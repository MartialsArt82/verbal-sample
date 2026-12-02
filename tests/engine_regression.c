#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
static const mpc_engine_t *a;
static double feed(void*s,double hz,int blocks,int channel,int noise){double e=0;int16_t in[256],out[256];unsigned seed=123;for(int k=0;k<blocks;k++){for(int i=0;i<128;i++){seed=seed*1664525u+1013904223u;double x=noise?((seed>>8)/16777216.0*2-1)*.15:.15*sin(6.283185307179586*hz*(k*128+i)/44100);in[2*i]=channel==1?0:(int16_t)(x*32767);in[2*i+1]=channel==0?0:(int16_t)(x*32767);}a->process(s,in,out,128);if(k>blocks-20)for(int i=0;i<256;i++){assert(abs(out[i])<32700);e+=(out[i]/32768.0)*(out[i]/32768.0);}}return e;}
static double readval(void*s,const char*k){char b[64];assert(a->get_param(s,k,b,sizeof b)>0);return atof(b);}
int main(void){a=mpc_engine();double tones[]={82.4069,110,146.832,220,261.626,440,659.255,783.991};for(int i=0;i<8;i++){void*s=a->create(NULL);assert(s);double e=feed(s,tones[i],180,0,0);double h=readval(s,"detected_hz");printf("%.2f Hz -> %.2f Hz energy %.4f\n",tones[i],h,e);assert(fabs(1200*log2(h/tones[i]))<20);assert(e>.01);a->destroy(s);}
void*s=a->create(NULL),*other=a->create(NULL);assert(feed(s,220,150,1,0)<1e-12);a->set_param(s,"input","1");assert(feed(s,220,150,1,0)>.01);assert(feed(other,0,150,0,0)<1e-12);assert(feed(s,0,500,0,0)<1e-8);assert(feed(s,0,500,0,1)<1e-8);a->set_param(s,"input","0");a->set_param(s,"enabled","0");assert(feed(s,220,500,0,0)<1e-8);a->set_param(s,"enabled","1");a->set_param(s,"output","NaN");assert(readval(s,"output")==.35);for(int w=0;w<4;w++){char b[8];snprintf(b,sizeof b,"%d",w);a->set_param(s,"wave",b);assert(feed(s,220,150,0,0)>.01);}a->set_param(s,"scale","1");a->set_param(s,"root","0");a->set_param(s,"octave","-1");feed(s,270,180,0,0);assert(fabs(readval(s,"synth_hz")-130.8128)<0.1);char saved[512];a->get_param(s,"state",saved,sizeof saved);a->set_param(other,"state",saved);assert(readval(other,"octave")==-1);a->set_param(other,"state","VS1,nan");assert(readval(other,"octave")==-1);a->process(s,NULL,(int16_t[256]){0},128);a->destroy(s);a->destroy(other);puts("DSP TESTS PASSED");}
