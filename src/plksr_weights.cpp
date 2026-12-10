// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// Access to the converted PLKSR-Rep weights (tools/plksr_convert.py output).
// Windows: an RCDATA resource in this DLL, written by CMakeLists.txt.
// Elsewhere (development builds): the file path the build passes in.
#include <cstddef>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fstream>
#include <iterator>
#include <mutex>
#include <vector>
#endif
#ifndef NATIVEPLUS_PLKSR_RESOURCE
#define NATIVEPLUS_PLKSR_RESOURCE 1201
#endif
bool nativeplus_plksr_weights(const unsigned char** data,std::size_t* size){
    if(!data||!size)return false;
    *data=nullptr;*size=0;
#ifdef _WIN32
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&nativeplus_plksr_weights),&module))return false;
    HRSRC info=FindResourceW(module,MAKEINTRESOURCEW(NATIVEPLUS_PLKSR_RESOURCE),MAKEINTRESOURCEW(10)); // RT_RCDATA
    if(!info)return false;
    HGLOBAL handle=LoadResource(module,info);const DWORD bytes=SizeofResource(module,info);
    const void* p=handle?LockResource(handle):nullptr;
    if(!p||!bytes)return false;
    *data=static_cast<const unsigned char*>(p);*size=bytes;return true;
#elif defined(NATIVEPLUS_PLKSR_BIN)
    static std::once_flag once;static std::vector<unsigned char> bytes;
    std::call_once(once,[]{std::ifstream f(NATIVEPLUS_PLKSR_BIN,std::ios::binary);if(f)bytes.assign(std::istreambuf_iterator<char>(f),{});});
    if(bytes.empty())return false;
    *data=bytes.data();*size=bytes.size();return true;
#else
    return false;
#endif
}
