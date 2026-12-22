#include "Card.hpp"

using namespace dsp;

struct SVector {
  uint16_t mWords[2] = {kOpcodeNop, kOpcodeNop};
};

// The program only expects the interrupt that the CPU sends with its mails, and returns from it at
// once. The others run through the empty vectors to the first halt.
[[dsp::code(0)]] extern constexpr SVector kVectors[kVectorCount] = {
    {},
    {},
    {},
    {},
    {},
    {},
    {{kOpcodeNop, kOpcodeHalt}},
    {{kOpcodeReturnFromInterrupt, kOpcodeHalt}}, // kI_CpuMail
};
