/* The DSP program that computes the key for starting a program on a Game Boy Advance over the link
 * cable, from the Dolphin SDK's GBA library.
 *
 * What the parameters mean is from Dolphin's GBAUCode (Source/Core/Core/HW/DSPHLE/UCodes/GBA.cpp):
 * https://github.com/dolphin-emu/dolphin */

#pragma once

#include "../Protocol.h"

#include <dsp.h>
#include <stddef.h>

/* What the CPU gives, as it is in main memory. */
typedef struct {
  uint16_t challenge[2];    /* from the Game Boy Advance, in its byte order */
  uint16_t palette[2];      /* of the logo, 0 to 6 */
  uint16_t paletteSpeed[2]; /* -4 to 4 */
  uint16_t length[2];       /* of the program to send, in bytes */
  uint16_t destination[2];  /* of the key, in main memory */
  uint16_t unused[6];
} GbaParameters;

/* Data memory from address 0. */
typedef struct {
  GbaParameters parameters;
  uint16_t beforeInfo; /* the ROM's functions store something here */
  uint16_t info[2];    /* the second half of the key before it is encrypted */
  uint16_t scratch[13];
  uint16_t key[4]; /* the result */
  uint16_t afterKey[12];
} GbaWork;

extern volatile GbaWork gWork __attribute__((dsp_port(0)));

/* The address of a part of gWork, for address registers. */
#define ADDRESS_OF(member) (offsetof(GbaWork, member) / sizeof(uint16_t))

/* Steps that are functions here but part of their caller in the program. */
#define STEP static inline __attribute__((always_inline)) void

/* Key.c. Computes the key and stores it in main memory. */
void ComputeKey(void);

/* NextProgram.c. Receives where the next program is, and starts it. */
void StartNextProgram(void) __attribute__((noreturn));
