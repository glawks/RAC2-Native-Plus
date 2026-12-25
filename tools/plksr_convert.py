# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 glawks
"""Convert a PLKSR-Rep checkpoint (.pth) into the flat float32 file Native+ embeds.

    python plksr_convert.py vipsl-plksr-rep.pth plksr-rep.bin [--sha256 HEX]

Standard library only: a PyTorch zip checkpoint is data.pkl plus raw storages. The pickle is read with
a restricted unpickler that only rebuilds tensors and plain containers, never arbitrary objects.
RepVGG 1x1 branches are folded into the 3x3 centre tap, as Icon Lab's reference/plksr_rep.py does.
Output: b"NPPLKSR1", u32 count, then per tensor u16 name length, name, u8 rank, u32 dims, float32 data.
"""
import argparse, collections, hashlib, pickle, re, struct, sys, zipfile
from pathlib import Path

DTYPES = {'FloatStorage': ('f', 4), 'HalfStorage': ('e', 2), 'DoubleStorage': ('d', 8), 'BFloat16Storage': ('bf16', 2)}


class Storage:
    def __init__(self, kind, data):
        fmt, size = DTYPES[kind]
        if len(data) % size: raise ValueError('storage size mismatch')
        if fmt == 'bf16':
            data = b''.join(b'\0\0' + data[i:i + 2] for i in range(0, len(data), 2)); fmt = 'f'; size = 4
        self.values = struct.unpack('<%d%s' % (len(data) // size, fmt), data)


class Tensor:
    def __init__(self, storage, offset, size, stride):
        self.shape = tuple(size)
        n = 1
        for d in size: n *= d
        if n == 0: self.values = []; return
        idx = [offset]
        for d, s in zip(size, stride): idx = [i + k * s for i in idx for k in range(d)]
        if max(idx) >= len(storage.values): raise ValueError('tensor outside its storage')
        self.values = [float(storage.values[i]) for i in idx]


def _rebuild_tensor(storage, offset, size, stride, *rest):
    return Tensor(storage, offset, size, stride)


def _rebuild_parameter(data, *rest):
    return data


class Loader(pickle.Unpickler):
    def __init__(self, f, archive, prefix):
        super().__init__(f); self.archive = archive; self.prefix = prefix; self.cache = {}

    def find_class(self, module, name):
        allowed = {('torch._utils', '_rebuild_tensor_v2'): _rebuild_tensor, ('torch._utils', '_rebuild_tensor'): _rebuild_tensor,
                   ('torch._utils', '_rebuild_parameter'): _rebuild_parameter, ('collections', 'OrderedDict'): collections.OrderedDict}
        if (module, name) in allowed: return allowed[(module, name)]
        if module == 'torch' and name in DTYPES: return name
        raise pickle.UnpicklingError(f'refusing {module}.{name}')

    def persistent_load(self, pid):
        if not isinstance(pid, tuple) or pid[0] != 'storage': raise pickle.UnpicklingError('unexpected persistent id')
        kind, key = pid[1], str(pid[2])
        if kind not in DTYPES: raise pickle.UnpicklingError(f'unsupported storage {kind}')
        if key not in self.cache: self.cache[key] = Storage(kind, self.archive.read(f'{self.prefix}data/{key}'))
        return self.cache[key]


def load_state(path):
    with zipfile.ZipFile(path) as z:
        pkl = [n for n in z.namelist() if n.endswith('data.pkl')]
        if len(pkl) != 1: raise ValueError('not a PyTorch zip checkpoint')
        prefix = pkl[0][:-len('data.pkl')]
        order = prefix + 'byteorder'
        if order in z.namelist() and z.read(order).strip() != b'little': raise ValueError('big-endian checkpoint')
        with z.open(pkl[0]) as f: state = Loader(f, z, prefix).load()
    for key in ('params_ema', 'params', 'state_dict'):
        if isinstance(state, dict) and isinstance(state.get(key), dict): state = state[key]; break
    return {k.removeprefix('module.'): v for k, v in state.items() if isinstance(v, Tensor)}


def folded(state, name):
    w, w1 = state[name + '.rbr_dense.weight'], state[name + '.rbr_1x1.weight']
    o, i, k, k2 = w.shape
    if k != k2 or k % 2 == 0 or w1.shape != (o, i, 1, 1): raise ValueError(f'{name}: unexpected RepVGG shapes')
    v = list(w.values)
    for a in range(o):
        for b in range(i): v[((a * i + b) * k + k // 2) * k + k // 2] += w1.values[a * i + b]
    bias = [x + y for x, y in zip(state[name + '.rbr_dense.bias'].values, state[name + '.rbr_1x1.bias'].values)]
    return (w.shape, v), ((o,), bias)


def convert(state):
    def plain(name): t, b = state[name + '.weight'], state[name + '.bias']; return (t.shape, t.values), (b.shape, b.values)
    blocks = sorted({int(k.split('.')[1]) for k in state if '.lk.' in k})
    if not blocks: raise ValueError('not a PLKSR-Rep checkpoint (no .lk. large-kernel weights)')
    last = max(int(k.split('.')[1]) for k in state if re.match(r'feats\.\d+\.', k))
    out = collections.OrderedDict()
    def put(name, wb): out[name + '_w'], out[name + '_b'] = wb
    put('head', plain('feats.0'))
    for n, i in enumerate(blocks):
        s = f'feats.{i}.'
        put(f'b{n}_mix1', folded(state, s + 'channe_mixer.conv1'))
        put(f'b{n}_mix2', folded(state, s + 'channe_mixer.conv2'))
        put(f'b{n}_lk', plain(s + 'lk.conv'))
        put(f'b{n}_attn', plain(s + 'attn.f.0'))
        put(f'b{n}_refine', plain(s + 'refine'))
    put('tail', plain(f'feats.{last}'))
    return out


def write(tensors, path):
    data = bytearray(b'NPPLKSR1' + struct.pack('<I', len(tensors)))
    for name, (shape, values) in tensors.items():
        n = 1
        for d in shape: n *= d
        if n != len(values): raise ValueError(f'{name}: shape/data mismatch')
        raw = name.encode()
        data += struct.pack('<H', len(raw)) + raw + struct.pack('<B', len(shape)) + struct.pack(f'<{len(shape)}I', *shape)
        data += struct.pack(f'<{n}f', *values)
    tmp = Path(str(path) + '.tmp'); tmp.write_bytes(bytes(data)); tmp.replace(path)
    return len(data)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('checkpoint', type=Path); ap.add_argument('output', type=Path); ap.add_argument('--sha256')
    a = ap.parse_args()
    raw = a.checkpoint.read_bytes()
    if a.sha256 and hashlib.sha256(raw).hexdigest() != a.sha256.lower():
        sys.exit(f'{a.checkpoint}: SHA-256 does not match the published PLKSR-Rep weights')
    tensors = convert(load_state(a.checkpoint))
    size = write(tensors, a.output)
    blocks = sum(1 for k in tensors if k.endswith('_lk_w'))
    print(f'PLKSR-Rep: {blocks} blocks, dim {tensors["head_w"][0][0]}, {size} bytes -> {a.output}')


if __name__ == '__main__':
    main()
