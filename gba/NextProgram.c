#include "Gba.h"

/* Waits for a mail in gMailFromCpuLow and gives its low half to a variable. The high half stays in
 * AC0.M. */
#define RECEIVE(variable)                                                                          \
  do {                                                                                             \
    DspRomWaitForCpuMail();                                                                        \
    variable = gMailFromCpuLow;                                                                    \
  } while (0)

void StartNextProgram(void) {
  /* Addresses in main memory also use the high half of their mail. */
  uint16_t mailHigh DSP_REG("AC0.M");
  uint16_t unused DSP_REG("AC0.L");

  /* Where the loader in the ROM expects everything. */
  uint16_t codeHigh DSP_REG("IX0");
  uint16_t codeLow DSP_REG("IX1");
  uint16_t codeLength DSP_REG("IX3");
  uint16_t codeAddress DSP_REG("IX2");
  uint16_t entry DSP_REG("AR0");
  uint16_t dataHigh DSP_REG("AX0.H");
  uint16_t dataLow DSP_REG("AX0.L");
  uint16_t dataLength DSP_REG("AX1.L");
  uint16_t dataAddress DSP_REG("AX1.H");

  DspUse16Bits();

  /* Where the CPU could keep this program's data. There is none worth keeping. */
  RECEIVE(unused);
  RECEIVE(unused);
  RECEIVE(unused);

  /* The code of the next program. */
  RECEIVE(codeLow);
  mailHigh = mailHigh & DSP_MAIN_MEMORY_MASK;
  codeHigh = mailHigh;
  RECEIVE(codeLength);
  RECEIVE(codeAddress);
  RECEIVE(entry);

  /* Its data. */
  RECEIVE(dataLow);
  mailHigh = mailHigh & DSP_MAIN_MEMORY_MASK;
  dataHigh = mailHigh;
  RECEIVE(dataLength);
  RECEIVE(dataAddress);

  DspDisableCpuInterrupt();
  DspClearStatusBit12();
  DspRomStartProgram();
}
