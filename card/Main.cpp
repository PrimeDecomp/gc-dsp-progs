#include "Card.hpp"

using namespace dsp;

namespace {
// The high half of the mail before the address of the parameters.
constexpr uint16_t kParametersFollow = 0xff00;

// Where the ROM expects the parameters in data memory, and how many bytes they have.
constexpr uint16_t kParameters = 0x400;
constexpr uint16_t kParameterBytes = 0x10;

} // namespace

// In the ROM. Computes the answer from the parameters, and stores it in main memory.
[[dsp::rom(0x8644)]] void ComputeAnswer();

STEP SetUp() {
  SetStatusBit12();
  DisableInterrupts();
  ClearStatusBit10();
  EnableCpuInterrupt();

  rShortAddressPage = kHardwarePage;
  rWrap0 = kNoWrap;
  rWrap1 = kNoWrap;
  rWrap2 = kNoWrap;
  rWrap3 = kNoWrap;

  // In this mode, a comparison of a whole accumulator is one of its middle.
  Use40Bits();
}

STEP Tell(uint16_t message) {
  WaitForDspMail();
  gMailToCpuHigh = kMailFromDsp;
  gMailToCpuLow = message;
  gInterruptCpu = 1;
}

// Loads the parameters from the address in the second mail.
STEP ReceiveParameters() {
  int32_t mail [[dsp::reg("ACC1")]];
  uint16_t mailHigh [[dsp::reg("AC1.M")]];
  uint16_t mailLow [[dsp::reg("AC1.L")]];
  do {
    WaitForCpuMail();
    mailLow = gMailFromCpuLow;
  } while (mail != Middle(kParametersFollow));

  WaitForCpuMail();
  uint16_t mainMemoryHigh [[dsp::reg("AC0.M")]] = mailHigh;
  uint16_t mainMemoryLow [[dsp::reg("AC0.L")]] = gMailFromCpuLow;
  mainMemoryHigh = mainMemoryHigh & kMainMemoryMask;

  uint16_t dspAddress [[dsp::reg("AX0.L")]] = kParameters;
  uint16_t length [[dsp::reg("AX0.H")]] = kParameterBytes;
  uint16_t direction [[dsp::reg("AX1.L")]] = kDC_ToData;
  Use16Bits();
  Transfer();
}

// What the DSP does next is up to the CPU.
[[noreturn, gnu::always_inline]] static inline void FollowCpu() {
  int32_t mail [[dsp::reg("ACC1")]];
  uint16_t message [[dsp::reg("AC1.M")]];

  Use40Bits();
  while (true) {
    WaitForCpuMail();
    if (mail != Middle(kMailFromCpu)) {
      continue;
    }

    message = gMailFromCpuLow;
    if (mail == Middle(kNextProgram)) {
      StartNextProgram();
    }

    if (mail == Middle(kReset)) {
      rom::Reset();
    }
  }
}

[[dsp::entry]] [[noreturn]] void Start() {
  SetUp();
  Tell(kReady);

  ReceiveParameters();
  ComputeAnswer();
  Tell(kDone);

  FollowCpu();
}
