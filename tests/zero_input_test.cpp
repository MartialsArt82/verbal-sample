// SPDX-License-Identifier: MIT
// Copyright (C) 2026 Paul Weigl
// A zero-input instrument must not inspect even a host-supplied dummy input table.
#include "vst2_abi.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>
int main(int argc, char** argv) {
    const char* path=argc>1?argv[1]:"build/native/VerbalInstrument.so";
    void* lib=dlopen(path,RTLD_NOW); assert(lib);
    auto entry=reinterpret_cast<Vst2Effect*(*)(Vst2Host)>(dlsym(lib,"VSTPluginMain")); assert(entry);
    auto* effect=entry(nullptr); assert(effect && effect->inputs==0);
    effect->dispatcher(effect,10,0,0,nullptr,48000);
    const size_t page=size_t(sysconf(_SC_PAGESIZE));
    void* memory=mmap(nullptr,2*page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
    assert(memory!=MAP_FAILED);
    assert(mprotect(static_cast<char*>(memory)+page,page,PROT_NONE)==0);
    // Match Melodee's legal one-slot dummy array: slot 0 exists; slot 1 is inaccessible.
    float silent[128]{},left[128]{},right[128]{};
    auto** inputs=reinterpret_cast<float**>(static_cast<char*>(memory)+page-sizeof(float*));
    inputs[0]=silent;
    float* outputs[]={left,right};
    effect->process_replacing(effect,inputs,outputs,128);
    for(float sample:left)assert(std::isfinite(sample));
    // No input pointers at all must be accepted as well.
    effect->process_replacing(effect,nullptr,outputs,128);
    effect->dispatcher(effect,1,0,0,nullptr,0);
    dlclose(lib);assert(munmap(memory,2*page)==0);
    std::puts("Zero-input instrument: guarded one-slot host table and nullptr passed");
}
