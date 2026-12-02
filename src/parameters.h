// MIT. Stable parameter slots: Verbal's original 27 engine values, then Oscillator 2.
#pragma once
#include <cmath>
#include <algorithm>
#include <cstdio>
struct Parameter { const char *key, *name; double low, high, initial; bool stepped, logarithmic; };
constexpr Parameter parameters[] = {
 {"input","Input",0,2,0,true,false}, {"threshold","Gate",-70,-15,-42,false,false},
 {"confidence","Conf",.6,.99,.85,false,false}, {"octave","Octave",-3,3,0,true,false},
 {"mode","Pitch",0,1,1,true,false}, {"root","Root",0,11,0,true,false},
 {"scale","Scale",0,2,0,true,false}, {"wave","Legacy",0,3,0,true,false},
 {"tone","Tone",150,10000,1800,false,true}, {"glide","Glide",0,250,8,false,false},
 {"attack","Attack",1,100,3,false,true}, {"release","Release",10,800,70,false,true},
 {"output","Level",0,.8,.35,false,false}, {"dry","Voice",0,1,1,false,false},
 {"enabled","Enabled",0,1,1,true,false}, {"sensitivity","Express",.25,4,1,false,false},
 {"key","Key",0,26,25,true,false}, {"response","Track",0,2,0,true,false},
 {"midi_out","MIDIOut",0,1,0,true,false}, {"midi_channel","Channel",1,16,1,true,false},
 {"sound","Sound",0,7,0,true,false}, {"synth_on","SynthOn",0,1,1,true,false},
 {"mix","Mix",0,1,0,false,false}, {"midi_only","MIDIOnly",0,1,0,true,false},
 {"mic_gain","In Gain",-24,24,0,false,false}, {"chord","Chord",0,11,0,true,false},
 {"stability","Stable",0,100,30,false,false},
 {"osc2_wave","Osc2",0,7,1,true,false}, {"osc2_octave","Oct2",-2,2,0,true,false},
 {"osc2_detune","Detune",-50,50,7,false,false}, {"osc2_level","Blend",0,1,0,false,false}
};
constexpr int parameter_count = sizeof(parameters)/sizeof(parameters[0]);
inline double actual(int i,float v) {
 const auto &p=parameters[i];
 double x=p.logarithmic?p.low*std::pow(p.high/p.low,v):p.low+(p.high-p.low)*v;
 return p.stepped?std::round(x):x;
}
inline float normal(int i,double x) {
 const auto&p=parameters[i];
 return float(p.logarithmic?std::log(x/p.low)/std::log(p.high/p.low):(x-p.low)/(p.high-p.low));
}
inline float canonical(int i,float v) { return normal(i,actual(i,std::clamp(v,0.f,1.f))); }
struct Page { const char* name; int ids[3]; };
#ifdef VERBAL_INSTRUMENT
constexpr Page pages[] = {
 {"OSCILLATOR 1",{20,12,15}}, {"OSCILLATOR 2",{27,28,30}},
 {"TONE AND TUNE",{8,29,9}}, {"ENVELOPE",{10,11,15}}
};
#else
constexpr Page pages[] = {
 {"INPUT",{24,1,2}}, {"TRACKING",{17,26,3}}, {"SCALE",{5,6,25}},
 {"KEY",{16,4,0}}, {"OSCILLATOR 1",{20,12,15}},
 {"OSCILLATOR 2",{27,28,30}}, {"TONE AND TUNE",{8,29,9}},
 {"ENVELOPE",{10,11,15}}, {"MIXER",{22,13,12}}
};
#endif
constexpr int page_count = sizeof(pages)/sizeof(pages[0]);
inline void value_text(int i,float v,char*b,size_t size) {
 double x=actual(i,v); int n=int(std::round(x));
 const char* waves[]={"SINE","SAW","SQUARE","TRI","BASS","LEAD","ORGAN","FM BELL"};
 const char* notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 if(i==20||i==27) std::snprintf(b,size,"%s",waves[n]);
 else if(i==0) std::snprintf(b,size,"%s",n==0?"LEFT":n==1?"RIGHT":"STEREO");
 else if(i==5) std::snprintf(b,size,"%s",notes[n]);
 else if(i==6) std::snprintf(b,size,"%s",n==0?"CHROM":n==1?"MAJOR":"MINOR");
 else if(i==16) { if(n==0)std::snprintf(b,size,"CUSTOM");else if(n>=25)std::snprintf(b,size,"%s",n==25?"CHROM":"FREE");else std::snprintf(b,size,"%s %s",notes[(n-1)%12],n<=12?"MAJ":"MIN"); }
 else if(i==17) std::snprintf(b,size,"%s",n==0?"FAST":n==1?"NORMAL":"STABLE");
 else if(i==4) std::snprintf(b,size,"%s",n?"SNAP":"FREE");
 else if(i==25) { const char* names[]={"MONO","SCALE 3RD","TRIAD","SCALE 7TH","MAJOR","MINOR","SUS2","SUS4","5TH","OCTAVE","MAJ7","MIN7"};std::snprintf(b,size,"%s",names[n]); }
 else if(i==24||i==1) std::snprintf(b,size,"%.1f DB",x);
 else if(i==8) std::snprintf(b,size,"%.0f HZ",x);
 else if(i==9||i==10||i==11) std::snprintf(b,size,"%.0f MS",x);
 else if(i==29) std::snprintf(b,size,"%.0f CT",x);
 else if(i==3||i==28) std::snprintf(b,size,"%d OCT",n);
 else if(i==12||i==13||i==30) std::snprintf(b,size,"%.0f%%",x*100);
 else if(i==15) std::snprintf(b,size,"%.2f X",x);
 else if(i==22) std::snprintf(b,size,"%.0f%% VOX",x*100);
 else if(i==26) std::snprintf(b,size,"%.0f%%",x);
 else std::snprintf(b,size,"%.2f",x);
}
