#include "ctx.h"


// The sound engine for SMB1 for SMB2J are nearly identical, with the exception of SMB2J's Wind and Skid sfxs.
// There's also the FDS alternate sound engine, but that's only used for SMB2J's ending (not included here).

// If enabled, fixes a rare bug that accesses out-of-bounds envelope data when music changes suddenly.
// This does not affect gameplay mechanics.
#define BUG_FIX_SOUND_OUT_OF_BOUNDS_ENVELOPE

#define NOTE_CONST(x) x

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

// Sweep up by decrementing the period value, resulting in higher frequencies over time.
// clockdiv and bitshiftcount are between 0 and 7 inclusive.
#define SWEEP_UP(clockdiv, bitshiftcount)   (0x80 | ((clockdiv & 7) << 4) | 0x08 | ((bitshiftcount) & 7))

// Sweep down by incrementing the period value, resulting in lower frequencies over time.
// clockdiv and bitshiftcount are between 0 and 7 inclusive.
#define SWEEP_DOWN(clockdiv, bitshiftcount) (0x80 | ((clockdiv & 7) << 4) | 0x00 | ((bitshiftcount) & 7))

static u8 Dump_Freq_Regs(const u8 note, const u8 channel);
static u8 SetFreq_Squ1(const u8 note);
static u8 SetFreq_Squ2(const u8 note);
static void SetFreq_Tri(const u8 note);

static void SkipSoundSubroutines(void);
static void Dump_Squ1_Regs(const u8 volume, const u8 sweep);
static void PlaySqu1Sfx(const u8 note, const u8 volume, const u8 sweep);
static void PlaySqu2Sfx(const u8 note, const u8 volume, const u8 sweep);
static void Square1SfxHandler(void);
static void StopSquare1Sfx(void);
static void StopSquare2Sfx(void);
static void Square2SfxHandler(void);

static void PlayNoiseSfx(u8 vol, u8 noise_period);
static void NoiseSfxHandler(void);

static void ContinueMusic(void);
static void MusicHandler(void);
static void LoadEventMusic(u8 param_1);
static void LoadAreaMusic(u8 param_1);
static void HandleAreaMusicLoopB(u8 param_1);
static void FindAreaMusicHeader(u8 param_1);
static void FindEventMusicHeader(u8 param_1,u8 param_2);
static void LoadHeader(u8 param_1);
static void HandleSquare2Music(void);
static void HandleSquare1Music(void);
static void HandleTriangleMusic(void);
static void HandleNoiseMusic(void);
static struct_ay AlternateLengthHandler(u8 param_1);
static struct_ay ProcessLengthData(u8 param_1);
static struct_axy LoadControlRegs(void);
static u8 LoadEnvelopeData(u8 param_1);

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


static inline void noise_dec_len(void) {
  // Inlined: DecrementSfx3Length
  Noise_SfxLenCounter -= 1;
  if (Noise_SfxLenCounter == 0) {
    apu_noise_vol(0xf0);

#ifdef SMB2J_MODE
    apu_tri_linear(0);
#endif

    NoiseSoundBuffer = 0;
  }
}

static inline void sq1_dec_len(void) {
  // Inlined: DecrementSfx1Length
  Squ1_SfxLenCounter -= 1;
  if (Squ1_SfxLenCounter == 0) {
    StopSquare1Sfx();
  }
}

static inline void sq2_stop(void) {
  // Inlined: EmptySfx2Buffer
  Square2SoundBuffer = 0;
  StopSquare2Sfx();
}

static inline void sq2_dec_len(void) {
  // Inlined: DecrementSfx2Length
  Squ2_SfxLenCounter -= 1;
  if (Squ2_SfxLenCounter == 0) {
    sq2_stop();
  }
}


// Combines: PlayBrickShatter, ContinueBrickShatter
static inline void sound_noise_brickshatter(const bool started) {
  // From BrickShatterEnvData
  // Might be different from PAL (TODO: check)
  static const u8 volumes[0x10] = {
    0x5, 0x6, 0x6, 0x7, 0x7, 0x8, 0x9, 0x9,
    0xa, 0xa, 0xc, 0xd, 0xd, 0xe, 0xe, 0xf,
  };

  // From BrickShatterFreqData
  // Might be different from PAL (TODO: check)
  static const u8 periods[0x10] = {
    0x1, 0xe, 0xe, 0xd, 0xb, 0x6, 0xc, 0xf,
    0xa, 0x9, 0x3, 0xd, 0x8, 0xd, 0x6, 0xc,
  };

  if (started) {
    Noise_SfxLenCounter = 0x20;
  }

  if ((Noise_SfxLenCounter & 1) != 0) {
    PlayNoiseSfx(NOISEVOL(volumes[Noise_SfxLenCounter >> 1]), periods[Noise_SfxLenCounter >> 1]);
  }

  noise_dec_len();
}

// Combines: PlayBowserFlame, ContinueBowserFlame
static inline void sound_noise_bowserflame(const bool started) {
  // From BowserFlameEnvData
  // Might be different from PAL (TODO: check)
  static const u8 volumes[0x20] = {
    0x5, 0x6, 0x6, 0x7, 0x7, 0x8, 0x9, 0x9,
    0xa, 0xa, 0xc, 0xd, 0xd, 0xe, 0xe, 0xf,
    0xf, 0xf, 0xf, 0xe, 0xd, 0xc, 0xe, 0xf,
    0xf, 0xe, 0xd, 0xc, 0xa, 0x8, 0x6, 0x4,
  };

  if (started) {
    Noise_SfxLenCounter = 0x40;
  }

  const u8 idx = Noise_SfxLenCounter >> 1;

  u8 vol;

  if (idx == 0) {
    // NES note: The index is regularly 0, which underflows BowserFlameEnvData-1.
    // This is the last item of WaterEventMusEnvData.
    // This value is 0x93 in unmodified ROMs.
    vol = WaterEventMusEnvData[WaterEventMusicEnvData_IntendedLength-1];
  } else {
    vol = NOISEVOL(volumes[idx-1]);
  }

  // NES note: there's a check in the original SMB1 to jump to ContinueMusic if vol == 0.
  // This never happens in unmodified ROMs, so it's absent in this port.

  // #ifdef SMB1_MODE
  //   if (vol == 0) {
  //     ContinueMusic();
  //     return;
  //   }
  // #endif

  const u8 noise_period = 0xf;
  PlayNoiseSfx(vol, noise_period);

  noise_dec_len();
}

// Combines: PlayWindSfx, ContinueWindSfx
MAYBE_UNUSED static inline void sound_noise_wind(const bool started) {
  if (started) {
    Noise_SfxLenCounter = 0xc0;
  } else {
    // Inlined: ContinueWindSfx
    static const u8 freq_data[25] = {
      0x37, 0x46, 0x55, 0x64, 0x74, 0x83, 0x93, 0xa2,
      0xb1, 0xc0, 0xd0, 0xe0, 0xf1, 0xf1, 0xf2, 0xe2,
      0xe2, 0xc3, 0xa3, 0x84, 0x64, 0x44, 0x35, 0x25,
      0x01
    };

    // SMBJ tested for the NoiseSoundQueue bit here, but it tests for either bit 2 or 3, depending on who called it.
    // We moved these checks to the callers

    // There's an off-by-1 bug where the index may be the likely intended length of the envelope table (24).

    const u8 idx = Noise_SfxLenCounter >> 3;
    const u8 env = freq_data[idx];
    PlayNoiseSfx(NOISEVOL(env >> 4), (env & 0xf) | 0x10);

    noise_dec_len();
  }
}

// Combines: PlaySkidSfx, ContinueSkidSfx
MAYBE_UNUSED static inline void sound_noise_skid(const bool started) {
  if (started) {
    Noise_SfxLenCounter = 6;
  }

  static const u8 freq_data[6] = { 0x47, 0x49, 0x42, 0x4a, 0x43, 0x4b };
  apu_tri_lo(freq_data[Noise_SfxLenCounter - 1]);
  apu_tri_linear(0x18);
  apu_tri_hi(0x18);

  noise_dec_len();
}

// Combines: PlaySmallJump, ContinueSndJump
static inline void sound_sq1_jump_small(const bool started) {
  if (started) {
    PlaySqu1Sfx(NOTE_A_4, PULSEWIDTH2 | PULSEENV(2), SWEEP_DOWN(2, 7));
    Squ1_SfxLenCounter = 0x28;
  }

  if (Squ1_SfxLenCounter == 0x25) {
    Dump_Squ1_Regs(PULSEWIDTH1 | PULSEVOL(15), SWEEP_DOWN(7, 6));
  } else if (Squ1_SfxLenCounter == 0x20) {
    Dump_Squ1_Regs(PULSEWIDTH1 | PULSEENV(8), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}

// Combines: PlayBigJump, ContinueSndJump
static inline void sound_sq1_jump_big(const bool started) {
  if (started) {
    PlaySqu1Sfx(NOTE_D_4, PULSEWIDTH2 | PULSEENV(2), SWEEP_DOWN(2, 7));
    Squ1_SfxLenCounter = 0x28;
  }

  if (Squ1_SfxLenCounter == 0x25) {
    Dump_Squ1_Regs(PULSEWIDTH1 | PULSEVOL(15), SWEEP_DOWN(7, 6));
  } else if (Squ1_SfxLenCounter == 0x20) {
    Dump_Squ1_Regs(PULSEWIDTH1 | PULSEENV(8), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}

// Combines: PlayBump, ContinueBumpThrow
static inline void sound_sq1_bump(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 10;
    PlaySqu1Sfx(NOTE_G_3, PULSEWIDTH2 | PULSEVOL(14), SWEEP_DOWN(1, 3));
  }

  if (Squ1_SfxLenCounter == 6) {
    apu_sq1_sweep(SWEEP_UP(3, 3));
  }

  sq1_dec_len();
}

// Combines: PlaySwimStomp, ContinueSwimStomp
static inline void sound_sq1_swim_or_squish(const bool started) {
  // From SwimStompEnvelopeData
  static const u8 volumes[0xe] = {
    0xf, 0xb, 0x8, 0x6, 0x5, 0x4, 0x2, 0x0,
    0x0, 0xa, 0x7, 0x5, 0x3, 0x2
  };

  if (started) {
    Squ1_SfxLenCounter = 0xe;
    PlaySqu1Sfx(NOTE_A_4, PULSEWIDTH2 | PULSEVOL(14), SWEEP_UP(1, 4));
  }

  apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(volumes[Squ1_SfxLenCounter - 1]));
  if (Squ1_SfxLenCounter == 6) {
    apu_sq1_lo(0x9e);
  }

  sq1_dec_len();
}

// Combines: PlayFireballThrow, ContinueBumpThrow
static inline void sound_sq1_fireball(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 5;
    PlaySqu1Sfx(NOTE_G_3, PULSEWIDTH2 | PULSEVOL(14), SWEEP_UP(1, 1));
  }

  if (Squ1_SfxLenCounter == 6) {
    apu_sq1_sweep(SWEEP_UP(3, 3));
  }

  sq1_dec_len();
}

// Combines: PlaySmackEnemy, ContinueSmackEnemy
static inline void sound_sq1_kick(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 0xe;
    PlaySqu1Sfx(NOTE_As4, PULSEWIDTH2 | PULSEVOL(15), SWEEP_UP(4, 3));
  } else {
    if (Squ1_SfxLenCounter == 8) {
      apu_sq1_lo(0xa0);
      apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(15));
    } else {
      apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(0));
    }
  }

  sq1_dec_len();
}

// Combines: PlayPipeDownInj, ContinuePipeDownInj
static inline void sound_sq1_pipe_or_injury(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 0x2f;
  }

  // Note: Starting at 0x2f, the pattern looks like this as it decrements to 0:
  // ___1___1___________1___1___________1___1________
  // ^ 0x2f                                         ^ 0x00
  if ((Squ1_SfxLenCounter & 0xb) == 8) {
    PlaySqu1Sfx(NOTE_E_6, PULSEWIDTH2 | PULSEVOL(10), SWEEP_DOWN(1, 1));
  }

  sq1_dec_len();
}

// Combines: PlayFlagpoleSlide (no Continue variant)
static inline void sound_sq1_flagpole(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 0x40;
    SetFreq_Squ1(NOTE_A_3);
    Dump_Squ1_Regs(PULSEWIDTH2 | PULSEVOL(9), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}

// Combines: PlayCoinGrab, Cont_CGrab_TTick/ContinueCGrabTTick
static inline void sound_sq2_coin(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x35;
    PlaySqu2Sfx(NOTE_B_5, PULSEWIDTH2 | PULSEENV(13), SWEEP_DISABLE);
  }

  if (Squ2_SfxLenCounter == 0x30) {
    apu_sq2_lo(0x54);
  }

  sq2_dec_len();
}

// Combines: PlayTimerTick, Cont_CGrab_TTick/ContinueCGrabTTick
static inline void sound_sq2_timer_tick(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 6;
    PlaySqu2Sfx(NOTE_B_5, PULSEWIDTH2 | PULSEVOL(8), SWEEP_DISABLE);
  }

  if (Squ2_SfxLenCounter == 0x30) {
    apu_sq2_lo(0x54);
  }

  sq2_dec_len();
}

// From PUp_VGrow_FreqData
static const u8 POWERUP_BLOCK_OR_VINE_NOTES[0x20] = {
  NOTE_C_4, NOTE_none, NOTE_G_4, NOTE_Gs4, NOTE_Cs4, NOTE_none, NOTE_Gs4, NOTE_A_4,
  NOTE_D_4, NOTE_none, NOTE_A_4, NOTE_As4, NOTE_Ds4, NOTE_none, NOTE_As4, NOTE_B_4,
  NOTE_E_4, NOTE_none, NOTE_B_4, NOTE_C_5, NOTE_F_4, NOTE_none, NOTE_C_5, NOTE_Cs5,
  NOTE_Fs4, NOTE_none, NOTE_Cs5, NOTE_D_5, NOTE_G_4, NOTE_none, NOTE_D_5, NOTE_Ds5,
};

// Combines: PlayGrowPowerUp, ContinueGrowItems
static inline void sound_sq2_powerup_block(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x10;
    apu_sq2_sweep(SWEEP_DISABLE);
    Sfx_SecondaryCounter = 0;
  }

  Sfx_SecondaryCounter += 1;
  if (Sfx_SecondaryCounter >> 1 == Squ2_SfxLenCounter) {
    sq2_stop();
  } else {
    apu_sq2_vol(PULSEWIDTH2 | PULSEVOL(13));
    SetFreq_Squ2(POWERUP_BLOCK_OR_VINE_NOTES[Sfx_SecondaryCounter >> 1]);
  }
}

// Combines: PlayGrowVine, ContinueGrowItems
static inline void sound_sq2_vine(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x20;
    apu_sq2_sweep(SWEEP_DISABLE);
    Sfx_SecondaryCounter = 0;
  }

  Sfx_SecondaryCounter += 1;
  if (Sfx_SecondaryCounter >> 1 == Squ2_SfxLenCounter) {
    sq2_stop();
  } else {
    apu_sq2_vol(PULSEWIDTH2 | PULSEVOL(13));
    SetFreq_Squ2(POWERUP_BLOCK_OR_VINE_NOTES[Sfx_SecondaryCounter >> 1]);
  }
}

// Combines: PlayBlast, ContinueBlast
static inline void sound_sq2_kaboom(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x20;
    PlaySqu2Sfx(NOTE_D_3, PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(1, 4));
  }

  if (Squ2_SfxLenCounter == 0x18) {
    PlaySqu2Sfx(NOTE_D_4, PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(1, 3));
  }

  sq2_dec_len();
}

// Combines: PlayPowerUpGrab, ContinuePowerUpGrab
static inline void sound_sq2_powerup_grab(const bool started) {
  // From PowerUpGrabFreqData
  // Note: this array is played in reverse
  static const u8 notes[0x36] = {
    NOTE_F_6, NOTE_As6, NOTE_F_6, NOTE_D_6, NOTE_As5, NOTE_F_5, NOTE_As5, NOTE_F_5, NOTE_D_5,
    NOTE_As4, NOTE_Ds6, NOTE_Gs6, NOTE_Ds6, NOTE_C_6, NOTE_Gs5, NOTE_Ds5, NOTE_Gs5, NOTE_Ds5,
    NOTE_C_5, NOTE_Gs4, NOTE_G_5, NOTE_C_6, NOTE_G_5, NOTE_E_5, NOTE_C_5, NOTE_G_4, NOTE_C_5,
  };

  if (started) {
    Squ2_SfxLenCounter = 0x36;
  }

  if ((Squ2_SfxLenCounter & 1) == 0) {
    const u8 idx = Squ2_SfxLenCounter >> 1;
    PlaySqu2Sfx(notes[idx - 1], PULSEWIDTH1 | PULSEVOL(13), SWEEP_DISABLE);
  }

  sq2_dec_len();
}

// Combines: PlayExtraLife, ContinueExtraLife
static inline void sound_sq2_1up(const bool started) {
  // From ExtraLifeFreqData
  // Note: this array is played in reverse
  static const u8 notes[6] = {
    NOTE_G_7, NOTE_D_7, NOTE_C_7, NOTE_E_7, NOTE_G_6, NOTE_E_6
  };

  if (started) {
    Squ2_SfxLenCounter = 6 << 3;
  }

  if ((Squ2_SfxLenCounter & 7) == 0) {
    const u8 idx = Squ2_SfxLenCounter >> 3;
    expect(idx > 0);
    PlaySqu2Sfx(notes[idx - 1], PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
  }

  sq2_dec_len();
}

// Combines: PlayBowserFall, ContinueBowserFall
static inline void sound_sq2_bowserfall(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x38;
    PlaySqu2Sfx(NOTE_D_4, PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(4, 4));
  }

  if (Squ2_SfxLenCounter == 8) {
    PlaySqu2Sfx(NOTE_G_2, PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(2, 4));
  }

  sq2_dec_len();
}


#define START_SOUND(flags, flag, f) \
  if ((flags) & (flag)) { f(true); return; }

#define CONTINUE_SOUND(flags, flag, f) \
  if ((flags) & (flag)) { f(false); return; }


// SMB:f667
// SM2MAIN:d677
// Signature: [] -> []
void NoiseSfxHandler(void) {
  // The original game modified (bit-shifted) NoiseSoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 nsq = NoiseSoundQueue;
  const u8 nsb = NoiseSoundBuffer;

#ifdef SMB1_MODE
  // We don't expect other bits to be set
  expect_weak((nsq & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);
  expect_weak((nsb & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);

  if (nsq != 0) {
    NoiseSoundBuffer = nsq;
  }

  START_SOUND(nsq, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);
  START_SOUND(nsq, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);
  CONTINUE_SOUND(nsb, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);
  CONTINUE_SOUND(nsb, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);
#endif

#ifdef SMB2J_MODE
  // SMB2J's noise sound priority is a bit screwier for some reason

  // We don't expect other bits to be set
  expect_weak((nsq & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);
  expect_weak((nsb & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);

  CONTINUE_SOUND(nsb, SOUND_NOISE_SKID, sound_noise_skid);

  if ((nsq & SOUND_NOISE_SKID) || (nsq & SOUND_NOISE_BRICKSHATTER)) {
    NoiseSoundBuffer = nsq;
  }

  START_SOUND(nsq, SOUND_NOISE_SKID, sound_noise_skid);

  START_SOUND(nsq, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);
  CONTINUE_SOUND(nsb, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);

  if (nsq & SOUND_NOISE_BOWSERFLAME) {
    NoiseSoundBuffer = nsq;
  }

  START_SOUND(nsq, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);
  CONTINUE_SOUND(nsb, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);

  // Yes, these are in the opposite order

  if (nsq & SOUND_NOISE_WIND) {
    CONTINUE_SOUND(nsb, SOUND_NOISE_WIND, sound_noise_wind);

    // Note: There's normally a test on bit 3 (0x08) for the NoiseSoundQueue variable, in PlayWindSfx.
    // If it were set, it'd continue the wind sound effect.
    // This is probably a coding oversight from doing an extra `LSR` instruction to check the bit.
    // This bit should never be set, so it's ignored in this port.

    NoiseSoundBuffer = nsq;
    START_SOUND(nsq, SOUND_NOISE_WIND, sound_noise_wind);
  }
#endif
}


// SMB:f41b
// SM2MAIN:d3eb
// Signature: [] -> []
void Square1SfxHandler(void) {
  // The original game modified (bit-shifted) Square1SoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 ssq = Square1SoundQueue;
  const u8 ssb = Square1SoundBuffer;

  if (ssq != 0) {
    Square1SoundBuffer = ssq;
  }

  START_SOUND(ssq, SOUND_SQ1_JUMP_SMALL, sound_sq1_jump_small);
  START_SOUND(ssq, SOUND_SQ1_JUMP_BIG, sound_sq1_jump_big);
  START_SOUND(ssq, SOUND_SQ1_BUMP, sound_sq1_bump);
  START_SOUND(ssq, SOUND_SQ1_SWIM_OR_SQUISH, sound_sq1_swim_or_squish);
  START_SOUND(ssq, SOUND_SQ1_KICK, sound_sq1_kick);
  START_SOUND(ssq, SOUND_SQ1_PIPE_OR_INJURY, sound_sq1_pipe_or_injury);
  START_SOUND(ssq, SOUND_SQ1_FIREBALL, sound_sq1_fireball);
  START_SOUND(ssq, SOUND_SQ1_FLAGPOLE, sound_sq1_flagpole);

  CONTINUE_SOUND(ssb, SOUND_SQ1_JUMP_SMALL, sound_sq1_jump_small);
  CONTINUE_SOUND(ssb, SOUND_SQ1_JUMP_BIG, sound_sq1_jump_big);
  CONTINUE_SOUND(ssb, SOUND_SQ1_BUMP, sound_sq1_bump);
  CONTINUE_SOUND(ssb, SOUND_SQ1_SWIM_OR_SQUISH, sound_sq1_swim_or_squish);
  CONTINUE_SOUND(ssb, SOUND_SQ1_KICK, sound_sq1_kick);
  CONTINUE_SOUND(ssb, SOUND_SQ1_PIPE_OR_INJURY, sound_sq1_pipe_or_injury);
  CONTINUE_SOUND(ssb, SOUND_SQ1_FIREBALL, sound_sq1_fireball);
  CONTINUE_SOUND(ssb, SOUND_SQ1_FLAGPOLE, sound_sq1_flagpole);
}


// SMB:f57c
// SM2MAIN:d54c
// Signature: [] -> []
void Square2SfxHandler(void) {
  // The original game modified (bit-shifted) Square2SoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 ssq = Square2SoundQueue;
  const u8 ssb = Square2SoundBuffer;

  CONTINUE_SOUND(ssb, SOUND_SQ2_1UP, sound_sq2_1up);

  if (ssq != 0) {
    Square2SoundBuffer = ssq;
  }

  START_SOUND(ssq, SOUND_SQ2_BOWSERFALL, sound_sq2_bowserfall);
  START_SOUND(ssq, SOUND_SQ2_COIN, sound_sq2_coin);
  START_SOUND(ssq, SOUND_SQ2_POWERUP_BLOCK, sound_sq2_powerup_block);
  START_SOUND(ssq, SOUND_SQ2_VINE, sound_sq2_vine);
  START_SOUND(ssq, SOUND_SQ2_KABOOM, sound_sq2_kaboom);
  START_SOUND(ssq, SOUND_SQ2_TIMER_TICK, sound_sq2_timer_tick);
  START_SOUND(ssq, SOUND_SQ2_POWERUP_GRAB, sound_sq2_powerup_grab);
  START_SOUND(ssq, SOUND_SQ2_1UP, sound_sq2_1up);

  CONTINUE_SOUND(ssb, SOUND_SQ2_BOWSERFALL, sound_sq2_bowserfall);
  CONTINUE_SOUND(ssb, SOUND_SQ2_COIN, sound_sq2_coin);
  CONTINUE_SOUND(ssb, SOUND_SQ2_POWERUP_BLOCK, sound_sq2_powerup_block);
  CONTINUE_SOUND(ssb, SOUND_SQ2_VINE, sound_sq2_vine);
  CONTINUE_SOUND(ssb, SOUND_SQ2_KABOOM, sound_sq2_kaboom);
  CONTINUE_SOUND(ssb, SOUND_SQ2_TIMER_TICK, sound_sq2_timer_tick);
  CONTINUE_SOUND(ssb, SOUND_SQ2_POWERUP_GRAB, sound_sq2_powerup_grab);
  CONTINUE_SOUND(ssb, SOUND_SQ2_1UP, sound_sq2_1up);
}

// SMB:f38d
// SM2MAIN:d35d
// Signature: [A, X] -> [A]
u8 Dump_Freq_Regs(const u8 note, const u8 channel) {
  // channel is always 0, 4, or 8

  // apu_sq1_lo, apu_sq1_hi
  // apu_sq2_lo, apu_sq2_hi
  // apu_tri_lo, apu_tri_hi

  // These checks weren't in the original, but adding them for safety
  expect_weak((note % 2) == 0);
  if ((note % 2) != 0) {
    return 0;
  }
  if (note >= NUM_FREQ_REG_LOOKUP*2 - 1) {
    return 0;
  }

  const u8 offset = note / 2;

  // TODO: use PAL if playing PAL version of the game

  if ((FREQ_REG_LOOKUP_NTSC[offset] & 0xff) != 0) {
    const u8 a = FREQ_REG_LOOKUP_NTSC[offset] & 0xff;
    const u8 b = (FREQ_REG_LOOKUP_NTSC[offset] >> 8) | 8;

    switch (channel) {
    case 0: apu_sq1_lo(a); apu_sq1_hi(b); break;
    case 4: apu_sq2_lo(a); apu_sq2_hi(b); break;
    case 8: apu_tri_lo(a); apu_tri_hi(b); break;
    default:
      break;
    }
    return b;
  } else {
    return 0;
  }
}


// SMB:f64d, SM2MAIN:d658
// Signature: [A, X] -> []
void PlayNoiseSfx(const u8 vol, const u8 noise_period) {
  apu_noise_vol(vol);
  apu_noise_lo(noise_period);
  apu_noise_hi(0x18);
  // Note: DecrementSfx3Length moved to caller
}


// SMB:f2d0
// SM2MAIN:d2a0
// Signature: [] -> []
void SoundEngine(void) {
  if (OperMode == OM_UNK_0) {
    apu_snd_chn(0);
    return;
  }
  apu_framecounter_ctrl(0xff);
  apu_snd_chn(0xf);
  if (!PauseModeFlag && PauseSoundQueue != 1) {
    Square1SfxHandler();
    Square2SfxHandler();
    NoiseSfxHandler();
    MusicHandler();
    AreaMusicQueue = MUSIC_AREA_NONE;
    EventMusicQueue = MUSIC_EVENT_NONE;
    SkipSoundSubroutines();
    return;
  }
  if (PauseSoundBuffer == 0) {
    if (PauseSoundQueue == 0) {
      SkipSoundSubroutines();
      return;
    }
    PauseSoundBuffer = PauseSoundQueue;

    // Note: the original would set the value to exactly PauseSoundQueue.
    // This port tests with non-zero.
    PauseModeFlag = PauseSoundQueue != 0;

    Square1SoundBuffer = 0;
    Square2SoundBuffer = 0;
    NoiseSoundBuffer = 0;
    apu_snd_chn(0);
    apu_snd_chn(0xf);
    Squ1_SfxLenCounter = 0x2a;

    PlaySqu1Sfx(NOTE_E_6, PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
  } else if (Squ1_SfxLenCounter == 0x24) {
    PlaySqu1Sfx(NOTE_C_6, PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
  } else if (Squ1_SfxLenCounter == 0x1e) {
    PlaySqu1Sfx(NOTE_E_6, PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
  } else if (Squ1_SfxLenCounter == 0x18) {
    PlaySqu1Sfx(NOTE_C_6, PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
  }

  Squ1_SfxLenCounter -= 1;
  if (Squ1_SfxLenCounter == 0) {
    apu_snd_chn(0);
    if (PauseSoundBuffer == 2) {
      PauseModeFlag = false;
    }
    PauseSoundBuffer = 0;
  }
  SkipSoundSubroutines();
}

// SMB:f35d
// SM2MAIN:d32d
// Signature: [] -> []
void SkipSoundSubroutines(void) {
  Square1SoundQueue = SOUND_SQ1_NONE;
  Square2SoundQueue = SOUND_SQ2_NONE;
  NoiseSoundQueue = SOUND_NOISE_NONE;
  PauseSoundQueue = 0;

  const u8 prev_counter = DAC_Counter;

  if ((AreaMusicBuffer & 3) != 0 && DAC_Counter < 0x30) {
    DAC_Counter += 1;
  } else if ((AreaMusicBuffer & 3) == 0 && DAC_Counter > 0) {
    DAC_Counter -= 1;
  }

  apu_dmc_raw(prev_counter);
}

// SMB:f381
// SM2MAIN:d351
// Signature: [X, Y] -> []
void Dump_Squ1_Regs(const u8 volume, const u8 sweep) {
  apu_sq1_sweep(sweep);
  apu_sq1_vol(volume);
}

// SMB:f388
// SM2MAIN:d358
// Signature: [A, X, Y] -> []
void PlaySqu1Sfx(const u8 note, const u8 volume, const u8 sweep) {
  Dump_Squ1_Regs(volume, sweep);
  SetFreq_Squ1(note);
}

// SMB:f38b
// SM2MAIN:d35b
// Signature: [A] -> [A]
u8 SetFreq_Squ1(const u8 note) {
  return Dump_Freq_Regs(note, 0);
}

// SMB:f3a6
// SM2MAIN:d376
// Signature: [A, X, Y] -> []
void PlaySqu2Sfx(const u8 note, const u8 volume, const u8 sweep) {
  apu_sq2_vol(volume);
  apu_sq2_sweep(sweep);
  SetFreq_Squ2(note);
}

// SMB:f3a9
// SM2MAIN:d379
// Signature: [A] -> [A]
u8 SetFreq_Squ2(const u8 note) {
  return Dump_Freq_Regs(note, 4);
}

// SMB:f3ad
// SM2MAIN:d37d
// Signature: [A] -> []
void SetFreq_Tri(const u8 note) {
  Dump_Freq_Regs(note, 8);
}

// SMB:f4a7
// SM2MAIN:d477
// Signature: [] -> []
void StopSquare1Sfx(void) {
  Square1SoundBuffer = 0;
  apu_snd_chn(0xe);
  apu_snd_chn(0xf);
}

// SMB:f571
// SM2MAIN:d541
// Signature: [] -> []
void StopSquare2Sfx(void) {
  apu_snd_chn(0xd);
  apu_snd_chn(0xf);
}

// SMB:f691
// SM2MAIN:d6cd
// Signature: [] -> []
void ContinueMusic(void) {
  HandleSquare2Music();
}

// SMB:f694
// SM2MAIN:d6d0
// Signature: [] -> []
void MusicHandler(void) {
  if (EventMusicQueue != MUSIC_EVENT_NONE) {
    LoadEventMusic(EventMusicQueue);
    return;
  }
  if (AreaMusicQueue != MUSIC_AREA_NONE) {
    LoadAreaMusic(AreaMusicQueue);
    return;
  }
  if (EventMusicBuffer != 0 || AreaMusicBuffer != 0) {
    ContinueMusic();
  }
}

// SMB:f6a4
// SM2MAIN:d6e0
// Signature: [A] -> []
void LoadEventMusic(const u8 param_1) {
  EventMusicBuffer = param_1;
  if (param_1 == 1) {
    StopSquare1Sfx();
    StopSquare2Sfx();
  }
  AreaMusicBuffer_Alt = AreaMusicBuffer;
  NoteLengthTblAdder = 0;
  AreaMusicBuffer = 0;

  if (param_1 == MUSIC_EVENT_TIMERUNNINGOUT) {
    // Make the music play faster!
    NoteLengthTblAdder = 8;
  }
  FindEventMusicHeader(param_1, 0);
}

// SMB:f6c8
// SM2MAIN:d704
// Signature: [A] -> []
void LoadAreaMusic(const u8 param_1) {
  if (param_1 == 4) {
    StopSquare1Sfx();
  }
  GroundMusicHeaderOfs = 0x10;
  HandleAreaMusicLoopB(param_1);
}

// SMB:f6d4
// SM2MAIN:d710
// Signature: [A] -> []
void HandleAreaMusicLoopB(const u8 param_1) {
  EventMusicBuffer = 0;
  AreaMusicBuffer = param_1;
  if (param_1 != 1) {
    FindAreaMusicHeader(param_1);
    return;
  }
  GroundMusicHeaderOfs += 1;
  if (GroundMusicHeaderOfs != 0x32) {
    LoadHeader(GroundMusicHeaderOfs);
    return;
  }

  // The below code is inlined from a branch equivalent to calling:
  // HandleAreaMusicLoopB(1);

  EventMusicBuffer = 0;
  AreaMusicBuffer = 1;
  GroundMusicHeaderOfs = 0x12;
  LoadHeader(GroundMusicHeaderOfs);
}

// SMB:f6ed
// SM2MAIN:d729
// Signature: [A] -> []
void FindAreaMusicHeader(const u8 param_1) {
  MusicOffset_Square2 = 8;
  FindEventMusicHeader(param_1, 8);
}

// SMB:f6f1
// SM2MAIN:d72d
// Signature: [A, Y] -> []
void FindEventMusicHeader(const u8 param_1, const u8 param_2) {
  // The second argument is either 0 or 8 in practice.

  assert_smb_crashbug(param_1 != 0, "An infinite loop would've occurred in the original game");


  // 1 to 16 (inclusive) in practice
  LoadHeader(param_2 + find_first_bit_position(param_1));
}

// SMB:f6f5
// SM2MAIN:d731
// Signature: [Y] -> []
void LoadHeader(const u8 param_1) {
  // Get the offset of the header within the data

  const u8 off = MusicHeaderData[param_1 - 1];

  NoteLenLookupTblOfs  = MusicHeaderData[off];
  const u8 lo        = MusicHeaderData[off + 1];
  const u8 hi        = MusicHeaderData[off + 2];
  MusicOffset_Triangle = MusicHeaderData[off + 3];
  MusicOffset_Square1  = MusicHeaderData[off + 4];
  MusicOffset_Noise    = MusicHeaderData[off + 5];

  const u16 addr = (hi << 8) | lo;
  MusicData = rom_ptr(addr);

  Squ2_NoteLenCounter = 1;
  Squ1_NoteLenCounter = 1;
  Tri_NoteLenCounter = 1;
  Noise_BeatLenCounter = 1;
  MusicOffset_Square2 = 0;
  AltRegContentFlag = false;
  apu_snd_chn(0xb);
  apu_snd_chn(0xf);
  NoiseDataLoopbackOfs = MusicOffset_Noise;
  HandleSquare2Music();
}

static void EndOfMusicData(void) {
  u8 bVar1 = EventMusicBuffer;
  if (EventMusicBuffer == 0x40) {
    bVar1 = AreaMusicBuffer_Alt;
    if (AreaMusicBuffer_Alt != 0) {
      HandleAreaMusicLoopB(bVar1);
      return;
    }
  }
  if ((bVar1 & 4) != 0) {
    LoadEventMusic(bVar1 & 4);
    return;
  }

  bVar1 = AreaMusicBuffer & 0x5f;
  if (bVar1 == 0) {
    AreaMusicBuffer = 0;
    EventMusicBuffer = 0;
    apu_tri_linear(0);
    apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(0));
    apu_sq2_vol(PULSEWIDTH2 | PULSEVOL(0));
  } else {
    HandleAreaMusicLoopB(bVar1);
  }
}

// SMB:f73a
// SM2MAIN:d776
// Signature: [] -> []
void HandleSquare2Music(void) {
  Squ2_NoteLenCounter -= 1;
  if (Squ2_NoteLenCounter == 0) {
    u8 data = MusicData[MusicOffset_Square2++];
    if (data == 0) {
      EndOfMusicData();
      return;
    }
    if (data >= 0x80) {
      const struct_ay sVar4 = ProcessLengthData(data);
      Squ2_NoteLenBuffer = sVar4.a;
      data = MusicData[MusicOffset_Square2++];
    }
    if (Square2SoundBuffer == 0) {
      const u8 sVar5 = SetFreq_Squ2(data);

      if (sVar5 != 0) {
        const struct_axy sVar6 = LoadControlRegs();
        Squ2_EnvelopeDataCtrl = sVar6.a;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(sVar6.x);
        apu_sq2_sweep(sVar6.y);
      } else {
        Squ2_EnvelopeDataCtrl = sVar5;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(PULSEWIDTH0 | PULSEENV(4));
        apu_sq2_sweep(data);
      }
    }
    Squ2_NoteLenCounter = Squ2_NoteLenBuffer;
  }
  if ((Square2SoundBuffer == 0) && ((EventMusicBuffer & 0x91) == 0)) {
    apu_sq2_vol(LoadEnvelopeData(Squ2_EnvelopeDataCtrl));
    apu_sq2_sweep(SWEEP_DISABLE);
    if (Squ2_EnvelopeDataCtrl != 0) {
      Squ2_EnvelopeDataCtrl -= 1;
    }
  }
  HandleSquare1Music();
  HandleTriangleMusic();
  HandleNoiseMusic();
}

// SMB:f7bc
// SM2MAIN:d7f8
// Signature: [] -> []
void HandleSquare1Music(void) {
  // Note: Moved HandleTriangleMusic() tail call to caller

  if (MusicOffset_Square1 == 0) {
    return;
  }

  Squ1_NoteLenCounter -= 1;
  if (Squ1_NoteLenCounter == 0) {
    while (MusicData[MusicOffset_Square1] == 0) {
      apu_sq1_vol(PULSEWIDTH2 | PULSEENV(3));
      apu_sq1_sweep(SWEEP_DOWN(1, 4));

      // NES note: The original would set to 0x94
      AltRegContentFlag = true;

      MusicOffset_Square1 += 1;
    }

    const u8 data = MusicData[MusicOffset_Square1++];

    const struct_ay sVar6 = AlternateLengthHandler(data);
    Squ1_NoteLenCounter = sVar6.a;

    if (Square1SoundBuffer != 0) {
      return;
    }

    const u8 sVar5 = SetFreq_Squ1(data & 0x3e);
    if (sVar5 != 0) {
      const struct_axy sVar7 = LoadControlRegs();
      Squ1_EnvelopeDataCtrl = sVar7.a;
      Dump_Squ1_Regs(sVar7.x, sVar7.y);
    } else {
      const u8 y = data & 0x3e;
      Squ1_EnvelopeDataCtrl = 0;
      Dump_Squ1_Regs(PULSEWIDTH0 | PULSEENV(0), y);
    }
  }

  if (Square1SoundBuffer != 0) {
    return;
  }

  if ((EventMusicBuffer & 0x91) == 0) {
    apu_sq1_vol(LoadEnvelopeData(Squ1_EnvelopeDataCtrl));
    if (Squ1_EnvelopeDataCtrl != 0) {
      Squ1_EnvelopeDataCtrl -= 1;
    }
  }

  if (AltRegContentFlag) {
    apu_sq1_sweep(SWEEP_DOWN(1, 4));
  } else {
    apu_sq1_sweep(SWEEP_DISABLE);
  }
}

// SMB:f81a
// SM2MAIN:d856
// Signature: [] -> []
void HandleTriangleMusic(void) {
  u8 bVar2;
  struct_ay sVar3;

  // Note: Moved HandleNoiseMusic() tail call to caller

  Tri_NoteLenCounter -= 1;
  if (Tri_NoteLenCounter != 0) {
    return;
  }

  bVar2 = MusicData[MusicOffset_Triangle++];
  if (bVar2 >= 0x80) {
    sVar3 = ProcessLengthData(bVar2);
    Tri_NoteLenBuffer = sVar3.a;
    apu_tri_linear(0x1f);
    bVar2 = MusicData[MusicOffset_Triangle++];
  }

  if (bVar2 == 0) {
    apu_tri_linear(0);
    return;
  }

  SetFreq_Tri(bVar2);
  Tri_NoteLenCounter = Tri_NoteLenBuffer;
  if (((EventMusicBuffer & 0x6e) != 0) || ((AreaMusicBuffer & 10) != 0)) {
    if (Tri_NoteLenBuffer >= 0x12){
      apu_tri_linear(0xff);
    } else if ((EventMusicBuffer & 8) == 0) {
      apu_tri_linear(0x1f);
    } else {
      apu_tri_linear(0x0f);
    }
  }
}

// SMB:f86d
// SM2MAIN:d8a9
// Signature: [] -> []
void HandleNoiseMusic(void) {
  if ((AreaMusicBuffer & 0xf3) == 0) {
    return;
  }

  Noise_BeatLenCounter -= 1;

  if (Noise_BeatLenCounter != 0) {
    return;
  }

  // the original game would loop here forever if MusicData[MusicOffset_Noise] == 0 and MusicData[NoiseDataLoopbackOfs] == 0
  // we're getting rid of the loop for readability

  if (MusicData[MusicOffset_Noise] == 0) {
    assert_smb_crashbug(MusicData[NoiseDataLoopbackOfs] != 0, "An infinite loop would've occurred in the original game");

    MusicOffset_Noise = NoiseDataLoopbackOfs;
  }

  const u8 data = MusicData[MusicOffset_Noise++];

  const struct_ay sVar3 = AlternateLengthHandler(data);

  Noise_BeatLenCounter = sVar3.a;

  u8 vol;
  u8 noise_period;
  u8 length_counter;

  if ((data & 0x3e) == 0x30) {
    vol = 12;
    noise_period = 3;
    length_counter = 0x58;
  } else if ((data & 0x3e) == 0x20) {
    vol = 12;
    noise_period = 12;
    length_counter = 0x18;
  } else if ((data & 0x10) != 0) {
    vol = 12;
    noise_period = 3;
    length_counter = 0x18;
  } else {
    vol = 0;
    noise_period = data;
    length_counter = sVar3.y;
  }

  // Inlined: PlayBeat
  apu_noise_vol(NOISEVOL(vol));
  apu_noise_lo(noise_period);
  apu_noise_hi(length_counter);
}

// SMB:f8c5
// SM2MAIN:d901
// Signature: [A] -> [A, Y]
struct_ay AlternateLengthHandler(const u8 param_1) {
  // Given the bitfield: abcdefgh
  // computes the value: 00000hab

  return ProcessLengthData(((param_1 << 2)&0x04) | ((param_1 >> 6)&0x03));
}

// SMB:f8cb
// SM2MAIN:d907
// Signature: [A] -> [A, Y]
struct_ay ProcessLengthData(const u8 param_1) {
  u8 offset;

  struct_ay sVar2;

  // normally, the addition never carries. but we're keeping the oversight in, in case of glitches (confirm this?).
  // NoteLenLookupTblOffs is meant to be 0x00, 08, 10, 18, or 20.
  // NoteLengthTblAdder is either 0 or 8 (8 is when time is running out)

  offset = (param_1 & 7) + NoteLenLookupTblOfs + NoteLengthTblAdder;
  offset += ((u16)(param_1 & 7) + (u16)NoteLenLookupTblOfs) >= 256;

  sVar2.a = MusicLengthLookupTbl[offset];
  sVar2.y = offset;
  return sVar2;
}

// SMB:f8d8
// SM2MAIN:d914
// Signature: [] -> [A, X, Y]
struct_axy LoadControlRegs(void) {
  u8 a;

  if ((EventMusicBuffer & 8) != 0) {
    a = EndOfCastleMusicEnvData_IntendedLength;
  } else if ((AreaMusicBuffer & 0x7d) != 0) {
    a = AreaMusicEnvData_IntendedLength;
  } else {
    a = WaterEventMusicEnvData_IntendedLength;
  }

  struct_axy ret;
  ret.a = a;
  ret.x = 0x82;
  ret.y = 0x7f;

  return ret;
}

// SMB:f8f4
// SM2MAIN:d930
// Signature: [Y] -> [A]
u8 LoadEnvelopeData(u8 idx) {
  // NES note: The array index regularly goes beyond what's likely their intended bounds.
  // Usually one item beyond.
  // When a square note starts, the envelope index is initialized by LoadControlRegs, which sets it to the array's length.
  // This cases an off-by-1 bug, where the first envelope value played is from the adjacent array.
  //
  // Attempting to "fix" it by capping the index changes the sound, so we're keeping the oversight in.

  // There's also a rarer bug where the index can be out of bounds well beyond 1 item.
  // This happens if the switch for which envelope to play changes more suddenly than expected.
  // An example is in the x-4 levels when Bowser is killed by a fire flower and the axe is picked up immediately.
  // It occurs in level 1-4 in this SMB1 TAS (about 2:14 in): https://tasvideos.org/6913S

#ifdef BUG_FIX_SOUND_OUT_OF_BOUNDS_ENVELOPE
  // Bug fix: Cap if strictly above index array (keeps off-by-1 bug, fixes rarer bug)
#  define CAP_IDX_TO(n) if (idx > n) { idx = n; }
#else
#  define CAP_IDX_TO(N)
#endif

  if ((EventMusicBuffer & 8) != 0) {
    CAP_IDX_TO(EndOfCastleMusicEnvData_IntendedLength);

    return EndOfCastleMusicEnvData[idx];
  } else if ((AreaMusicBuffer & 0x7d) != 0) {
    CAP_IDX_TO(AreaMusicEnvData_IntendedLength);

    return AreaMusicEnvData[idx];
  } else {
    CAP_IDX_TO(WaterEventMusicEnvData_IntendedLength);

    return WaterEventMusEnvData[idx];
  }

#undef CAP_IDX_TO
}


#ifdef SMB2J_MODE
// SM2DATA3:cc5f
// Signature: [] -> []
void AlternateSoundEngine(void) {
  // TODO - implement this
  static bool visited = false;
  if (!visited) {
    warning("AlternateSoundEngine is unimplemented. There'd normally be FDS music playing, but the chip's not supported right now. The ending sequence is broken, too. Sorry!\n");
    visited = true;
  }
  // SoundEngine();
}
#endif
