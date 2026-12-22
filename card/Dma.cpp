#include "Card.hpp"

using namespace dsp;

void Transfer() {
  // Parameters.
  uint16_t mainMemoryHigh [[dsp::reg("AC0.M")]];
  uint16_t mainMemoryLow [[dsp::reg("AC0.L")]];
  uint16_t dspAddress [[dsp::reg("AX0.L")]];
  uint16_t direction [[dsp::reg("AX1.L")]];
  uint16_t length [[dsp::reg("AX0.H")]];

  // The length starts the transfer.
  gDmaMainMemoryHigh = mainMemoryHigh;
  gDmaMainMemoryLow = mainMemoryLow;
  gDmaDspAddress = dspAddress;
  gDmaControl = direction;
  gDmaLength = length;

  uint16_t status [[dsp::reg("AC0.M")]];
  do {
    status = gDmaControl;
  } while (status & kDC_Busy);
}
