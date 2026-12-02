// MIT. Verbal Sample 0.2.2: native Melodee preference + SDK compatibility adapter.
#include <sample_screen.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include "parameters.h"
#include "vst2_abi.h"
extern "C" {
#include "engine.h"
}
#include "canvas.h"

namespace {
#ifdef VERBAL_INSTRUMENT
constexpr uint32_t version=202, uid=0x56625369; // VbSi
#else
constexpr uint32_t version=202, uid=0x5662536d;
#endif // VbSm; independent from Live III Verbal PwVs.
constexpr uint32_t bg=0x373c42, text=0xf0f0ee, dim=0xa7adb4, card=0x15191e;
constexpr uint32_t colours[3]={0xff596e,0x52da9a,0x6ab5ff};
struct Plugin {
 Vst2Effect effect{}; Vst2Host host=nullptr; bool screens=false, native_ui=false;
 const mpc_engine_t* api=mpc_engine(); void* engine=nullptr;
 std::atomic<float> values[parameter_count]; float applied[parameter_count];
 std::atomic<int> note{-1}, mask{0}, meter{0};
 std::atomic<uint32_t> revision{1};
 std::atomic<bool> reset_requested{false};
 std::array<std::array<uint8_t,3>,256> midi_pending{}; unsigned midi_count=0;
 double rate=48000, clock=0; uint64_t input_count=0, rendered=0;
 int16_t input_block[128]{}; float output_ring[512][2]{}; float previous_input[2]{};
 unsigned fill=0, snapshot_frames=0;
 int page=0, pending=0; bool choosing=true;
 uint32_t drawn_revision=0; int drawn_note=-2,drawn_mask=-1,drawn_meter=-1;
 int drawn_page=-1,drawn_pending=-1; bool drawn_choosing=false;
 int16_t drawn_pots[3]={-2,-2,-2}; uint8_t drawn_live[3]={2,2,2};
 uint32_t drawn_area=99,drawn_width=0,drawn_height=0;
 struct Chunk { uint32_t magic,version,count; float values[parameter_count]; } chunk{};
 Plugin() {
  engine=api->create(nullptr);
  for(int i=0;i<parameter_count;i++){values[i].store(normal(i,parameters[i].initial));applied[i]=-1;}
 }
 ~Plugin(){if(engine)api->destroy(engine);}
 float value(int i)const{return values[i].load(std::memory_order_relaxed);}
 void set(int i,float v){if(i<0||i>=parameter_count||!std::isfinite(v))return; values[i].store(canonical(i,v),std::memory_order_relaxed);
  if(i==5||i==6)values[16].store(0.f,std::memory_order_relaxed);
  if(i==16&&actual(i,canonical(i,v))>=1)values[4].store(actual(i,canonical(i,v))>=26?0.f:1.f,std::memory_order_relaxed);
  revision.fetch_add(1,std::memory_order_relaxed);}
 void apply() {
  // Only the audio thread touches the engine. UI/host parameters are atomic mailboxes.
  bool changed=false;
  for(int i=0;i<parameter_count;i++){float v=value(i);if(v==applied[i])continue;changed=true;
   char b[40];std::snprintf(b,sizeof b,"%.9g",actual(i,v));api->set_param(engine,parameters[i].key,b);applied[i]=v;
  }
  if(changed){char b[40];std::snprintf(b,sizeof b,"%.9g",actual(16,value(16)));api->set_param(engine,"key",b);std::snprintf(b,sizeof b,"%.9g",actual(4,value(4)));api->set_param(engine,"mode",b);}
 }
 void reset(){clock=0;input_count=rendered=0;fill=snapshot_frames=0;std::memset(output_ring,0,sizeof output_ring);std::memset(previous_input,0,sizeof previous_input);api->set_param(engine,"transport","0");}
 void process(float**in,float**out,int n) {
#ifdef VERBAL_INSTRUMENT
  // VST2 numInputs == 0: a host may pass nullptr or a dummy table of ANY size.
  // Never inspect that table; microphone capture belongs to the Melodee host.
  (void)in;
#endif
  if(n<=0||!out||!out[0]||!out[1])return;
  if(!engine){std::fill_n(out[0],n,0);std::fill_n(out[1],n,0);return;}
  if(reset_requested.exchange(false))reset();
  apply();
  for(unsigned i=0;i<midi_count;i++)api->midi(engine,midi_pending[i].data(),3);
  midi_count=0;
  const double ratio=44100./rate;
  for(int f=0;f<n;f++){
   float x[2]={0,0};
#ifndef VERBAL_INSTRUMENT
   x[0]=in&&in[0]?in[0][f]:0;
   x[1]=in&&in[1]?in[1][f]:0;
#endif
   for(float &v:x)if(!std::isfinite(v))v=0; // A faulty upstream source must not poison the detector.
   double old_clock=clock;clock+=ratio;
   while(double(input_count+1)<=clock){
    const double t=std::clamp((double(input_count+1)-old_clock)/ratio,0.,1.);
    for(int c=0;c<2;c++)input_block[2*fill+c]=int16_t(std::lrint(std::clamp(previous_input[c]+float(t)*(x[c]-previous_input[c]),-1.f,.999969f)*32768));
    ++input_count;
    if(++fill==64){
     int16_t block[128];api->process(engine,input_block,block,64);fill=0;
     for(int k=0;k<64;k++,rendered++)for(int c=0;c<2;c++)output_ring[rendered%512][c]=block[2*k+c]/32768.f;
     snapshot_frames+=64;
     if(snapshot_frames>=1470){snapshot_frames=0;char b[64];
      api->get_param(engine,"sample_note",b,sizeof b);note.store(std::atoi(b));
      api->get_param(engine,"sample_mask",b,sizeof b);mask.store(std::atoi(b));
      api->get_param(engine,"input_meter",b,sizeof b);meter.store(int(std::atof(b)*100));
     }
    }
   }
   previous_input[0]=x[0];previous_input[1]=x[1];
   // Fixed 128 engine-frame headroom decouples 64-frame processing from host block size.
   double at=clock-128;
   if(at<0){out[0][f]=out[1][f]=0;continue;}
   uint64_t i=uint64_t(at);float t=float(at-double(i));
   if(i+1>=rendered){out[0][f]=out[1][f]=0;continue;}
   for(int c=0;c<2;c++)out[c][f]=output_ring[i%512][c]+t*(output_ring[(i+1)%512][c]-output_ring[i%512][c]);
  }
 }
};
Plugin& of(Vst2Effect*e){return *static_cast<Plugin*>(e->object);}
Plugin& of(const void*e){return of(static_cast<Vst2Effect*>(const_cast<void*>(e)));}
void copy(void* ptr,const char*s,size_t n=64){if(!ptr||!n)return;size_t len=std::min(n-1,std::strlen(s));std::memcpy(ptr,s,len);static_cast<char*>(ptr)[len]=0;}

bool draw(const void* e,const sample_screen_frame_t*f){
 if(!f||!f->pixels||f->stride<f->width||f->width<240||f->width>320||f->height<96||f->height>240)return false;
 auto&s=of(e);uint32_t rev=s.revision.load();int note=s.note.load(),mask=s.mask.load(),meter=s.meter.load();
 bool changed=f->redraw_all||rev!=s.drawn_revision||note!=s.drawn_note||mask!=s.drawn_mask||meter!=s.drawn_meter||s.page!=s.drawn_page||s.pending!=s.drawn_pending||s.choosing!=s.drawn_choosing||f->area!=s.drawn_area||f->width!=s.drawn_width||f->height!=s.drawn_height;
 for(int k=0;k<3;k++)changed=changed||f->pots[k]!=s.drawn_pots[k]||f->pots_live[k]!=s.drawn_live[k];
 if(!changed)return false;
 Canvas g{f->pixels,int(f->width),int(f->height),int(f->stride)};
 // A quiet brushed surface; static lines, no full-screen animation.
 for(int y=0;y<g.h;y++)g.fill(0,y,g.w,1,bg+uint32_t(y%4==0?0x020202:0));
 g.print(8,7,"VERBAL",text);g.print(g.w-66,10,"0.2.2",dim,1);
 int showing=s.choosing?s.pending:s.page;
 g.print(8,28,pages[showing].name,colours[1],1);
 char status[48];
 const char*names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 if(note>=0)std::snprintf(status,sizeof status,"%s%d",names[note%12],note/12-1);else std::snprintf(status,sizeof status,"SING / HUM");
 g.print(8,43,status,text,1);
 int mw=g.w/2;g.fill(g.w-mw-8,43,mw,7,card);
 for(int x=0;x<mw*std::clamp(meter,0,100)/100;x++)g.fill(g.w-mw-8+x,43,1,7,x>mw*.9?colours[0]:x>mw*.75?0xffc15c:colours[1]);
 if(s.choosing){
  if(g.h<130){
   g.fill(6,57,g.w-12,g.h-73,card);
   g.print(16,65,pages[showing].name,colours[1],1);
  }else{
   g.fill(6,61,g.w-12,g.h-85,card);
   g.print(16,73,"CHOOSE A PAGE",text,1);
   g.print(16,g.h<175?87:94,pages[showing].name,colours[1],g.h>=175&&g.w>=300?2:1);
   g.print(16,std::min(123,g.h-40),"WHEEL OR -/+ TO BROWSE",dim,1);
  }
 }else{
  const bool tiny=g.h<130,small=g.h<175;int cy=small?92:106;int radius=small?14:23;
  for(int k=0;k<3;k++){
   int x=k*g.w/3,w=g.w/3,id=pages[s.page].ids[k];float v=s.value(id);
   g.fill(x+3,tiny?57:60,w-6,tiny?22:(small?65:92),card);
   char label[32];std::snprintf(label,sizeof label,"%s",parameters[id].name);for(char*c=label;*c;c++)if(*c>='a'&&*c<='z')*c-=32;
   g.fill(x+5,tiny?58:64,w-10,9,card);g.print(x+8,tiny?59:66,label,colours[k],1);
   if(tiny){char b[32];value_text(id,v,b,sizeof b);g.print(x+8,71,b,text,1);continue;}
   float cx=x+w/2.f;
   g.disc(cx,cy,radius+2,0x090c10);g.disc(cx,cy,radius,0xcdd1d5);
   float a=-2.3562f+4.7124f*v;g.disc(cx+std::sin(a)*(radius-5),cy-std::cos(a)*(radius-5),3.5f,k==0?0x9e1230:k==1?0x005b36:0x16449c);
   char b[32];value_text(id,v,b,sizeof b);g.print(x+8,cy+radius+7,b,text,1);
  }
  if(!small){
   // Eight octaves: C0 through B7, with actual-register highlighting.
   const float kw=(g.w-14)/56.f;const int base=7,top=163,kh=std::max(12,g.h-190);
   const int white[]={0,2,4,5,7,9,11},black[]={1,3,6,8,10},after[]={0,1,3,4,5};
   auto lit=[&](int n){return note>=0&&n>=note&&n<=note+12&&(mask&(1<<(n%12)));};
   for(int o=0;o<8;o++){
    for(int k=0;k<7;k++){int n=12+o*12+white[k];g.fill(int(base+(o*7+k)*kw),top,std::max(1,int(kw)-1),kh,lit(n)?colours[1]:0xe5e7e8);}
    for(int k=0;k<5;k++){int n=12+o*12+black[k];g.fill(int(base+(o*7+after[k]+1)*kw-kw*.3f),top,std::max(1,int(kw*.6f)),kh*2/3,lit(n)?colours[1]:0x11151b);}
   }
  }
 }
 g.print(8,g.h-12,s.choosing?"PUSH TO OPEN   K1-K3 AFTER OPEN":"PUSH PAGES    K1-K3 EDIT",dim,1);
 s.drawn_revision=rev;s.drawn_note=note;s.drawn_mask=mask;s.drawn_meter=meter;s.drawn_page=s.page;s.drawn_pending=s.pending;s.drawn_choosing=s.choosing;s.drawn_area=f->area;s.drawn_width=f->width;s.drawn_height=f->height;
 for(int k=0;k<3;k++){s.drawn_pots[k]=f->pots[k];s.drawn_live[k]=f->pots_live[k];}
 return true;
}
bool input(const void*e,const sample_screen_input_t*in){
 if(!in)return false;
 auto&s=of(e);
 if(in->kind==SAMPLE_SCREEN_PUSH){s.choosing=!s.choosing;if(!s.choosing)s.page=s.pending;else s.pending=s.page;return true;}
 if(in->kind==SAMPLE_SCREEN_WHEEL||in->kind==SAMPLE_SCREEN_STEP){
  if(!s.choosing){s.choosing=true;s.pending=s.page;}
  // Clamp rather than wrap: arbitrarily large host deltas are safe.
  int64_t next=int64_t(s.pending)+in->value;s.pending=int(std::clamp<int64_t>(next,0,page_count-1));return true;
 }
 return false;
}
void controls(const void*e,uint32_t ids[3]){auto&s=of(e);for(int k=0;k<3;k++)ids[k]=s.choosing?SAMPLE_SCREEN_NO_CONTROL:uint32_t(pages[s.page].ids[k]);}
const sample_screen_t screen{draw,input,controls};
intptr_t dispatch(Vst2Effect*e,int32_t op,int32_t index,intptr_t value,void*ptr,float opt){
 auto&s=of(e);
 switch(op){
 case 0:s.native_ui=s.host&&s.host(e,37,0,0,(void*)"verbal.native-ui/1",0)==1;s.screens=!s.native_ui&&s.host&&s.host(e,37,0,0,(void*)SAMPLE_SCREEN_VST2_CANDO,0)==1;return 0;
 case 1:delete &s;return 0;
 case 3:copy(ptr,"Default",24);return 1;
 case 6:copy(ptr,"",8);return 0;
 case 7:if(index>=0&&index<parameter_count){char b[40];value_text(index,s.value(index),b,sizeof b);copy(ptr,b,8);}return 0;
 case 8:if(index>=0&&index<parameter_count)copy(ptr,parameters[index].name,8);return 0;
 case 10:if(std::isfinite(opt)&&opt>=8000&&opt<=192000){s.rate=opt;e->initial_delay=int(std::ceil(128.*s.rate/44100.));s.reset_requested.store(true);}return 0;
 case 11:return 0;
 case 12:s.reset_requested.store(true);return 0;
 case 23:if(!ptr)return 0;s.chunk.magic=uid;s.chunk.version=1;s.chunk.count=parameter_count;for(int i=0;i<parameter_count;i++)s.chunk.values[i]=s.value(i);*static_cast<void**>(ptr)=&s.chunk;return sizeof(s.chunk);
 case 24:{if(!ptr||value!=sizeof(s.chunk))return 0;Plugin::Chunk c;std::memcpy(&c,ptr,sizeof c);if(c.magic!=uid||c.version!=1||c.count!=parameter_count)return 0;for(float v:c.values)if(!std::isfinite(v)||v<0||v>1)return 0;for(int i=0;i<parameter_count;i++)s.values[i].store(canonical(i,c.values[i]));s.revision.fetch_add(1);return 1;}
#ifdef VERBAL_INSTRUMENT
 case 25:{
  struct Events {int32_t count;intptr_t reserved;void* events[1];};
  struct MidiEvent {int32_t type,size,delta,flags,note_length,note_offset;uint8_t data[4];char rest[4];};
  if(!ptr)return 0;
  auto*events=static_cast<Events*>(ptr);
  for(int i=0;i<std::clamp(events->count,0,256);i++){auto*m=static_cast<MidiEvent*>(events->events[i]);if(m&&m->type==1&&m->size>=24&&s.midi_count<s.midi_pending.size())s.midi_pending[s.midi_count++]={m->data[0],m->data[1],m->data[2]};}
  return 1;
 }
#endif
 case 26:return index>=0&&index<parameter_count;
 case 35:
#ifdef VERBAL_INSTRUMENT
 return 2;
#else
 return 1;
#endif // effect category
 case 45:case 48:
#ifdef VERBAL_INSTRUMENT
 copy(ptr,"Verbal Instrument");
#else
 copy(ptr,"Verbal Sample");
#endif
 return 1;
 case 47:copy(ptr,"Paul Weigl");return 1;
 case 49:return version;
 case 50:return !s.native_ui&&index==SAMPLE_SCREEN_VST2?reinterpret_cast<intptr_t>(&screen):0;
 case 51:
#ifdef VERBAL_INSTRUMENT
 if(ptr&&!std::strcmp(static_cast<const char*>(ptr),"receiveVstMidiEvent"))return 1;
#endif
 return !s.native_ui&&ptr&&!std::strcmp(static_cast<const char*>(ptr),SAMPLE_SCREEN_VST2_CANDO)?1:0;
 case 58:return 2400;
 default:return 0;
 }
}
}
extern "C" __attribute__((visibility("default"))) Vst2Effect* VSTPluginMain(Vst2Host host){
 auto*s=new(std::nothrow)Plugin;if(!s)return nullptr;if(!s->engine){delete s;return nullptr;}
 s->host=host;auto&e=s->effect;e.magic=vst2_magic;e.dispatcher=dispatch;e.object=s;e.programs=1;e.params=parameter_count;e.inputs=e.outputs=2;e.flags=vst2_can_replace|(1<<5);
#ifdef VERBAL_INSTRUMENT
 e.flags|=1<<8;e.inputs=0;
#endif
 e.unique_id=uid;e.version=version;e.initial_delay=140;
 e.set_parameter=[](Vst2Effect*e,int32_t i,float v){of(e).set(i,v);};
 e.get_parameter=[](Vst2Effect*e,int32_t i){return i>=0&&i<parameter_count?of(e).value(i):0.f;};
 e.process_replacing=[](Vst2Effect*e,float**in,float**out,int32_t n){auto&s=of(e);s.process(in,out,n);if(s.screens&&s.host)s.host(e,35,SAMPLE_SCREEN_VST2,0,nullptr,0);};
 return &e;
}
