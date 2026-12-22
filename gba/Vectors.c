#include "Gba.h"

typedef uint16_t Vector[2];

/* The program only expects the interrupt that the CPU sends with its mails, and returns from it at
 * once. The others run through the empty vectors to the first halt. */
__attribute__((dsp_code(0))) const Vector kVectors[DSP_VECTOR_COUNT] = {
    [DSP_CPU_MAIL - 1] = {DSP_OPCODE_NOP, DSP_OPCODE_HALT},
    [DSP_CPU_MAIL] = {DSP_OPCODE_RETURN_FROM_INTERRUPT, DSP_OPCODE_HALT},
};
