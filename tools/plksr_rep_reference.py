# SPDX-License-Identifier: GPL-3.0-only
# Copyright (c) 2026 glawks
"""PLKSR-Rep (team VIPSL, NTIRE 2026 Mobile Real-World SR), the "Detailed" network of Nanotech Upscaler.

Built from the checkpoint's own tensors, the same way Nanotech's tools/convert_weights.py reads it:
feats.0 conv, then PLK blocks (channel mixer: two RepVGG 3x3 convs with their 1x1 branches folded in
and GELU between; a large kernel on the first channels; a 3x3 sigmoid attention gate; a 1x1 refine
plus the block input), then a conv to 48 channels, a 4x pixel shuffle, plus the input repeated 4x4.
Weights are loaded with weights_only=True. Needs PyTorch and NumPy only (no Spandrel, no BasicSR).
"""
import torch
import torch.nn.functional as F

SHA256 = '2990afbf1460cf4b6cb6b34a5c2994ec6f4d3a64328565c87bd2fa85b23484af'
FILENAME = 'vipsl-plksr-rep.pth'
URL = 'https://drive.usercontent.google.com/download?export=download&confirm=t&id=1sfCu9c7Rr6legy6ShxwaxgNMgt0W3VJa'


def _state(path):
    state = torch.load(path, map_location='cpu', weights_only=True)
    for key in ('params_ema', 'params', 'state_dict'):
        if isinstance(state, dict) and isinstance(state.get(key), dict):
            state = state[key]
            break
    return {k.removeprefix('module.'): v.float() for k, v in state.items()}


def _folded(state, name):
    w = state[name + '.rbr_dense.weight'].clone()
    k = w.shape[-1]
    w[:, :, k // 2, k // 2] += state[name + '.rbr_1x1.weight'][:, :, 0, 0]
    return w, state[name + '.rbr_dense.bias'] + state[name + '.rbr_1x1.bias']


class PLKSRRep(torch.nn.Module):
    def __init__(self, state):
        super().__init__()
        blocks = sorted({int(k.split('.')[1]) for k in state if '.lk.' in k})
        if not blocks:
            raise ValueError('not a PLKSR-Rep checkpoint (no .lk. large-kernel weights)')
        last = max(int(k.split('.')[1]) for k in state if k.startswith('feats.'))
        p = {}

        def put(name, wb):
            p[name + '_w'], p[name + '_b'] = wb

        put('head', (state['feats.0.weight'], state['feats.0.bias']))
        for i in blocks:
            s = f'feats.{i}.'
            put(f'b{i}_mix1', _folded(state, s + 'channe_mixer.conv1'))
            put(f'b{i}_mix2', _folded(state, s + 'channe_mixer.conv2'))
            put(f'b{i}_lk', (state[s + 'lk.conv.weight'], state[s + 'lk.conv.bias']))
            put(f'b{i}_attn', (state[s + 'attn.f.0.weight'], state[s + 'attn.f.0.bias']))
            put(f'b{i}_refine', (state[s + 'refine.weight'], state[s + 'refine.bias']))
        put('tail', (state[f'feats.{last}.weight'], state[f'feats.{last}.bias']))
        for name, t in p.items():
            self.register_buffer(name, t.contiguous())
        self.blocks = blocks
        self.scale = int(round((self.tail_w.shape[0] // 3) ** 0.5))
        if self.scale ** 2 * 3 != self.tail_w.shape[0]:
            raise ValueError('unexpected output layer')

    @staticmethod
    def _conv(x, w, b):
        return F.conv2d(x, w, b, padding=w.shape[-1] // 2)

    def forward(self, x):
        c = self._conv
        f = c(x, self.head_w, self.head_b)
        for i in self.blocks:
            g = getattr
            t = F.gelu(c(f, g(self, f'b{i}_mix1_w'), g(self, f'b{i}_mix1_b')))
            t = c(t, g(self, f'b{i}_mix2_w'), g(self, f'b{i}_mix2_b'))
            lw = g(self, f'b{i}_lk_w')
            n = lw.shape[1]
            t = torch.cat([c(t[:, :n], lw, g(self, f'b{i}_lk_b')), t[:, n:]], 1)
            t = t * torch.sigmoid(c(t, g(self, f'b{i}_attn_w'), g(self, f'b{i}_attn_b')))
            f = c(t, g(self, f'b{i}_refine_w'), g(self, f'b{i}_refine_b')) + f
        out = F.pixel_shuffle(c(f, self.tail_w, self.tail_b), self.scale)
        return out + F.interpolate(x, scale_factor=self.scale, mode='nearest')


def load(path, device='cpu'):
    return PLKSRRep(_state(path)).to(device).eval()


def upscale(net, rgb, device='cpu', margin=8):
    """rgb: HxWx3 float32 array in 0..1. Edges are reflected so the network sees neighbours."""
    import numpy as np
    t = torch.from_numpy(np.ascontiguousarray(rgb)).permute(2, 0, 1).unsqueeze(0).to(device)
    m = min(margin, t.shape[-1] - 1, t.shape[-2] - 1)
    t = F.pad(t, (m, m, m, m), mode='reflect')
    with torch.inference_mode():
        y = net(t)
    s = net.scale * m
    y = y[..., s:y.shape[-2] - s, s:y.shape[-1] - s]
    return y.squeeze(0).clamp(0, 1).permute(1, 2, 0).cpu().numpy()
