// MIT. Load the built shared object through its public ABI, not a linked test copy.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include "vst2_abi.h"
#include <sample_screen.h>
static intptr_t host(Vst2Effect*,int32_t op,int32_t,intptr_t,void*p,float){return op==37&&p&&!std::strcmp((char*)p,SAMPLE_SCREEN_VST2_CANDO)?1:0;}
int main(){
 void*lib=dlopen("build/native/VerbalSample.so",RTLD_NOW|RTLD_LOCAL);if(!lib){std::puts(dlerror());return 1;}
 auto entry=reinterpret_cast<Vst2Effect*(*)(Vst2Host)>(dlsym(lib,"VSTPluginMain"));assert(entry);auto*e=entry(host);assert(e&&e->magic==vst2_magic&&e->params==31);
 e->dispatcher(e,0,0,0,nullptr,0);e->dispatcher(e,10,0,0,nullptr,48000);char name[64]{};e->dispatcher(e,45,0,0,name,0);assert(!std::strcmp(name,"Verbal Sample"));
 assert(e->dispatcher(e,51,0,0,(void*)SAMPLE_SCREEN_VST2_CANDO,0)==1);
 auto*screen=reinterpret_cast<const sample_screen_t*>(e->dispatcher(e,50,SAMPLE_SCREEN_VST2,0,nullptr,0));assert(screen&&screen->input&&screen->draw&&screen->controls);
 float in1[128],in2[128],out1[128],out2[128];float*in[]={in1,in2},*out[]={out1,out2};double energy=0;
 for(int block=0;block<500;block++){for(int k=0;k<128;k++)in1[k]=in2[k]=.15f*std::sin(6.28318530718*220*(block*128+k)/48000.);e->process_replacing(e,in,out,128);for(float v:out1){assert(std::isfinite(v));energy+=v*v;}}
 assert(energy>1);e->dispatcher(e,1,0,0,nullptr,0);dlclose(lib);std::puts("Shared-library ABI load and microphone-to-synth processing passed");
}
