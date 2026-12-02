#pragma once
#include <stdint.h>
/* Six raw DSP values: Sound, Tone, Glide, Attack, Release, Synth Level.
 * Open/mmap/close only at instance create/destroy. Audio uses bounded lock-free
 * atomics and a monotonic timestamp; no file access, waiting or allocation. */
typedef struct vs_patch vs_patch;
vs_patch *vs_patch_open(void);
void vs_patch_close(vs_patch *p);
uint32_t vs_patch_now(void);
int vs_patch_publish(vs_patch *p,int channel,const double values[6],uint32_t now);
int vs_patch_read(vs_patch *p,int channel,double values[6],uint32_t now);
