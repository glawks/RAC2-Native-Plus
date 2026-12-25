// SPDX-License-Identifier: GPL-3.0-only
// Copyright (c) 2026 glawks
// Access to the converted PLKSR-Rep weights (tools/plksr_convert.py output).
// Windows: an RCDATA resource in this DLL, written by CMakeLists.txt.
// Elsewhere: the assembler puts the file in the library's read-only data.
#include <cstddef>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(NATIVEPLUS_PLKSR_BIN)
#ifdef __APPLE__
#define NATIVEPLUS_SYMBOL(name) "_" name
#define NATIVEPLUS_RODATA ".section __TEXT,__const\n"
#define NATIVEPLUS_RODATA_END ".text\n"
#define NATIVEPLUS_HIDDEN ".private_extern "
#else
#define NATIVEPLUS_SYMBOL(name) name
#define NATIVEPLUS_RODATA ".pushsection .rodata.nativeplus_plksr,\"a\",@progbits\n"
#define NATIVEPLUS_RODATA_END ".popsection\n"
#define NATIVEPLUS_HIDDEN ".hidden "
#endif
__asm__(NATIVEPLUS_RODATA
        ".globl " NATIVEPLUS_SYMBOL("nativeplus_plksr_begin") "\n"
        NATIVEPLUS_HIDDEN NATIVEPLUS_SYMBOL("nativeplus_plksr_begin") "\n"
        ".globl " NATIVEPLUS_SYMBOL("nativeplus_plksr_end") "\n"
        NATIVEPLUS_HIDDEN NATIVEPLUS_SYMBOL("nativeplus_plksr_end") "\n"
        ".p2align 4\n"
        NATIVEPLUS_SYMBOL("nativeplus_plksr_begin") ":\n"
        ".incbin \"" NATIVEPLUS_PLKSR_BIN "\"\n"
        NATIVEPLUS_SYMBOL("nativeplus_plksr_end") ":\n"
        ".byte 0\n"
        NATIVEPLUS_RODATA_END);
extern "C" __attribute__((visibility("hidden"))) const unsigned char nativeplus_plksr_begin[];
extern "C" __attribute__((visibility("hidden"))) const unsigned char nativeplus_plksr_end[];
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
    *data=nativeplus_plksr_begin;*size=static_cast<std::size_t>(nativeplus_plksr_end-nativeplus_plksr_begin);
    return *size!=0;
#else
    return false;
#endif
}
