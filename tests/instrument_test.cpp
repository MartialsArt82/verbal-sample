#include "vst2_abi.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <dlfcn.h>
#include <cstring>
struct Midi {int32_t type=1,size=32,delta=0,flags=0,len=0,offset=0;uint8_t data[4]{};char rest[4]{};};
struct Events {int32_t count=1;intptr_t reserved=0;void* events[1];};
int main(){
    void*lib=dlopen("build/native/VerbalInstrument.so",RTLD_NOW);assert(lib);
    auto entry=reinterpret_cast<Vst2Effect*(*)(Vst2Host)>(dlsym(lib,"VSTPluginMain"));assert(entry);auto*e=entry(nullptr);assert(e&&e->unique_id==0x56625369&&(e->flags&(1<<8))&&e->inputs==0);
    e->dispatcher(e,10,0,0,nullptr,48000);Midi m;Events events;events.events[0]=&m;m.data[0]=0x90;m.data[1]=69;m.data[2]=100;e->dispatcher(e,25,0,0,&events,0);
    float a[128],b[128];float*out[]={a,b};double energy=0;
    for(int k=0;k<200;k++){e->process_replacing(e,nullptr,out,128);for(float v:a){assert(std::isfinite(v));energy+=v*v;}}
    assert(energy>1);
    e->set_parameter(e,15,0); // Expression 0.25x: keep the original parameter slot.
    for(int k=0;k<50;k++)e->process_replacing(e,nullptr,out,128);
    double quiet_energy=0;
    for(int k=0;k<200;k++){e->process_replacing(e,nullptr,out,128);for(float v:a)quiet_energy+=v*v;}
    assert(quiet_energy<energy*.2);
    m.data[0]=0x80;m.data[2]=0;e->dispatcher(e,25,0,0,&events,0);
    for(int k=0;k<1000;k++)e->process_replacing(e,nullptr,out,128);
    for(float v:a)assert(std::fabs(v)<.0001);
    e->dispatcher(e,1,0,0,nullptr,0);dlclose(lib);std::puts("MIDI instrument ABI, polyphonic-engine note on/off and silence passed");
}
