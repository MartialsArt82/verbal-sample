#pragma once
#include <stdint.h>
typedef struct vs_midi vs_midi;
vs_midi *vs_midi_create(void);
void vs_midi_destroy(vs_midi *m);
void vs_midi_send(vs_midi *m, uint8_t status, uint8_t note, uint8_t velocity);
void vs_midi_heartbeat(vs_midi *m);
int vs_midi_status(vs_midi *m);
