#include "Card.hpp"

using namespace dsp;

void WaitForDspMail() {
  uint16_t mailHigh [[dsp::reg("AC1.M")]];
  do {
    mailHigh = gMailToCpuHigh;
  } while (mailHigh & kMailWaiting);
}

void WaitForCpuMail() {
  uint16_t mailHigh [[dsp::reg("AC1.M")]];
  do {
    mailHigh = gMailFromCpuHigh;
  } while (!(mailHigh & kMailWaiting));
}
