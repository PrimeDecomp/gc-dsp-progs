/* Computes the two words that the CPU sends to the Game Boy Advance:
 *
 *   key[0..1]  the challenge from the Game Boy Advance, in the other byte order, xor "sedo"
 *   key[2..3]  a checksum, the palette, and the number of packets in two bytes, xor "sedo" or
 *              "Kawa"
 *
 * This follows the original instruction by instruction, so its variables are registers. */

#include "Gba.h"

/* Numbers in the coefficient ROM, which is where this program hides its constants, and what the
 * code makes of them. */
enum {
  kUnusedNumber = 0x456,   /* no effect */
  kSedoLowHigh = 0x5f6,    /* << 8: 0x6500 */
  kSedoLowLow = 0x766,     /* & 0x00ff: 0x73 */
  kSedoHighHigh = 0x66c,   /* << 4 & 0xff00: 0x6f00 */
  kSedoHighLow = 0x231,    /* >> 8: 0x64 */
  kBackwardOffset = 0x71b, /* low byte: 2 (0 in Dolphin's free ROM, as of 2026) */
  kStillBits = 0x043,      /* & 0xfff0: 0x70 */
  kForwardOffset = 0x285,  /* low byte: -1 */
  kSevenBits = 0x1b8,      /* 0x007f */
  kZero1 = 0x65b,          /* 0 */
  kZero2 = 0x66b,          /* 0 */
  kHeaderSize = 0x723,     /* >> 12 with the sign: -0x200 */
  kTopBit = 0x491,         /* & 0xd0f0: 0x4000 */
  kMiddleBitsLow = 0x468,  /* with the next one, >> 4: 0x3f80 */
  kMiddleBitsHigh = 0x1fc,
  kChoiceBit = 0x5f1,  /* 0x0200 */
  kSedoFirst = 0x0e2,  /* << 8: 0x6f00 */
  kSedoSecond = 0x03b, /* - 1: 0x64 */
  kSedoSum = 0x229,    /* - the next one: 0x6573 */
  kSedoDifference = 0x1f8,
  kKawaFirst = 0x0ca, /* << 8: 0x6100 */
  kKawaSum = 0x259,   /* + the next one: 0x614b */
  kKawaAddend = 0x6fe,
};

/* Masks that take the wanted bits out of them. */
enum {
  kLowByte = 0x00ff,
  kHighByte = 0xff00,
  kUnusedMask = 0xffd0,
  kWithoutLowDigit = 0xfff0,
  kTopBitMask = 0xd0f0,
};

/* Everything after the parameters is cleared. */
enum { kWordsToClear = (sizeof(GbaWork) - sizeof(GbaParameters)) / sizeof(uint16_t) };

/* Parts of larger functions in the ROM that happen to do something useful here. */

/* *AR2 = AC1.L; AC1.M |= AX0.H; AR2 += IX2; *AR2++ = AC1.M */
void RomOrAndStore(void) __attribute__((dsp_rom(0x8809)));

/* ACC0 += the 32 bits at AR2; AC0.M |= AX0.H; stores ACC0 one word later */
void RomAddAndStore(void) __attribute__((dsp_rom(0x88e5)));

/* AC1.M ^= AX1.H; *AR2-- = AC1.M */
void RomXorAndStore(void) __attribute__((dsp_rom(0x8723)));

/* ACC1 >>= 16; ACC0 = 0; stores ACC1 at AR3 */
void RomStoreShifted(void) __attribute__((dsp_rom(0x81f4)));

/* AC1.M += 7; ACC1 >>= 16; stores ACC1 at AR3 */
void RomAdd7AndStore(void) __attribute__((dsp_rom(0x8458)));

STEP ClearWork(void) {
  uint16_t to DSP_REG("AR1");

  DspClear(DSP_ACC0);
  to = ADDRESS_OF(beforeInfo);
  DspRepeatNextTimes(kWordsToClear);
  DspStoreIncrement(DSP_AR1, DSP_AC0M);
}

/* Swaps the bytes of the next half of the challenge, then stores it xor AX1.H. */
STEP DecodeHalf(void) {
  uint16_t high DSP_REG("AC0.M");
  uint16_t low DSP_REG("AC0.L");
  uint16_t newHigh DSP_REG("AC1.M");
  uint16_t newLow DSP_REG("AX0.H");

  /* The high byte goes to AC0.M, and the low byte to the top of AC0.L. */
  DspLoadIncrement(DSP_AC0M, DSP_AR0);
  DspShiftRight(DSP_ACC0, 8);

  /* Together again, the other way around. */
  newHigh = low;
  newLow = high;
  RomOrAndStore();
  RomXorAndStore();
}

/* key[0..1] = swapped challenge ^ 0x6f646573, which is "odes" */
STEP DecodeChallenge(void) {
  uint16_t magicRest DSP_REG("AC0.L");
  uint16_t unused DSP_REG("AX0.L");
  uint16_t from DSP_REG("AR0");
  uint16_t to DSP_REG("AR2");
  uint16_t step DSP_REG("IX2");
  uint16_t magicHigh DSP_REG("AC0.M");
  uint16_t magicLow DSP_REG("AC1.M");
  uint16_t bits DSP_REG("AX0.H");

  magicLow = gCoefficientRom[kUnusedNumber];
  magicLow = magicLow & kUnusedMask;
  DspClearProduct(DspWithMove(DSP_AX1L, DSP_AC1M));
  from = ADDRESS_OF(parameters.challenge);
  step = 0;
  to = ADDRESS_OF(key) - 1;

  /* AX1.H = 0x6573 */
  magicHigh = gCoefficientRom[kSedoLowHigh];
  DspShiftLeft(DSP_ACC0, 8);
  magicLow = gCoefficientRom[kSedoLowLow];
  magicLow = magicLow & kLowByte;
  bits = magicLow;
  RomAddAndStore();
  unused = magicRest;
  DspClear(DSP_ACC0, DspWithMove(DSP_AX1H, DSP_AC0M));

  DecodeHalf();

  /* Back to the word before the first half. */
  DspDecrementAddress(DSP_AR2);
  DspClear(DSP_ACC0, DspWithDecrement(DSP_AR2));

  /* AX1.H = 0x6f64 */
  magicHigh = gCoefficientRom[kSedoHighHigh];
  DspShiftLeft(DSP_ACC0, 4);
  magicHigh = magicHigh & kHighByte;
  magicLow = gCoefficientRom[kSedoHighLow];
  DspShiftRight(DSP_ACC1, 8);
  magicLow = magicLow & kLowByte;
  bits = magicLow;
  RomAddAndStore();
  unused = magicRest;
  DspClear(DSP_ACC0, DspWithMove(DSP_AX1H, DSP_AC0M));

  DecodeHalf();
}

/* Puts the palette of the logo (0 to 6) and its speed (-4 to 4) into the low byte of info[0]. */
STEP PackPalette(void) {
  uint16_t to DSP_REG("AR2");
  uint16_t step DSP_REG("IX2");
  uint16_t speed DSP_REG("AC1.H");
  uint16_t offset DSP_REG("AC0.H");
  uint16_t value DSP_REG("AC1.M");
  uint16_t other DSP_REG("AC0.M");
  uint16_t bits DSP_REG("AX0.H");

  /* Compares 0 with the speed. */
  DspClear(DSP_ACC0);
  DspClear(DSP_ACC1);
  speed = gWork.parameters.paletteSpeed[1];
  DspArithmeticShiftRight16(DSP_ACC1);
  DspCompare();
  /* The program has the three cases in this order. */
  do {
    if (!DspIsZero()) {
      if (DspIsLess()) {
        break;
      }

      /* Speed below 0: palette << 4 | (2 - speed) << 1 */
      to = ADDRESS_OF(beforeInfo);
      step = 1;
      offset = gCoefficientRom[kBackwardOffset];
      DspArithmeticShiftRight16(DSP_ACC0);
      DspNegate(DSP_ACC1);
      DspAddOther(DSP_ACC1);
      DspShiftLeft(DSP_ACC1, 1);
      bits = value;
      value = gWork.parameters.palette[1];
      DspShiftLeft(DSP_ACC1, 4);
      RomOrAndStore();
    } else {
      /* Speed 0: 0x70 | palette << 1 */
      to = ADDRESS_OF(info);
      value = gWork.parameters.palette[1];
      DspShiftLeft(DSP_ACC1, 1);
      bits = value;
      other = gCoefficientRom[kStillBits];
      other = other & kWithoutLowDigit;
      RomAddAndStore();
    }
    return;
  } while (false);

  /* Speed above 0: palette << 4 | (speed - 1) << 1 */
  to = ADDRESS_OF(beforeInfo);
  step = 1;
  offset = gCoefficientRom[kForwardOffset];
  DspArithmeticShiftRight16(DSP_ACC0);
  DspAddOther(DSP_ACC1);
  DspShiftLeft(DSP_ACC1, 1);
  other = gWork.parameters.palette[1];
  DspShiftLeft(DSP_ACC0, 4);
  bits = other;
  RomOrAndStore();
}

/* ACC0 = the number of packets of 8 bytes after the header of 0x200 bytes, or 0. */
STEP CountPackets(void) {
  uint16_t to DSP_REG("AR2");
  uint16_t toLength DSP_REG("AR3");
  uint16_t high DSP_REG("AC0.M");
  uint16_t low DSP_REG("AC1.M");
  uint16_t bits DSP_REG("AX0.H");

  toLength = ADDRESS_OF(scratch);
  DspStoreIncrement(DSP_AR3, DSP_AC0M);
  DspClear(DSP_ACC1, DspWithStore(DSP_AR3, DSP_AC0L));

  /* The low half of the length, plus 7. */
  toLength = ADDRESS_OF(scratch);
  low = gWork.parameters.length[1];
  high = gCoefficientRom[kSevenBits];
  high = high & kWithoutLowDigit;
  bits = high;
  RomStoreShifted();
  DspShiftLeft16(DSP_ACC1);
  RomAdd7AndStore();

  /* With the high half, this rounds the length up to a multiple of 8. */
  DspUse40Bits();
  to = ADDRESS_OF(scratch[2]);
  high = gWork.parameters.length[0];
  bits = gCoefficientRom[kZero1];
  RomAddAndStore();
  DspArithmeticShiftRight(DSP_ACC0, 3);
  DspShiftLeft(DSP_ACC0, 3);
  DspStoreIncrement(DSP_AR2, DSP_AC0M);
  DspStoreIncrement(DSP_AR2, DSP_AC0L);

  /* Without the header. */
  to = ADDRESS_OF(scratch[3]);
  high = gCoefficientRom[kHeaderSize];
  DspArithmeticShiftRight(DSP_ACC0, 12);
  bits = gCoefficientRom[kZero2];
  RomAddAndStore();
  DspTest(DSP_ACC0);
  if (DspIsLess()) {
    DspClear(DSP_ACC0);
  }

  DspArithmeticShiftRight(DSP_ACC0, 3);
  DspUse16Bits();
}

/* Adds the number of packets to info, with 7 bits in each byte. The bit that is left goes to the
 * palette. Leaves the masks in IX1 and IX2. */
STEP PackPackets(void) {
  uint16_t packets DSP_REG("AC0.M");
  uint16_t otherPackets DSP_REG("AC1.M");
  uint16_t constant DSP_REG("AC1.M");
  uint16_t constantHigh DSP_REG("AC1.H");
  uint16_t word DSP_REG("AC1.M");
  uint16_t number DSP_REG("AX0.H");
  uint16_t mask DSP_REG("AX1.H");
  uint16_t topBit DSP_REG("IX1");
  uint16_t middleBits DSP_REG("IX2");

  /* IX1 = 0x4000 */
  constant = gCoefficientRom[kTopBit];
  constant = constant & kTopBitMask;
  topBit = constant;

  /* IX2 = 0x3f80 */
  constant = gCoefficientRom[kMiddleBitsLow];
  constantHigh = gCoefficientRom[kMiddleBitsHigh];
  DspShiftRight(DSP_ACC1, 4);
  middleBits = constant;

  /* AC1.L = 0x3f80, which becomes the mask 0x7f below. */
  constantHigh = gCoefficientRom[kSevenBits];
  DspArithmeticShiftRight16(DSP_ACC1);

  /* The number goes to the middle of the accumulator. */
  DspShiftLeft(DSP_ACC0, 24);
  DspShiftRight(DSP_ACC0, 8);
  number = packets;
  otherPackets = packets;

  /* ACC0 = (number & 0x4000) << 2 */
  mask = topBit;
  DspAndRegister(DSP_ACC0, DSP_AX1H);
  DspShiftLeft(DSP_ACC0, 2);

  /* ACC0 += (number & 0x3f80) << 1 */
  mask = middleBits;
  DspAndRegister(DSP_ACC1, DSP_AX1H);
  DspShiftLeft(DSP_ACC1, 1);
  DspAddOther(DSP_ACC0);

  /* ACC0 += number & 0x7f */
  DspShiftLeft(DSP_ACC1, 24);
  DspArithmeticShiftRight16(DSP_ACC1);
  DspAndRegister(DSP_ACC1, DSP_AX0H);
  DspAddOther(DSP_ACC0);

  /* info |= ACC0 */
  word = gWork.info[1];
  DspOrOther(DSP_ACC1);
  gWork.info[1] = word;
  DspShiftRight(DSP_ACC0, 16);
  word = gWork.info[0];
  DspOrOther(DSP_ACC1);
  gWork.info[0] = word;
}

/* AC0.M and IX1 = info with a checksum in its first byte, and the high bit set in every byte. */
STEP AddChecksum(void) {
  uint16_t low DSP_REG("AC1.L");
  uint16_t middle DSP_REG("AC1.M");
  uint16_t word DSP_REG("AC1.M");
  uint16_t result DSP_REG("AC0.M");
  uint16_t resultLow DSP_REG("IX1");
  uint16_t lowByte DSP_REG("AX0.H");
  uint16_t highBits DSP_REG("AX1.H");
  uint16_t topBit DSP_REG("IX1");
  uint16_t middleBits DSP_REG("IX2");
  uint16_t sum DSP_REG("AC0.M");

  /* AX0.H = 0x00ff and AX1.H = 0x8080, from the masks of the last step. */
  low = topBit;
  DspShiftLeft(DSP_ACC1, 1);
  middle = middleBits;
  DspShiftLeft16(DSP_ACC1);
  DspArithmeticShiftRight(DSP_ACC1, 8);
  DspShiftRight16(DSP_ACC1);
  lowByte = middle;
  highBits = low;

  /* AC0.M = the sum of the last three bytes */
  DspClear(DSP_ACC0);
  sum = gWork.info[0];
  DspAndRegister(DSP_ACC0, DSP_AX0H);
  DspClear(DSP_ACC1);
  word = gWork.info[1];
  DspAndRegister(DSP_ACC1, DSP_AX0H);
  DspAddOther(DSP_ACC0);
  word = gWork.info[1];
  DspShiftRight(DSP_ACC1, 8);
  DspAddOther(DSP_ACC0);

  /* AC0.M = sum << 8 | 0x8080 | info[0] */
  DspClear(DSP_ACC1);
  word = sum;
  DspShiftLeft(DSP_ACC1, 8);
  DspOrRegister(DSP_ACC1, DSP_AX1H);
  result = gWork.info[0];
  DspOrOther(DSP_ACC0);

  /* IX1 = 0x8080 | info[1] */
  word = gWork.info[1];
  DspOrRegister(DSP_ACC1, DSP_AX1H);
  resultLow = word;
}

/* key[2..3] = AC0.M:IX1 ^ a word that one of its own bits chooses */
STEP Encrypt(void) {
  uint16_t first DSP_REG("AC0.L");
  uint16_t second DSP_REG("AC1.L");
  uint16_t high DSP_REG("AC0.M");
  uint16_t low DSP_REG("IX1");
  uint16_t magic DSP_REG("AC1.M");
  uint16_t bits DSP_REG("AX0.H");

  bits = gCoefficientRom[kChoiceBit];
  DspAndRegister(DSP_ACC1, DSP_AX0H);
  if (DspIsNotZero()) {
    /* 0x6f64 */
    magic = gCoefficientRom[kSedoFirst];
    DspShiftLeft(DSP_ACC1, 8);
    bits = magic;
    magic = gCoefficientRom[kSedoSecond];
    DspDecrementMiddle(DSP_ACC1);
    DspOrRegister(DSP_ACC1, DSP_AX0H);
    DspXorOther(DSP_ACC0);
    gWork.key[2] = high;

    /* 0x6573 */
    first = gCoefficientRom[kSedoSum];
    second = gCoefficientRom[kSedoDifference];
    DspSubtractOther(DSP_ACC0);
    DspShiftLeft16(DSP_ACC0);
    magic = low;
    DspXorOther(DSP_ACC0);
  } else {
    /* 0x6177 */
    magic = gCoefficientRom[kKawaFirst];
    DspShiftLeft(DSP_ACC1, 8);
    bits = magic;
    magic = gCoefficientRom[kStillBits];
    DspIncrementMiddle(DSP_ACC1);
    DspOrRegister(DSP_ACC1, DSP_AX0H);
    DspXorOther(DSP_ACC0);
    gWork.key[2] = high;

    /* 0x614b */
    first = gCoefficientRom[kKawaSum];
    second = gCoefficientRom[kKawaAddend];
    DspAddOther(DSP_ACC0);
    DspShiftLeft16(DSP_ACC0);
    magic = low;
    DspXorOther(DSP_ACC0);
  }
  gWork.key[3] = high;
}

STEP StoreKey(void) {
  uint16_t toHigh DSP_REG("AX0.H");
  uint16_t toLow DSP_REG("AX0.L");
  uint16_t from DSP_REG("AX1.H");
  uint16_t length DSP_REG("AX1.L");
  uint16_t codeLength DSP_REG("IX3");

  toHigh = gWork.parameters.destination[0];
  toLow = gWork.parameters.destination[1];
  from = ADDRESS_OF(key);
  length = sizeof(gWork.key);
  codeLength = 0;
  DspRomStoreData();
}

void ComputeKey(void) {
  ClearWork();
  DecodeChallenge();
  PackPalette();
  CountPackets();
  PackPackets();
  AddChecksum();
  Encrypt();
  StoreKey();
}
