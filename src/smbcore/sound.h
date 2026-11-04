#ifndef SMBCORE_SOUND_H
#define SMBCORE_SOUND_H

#include "base.h"
#include "interface.h"

#define NUM_FREQ_REG_LOOKUP 51

// Ranges from G_2 to G_7
//
// Missing notes:
// G#2, A_2, A#2, B_2
// C#3
// F#6, A_6, B_6
// C#7, D#7, F_7, F#7
enum {
  NOTE_Gs5_variant = 0x00, // G#5  -30 cents NTSC,  F#5  +43 cents PAL
  NOTE_D_7 = 0x02,    // D_7   -14 cents NTSC    +9 cents PAL
  NOTE_none = 0x04,

  NOTE_E_3 = 0x06,    // E_3    -1 cents NTSC   +10 cents PAL
  NOTE_F_3 = 0x08,    // F_3    -1 cents NTSC    +9 cents PAL
  NOTE_Fs3 = 0x0a,    // F#3    -1 cents NTSC    +8 cents PAL
  NOTE_G_3 = 0x0c,    // G_3    -1 cents NTSC   +10 cents PAL
  NOTE_Gs3 = 0x0e,    // G#3    -1 cents NTSC    +8 cents PAL
  NOTE_As3 = 0x10,    // A#3    +0 cents NTSC   +11 cents PAL
  NOTE_B_3 = 0x12,    // B_3    +0 cents NTSC   +12 cents PAL
  NOTE_C_4 = 0x14,    // C_4    -2 cents NTSC   +10 cents PAL
  NOTE_Cs4 = 0x16,    // C#4    -2 cents NTSC    +9 cents PAL
  NOTE_D_4 = 0x18,    // D_4    +0 cents NTSC    +9 cents PAL
  NOTE_Ds4 = 0x1a,    // D#4    -2 cents NTSC   +10 cents PAL
  NOTE_E_4 = 0x1c,    // E_4    -3 cents NTSC    +7 cents PAL
  NOTE_F_4 = 0x1e,    // F_4    -4 cents NTSC    +9 cents PAL
  NOTE_Fs4 = 0x20,    // F#4    -4 cents NTSC    +5 cents PAL
  NOTE_G_4 = 0x22,    // G_4    -4 cents NTSC    +7 cents PAL
  NOTE_Gs4 = 0x24,    // G#4    -4 cents NTSC    +8 cents PAL
  NOTE_A_4 = 0x26,    // A_4    -5 cents NTSC    +9 cents PAL
  NOTE_As4 = 0x28,    // A#4    +0 cents NTSC    +7 cents PAL
  NOTE_B_4 = 0x2a,    // B_4    -4 cents NTSC    +3 cents PAL
  NOTE_C_5 = 0x2c,    // C_5    -2 cents NTSC    +5 cents PAL
  NOTE_Cs5 = 0x2e,    // C#5    -2 cents NTSC    +4 cents PAL
  NOTE_D_5 = 0x30,    // D_5    -5 cents NTSC    +9 cents PAL
  NOTE_Ds5 = 0x32,    // D#5    -2 cents NTSC   +10 cents PAL
  NOTE_E_5 = 0x34,    // E_5    -3 cents NTSC    +7 cents PAL
  NOTE_F_5 = 0x36,    // F_5    -9 cents NTSC    -3 cents PAL
  NOTE_Fs5 = 0x38,    // F#5   -10 cents NTSC    +5 cents PAL
  NOTE_G_5 = 0x3a,    // G_5    -4 cents NTSC    +7 cents PAL
  NOTE_Gs5 = 0x3c,    // G#5    -4 cents NTSC    +1 cents PAL
  NOTE_As5 = 0x3e,    // A#5    +0 cents NTSC    +7 cents PAL
  NOTE_A_5 = 0x40,    // A_5    +2 cents NTSC   +16 cents PAL
  NOTE_B_5 = 0x42,    // B_5   -11 cents NTSC    +3 cents PAL
  NOTE_E_6 = 0x44,    // E_6    -3 cents NTSC    -4 cents PAL
  NOTE_Cs6 = 0x46,    // C#6    -2 cents NTSC   +13 cents PAL
  NOTE_D_6 = 0x48,    // D_6   -14 cents NTSC   -10 cents PAL
  NOTE_Ds6 = 0x4a,    // D#6    -2 cents NTSC   +10 cents PAL
  NOTE_F_6 = 0x4c,    // F_6   -20 cents NTSC   -14 cents PAL
  NOTE_G_6 = 0x4e,    // G_6   -16 cents NTSC   -19 cents PAL
  NOTE_Gs6 = 0x50,    // G#6   -17 cents NTSC   -12 cents PAL
  NOTE_As6 = 0x52,    // A#6    +0 cents NTSC   +23 cents PAL
  NOTE_C_7 = 0x54,    // C_7   -18 cents NTSC   -12 cents PAL
  NOTE_E_7 = 0x56,    // E_7   -24 cents NTSC   -26 cents PAL
  NOTE_G_7 = 0x58,    // G_7   -16 cents NTSC    +7 cents PAL
  NOTE_G_2 = 0x5a,    // G_2    -1 cents NTSC   +10 cents PAL
  NOTE_C_3 = 0x5c,    // C_3    -2 cents NTSC   +10 cents PAL
  NOTE_D_3 = 0x5e,    // D_3    +0 cents NTSC   +12 cents PAL
  NOTE_Ds3 = 0x60,    // D#3    -2 cents NTSC    +8 cents PAL
  NOTE_A_3 = 0x62,    // A_3    -2 cents NTSC    +9 cents PAL
  NOTE_C_6 = 0x64,    // C_6    -2 cents NTSC    +5 cents PAL
};

// From: FreqRegLookupTbl
static const u16 FREQ_REG_LOOKUP_NTSC[NUM_FREQ_REG_LOOKUP] = {
  0x0088, 0x002f, 0x0000,
  0x02a6, 0x0280, 0x025c, 0x023a,
  0x021a, 0x01df, 0x01c4, 0x01ab,
  0x0193, 0x017c, 0x0167, 0x0153,
  0x0140, 0x012e, 0x011d, 0x010d,
  0x00fe, 0x00ef, 0x00e2, 0x00d5,
  0x00c9, 0x00be, 0x00b3, 0x00a9,
  0x00a0, 0x0097, 0x008e, 0x0086,
  0x0077, 0x007e, 0x0071, 0x0054,
  0x0064, 0x005f, 0x0059, 0x0050,
  0x0047, 0x0043, 0x003b, 0x0035,
  0x002a, 0x0023, 0x0475, 0x0357,
  0x02f9, 0x02cf, 0x01fc, 0x006a,
};

MAYBE_UNUSED static const u16 FREQ_REG_LOOKUP_PAL[NUM_FREQ_REG_LOOKUP] = {
  0x0088, 0x002b, 0x0000,
  0x0272, 0x024f, 0x022e, 0x020e,
  0x01f1, 0x01ba, 0x01a1, 0x018a,
  0x0174, 0x015f, 0x014b, 0x0139,
  0x0127, 0x0117, 0x0107, 0x00f8,
  0x00ea, 0x00dd, 0x00d1, 0x00c5,
  0x00ba, 0x00af, 0x00a5, 0x009c,
  0x0094, 0x008b, 0x0083, 0x007c,
  0x006e, 0x0074, 0x0068, 0x004e,
  0x005c, 0x0058, 0x0052, 0x004a,
  0x0042, 0x003e, 0x0036, 0x0031,
  0x0027, 0x0020, 0x041d, 0x0315,
  0x02be, 0x0298, 0x01d5, 0x0062,
};

static inline u16 note_to_period_ntsc(const u8 note) {
  // Note: Extracted from Dump_Freq_Regs

  // These checks weren't in the original, but adding them for safety
  expect_weak((note % 2) == 0);
  if ((note % 2) != 0) {
    return 0;
  }
  if (note >= NUM_FREQ_REG_LOOKUP*2 - 1) {
    return 0;
  }

  const u8 offset = note / 2;

  return FREQ_REG_LOOKUP_NTSC[offset];
}


#define PULSEWIDTH0 0x00
#define PULSEWIDTH1 0x40
#define PULSEWIDTH2 0x80
#define PULSEWIDTH3 0xC0
#define PULSE_LENGTH_COUNTER_HALT 0x20

// Volume is between 0 and 15 inclusive. Lower is quieter.
#define PULSEVOL(v) (0x10 | ((v) & 0xf))

// Envelope is between 0 and 15 inclusive. Lower is shorter.
#define PULSEENV(v) (0x00 | ((v) & 0xf))

#define NOISE_LENGTH_COUNTER_HALT 0x20

// Volume is between 0 and 15 inclusive. Lower is quieter.
#define NOISEVOL(v) (0x10 | ((v) & 0xf))

// Envelope is between 0 and 15 inclusive. Lower is shorter.
#define NOISEENV(v) (0x00 | ((v) & 0xf))

#define SWEEP_DISABLE 0x7f

// Semantically the same as SWEEP_DISABLE, but writes a different value to the APU
#define SWEEP_DISABLE_QUIRK 0x04

// Sweep up by decrementing the period value, resulting in higher frequencies over time.
// clockdiv and bitshiftcount are between 0 and 7 inclusive.
#define SWEEP_UP(clockdiv, bitshiftcount)   (0x80 | ((clockdiv & 7) << 4) | 0x08 | ((bitshiftcount) & 7))

// Sweep down by incrementing the period value, resulting in lower frequencies over time.
// clockdiv and bitshiftcount are between 0 and 7 inclusive.
#define SWEEP_DOWN(clockdiv, bitshiftcount) (0x80 | ((clockdiv & 7) << 4) | 0x00 | ((bitshiftcount) & 7))


// SMB:f38b
// SM2MAIN:d35b
// Signature: [A] -> []
static inline void sq1_playnote(const u8 note) {
  // Based on SetFreq_Squ1

  if (note == NOTE_none) {
    return;
  }

  const u16 period = note_to_period_ntsc(note);

  const u8 a = period & 0xff;
  const u8 b = (period >> 8) | 8;
  apu_sq1_lo(a);
  apu_sq1_hi(b);
}

// SMB:f3a9
// SM2MAIN:d379
// Signature: [A] -> []
static inline void sq2_playnote(const u8 note) {
  // Based on SetFreq_Squ2

  if (note == NOTE_none) {
    return;
  }

  const u16 period = note_to_period_ntsc(note);

  const u8 a = period & 0xff;
  const u8 b = (period >> 8) | 8;
  apu_sq2_lo(a);
  apu_sq2_hi(b);
}

// SMB:f3ad
// SM2MAIN:d37d
// Signature: [A] -> []
static inline void tri_playnote(const u8 note) {
  // Based on SetFreq_Tri

  if (note == NOTE_none) {
    return;
  }

  const u16 period = note_to_period_ntsc(note);

  const u8 a = period & 0xff;
  const u8 b = (period >> 8) | 8;
  apu_tri_lo(a);
  apu_tri_hi(b);
}

// SMB:f381
// SM2MAIN:d351
// Signature: [X, Y] -> []
static inline void sq1_set_vol_sweep(const u8 volume, const u8 sweep) {
  // Also known as: Dump_Squ1_Regs
  apu_sq1_sweep(sweep);
  apu_sq1_vol(volume);
}

// SMB:f39f
// SM2MAIN:d36f
// Signature: [X, Y] -> []
static inline void sq2_set_vol_sweep(const u8 volume, const u8 sweep) {
  // Also known as: Dump_Sq2_Regs
  apu_sq2_vol(volume);
  apu_sq2_sweep(sweep);
}

#endif
