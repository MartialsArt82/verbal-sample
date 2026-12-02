/* Verbal Sample: derived from Verbal 0.2.1, Paul Weigl. MIT license. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "midi_out.h"
#include "patch_sync.h"
#if defined(VS_DIAGNOSTICS) && !defined(VOICESYNTH_PLAYER)
#define VD_ENABLED 1
#include "diagnostics_impl.h"
#endif
#define SR 44100.0
#define DS 4
#define N 512
#define PI 3.14159265358979323846
#ifdef VOICESYNTH_PLAYER
#define NP 31
#define VOICE_DEFAULT 0
#define STATE_TAG "VS2"
#define EFFECT_VALUES(...) , __VA_ARGS__
#else
#define NP 31
#define VOICE_DEFAULT 1
#define STATE_TAG "VS6"
#define EFFECT_VALUES(...) , __VA_ARGS__
#endif
#ifdef VOICESYNTH_PLAYER
#define PLAYER_VOICES 16
typedef struct {double phase,phase2,freq,amp,filter,velocity;int note,channel,held;unsigned age;} PlayerVoice;
#endif
/* Append only: the first 21 stored engine values and 23 host slots are stable. */
static const char *keys[NP]={"input","threshold","confidence","octave","mode","root","scale","wave","tone","glide","attack","release","output","dry","enabled","sensitivity","key","response","midi_out","midi_channel","sound" EFFECT_VALUES("synth_on","mix","midi_only","mic_gain","chord","stability","osc2_wave","osc2_octave","osc2_detune","osc2_level")};
static const double defaults[NP]={0,-42,.85,0,1,0,0,0,1800,8,3,70,.35,VOICE_DEFAULT,1,1,25,1,0,1,0 EFFECT_VALUES(1,0,0,0,0,0,1,0,7,0)};
static const double lo[NP]={0,-70,.6,-3,0,0,0,0,150,0,1,10,0,0,0,.25,0,0,0,1,0 EFFECT_VALUES(0,0,0,-24,0,0,0,-2,-50,0)};
static const double hi[NP]={2,-15,.99,3,1,11,2,3,10000,250,100,800,.8,1,1,4,26,2,1,16,7 EFFECT_VALUES(1,1,1,24,11,100,7,2,50,1)};
typedef struct {
#ifdef VD_ENABLED
 vd_state diag;
#endif
 double p[NP],ring[N],work[N],diff[172];
 int pos,count,dec,hop;double lp1,lp2,dc,phase,freq,target,amp,filter,hz,quality,rms;
 int voiced,stable;double pending,note,raw_note;int last_note,last_channel,midi_note;double velocity;
 vs_midi *midi;
 vs_patch *patch;unsigned ui_dirty;
#ifdef VOICESYNTH_PLAYER
 PlayerVoice voices[PLAYER_VOICES];unsigned voice_age;double poly_gain;
 int patch_live;
#endif
#ifndef VOICESYNTH_PLAYER
 double input_gain,wet_gain,dry_gain,input_meter;
 double chord_phase[3],chord_mix[3],chord_semi[3];
 double osc2_phase[4],osc2_gain;
 int active_notes[4],active_count;
 int candidate_note,candidate_frames,bad_frames,clear_frames;
 double clear_low,clear_high;
 double pitch_history[3];int pitch_count,pitch_pos;
 /* UI-only snapshots: no detector dwell, audio buffering or stored parameters. */
 int feedback[48],feedback_frames,feedback_base;
 uint64_t feedback_dirty;
 char feedback_labels[12][24];
#endif
} Voice;
static double clamp(double v,double a,double b){return v<a?a:v>b?b:v;}
#ifndef VOICESYNTH_PLAYER
static void feedback_update(Voice*s);
static int chord_notes(Voice*s,int base,int notes[4]);
static int feedback_get(Voice*s,const char*k,char*b,int n);
#endif
#ifdef VD_ENABLED
static void diag_send(Voice*s,uint8_t st,uint8_t n,uint8_t v){vd_midi(&s->diag,st,n,v);vs_midi_send(s->midi,st,n,v);}
#define SEND(s,st,n,v) diag_send(s,st,n,v)
static void diag_pitch(Voice*s){
 if(!s->diag.enabled)return;
 vd_record r={0};r.type=VD_PITCH;r.sample=s->diag.current+1;
 r.valid=s->diag.valid;r.hz=s->hz;r.quality=s->quality;r.rms=s->rms;
 r.voiced=s->voiced;r.note=s->note;r.raw_note=s->raw_note;
 r.candidate=s->candidate_note;r.candidate_frames=s->candidate_frames;r.bad_frames=s->bad_frames;vd_push(&s->diag,&r);
}
#else
#define SEND(s,st,n,v) vs_midi_send((s)->midi,st,n,v)
#endif
static void note_off(Voice*s){
#ifndef VOICESYNTH_PLAYER
 for(int i=0;i<s->active_count;i++)SEND(s,0x80|s->last_channel,(uint8_t)s->active_notes[i],0);
 s->active_count=0;s->last_note=-1;
#else
 if(s->last_note>=0){SEND(s,0x80|s->last_channel,(uint8_t)s->last_note,0);s->last_note=-1;}
#endif
}
static void *create(const char *dir){(void)dir;Voice*s=calloc(1,sizeof *s);if(!s)return NULL;
 memcpy(s->p,defaults,sizeof defaults);s->freq=s->target=220;s->last_note=s->midi_note=-1;
 s->patch=vs_patch_open();
#ifndef VOICESYNTH_PLAYER
 s->input_gain=1;s->wet_gain=defaults[12];
 s->midi=vs_midi_create();
 s->feedback_base=48;feedback_update(s);
#ifdef VD_ENABLED
 vd_open(&s->diag);
#endif
#else
 s->poly_gain=1;for(int i=0;i<PLAYER_VOICES;i++)s->voices[i].note=-1;
#endif
 return s;
}
static void destroy(void*v){Voice*s=v;note_off(s);
#ifdef VD_ENABLED
 vd_close(&s->diag);
#endif
vs_midi_destroy(s->midi);vs_patch_close(s->patch);free(s);}
static void midi(void*v,const uint8_t*m,int n){Voice*s=v;(void)s;(void)m;(void)n;
#ifdef VOICESYNTH_PLAYER
 if(n<3)return;
 int type=m[0]&0xf0;
 if(m[1]>127||m[2]>127)return;
 int channel=m[0]&15;
 if(type==0x90&&m[2]){
  int pick=-1;
  for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].held&&s->voices[i].note==m[1]&&s->voices[i].channel==channel){pick=i;break;}
  if(pick<0)for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].note<0){pick=i;break;}
  if(pick<0)for(int i=0;i<PLAYER_VOICES;i++)if(!s->voices[i].held&&(pick<0||s->voices[i].amp<s->voices[pick].amp))pick=i;
  if(pick<0){pick=0;for(int i=1;i<PLAYER_VOICES;i++)if(s->voices[i].age<s->voices[pick].age)pick=i;}
  PlayerVoice*voice=&s->voices[pick];int was=voice->held&&voice->note==m[1]&&voice->channel==channel;
  if(!was)memset(voice,0,sizeof *voice);
  voice->note=m[1];voice->channel=channel;voice->held=1;voice->velocity=m[2]/127.;voice->age=++s->voice_age;
  double target=440*pow(2,(m[1]+12*round(s->p[3])-69)/12.);if(!was)voice->freq=target;
  s->midi_note=m[1];s->target=target;
 }else if(type==0x80||(type==0x90&&!m[2])){
  for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].note==m[1]&&s->voices[i].channel==channel)s->voices[i].held=0;
 }else if(type==0xb0&&(m[1]==120||m[1]==123)){
  for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].channel==channel){s->voices[i].held=0;if(m[1]==120){s->voices[i].note=-1;s->voices[i].amp=0;}}
 }
 s->voiced=0;unsigned newest=0;s->midi_note=-1;
 for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].held){s->voiced=1;if(s->voices[i].age>=newest){newest=s->voices[i].age;s->midi_note=s->voices[i].note;}}
#endif
}
static void set(void*v,const char*k,const char*value){Voice*s=v;char*end;
 /* Display-only meter writes (host automation echoes) are intentionally ignored. */
 if(!strcmp(k,"channel_pick")){
  double channel=strtod(value,&end);if(end==value||!isfinite(channel))return;
  char text[16];snprintf(text,sizeof text,"%d",1+(int)round(clamp(channel,0,15)));
  set(v,"midi_channel",text);return;
 }
 if(!strcmp(k,"transport")){if(atoi(value)==0){note_off(s);
#ifdef VOICESYNTH_PLAYER
 s->voiced=0;s->midi_note=-1;
 for(int i=0;i<PLAYER_VOICES;i++)s->voices[i].held=0;
#endif
 }return;}
 if(!strcmp(k,"state")){
  double values[NP];memcpy(values,defaults,sizeof values);const char*t=value;int count;
  if(!strncmp(t,"VS1,",4)){count=16;values[16]=0;}else if(!strncmp(t,"VS2,",4))count=21;
#ifndef VOICESYNTH_PLAYER
  else if(!strncmp(t,"VS3,",4))count=25;
  else if(!strncmp(t,"VS4,",4))count=26;
  else if(!strncmp(t,"VS5,",4))count=27;
  else if(!strncmp(t,"VS6,",4))count=NP;
#endif
  else return;
  t+=4;
  for(int i=0;i<count;i++){values[i]=strtod(t,&end);if(end==t||!isfinite(values[i])||values[i]<lo[i]||values[i]>hi[i])return;if(i<count-1){if(*end!=',')return;t=end+1;}else if(*end)return;}
  if(count==16)values[20]=values[7];
#ifndef VOICESYNTH_PLAYER
  /* At the center both paths have unity gain: retain legacy output/dry mix. */
  if(count<25)values[22]=.5;
#endif
  s->ui_dirty|=6;
#ifndef VOICESYNTH_PLAYER
  s->candidate_frames=s->bad_frames=s->clear_frames=0;s->pitch_count=s->pitch_pos=0;
#endif
  note_off(s);memcpy(s->p,values,sizeof values);return;
 }
 double x=strtod(value,&end);if(end==value||!isfinite(x))return;
 for(int i=0;i<NP;i++)if(!strcmp(k,keys[i])){
  /* Host echoes from the channel selector must not release an unchanged note. */
  if(i==19&&s->p[i]==clamp(x,lo[i],hi[i]))return;
  #ifndef VOICESYNTH_PLAYER
  if(i==26&&s->p[i]!=clamp(x,lo[i],hi[i])){s->candidate_frames=s->bad_frames=s->clear_frames=0;s->stable=0;s->pitch_count=s->pitch_pos=0;}
#endif
  s->p[i]=clamp(x,lo[i],hi[i]);
  if(i==7)s->p[20]=s->p[7];
  if(i==20&&x<4)s->p[7]=round(x);
  if(i==5||i==6)s->p[16]=0;
  if(i==16){s->p[14]=1;if(x>=1)s->p[4]=x>=26?0:1;} /* Key replaces the visible Enabled control. */
  if(i==18||i==19||i==14)note_off(s);
#ifndef VOICESYNTH_PLAYER
  if(i==23&&s->p[23]<.5&&s->p[18]<.5)note_off(s);
#endif
  if(i==19)s->ui_dirty|=6;
  return;
 }
}
static int get(void*v,const char*k,char*b,int n){Voice*s=v;
#ifndef VOICESYNTH_PLAYER
 if(!strncmp(k,"voice_",6))return feedback_get(s,k,b,n);
#endif
#ifdef VOICESYNTH_PLAYER
 if(!strcmp(k,"sample_note"))return snprintf(b,n,"%d",s->voiced?s->midi_note:-1);
 if(!strcmp(k,"sample_mask")){int mask=0;for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].held)mask|=1<<(s->voices[i].note%12);return snprintf(b,n,"%d",mask);}
#else
 if(!strcmp(k,"sample_note"))return snprintf(b,n,"%d",s->voiced?(int)clamp(round(s->note),0,127):-1);
 if(!strcmp(k,"sample_mask")){int notes[4],mask=0;if(s->voiced){int count=chord_notes(s,(int)clamp(round(s->note),0,127),notes);for(int i=0;i<count;i++)mask|=1<<(notes[i]%12);}return snprintf(b,n,"%d",mask);}
#endif
 if(!strcmp(k,"state")){char state[768];int len=snprintf(state,sizeof state,STATE_TAG);for(int i=0;i<NP;i++)len+=snprintf(state+len,sizeof state-len,",%.9g",s->p[i]);return snprintf(b,n,"%s",state);}
 for(int i=0;i<NP;i++)if(!strcmp(k,keys[i]))return snprintf(b,n,"%.9g",s->p[i]);
 if(!strcmp(k,"channel_pick"))return snprintf(b,n,"%.0f",round(s->p[19])-1);
#ifdef VOICESYNTH_PLAYER
 if(!strcmp(k,"sync_status")||!strcmp(k,"sync_status_display")){
  static const char*names[]={"Sine","Saw","Square","Triangle","Round Bass","Soft Lead","Organ","FM Bell"};
  if(!s->patch)return snprintf(b,n,"Sync unavailable");
  if(s->patch_live<0)return snprintf(b,n,"Invalid patch");
  return snprintf(b,n,"%s: %s",s->patch_live?"LIVE":"Saved",names[(int)round(s->p[20])]);
 }
#endif
 if(!strcmp(k,"pitch")||!strcmp(k,"pitch_display")){
#ifdef VOICESYNTH_PLAYER
  {int count=0;for(int i=0;i<PLAYER_VOICES;i++)if(s->voices[i].held)count++;
   return s->voiced?snprintf(b,n,"MIDI %d / %d voices",s->midi_note,count):snprintf(b,n,"READY");}
#else
  static const char*names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  int nn=(int)round(s->note);return s->voiced?snprintf(b,n,"%s%d  /  %.0f Hz",names[(nn%12+12)%12],nn/12-1,s->hz):snprintf(b,n,"SING / HUM");
#endif
 }
 if(!strcmp(k,"midi_status")||!strcmp(k,"midi_status_display")){int status=vs_midi_status(s->midi);return snprintf(b,n,"%s",status==1?"Voice Notes ready":status==0?"Opening MIDI...":"MIDI unavailable");}
 if(!strcmp(k,"detected_hz"))return snprintf(b,n,"%.6f",s->hz);
 if(!strcmp(k,"synth_hz"))return snprintf(b,n,"%.6f",s->target);
 if(!strcmp(k,"quality"))return snprintf(b,n,"%.6f",s->quality);
#ifndef VOICESYNTH_PLAYER
 if(!strcmp(k,"input_meter"))return snprintf(b,n,"%.6f",s->input_meter>1e-6?clamp((20*log10(s->input_meter)+60)/60,0,1):0);
 if(!strcmp(k,"mix_display"))return s->p[22]<=0?snprintf(b,n,"Synth only"):s->p[22]>=1?snprintf(b,n,"Voice only"):snprintf(b,n,"%.0f%% to Voice",100*s->p[22]);
 if(!strcmp(k,"stability_display"))return snprintf(b,n,"%.0f %%",s->p[26]);
 if(!strcmp(k,"mic_gain_display"))return snprintf(b,n,"%+.1f dB",s->p[24]);
 if(!strcmp(k,"input_level")||!strcmp(k,"input_level_display"))return s->input_meter>1e-6?snprintf(b,n,"Input %.0f dBFS",20*log10(s->input_meter)):snprintf(b,n,"Input silent");
#endif
 return 0;
}
static double quantize(Voice*s,double note){
 int key=(int)round(s->p[16]);if(key==26||s->p[4]<.5)return note;
 int root=(int)round(s->p[5]),scale=(int)round(s->p[6]);
 if(key>=1&&key<=12){root=key-1;scale=1;}else if(key>=13&&key<=24){root=key-13;scale=2;}else if(key==25){root=0;scale=0;}
 int mask=scale==1?0xAB5:scale==2?0x5AD:0xFFF;double best=1e9,out=round(note);
 for(int n=(int)floor(note)-12;n<=(int)ceil(note)+12;n++){int pc=((n-root)%12+12)%12;if((mask&(1<<pc))&&fabs(n-note)<best){best=fabs(n-note);out=n;}}
 return out;
}
#ifndef VOICESYNTH_PLAYER
/* Diatonic shapes stack scale degrees above the sung, quantized root. Fixed
 * shapes keep their chord quality; only their root follows Key/Custom Scale. */
static int chord_notes(Voice*s,int root,int out[4]){
 static const int shapes[12][4]={{0},{0,2},{0,2,4},{0,2,4,6},{0,4,7},{0,3,7},{0,2,7},{0,5,7},{0,7},{0,12},{0,4,7,11},{0,3,7,10}};
 static const int counts[12]={1,2,3,4,3,3,3,3,2,2,4,4};
 int mode=(int)round(s->p[25]),count=0;
 int key=(int)round(s->p[16]),tonic=(int)round(s->p[5]),scale=(int)round(s->p[6]);
 if(key>=1&&key<=12){tonic=key-1;scale=1;}else if(key>=13&&key<=24){tonic=key-13;scale=2;}
 else if(key>=25)scale=0;
 /* Chromatic / Free Pitch has no diatonic key: use major degrees above root. */
 if(!scale){scale=1;tonic=root;}
 int mask=scale==2?0x5AD:0xAB5;
 for(int i=0;i<counts[mode];i++){
  int note=root;
  if(mode>=1&&mode<=3){
   int steps=shapes[mode][i];while(steps>0){note++;int pc=((note-tonic)%12+12)%12;if(mask&(1<<pc))steps--;}
  }else note+=shapes[mode][i];
  if(note>=0&&note<=127)out[count++]=note;
 }
 return count;
}
/* The UI uses the same chord builder as synthesis/MIDI, including diatonic
 * thirds/sevenths. MIDI hysteresis can retain a note: show the transmitted
 * notes when available, otherwise the internal synth's current notes. */
static const char*feedback_suffix(const int*notes,int count){
 if(count==1)return "";
 int a=notes[1]-notes[0],b=count>2?notes[2]-notes[0]:0,c=count>3?notes[3]-notes[0]:0;
 if(count==2)return a==3?"m3rd":a==4?"3rd":a==7?"5":a==12?"oct":"";
 if(count==3)return a==2?"sus2":a==5?"sus4":a==3?(b==6?"dim":"m"):b==8?"aug":"";
 return a==3?(b==6?(c==9?"dim7":"m7b5"):c==11?"mMaj7":"m7"):c==11?"maj7":"7";
}
static void feedback_update(Voice*s){
 static const char*names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 int next[48]={0},tonic=(int)round(s->p[5]),scale=(int)round(s->p[6]),key=(int)round(s->p[16]);
 if(key>=1&&key<=12){tonic=key-1;scale=1;}else if(key>=13&&key<=24){tonic=key-13;scale=2;}
 else if(key>=25){tonic=0;scale=0;}
 int mask=scale==1?0xAB5:scale==2?0x5AD:0xFFF;
 int root=(int)clamp(round(s->note),0,127),notes[4],count=0;
 int sounding=s->voiced&&s->p[14]>=.5;
 if(sounding){
  if(s->active_count){root=s->last_note;count=s->active_count;memcpy(notes,s->active_notes,count*sizeof(int));}
  else count=chord_notes(s,root,notes);
 }
 /* Three C-to-B octaves follow the root; keep the viewport through silence. */
 if(sounding)s->feedback_base=(int)clamp((root/12)*12,0,96);
 for(int i=0,slot=0;i<12;i++){
  if(!(mask&(1<<i)))continue;
  int pc=(tonic+i)%12,chord[4],n=chord_notes(s,60+pc,chord);
  snprintf(s->feedback_labels[slot],sizeof s->feedback_labels[slot],"%s%s",names[pc],feedback_suffix(chord,n));
  next[slot++]=sounding&&root%12==pc?2:1;
 }
 int slots=0;for(int i=0;i<12;i++)if(mask&(1<<i))slots++;
 for(int i=slots;i<12;i++)s->feedback_labels[i][0]=0;
 for(int i=0;i<count;i++){int k=notes[i]-s->feedback_base;if(k>=0&&k<36)next[12+k]=1;}
 for(int i=0;i<48;i++)if(next[i]!=s->feedback[i]){s->feedback[i]=next[i];s->feedback_dirty|=UINT64_C(1)<<i;}
}
static int feedback_get(Voice*s,const char*k,char*b,int n){
 int i=-1;char tail;
 if(sscanf(k,"voice_slot_%d%c",&i,&tail)==1&&i>=0&&i<12)return snprintf(b,n,"%d",s->feedback[i]);
 if(sscanf(k,"voice_key_%d%c",&i,&tail)==1&&i>=0&&i<36)return snprintf(b,n,"%d",s->feedback[12+i]);
 if(sscanf(k,"voice_label_%d%c",&i,&tail)==1&&i>=0&&i<12)return snprintf(b,n,"%s",s->feedback_labels[i]);
 if(!strcmp(k,"voice_range"))return snprintf(b,n,"C%d - B%d",s->feedback_base/12-1,s->feedback_base/12+1);
 return 0;
}
/* Called under the wrapper's instance lock. Report numeric live data without
 * requesting a full UI rebuild for each audio block. */
#endif
int mpc_engine_changed(void*v,char*key,int len){Voice*s=v;
 static const char*changed[]={"input_meter","channel_pick","midi_channel"};
 for(unsigned i=0;i<3;i++)if(s->ui_dirty&(1u<<i)){s->ui_dirty&=~(1u<<i);snprintf(key,len,"%s",changed[i]);return 1;}
#ifndef VOICESYNTH_PLAYER
 for(int i=0;i<48;i++)if(s->feedback_dirty&(UINT64_C(1)<<i)){
  s->feedback_dirty&=~(UINT64_C(1)<<i);
  snprintf(key,len,i<12?"voice_slot_%d":"voice_key_%d",i<12?i:i-12);return 1;
 }
#endif
 return 0;
}
static void unvoiced(Voice*s){s->voiced=0;s->stable=0;s->hz=0;s->quality=0;}
#ifndef VOICESYNTH_PLAYER
/* Analysis steps, not audio blocks or wall time: independent of host block size.
 * Zero is the historical detector. Added dwell/hysteresis apply to both the
 * internal synth and MIDI so monitor and recorded notes agree. */
static int analysis_frames(const Voice*s){int response=(int)round(s->p[17]);return DS*(response==0?32:response==1?64:128);}
/* Compare interpolated minima. Raw integer-lag errors alone can make a pure
 * non-integer-period tone look more periodic at twice its real period. */
static double valley_error(const Voice*s,int lag){
 double a=s->diff[lag-1],b=s->diff[lag],c=s->diff[lag+1],den=a-2*b+c;
 return fmax(0,b-(den>1e-12?(a-c)*(a-c)/(8*den):0));
}
static int fundamental_present(const Voice*s,int span,int period){
 double a=s->diff[period-1],b=s->diff[period],c=s->diff[period+1],den=a-2*b+c;
 double lag=period+(fabs(den)>1e-12?clamp(.5*(a-c)/den,-.5,.5):0);
 int cycles=(int)(span/lag);if(cycles<2)return 0;
 int len=(int)floor(cycles*lag);double co=cos(2*PI/lag),si=sin(2*PI/lag),x=1,y=0,re=0,im=0,energy=0;
 for(int i=span-len;i<span;i++){
  double v=s->work[i];re+=v*x;im+=v*y;energy+=v*v;
  double next=x*co-y*si;y=y*co+x*si;x=next;
 }
 /* Longer periods can also align inharmonic interference by accident. Demand
  * actual energy at the proposed fundamental, not just its upper harmonics. */
 return 2*sqrt(re*re+im*im)/len>.08*sqrt(energy/len);
}
static void missing_pitch(Voice*s){
 double amount=s->p[26]/100.;s->candidate_frames=s->clear_frames=0;s->stable=0;
 if(amount>0&&s->voiced){
  s->bad_frames+=analysis_frames(s);
  if(s->bad_frames<(int)ceil(SR*.060*amount))return;
 }
 s->bad_frames=0;s->pitch_count=s->pitch_pos=0;unvoiced(s);
}
static void stable_pitch(Voice*s,double note,int needed){
 double amount=s->p[26]/100.,octave=12*round(s->p[3]);
 double latest=note;
 /* A single wildly wrong period must not become a note candidate. Only
  * valid analyses enter this short median, independent of Stability amount.
  * First onset is not delayed by filling the history. */
 if(s->voiced){
  s->pitch_history[s->pitch_pos]=note;s->pitch_pos=(s->pitch_pos+1)%3;
  if(s->pitch_count<3)s->pitch_count++;
  if(s->pitch_count==3){double a=s->pitch_history[0],b=s->pitch_history[1],c=s->pitch_history[2];note=fmax(fmin(a,b),fmin(fmax(a,b),c));}
 }
 double raw=note+octave,q=quantize(s,note)+octave;
 int next=(int)clamp(round(q),0,127),held=(int)clamp(round(s->note),0,127),step=analysis_frames(s);
 s->bad_frames=0;
 /* A median has one-hop memory. Never commit its stale candidate on the
  * very frame the microphone has already returned to the held pitch. */
 if(s->voiced&&next!=held&&(int)clamp(round(quantize(s,latest)+octave),0,127)!=next){s->candidate_frames=s->clear_frames=0;return;}
 /* A wider dead band ignores vibrato near a semitone/scale boundary. Do not
  * keep a note forbidden by a new key/scale. Full-semitone changes still pass. */
 if(s->voiced&&next!=held&&fabs(quantize(s,held-octave)+octave-held)<1e-6&&
    fabs(raw-next)+.20+.50*amount>=fabs(raw-held)){
  s->candidate_frames=s->clear_frames=0;return;
 }
 if(s->voiced&&next==held){
  s->candidate_frames=s->clear_frames=0;s->raw_note=raw;
  /* Free/continuous pitch can move within a note; smooth its small variations. */
  double alpha=1-exp(-step/(SR*fmax(.001,.080*amount)));
  s->note+=alpha*(q-s->note);s->target=440*pow(2,(s->note-69)/12);return;
 }
 if(!s->candidate_frames||next!=s->candidate_note){s->candidate_note=next;s->candidate_frames=step;s->clear_frames=0;}
 else s->candidate_frames+=step;
 /* Keep quality diagnostics, but do not turn ordinary vocal vibrato or
  * <0.97 confidence into an extra 180 ms of waiting. The median, note-boundary
  * hysteresis and consecutive candidate test each have a separate purpose. */
 int clear=s->quality>=fmax(.97,s->p[2])&&fabs(raw-next)<=.20&&(!s->voiced||abs(next-held)<12);
 if(clear){
  double low=s->clear_frames?fmin(s->clear_low,raw):raw,high=s->clear_frames?fmax(s->clear_high,raw):raw;
  if(high-low>.18){s->clear_frames=0;low=high=raw;}
  s->clear_low=low;s->clear_high=high;s->clear_frames+=step;
 }else s->clear_frames=0;
 int extra=s->voiced?(abs(next-held)>=12?2646:970):(int)ceil(SR*.030*amount);
 int required=needed*step+extra;
 int first_quick=needed*step+(int)ceil(SR*.010*amount);
 if(s->candidate_frames>=required||(!s->voiced&&s->clear_frames>=first_quick)){
  int was=s->voiced;s->raw_note=raw;s->note=q;s->target=440*pow(2,(q-69)/12);
  if(!was){s->freq=s->target;for(int i=0;i<3;i++)s->pitch_history[i]=note;s->pitch_count=3;s->pitch_pos=0;}
  s->voiced=1;s->candidate_frames=s->clear_frames=0;
 }
}
#endif
static void detect(Voice*s){
#ifdef VD_ENABLED
 s->diag.valid=0;
#endif
 int response=(int)round(s->p[17]);int corr=response==0?128:response==1?192:256;
 int span=corr+171; /* latest samples only; no stale prefix of the old 512 buffer */
 int start=(s->pos-span+N)%N;for(int i=0;i<span;i++)s->work[i]=s->ring[(start+i)%N];
 double energy=0;for(int i=span-64;i<span;i++)energy+=s->work[i]*s->work[i];s->rms=sqrt(energy/64);
 double gate=pow(10,s->p[1]/20);
#ifndef VOICESYNTH_PLAYER
 /* A held vowel can fall slightly below the onset gate without articulating
  * another note. Real silence still reaches missing_pitch and its bound. */
 if(s->voiced&&s->p[26]>0)gate*=.65;
#endif
 if(s->rms<gate){
#ifndef VOICESYNTH_PLAYER
  missing_pitch(s);
#else
  unvoiced(s);
#endif
  return;
 }
 double sum=0;s->diff[0]=1;int chosen=0;
 for(int t=1;t<=170;t++){double d=0;for(int j=0;j<corr;j++){double a=s->work[j]-s->work[j+t];d+=a*a;}sum+=d;s->diff[t]=sum>1e-18?d*t/sum:1;}
 for(int t=13;t<169;t++)if(s->diff[t]<1-s->p[2]){while(t<169&&s->diff[t+1]<s->diff[t])t++;chosen=t;break;}
#ifndef VOICESYNTH_PLAYER
 /* A strong 2nd/3rd harmonic can cross YIN's first-valley threshold before
  * the fundamental. Prefer the longer period only when it is substantially
  * more periodic, not merely a tiny numerical improvement on a pure tone.
  * Search all multiples relative to the original valley, never recursively. */
 if(chosen&&s->p[26]>0){
  int first=chosen;double first_diff=valley_error(s,first);
  for(int multiple=2;multiple<=3;multiple++){
   int center=first*multiple;if(center>168)break;
   int best=center;for(int t=center-2;t<=center+2&&t<170;t++)if(t>12&&s->diff[t]<s->diff[best])best=t;
   double error=valley_error(s,best);
   if(error<.008&&error<first_diff*.35&&first_diff-error>.005&&error<valley_error(s,chosen)&&fundamental_present(s,span,best))chosen=best;
  }
 }
#endif
 if(!chosen){
#ifndef VOICESYNTH_PLAYER
  missing_pitch(s);
#else
  unvoiced(s);
#endif
  return;
 }
 double a=s->diff[chosen-1],b=s->diff[chosen],c=s->diff[chosen+1],den=a-2*b+c;
 double lag=chosen+(fabs(den)>1e-12?clamp(.5*(a-c)/den,-.5,.5):0);
 s->hz=SR/DS/lag;s->quality=1-b;
#ifdef VD_ENABLED
 s->diag.valid=1;
#endif
double note=69+12*log2(s->hz/440.);
 #ifndef VOICESYNTH_PLAYER
 if(s->p[26]>0){stable_pitch(s,note,response==0?1:2);return;}
 s->bad_frames=s->candidate_frames=s->clear_frames=0;
#endif
 if(fabs(note-s->pending)<.7)s->stable++;else{s->pending=note;s->stable=1;}
 int needed=response==0?1:2;
 /* Keep the confirmed note during a candidate change. A valid new pitch is
  * not silence; the gate / confidence failures above still release at once. */
 if(s->stable>=needed){int was=s->voiced;s->raw_note=note+12*round(s->p[3]);s->note=quantize(s,note)+12*round(s->p[3]);s->target=440*pow(2,(s->note-69)/12);if(!was)s->freq=s->target;s->voiced=1;}
}
static void update_midi(Voice*s){
 int sending=s->p[18]>=.5;
#ifndef VOICESYNTH_PLAYER
 sending= sending||s->p[23]>=.5; /* MIDI Only also enables the controller output. */
#endif
 if(!sending||s->p[14]<.5||!s->voiced){note_off(s);return;}
 int note=(int)clamp(round(s->note),0,127),channel=(int)round(s->p[19])-1;
 /* MIDI-only hysteresis: the candidate must be 0.30 semitones closer than
  * the held note (15 cents beyond a midpoint). Keep first-note rounding and
  * the synth unchanged. Never hold a note excluded by the current scale. */
 double octave=12*round(s->p[3]);
 if(s->last_note>=0&&channel==s->last_channel&&note!=s->last_note&&
    fabs(quantize(s,s->last_note-octave)+octave-s->last_note)<1e-6&&
    fabs(s->raw_note-note)+.30>=fabs(s->raw_note-s->last_note))note=s->last_note;
#ifndef VOICESYNTH_PLAYER
 int notes[4],count=chord_notes(s,note,notes);
 if(note!=s->last_note||channel!=s->last_channel||count!=s->active_count||memcmp(notes,s->active_notes,count*sizeof(int))){
  note_off(s);int vel=(int)clamp(round(s->rms*600*s->p[15]),1,127);
  for(int i=0;i<count;i++){SEND(s,0x90|channel,(uint8_t)notes[i],(uint8_t)vel);s->active_notes[i]=notes[i];}
  s->active_count=count;s->last_note=note;s->last_channel=channel;
 }
#else
 if(note!=s->last_note||channel!=s->last_channel){note_off(s);int vel=(int)clamp(round(s->rms*600*s->p[15]),1,127);
  SEND(s,0x90|channel,(uint8_t)note,(uint8_t)vel);s->last_note=note;s->last_channel=channel;}
#endif
}
static double blep(double t,double dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
static double oscillator(double phase,double dt,int w){
 double sine=sin(2*PI*phase),saw=2*phase-1-blep(phase,dt);
 if(w==1)return saw;
 if(w==2){double t=fmod(phase+.5,1);return (phase<.5?1:-1)+blep(phase,dt)-blep(t,dt);}
 if(w==3)return 2/PI*asin(sine);
 if(w==4)return .75*sine+.25*saw;
 if(w==5)return .7*sine+.3*sin(4*PI*phase);
 if(w==6)return .55*sine+.3*sin(4*PI*phase)+.15*sin(6*PI*phase);
 if(w==7)return .75*sine+.25*sin(2*PI*phase+1.8*sin(4*PI*phase));
 return sine;
}
static void process(void*v,const int16_t*in,int16_t*out,int frames){Voice*s=v;vs_midi_heartbeat(s->midi);
#ifdef VD_ENABLED
 vd_begin(&s->diag,frames,s->p);
#endif
 if(frames>0&&s->patch){
  static const int patch_keys[]={20,8,9,10,11,12};double values[6];int channel=(int)round(s->p[19])-1;
#ifdef VOICESYNTH_PLAYER
  int result=vs_patch_read(s->patch,channel,values,vs_patch_now());s->patch_live=result>0;
  if(result>0){
   for(int i=0;i<6;i++)if(!isfinite(values[i])||values[i]<lo[patch_keys[i]]||values[i]>hi[patch_keys[i]])s->patch_live=-1;
   if(s->patch_live==1){for(int i=0;i<6;i++)s->p[patch_keys[i]]=values[i];s->p[3]=0;s->p[14]=1;}
  }
#else
  for(int i=0;i<6;i++)values[i]=s->p[patch_keys[i]];
  vs_patch_publish(s->patch,channel,values,vs_patch_now());
#endif
 }
 double glide=s->p[9]<=0?1:1-exp(-1/(SR*s->p[9]*.001));
 double attack=1-exp(-1/(SR*s->p[10]*.001)),release=1-exp(-1/(SR*s->p[11]*.001));
 double filt=1-exp(-2*PI*s->p[8]/SR);
#ifdef VOICESYNTH_PLAYER
 double ratio2=pow(2,(12*round(s->p[28])+s->p[29]/100)/12.);
 double targets[PLAYER_VOICES];
 for(int j=0;j<PLAYER_VOICES;j++)targets[j]=s->voices[j].note<0?0:440*pow(2,(s->voices[j].note+12*round(s->p[3])-69)/12.);
 const double slew=1-exp(-1/(SR*.003));
 for(int i=0;i<frames;i++){
  double mixed=0,sum_amp=0,peak_amp=0;int count=0;
  for(int j=0;j<PLAYER_VOICES;j++){
   PlayerVoice*voice=&s->voices[j];if(voice->note<0)continue;
   double goal=voice->held&&s->p[14]>.5?clamp(voice->velocity*s->p[15],0,1):0;
   voice->amp+=(goal>voice->amp?attack:release)*(goal-voice->amp);
   if(!voice->held&&voice->amp<1e-6){voice->note=-1;continue;}
   count++;sum_amp+=voice->amp;peak_amp=fmax(peak_amp,voice->amp);voice->freq+=glide*(targets[j]-voice->freq);
   double step=clamp(voice->freq/SR,.0001,.4);voice->phase+=step;if(voice->phase>=1)voice->phase-=1;
   double step2=clamp(voice->freq*ratio2/SR,.0001,.4);voice->phase2=fmod(voice->phase2+step2,1.);
   double y=(oscillator(voice->phase,step,(int)round(s->p[20]))+s->p[30]*oscillator(voice->phase2,step2,(int)round(s->p[27])))/(1+s->p[30]);voice->filter+=filt*(y-voice->filter);
   mixed+=voice->filter*voice->amp;
  }
  /* Quiet release tails must not make each following melody note quieter.
   * Equal-velocity chords still converge to the controller's averaged mix. */
  double norm=count>0?peak_amp/fmax(sum_amp,1e-12):1;s->poly_gain+=slew*(norm-s->poly_gain);
  double gain=fmin(s->poly_gain,1/fmax(1,sum_amp));
  int16_t sample=(int16_t)lrint(clamp(mixed*gain*s->p[12],-.98,.98)*32767);
  out[2*i]=out[2*i+1]=sample;
 }
 return;
#endif
#ifndef VOICESYNTH_PLAYER
 const double slew=1-exp(-1/(SR*.003));
 double input_target=pow(10,s->p[24]/20);
 double wet_target=s->p[23]>=.5?0:s->p[12]*fmin(1,2*(1-s->p[22]));
 double dry_target=s->p[23]>=.5?0:s->p[13]*fmin(1,2*s->p[22]);
 int chord[4],base=(int)clamp(round(s->note),0,127),voices=chord_notes(s,base,chord);
 for(int i=0;i<voices-1;i++)s->chord_semi[i]=chord[i+1]-base;
 double ratios[3];for(int i=0;i<3;i++)ratios[i]=pow(2,s->chord_semi[i]/12);
 double osc2_ratio=pow(2,(12*round(s->p[28])+s->p[29]/100)/12);
#endif
 for(int i=0;i<frames;i++){
  double l=in?in[2*i]/32768.:0,r=in?in[2*i+1]/32768.:0;
#ifndef VOICESYNTH_PLAYER
  s->input_gain+=slew*(input_target-s->input_gain);l*=s->input_gain;r*=s->input_gain;
  s->wet_gain+=slew*(wet_target-s->wet_gain);s->dry_gain+=slew*(dry_target-s->dry_gain);
  int ch=(int)round(s->p[0]);double x=ch==0?l:ch==1?r:(l+r)*.5;
#ifdef VD_ENABLED
  s->diag.current=s->diag.sample+(unsigned)i;vd_audio(&s->diag,x);
#endif
  s->input_meter=fmax(fabs(x),s->input_meter*.9995);
  s->dc+=.002*(x-s->dc);x-=s->dc;s->lp1+=.18*(x-s->lp1);s->lp2+=.18*(s->lp1-s->lp2);
  if(++s->dec==DS){s->dec=0;s->ring[s->pos]=s->lp2;s->pos=(s->pos+1)%N;if(s->count<N)s->count++;
   int response=(int)round(s->p[17]),hop=response==0?32:response==1?64:128,span=(response==0?128:response==1?192:256)+171;
   if(++s->hop>=hop){s->hop=0;if(s->count>=span){detect(s);update_midi(s);
#ifdef VD_ENABLED
    diag_pitch(s);
#endif
}}
  }
#endif
  s->freq+=glide*(s->target-s->freq);double dt=clamp(s->freq/SR,.0001,.4);s->phase+=dt;if(s->phase>=1)s->phase-=1;
  int w=(int)round(s->p[20]);double y=oscillator(s->phase,dt,w);
#ifndef VOICESYNTH_PLAYER
  s->osc2_gain+=slew*(s->p[30]-s->osc2_gain);
  double step2=clamp(s->freq*osc2_ratio/SR,.0001,.4);
  s->osc2_phase[0]=fmod(s->osc2_phase[0]+step2,1);
  y+=s->osc2_gain*oscillator(s->osc2_phase[0],step2,(int)round(s->p[27]));
  double norm=1+s->osc2_gain;
  for(int j=0;j<3;j++){
   s->chord_mix[j]+=slew*((j<voices-1?1:0)-s->chord_mix[j]);
   if(s->chord_mix[j]>1e-9){double step=clamp(s->freq*ratios[j]/SR,.0001,.4);
    s->chord_phase[j]+=step;if(s->chord_phase[j]>=1)s->chord_phase[j]-=1;
    double step_other=clamp(s->freq*ratios[j]*osc2_ratio/SR,.0001,.4);
    s->osc2_phase[j+1]=fmod(s->osc2_phase[j+1]+step_other,1);
    y+=s->chord_mix[j]*(oscillator(s->chord_phase[j],step,w)+s->osc2_gain*oscillator(s->osc2_phase[j+1],step_other,(int)round(s->p[27])));norm+=s->chord_mix[j]*(1+s->osc2_gain);}
  }
  y/=norm;
#endif
#ifdef VOICESYNTH_PLAYER
  double goal=s->voiced&&s->p[14]>.5?s->velocity:0;
#else
  double goal=s->voiced&&s->p[14]>.5?clamp(s->rms*6*s->p[15],0,1):0;
#endif
  s->amp+=(goal>s->amp?attack:release)*(goal-s->amp);s->filter+=filt*(y-s->filter);
#ifdef VOICESYNTH_PLAYER
  double wet=s->filter*s->amp*s->p[12],dry=s->p[13];
#else
  double wet=s->filter*s->amp*s->wet_gain,dry=s->dry_gain;
#endif
  out[2*i]=(int16_t)lrint(clamp(wet+l*dry,-.98,.98)*32767);out[2*i+1]=(int16_t)lrint(clamp(wet+r*dry,-.98,.98)*32767);
 }
#ifndef VOICESYNTH_PLAYER
 s->ui_dirty|=1;
 /* At most 30 Hz UI work; never add latency to the microphone or MIDI path. */
 s->feedback_frames+=frames;if(s->feedback_frames>=1470){s->feedback_frames%=1470;feedback_update(s);}
#endif
#ifdef VD_ENABLED
 vd_end(&s->diag,frames);
#endif
}
static void render(void*v,int16_t*out,int n){process(v,NULL,out,n);}
static const mpc_engine_t api={create,destroy,midi,set,get,render,process,NULL};
const mpc_engine_t *mpc_engine(void){return &api;}
