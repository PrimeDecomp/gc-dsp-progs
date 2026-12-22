#include "Card.hpp"

using namespace dsp;

[[noreturn]] void StartNextProgram() {
  // Each mail has 16 bits of use in its low half. Addresses in main memory also use the high half,
  // which waiting for the mail leaves in $AC1.M.
  uint16_t mailHigh [[dsp::reg("AC1.M")]];
  uint16_t unused [[dsp::reg("AC1.L")]];

  // Where the loader in the ROM expects everything.
  uint16_t codeHigh [[dsp::reg("IX0")]];
  uint16_t codeLow [[dsp::reg("IX1")]];
  uint16_t codeLength [[dsp::reg("IX3")]];
  uint16_t codeAddress [[dsp::reg("IX2")]];
  uint16_t entry [[dsp::reg("AR0")]];
  uint16_t dataHigh [[dsp::reg("AX0.H")]];
  uint16_t dataLow [[dsp::reg("AX0.L")]];
  uint16_t dataLength [[dsp::reg("AX1.L")]];
  uint16_t dataAddress [[dsp::reg("AX1.H")]];

  Use16Bits();

  // Where the CPU could keep this program's data. There is none worth keeping.
  WaitForCpuMail();
  unused = gMailFromCpuLow;
  WaitForCpuMail();
  unused = gMailFromCpuLow;
  WaitForCpuMail();
  unused = gMailFromCpuLow;

  // The code of the next program.
  WaitForCpuMail();
  codeLow = gMailFromCpuLow;
  mailHigh = mailHigh & kMainMemoryMask;
  codeHigh = mailHigh;
  WaitForCpuMail();
  codeLength = gMailFromCpuLow;
  WaitForCpuMail();
  codeAddress = gMailFromCpuLow;
  WaitForCpuMail();
  entry = gMailFromCpuLow;

  // Its data.
  WaitForCpuMail();
  dataLow = gMailFromCpuLow;
  mailHigh = mailHigh & kMainMemoryMask;
  dataHigh = mailHigh;
  WaitForCpuMail();
  dataLength = gMailFromCpuLow;
  WaitForCpuMail();
  dataAddress = gMailFromCpuLow;

  DisableCpuInterrupt();
  ClearStatusBit12();
  rom::StartProgram();
}
