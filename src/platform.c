/* MIT. Melodee adapter: no ALSA ports, shared memory or filesystem writes. */
#include "midi_out.h"
#include "patch_sync.h"
#include <stdlib.h>
struct vs_midi { unsigned count; uint8_t events[64][3]; };
vs_midi *vs_midi_create(void){return calloc(1,sizeof(vs_midi));}
void vs_midi_destroy(vs_midi*m){free(m);}
void vs_midi_send(vs_midi*m,uint8_t st,uint8_t n,uint8_t v){if(m&&m->count<64){m->events[m->count][0]=st;m->events[m->count][1]=n;m->events[m->count++][2]=v;}}
void vs_midi_heartbeat(vs_midi*m){if(m)m->count=0;}
int vs_midi_status(vs_midi*m){(void)m;return -1;}
vs_patch *vs_patch_open(void){return NULL;}
void vs_patch_close(vs_patch*p){(void)p;}
uint32_t vs_patch_now(void){return 0;}
int vs_patch_publish(vs_patch*p,int c,const double v[6],uint32_t n){(void)p;(void)c;(void)v;(void)n;return 0;}
int vs_patch_read(vs_patch*p,int c,double v[6],uint32_t n){(void)p;(void)c;(void)v;(void)n;return 0;}
