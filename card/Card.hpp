// The DSP program that computes the answer to a memory card's challenge, from the Dolphin SDK's
// CARD library.

#pragma once

#include "../Protocol.h"

#include <Dsp/Dsp.hpp>

// Steps that are functions here but part of their caller in the program.
#define STEP [[gnu::always_inline]] static inline void

// Mail.cpp. Both use $AC1.M, and the second leaves the high half of the mail in it.
void WaitForDspMail();
void WaitForCpuMail();

// Dma.cpp. Moves data between main memory and the DSP, and waits for the end. The parameters are in
// registers:
//
//   $AC0.M:$AC0.L  address in main memory
//   $AX0.L         address in the DSP
//   $AX1.L         direction, from EDmaControl
//   $AX0.H         length in bytes
void Transfer();

// NextProgram.cpp. Receives where the next program is, and starts it.
[[noreturn]] void StartNextProgram();
