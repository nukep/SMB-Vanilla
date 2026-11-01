#include "ctx.h"


// The sound engine for SMB1 for SMB2J are nearly identical, with the exception of SMB2J's Wind and Skid sfxs.
// There's also the FDS alternate sound engine, but that's only used for SMB2J's ending (not included here).

// If enabled, fixes a rare bug that accesses out-of-bounds envelope data when music changes suddenly.
// This does not affect gameplay mechanics.
#define BUG_FIX_SOUND_OUT_OF_BOUNDS_ENVELOPE

static void SkipSoundSubroutines(void);
static void Dump_Squ1_Regs(u8 param_1,u8 param_2);
static void PlaySqu1Sfx(u8 param_1,u8 param_2,u8 param_3);
static struct_az SetFreq_Squ1(u8 param_1);
static struct_az Dump_Freq_Regs(u8 param_1, u8 channel);
static void PlaySqu2Sfx(u8 param_1,u8 param_2,u8 param_3);
static struct_az SetFreq_Squ2(u8 param_1);
static void SetFreq_Tri(u8 param_1);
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
static struct_axy AlternateLengthHandler(u8 param_1);
static struct_ay ProcessLengthData(u8 param_1);
static struct_axy LoadControlRegs(void);
static u8 LoadEnvelopeData(u8 param_1);


#define BIT(v, n) (((v) & (1 << n)) != 0)

// SMB:f38d
// SM2MAIN:d35d
// Signature: [A, X] -> [A, Z]
struct_az Dump_Freq_Regs(const u8 param_1, const u8 channel) {
  // channel is always 0, 4, or 8

  struct_az ret;

  // apu_sq1_lo, apu_sq1_hi
  // apu_sq2_lo, apu_sq2_hi
  // apu_tri_lo, apu_tri_hi

  if (FreqRegLookupTbl[param_1 + 1] != 0) {
    const u8 a = FreqRegLookupTbl[param_1 + 1];
    const u8 b = FreqRegLookupTbl[param_1] | 8;

    switch (channel) {
    case 0: apu_sq1_lo(a); apu_sq1_hi(b); break;
    case 4: apu_sq2_lo(a); apu_sq2_hi(b); break;
    case 8: apu_tri_lo(a); apu_tri_hi(b); break;
    default:
      break;
    }
    ret.a = b;
    ret.z = false;
    return ret;
  } else {
    ret.a = FreqRegLookupTbl[param_1 + 1];
    ret.z = true;
    return ret;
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

#ifdef SMB1_MODE

static void get_noise_sound(int *continue_sound, bool *started) {
  // The original game modified (bit-shifted) NoiseSoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 nsq = NoiseSoundQueue;
  const u8 nsb = NoiseSoundBuffer;

  // We don't expect other bits to be set
  expect_weak((nsq & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);
  expect_weak((nsb & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);

  if (nsq != 0) {
    NoiseSoundBuffer = nsq;
  }
  if (nsq != 0) {
    if (nsq & SOUND_NOISE_BRICKSHATTER) {
      NoiseSoundBuffer = nsq;
      *continue_sound = SOUND_NOISE_BRICKSHATTER;
      *started = true;
    }
    else if (nsq & SOUND_NOISE_BOWSERFLAME) {
      NoiseSoundBuffer = nsq;
      *continue_sound = SOUND_NOISE_BOWSERFLAME;
      *started = true;
    }
  } else {
    if (nsb & SOUND_NOISE_BRICKSHATTER) {
      *continue_sound = SOUND_NOISE_BRICKSHATTER;
      *started = false;
      return;
    }
    if (nsb & SOUND_NOISE_BOWSERFLAME) {
      *continue_sound = SOUND_NOISE_BOWSERFLAME;
      *started = false;
      return;
    }
  }
}

#else

static void get_noise_sound(int *continue_sound, bool *started) {
  // The original game modified (bit-shifted) NoiseSoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 nsb = NoiseSoundBuffer;
  const u8 nsq = NoiseSoundQueue;

  // We don't expect other bits to be set
  expect_weak((nsq & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);
  expect_weak((nsb & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0);

  if (nsb & SOUND_NOISE_SKID) {
    *continue_sound = SOUND_NOISE_SKID;
    *started = false;
    return;
  }

  if (nsq & SOUND_NOISE_SKID) {
    NoiseSoundBuffer = nsq;
    *continue_sound = SOUND_NOISE_SKID;
    *started = true;
    return;
  }

  if (nsq & SOUND_NOISE_BRICKSHATTER) {
    NoiseSoundBuffer = nsq;
    *continue_sound = SOUND_NOISE_BRICKSHATTER;
    *started = true;
    return;
  }

  if (nsb & SOUND_NOISE_BRICKSHATTER) {
    *continue_sound = SOUND_NOISE_BRICKSHATTER;
    *started = false;
    return;
  }

  if (nsq & SOUND_NOISE_BOWSERFLAME) {
    NoiseSoundBuffer = nsq;
    *continue_sound = SOUND_NOISE_BOWSERFLAME;
    *started = true;
    return;
  }
  if (nsb & SOUND_NOISE_BOWSERFLAME) {
    *continue_sound = SOUND_NOISE_BOWSERFLAME;
    *started = false;
    return;
  }

  // yes, these are in the opposite order
  if ((nsb & SOUND_NOISE_WIND) && (nsq & SOUND_NOISE_WIND)) {
    *continue_sound = SOUND_NOISE_WIND;
    *started = false;
    return;
  }

  if (nsq & SOUND_NOISE_WIND) {
    NoiseSoundBuffer = nsq;
    *continue_sound = SOUND_NOISE_WIND;
    *started = true;
    return;
  }
}
#endif

// SMB:f667
// SM2MAIN:d677
// Signature: [] -> []
void NoiseSfxHandler(void) {
  int continue_sound = SOUND_NOISE_NONE;
  bool started = false;

  get_noise_sound(&continue_sound, &started);

  bool dec_len = true;

  switch (continue_sound) {
  default: {
    dec_len = false;
    break;
  }

  case SOUND_NOISE_BRICKSHATTER: {
    if (started) {
      Noise_SfxLenCounter = 0x20;
    }
    // Inlined: ContinueBrickShatter
    if ((Noise_SfxLenCounter & 1) != 0) {
      PlayNoiseSfx(BrickShatterEnvData[Noise_SfxLenCounter >> 1], BrickShatterFreqData[Noise_SfxLenCounter >> 1]);
    }
    break;
  }

  case SOUND_NOISE_BOWSERFLAME: {
    if (started) {
      Noise_SfxLenCounter = 0x40;
    }
    // Inlined: ContinueBowserFlame
    const u8 idx = Noise_SfxLenCounter >> 1;
    // NES note: The index is regularly 0, which underflows BowserFlameEnvData-1.
    const u8 vol = BowserFlameEnvData_Minus1[idx];

#ifdef SMB1_MODE
    if (vol == 0) {
      ContinueMusic();
      return;
    }
#endif

    PlayNoiseSfx(vol, 0xf);
    break;
  }

  case SOUND_NOISE_WIND: {
    if (started) {
      Noise_SfxLenCounter = 0xc0;
      // Note: There's normally a test on bit 3 (0x08) for the NoiseSoundQueue variable, in PlayWindSfx (inlined here).
      // If it were set, it'd continue the wind sound effect.
      // This is probably a coding oversight from doing an extra `LSR` instruction to check the bit.
      // This bit should never be set, so it's ignored in this port.

      dec_len = false;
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
      PlayNoiseSfx((env >> 4) | 0x10, (env & 0xf) | 0x10);
    }
    break;
  }

  case SOUND_NOISE_SKID: {
    if (started) {
      Noise_SfxLenCounter = 6;
    }
    // Inlined: ContinueSkidSfx
    static const u8 freq_data[6] = { 0x47, 0x49, 0x42, 0x4a, 0x43, 0x4b };
    apu_tri_lo(freq_data[Noise_SfxLenCounter - 1]);
    apu_tri_linear(0x18);
    apu_tri_hi(0x18);
    break;
  }
  }

  if (dec_len) {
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

    // Pause sound, 1/4 (E note)
    PlaySqu1Sfx(0x44, 0x84, 0x7f);
  } else if (Squ1_SfxLenCounter == 0x24) {
    // Pause sound, 2/4 (C note)
    PlaySqu1Sfx(0x64, 0x84, 0x7f);
  } else if (Squ1_SfxLenCounter == 0x1e) {
    // Pause sound, 3/4 (E note)
    PlaySqu1Sfx(0x44, 0x84, 0x7f);
  } else if (Squ1_SfxLenCounter == 0x18) {
    // Pause sound, 4/4 (C note)
    PlaySqu1Sfx(0x64, 0x84, 0x7f);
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
void Dump_Squ1_Regs(const u8 param_1, const u8 param_2) {
  apu_sq1_sweep(param_2);
  apu_sq1_vol(param_1);
}

// SMB:f388
// SM2MAIN:d358
// Signature: [A, X, Y] -> []
void PlaySqu1Sfx(const u8 param_1, const u8 param_2, const u8 param_3) {
  Dump_Squ1_Regs(param_2, param_3);
  SetFreq_Squ1(param_1);
}

// SMB:f38b
// SM2MAIN:d35b
// Signature: [A] -> [A, Z]
struct_az SetFreq_Squ1(const u8 param_1) {
  return Dump_Freq_Regs(param_1, 0);
}

// SMB:f3a6
// SM2MAIN:d376
// Signature: [A, X, Y] -> []
void PlaySqu2Sfx(const u8 param_1, const u8 param_2, const u8 param_3) {
  apu_sq2_vol(param_2);
  apu_sq2_sweep(param_3);
  SetFreq_Squ2(param_1);
}

// SMB:f3a9
// SM2MAIN:d379
// Signature: [A] -> [A, Z]
struct_az SetFreq_Squ2(const u8 param_1) {
  return Dump_Freq_Regs(param_1, 4);
}

// SMB:f3ad
// SM2MAIN:d37d
// Signature: [A] -> []
void SetFreq_Tri(const u8 param_1) {
  Dump_Freq_Regs(param_1, 8);
}

// SMB:f41b
// SM2MAIN:d3eb
// Signature: [] -> []
void Square1SfxHandler(void) {
  // The original game modified (bit-shifted) Square1SoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 ssq = Square1SoundQueue;
  const u8 ssb = Square1SoundBuffer;

  int continue_sound = SOUND_SQ1_NONE;

  if (ssq != 0) {
    Square1SoundBuffer = ssq;
  }
  if (ssq & SOUND_SQ1_JUMP_SMALL) {
    PlaySqu1Sfx(0x26, 0x82, 0xa7);
    Squ1_SfxLenCounter = 0x28;
    continue_sound = SOUND_SQ1_JUMP_SMALL;
  } else if (ssq & SOUND_SQ1_JUMP_BIG) {
    PlaySqu1Sfx(0x18, 0x82, 0xa7);
    Squ1_SfxLenCounter = 0x28;
    continue_sound = SOUND_SQ1_JUMP_BIG;
  } else if (ssq & SOUND_SQ1_BUMP) {
    Squ1_SfxLenCounter = 10;
    PlaySqu1Sfx(0xc, 0x9e, 0x93);
    continue_sound = SOUND_SQ1_BUMP;
  } else if (ssq & SOUND_SQ1_SWIM_OR_SQUISH) {
    Squ1_SfxLenCounter = 0xe;
    PlaySqu1Sfx(0x26, 0x9e, 0x9c);
    continue_sound = SOUND_SQ1_SWIM_OR_SQUISH;
  } else if (ssq & SOUND_SQ1_KICK) {
    Squ1_SfxLenCounter = 0xe;
    PlaySqu1Sfx(0x28, 0x9f, 0xcb);
    continue_sound = SOUND_SQ1_KICK;
  } else if (ssq & SOUND_SQ1_PIPE_OR_INJURY) {
    Squ1_SfxLenCounter = 0x2f;
    continue_sound = SOUND_SQ1_PIPE_OR_INJURY;
  } else if (ssq & SOUND_SQ1_FIREBALL) {
    Squ1_SfxLenCounter = 5;
    PlaySqu1Sfx(0xc, 0x9e, 0x99);
    continue_sound = SOUND_SQ1_FIREBALL;
  } else if (ssq & SOUND_SQ1_FLAGPOLE) {
    Squ1_SfxLenCounter = 0x40;
    SetFreq_Squ1(0x62);
    Dump_Squ1_Regs(0x99, 0xbc);

    continue_sound = SOUND_SQ1_FLAGPOLE;
  } else {
    if (ssb & SOUND_SQ1_JUMP_SMALL) { continue_sound = SOUND_SQ1_JUMP_SMALL; }
    else if (ssb & SOUND_SQ1_JUMP_BIG) { continue_sound = SOUND_SQ1_JUMP_BIG; }
    else if (ssb & SOUND_SQ1_BUMP) { continue_sound = SOUND_SQ1_BUMP; }
    else if (ssb & SOUND_SQ1_SWIM_OR_SQUISH) { continue_sound = SOUND_SQ1_SWIM_OR_SQUISH; }
    else if (ssb & SOUND_SQ1_KICK) { continue_sound = SOUND_SQ1_KICK; }
    else if (ssb & SOUND_SQ1_PIPE_OR_INJURY) { continue_sound = SOUND_SQ1_PIPE_OR_INJURY; }
    else if (ssb & SOUND_SQ1_FIREBALL) { continue_sound = SOUND_SQ1_FIREBALL; }
    else if (ssb & SOUND_SQ1_FLAGPOLE) { continue_sound = SOUND_SQ1_FLAGPOLE; }
  }

  bool dec_sq1 = true;

  switch (continue_sound) {
    default: {
      dec_sq1 = false;
      break;
    }

    case SOUND_SQ1_JUMP_SMALL:
    case SOUND_SQ1_JUMP_BIG: {
      // Inlined: ContinueSndJump
      if (Squ1_SfxLenCounter == 0x25) {
        Dump_Squ1_Regs(0x5f, 0xf6);
      } else if (Squ1_SfxLenCounter == 0x20) {
        Dump_Squ1_Regs(0x48, 0xbc);
      }
      break;
    }
    case SOUND_SQ1_BUMP:
    case SOUND_SQ1_FIREBALL: {
      // Inlined: ContinueBumpThrow
      if (Squ1_SfxLenCounter == 6) {
        apu_sq1_sweep(0xbb);
      }
      break;
    }
    case SOUND_SQ1_SWIM_OR_SQUISH: {
      // Inlined: ContinueSwimStomp
      apu_sq1_vol(SwimStompEnvelopeData[Squ1_SfxLenCounter - 1]);
      if (Squ1_SfxLenCounter == 6) {
        apu_sq1_lo(0x9e);
      }
      break;
    }
    case SOUND_SQ1_KICK: {
      // Inlined: ContinueSmackEnemy
      if (Squ1_SfxLenCounter != 0xe) {
        // Don't run this if the sound was just queued

        if (Squ1_SfxLenCounter == 8) {
          apu_sq1_lo(0xa0);
          apu_sq1_vol(0x9f);
        } else {
          apu_sq1_vol(0x90);
        }
      }
      break;
    }
    case SOUND_SQ1_PIPE_OR_INJURY: {
      // Inlined: ContinuePipeDownInj

      // Note: Starting at 0x2f, the pattern looks like this as it decrements to 0:
      // ___1___1___________1___1___________1___1________
      // ^ 0x2f                                         ^ 0x00
      if ((Squ1_SfxLenCounter & 0xb) == 8) {
        PlaySqu1Sfx(0x44, 0x9a, 0x91);
      }
      break;
    }
    case SOUND_SQ1_FLAGPOLE: {
      break;
    }
  }

  if (dec_sq1) {
    Squ1_SfxLenCounter -= 1;
    if (Squ1_SfxLenCounter == 0) {
      StopSquare1Sfx();
    }
  }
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

// SMB:f57c
// SM2MAIN:d54c
// Signature: [] -> []
void Square2SfxHandler(void) {
  // The original game modified (bit-shifted) Square2SoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const u8 ssq = Square2SoundQueue;
  const u8 ssb = Square2SoundBuffer;

  int continue_sound = SOUND_SQ2_NONE;

  if (ssb & SOUND_SQ2_1UP) {
    continue_sound = SOUND_SQ2_1UP;
  } else {
    if (ssq != 0) {
      Square2SoundBuffer = ssq;
    }
    if (ssq & SOUND_SQ2_BOWSERFALL) {
      Squ2_SfxLenCounter = 0x38;
      PlaySqu2Sfx(0x18, 0x9f, 0xc4);
      continue_sound = SOUND_SQ2_BOWSERFALL;
    } else if (ssq & SOUND_SQ2_COIN) {
      Squ2_SfxLenCounter = 0x35;
      PlaySqu2Sfx(0x42, 0x8d, 0x7f);
      continue_sound = SOUND_SQ2_COIN;
    } else if (ssq & SOUND_SQ2_POWERUP_BLOCK) {
      Squ2_SfxLenCounter = 0x10;
      apu_sq2_sweep(0x7f);
      Sfx_SecondaryCounter = 0;
      continue_sound = SOUND_SQ2_POWERUP_BLOCK;
    } else if (ssq & SOUND_SQ2_VINE) {
      Squ2_SfxLenCounter = 0x20;
      apu_sq2_sweep(0x7f);
      Sfx_SecondaryCounter = 0;
      continue_sound = SOUND_SQ2_VINE;
    } else if (ssq & SOUND_SQ2_KABOOM) {
      Squ2_SfxLenCounter = 0x20;
      PlaySqu2Sfx(0x5e, 0x9f, 0x94);
      continue_sound = SOUND_SQ2_KABOOM;
    } else if (ssq & SOUND_SQ2_TIMER_TICK) {
      Squ2_SfxLenCounter = 6;
      PlaySqu2Sfx(0x42, 0x98, 0x7f);
      continue_sound = SOUND_SQ2_TIMER_TICK;
    } else if (ssq & SOUND_SQ2_POWERUP_GRAB) {
      Squ2_SfxLenCounter = 0x36;
      continue_sound = SOUND_SQ2_POWERUP_GRAB;
    } else if (ssq & SOUND_SQ2_1UP) {
      Squ2_SfxLenCounter = 0x30;
      continue_sound = SOUND_SQ2_1UP;
    } else {
      if (ssb & SOUND_SQ2_BOWSERFALL) { continue_sound = SOUND_SQ2_BOWSERFALL; }
      else if (ssb & SOUND_SQ2_COIN) { continue_sound = SOUND_SQ2_COIN; }
      else if (ssb & SOUND_SQ2_POWERUP_BLOCK) { continue_sound = SOUND_SQ2_POWERUP_BLOCK; }
      else if (ssb & SOUND_SQ2_VINE) { continue_sound = SOUND_SQ2_VINE; }
      else if (ssb & SOUND_SQ2_KABOOM) { continue_sound = SOUND_SQ2_KABOOM; }
      else if (ssb & SOUND_SQ2_TIMER_TICK) { continue_sound = SOUND_SQ2_TIMER_TICK; }
      else if (ssb & SOUND_SQ2_POWERUP_GRAB) { continue_sound = SOUND_SQ2_POWERUP_GRAB; }
      else if (ssb & SOUND_SQ2_1UP) { continue_sound = SOUND_SQ2_1UP; }
    }
  }

  bool stop_sq2 = false;
  bool dec_sq2 = true;

  switch (continue_sound) {
    default: {
      dec_sq2 = false;
      break;
    }

    case SOUND_SQ2_COIN:
    case SOUND_SQ2_TIMER_TICK: {
      // Inlined: ContinueCGrabTTick
      if (Squ2_SfxLenCounter == 0x30) {
        apu_sq2_lo(0x54);
      }
      break;
    }

    case SOUND_SQ2_POWERUP_BLOCK:
    case SOUND_SQ2_VINE: {
      // Inlined: ContinueGrowItems
      Sfx_SecondaryCounter += 1;
      if (Sfx_SecondaryCounter >> 1 == Squ2_SfxLenCounter) {
        stop_sq2 = true;
      } else {
        apu_sq2_vol(0x9d);
        SetFreq_Squ2(PUp_VGrow_FreqData[Sfx_SecondaryCounter >> 1]);
      }
      dec_sq2 = false;
      break;
    }
    case SOUND_SQ2_KABOOM: {
      // Inlined: ContinueBlast
      if (Squ2_SfxLenCounter == 0x18) {
        PlaySqu2Sfx(0x18, 0x9f, 0x93);
      }
      break;
    }
    case SOUND_SQ2_POWERUP_GRAB: {
      // Inlined: ContinuePowerUpGrab
      if ((Squ2_SfxLenCounter & 1) == 0) {
        const u8 idx = Squ2_SfxLenCounter >> 1;
        PlaySqu2Sfx(PowerUpGrabFreqData[idx - 1], 0x5d, 0x7f);
      }
      break;
    }
    case SOUND_SQ2_1UP: {
      // Inlined: ContinueExtraLife
      if ((Squ2_SfxLenCounter & 7) == 0) {
        const u8 idx = Squ2_SfxLenCounter >> 3;
        PlaySqu2Sfx(ExtraLifeFreqData[idx - 1], 0x82, 0x7f);
      }
      break;
    }
    case SOUND_SQ2_BOWSERFALL: {
      // Inlined: ContinueBowserFall
      if (Squ2_SfxLenCounter == 8) {
        PlaySqu2Sfx(0x5a, 0x9f, 0xa4);
      }
      break;
    }
  }

  if (dec_sq2) {
    Squ2_SfxLenCounter -= 1;
    if (Squ2_SfxLenCounter == 0) {
      stop_sq2 = true;
    }
  }

  if (stop_sq2) {
    Square2SoundBuffer = 0;
    StopSquare2Sfx();
  }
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
  GroundMusicHeaderOfs = 0x11;
  HandleAreaMusicLoopB(1);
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

// SMB:f73a
// SM2MAIN:d776
// Signature: [] -> []
void HandleSquare2Music(void) {
  u8 bVar1;
  struct_ay sVar4;
  struct_az sVar5;
  struct_axy sVar6;

  Squ2_NoteLenCounter -= 1;
  if (Squ2_NoteLenCounter == 0) {
    bVar1 = MusicData[MusicOffset_Square2++];
    if (bVar1 == 0) {
      bVar1 = EventMusicBuffer;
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
        apu_sq1_vol(0x90);
        apu_sq2_vol(0x90);
      } else {
        HandleAreaMusicLoopB(bVar1);
      }
      return;
    }
    if (bVar1 >= 0x80) {
      sVar4 = ProcessLengthData(bVar1);
      Squ2_NoteLenBuffer = sVar4.a;
      bVar1 = MusicData[MusicOffset_Square2++];
    }
    if (Square2SoundBuffer == 0) {
      sVar5 = SetFreq_Squ2(bVar1);

      if (!sVar5.z) {
        sVar6 = LoadControlRegs();
        Squ2_EnvelopeDataCtrl = sVar6.a;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(sVar6.x);
        apu_sq2_sweep(sVar6.y);
      } else {
        Squ2_EnvelopeDataCtrl = sVar5.a;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(4);
        apu_sq2_sweep(bVar1);
      }
    }
    Squ2_NoteLenCounter = Squ2_NoteLenBuffer;
  }
  if ((Square2SoundBuffer == 0) && ((EventMusicBuffer & 0x91) == 0)) {
    apu_sq2_vol(LoadEnvelopeData(Squ2_EnvelopeDataCtrl));
    apu_sq2_sweep(0x7f);
    if (Squ2_EnvelopeDataCtrl != 0) {
      Squ2_EnvelopeDataCtrl -= 1;
    }
  }
  HandleSquare1Music();
}

// SMB:f7bc
// SM2MAIN:d7f8
// Signature: [] -> []
void HandleSquare1Music(void) {
  struct_az sVar5;
  struct_axy sVar6;

  if (MusicOffset_Square1 == 0) {
    HandleTriangleMusic();
    return;
  }

  Squ1_NoteLenCounter -= 1;
  if (Squ1_NoteLenCounter == 0) {
    while (MusicData[MusicOffset_Square1] == 0) {
      apu_sq1_vol(0x83);
      apu_sq1_sweep(0x94);

      // NES note: The original would set to 0x94
      AltRegContentFlag = true;

      MusicOffset_Square1 += 1;
    }

    sVar6 = AlternateLengthHandler(MusicData[MusicOffset_Square1++]);
    Squ1_NoteLenCounter = sVar6.a;

    if (Square1SoundBuffer != 0) {
      HandleTriangleMusic();
      return;
    }

    sVar5 = SetFreq_Squ1(sVar6.x & 0x3e);
    u8 a = sVar5.a;
    u8 x = 0;
    u8 y = sVar6.x & 0x3e;
    if (!sVar5.z) {
      sVar6 = LoadControlRegs();
      a = sVar6.a;
      x = sVar6.x;
      y = sVar6.y;
    }
    Squ1_EnvelopeDataCtrl = a;
    Dump_Squ1_Regs(x, y);
  }

  if (Square1SoundBuffer != 0) {
    HandleTriangleMusic();
    return;
  }

  if ((EventMusicBuffer & 0x91) == 0) {
    apu_sq1_vol(LoadEnvelopeData(Squ1_EnvelopeDataCtrl));
    if (Squ1_EnvelopeDataCtrl != 0) {
      Squ1_EnvelopeDataCtrl -= 1;
    }
  }

  apu_sq1_sweep(AltRegContentFlag ? 0x94 : 0x7f);
  HandleTriangleMusic();
}

// SMB:f81a
// SM2MAIN:d856
// Signature: [] -> []
void HandleTriangleMusic(void) {
  u8 bVar2;
  struct_ay sVar3;

  Tri_NoteLenCounter -= 1;
  if (Tri_NoteLenCounter != 0) {
    HandleNoiseMusic();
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
    HandleNoiseMusic();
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

  HandleNoiseMusic();
}

// SMB:f86d
// SM2MAIN:d8a9
// Signature: [] -> []
void HandleNoiseMusic(void) {
  struct_axy sVar3;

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

  sVar3 = AlternateLengthHandler(MusicData[MusicOffset_Noise++]);

  Noise_BeatLenCounter = sVar3.a;

  u8 vol;
  u8 lo;
  u8 hi;

  if ((sVar3.x & 0x3e) == 0x30) {
    vol = 0x1c;
    lo = 3;
    hi = 0x58;
  } else if ((sVar3.x & 0x3e) == 0x20) {
    vol = 0x1c;
    lo = 0xc;
    hi = 0x18;
  } else if ((sVar3.x & 0x10) != 0) {
    vol = 0x1c;
    lo = 3;
    hi = 0x18;
  } else {
    vol = 0x10;
    lo = sVar3.x;
    hi = sVar3.y;
  }

  // Inlined: PlayBeat
  apu_noise_vol(vol);
  apu_noise_lo(lo);
  apu_noise_hi(hi);
}

// SMB:f8c5
// SM2MAIN:d901
// Signature: [A] -> [A, X, Y]
struct_axy AlternateLengthHandler(const u8 param_1) {
  struct_ay sVar1;
  struct_axy sVar2;

  // Given the bitfield: abcdefgh
  // computes the value: 00000hab

  sVar1 = ProcessLengthData(((param_1 << 2)&0x04) | ((param_1 >> 6)&0x03));
  sVar2.y = sVar1.y;
  sVar2.a = sVar1.a;
  sVar2.x = param_1;
  return sVar2;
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

#undef BIT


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
