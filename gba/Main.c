#include "Gba.h"

/* The high half of the mail before the address of the parameters. */
enum { kParametersFollow = 0xabba };

STEP SetUp(void) {
  DspSetStatusBit12();
  DspDisableInterrupts();
  DspClearStatusBit10();
  DspEnableCpuInterrupt();

  rShortAddressPage = DSP_HARDWARE_PAGE;
  rWrap0 = DSP_NO_WRAP;
  rWrap1 = DSP_NO_WRAP;
  rWrap2 = DSP_NO_WRAP;
  rWrap3 = DSP_NO_WRAP;

  DspUse40Bits();
  DspKeepProducts();
  DspSignedLowHalves();
}

STEP Tell(uint16_t message) {
  DspRomWaitForDspMail();
  gMailToCpuHigh = kMailFromDsp;
  gMailToCpuLow = message;
  gInterruptCpu = 1;
}

/* Loads the parameters from the address in the second mail. */
STEP ReceiveParameters(void) {
  int32_t mail DSP_REG("ACC0");
  uint16_t mailHigh DSP_REG("AC0.M");
  uint16_t mailLow DSP_REG("AC0.L");
  do {
    DspRomWaitForCpuMail();
    mailLow = gMailFromCpuLow;
  } while (mail != DspMiddle(kParametersFollow));

  /* The loader in the ROM moves data before it loads a program. */
  uint16_t dataHigh DSP_REG("AX0.H");
  uint16_t dataLow DSP_REG("AX0.L");
  uint16_t dataAddress DSP_REG("AX1.H");
  uint16_t dataLength DSP_REG("AX1.L");
  uint16_t codeLength DSP_REG("IX3");

  DspUse16Bits();
  DspRomWaitForCpuMail();
  dataLow = gMailFromCpuLow;
  mailHigh = mailHigh & DSP_MAIN_MEMORY_MASK;
  dataHigh = mailHigh;
  dataAddress = ADDRESS_OF(parameters);
  dataLength = sizeof(GbaParameters);
  codeLength = 0;
  DspRomLoadData();
}

/* What the DSP does next is up to the CPU. */
static inline __attribute__((always_inline, noreturn)) void FollowCpu(void) {
  int32_t mail DSP_REG("ACC0");
  uint16_t message DSP_REG("AC0.M");

  DspUse40Bits();
  while (true) {
    DspRomWaitForCpuMail();
    if (mail != DspMiddle(kMailFromCpu)) {
      continue;
    }

    message = gMailFromCpuLow;
    if (mail == DspMiddle(kNextProgram)) {
      StartNextProgram();
    }

    if (mail == DspMiddle(kReset)) {
      DspRomReset();
    }
  }
}

__attribute__((dsp_entry, noreturn)) void Start(void) {
  SetUp();
  Tell(kReady);

  ReceiveParameters();
  ComputeKey();
  Tell(kDone);

  FollowCpu();
}
