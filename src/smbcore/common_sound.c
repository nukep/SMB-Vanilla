#include "consts.h"
#include "ctx.h"
#include "sound.h"
#include "interface.h"
#include "vars_redefs.h"


// The sound engine for SMB1 for SMB2J are nearly identical, with the exception of SMB2J's Wind and Skid sfxs.
// There's also the FDS alternate sound engine, but that's only used for SMB2J's ending (not included here).

// If enabled, fixes a rare bug that accesses out-of-bounds envelope data when music changes suddenly.
// This does not affect gameplay mechanics.
#define BUG_FIX_SOUND_OUT_OF_BOUNDS_ENVELOPE


#define EndOfCastleMusicEnvData_IntendedLength    4
#define AreaMusicEnvData_IntendedLength           8
#define WaterEventMusicEnvData_IntendedLength     40


static void HandleSquare2Music(void);
static void HandleSquare1Music(void);
static void HandleTriangleMusic(void);
static void HandleNoiseMusic(void);

static void Square1SfxHandler(void);
static void StopSquare1Sfx(void);
static void StopSquare2Sfx(void);

static void PlayNoiseSfx(u8 vol, u8 noise_period);
static void NoiseSfxHandler(void);

static bool MusicHandler(void);
static void LoadEventMusic(const enum SMB_musicevent music);
static void HandleAreaMusicLoopB(const enum SMB_musicarea music);
static void FindEventMusicHeader(u8 param_1,u8 param_2);
static void LoadHeader(u8 param_1);
static struct_ay AlternateLengthHandler(u8 param_1);
static struct_ay ProcessLengthData(u8 param_1);
static u8 get_eventmusic_envelope_length(void);
static u8 LoadEnvelopeData(u8 param_1);


static inline void sq1_dec_len(void) {
  // Inlined: DecrementSfx1Length
  Squ1_SfxLenCounter -= 1;
  if (Squ1_SfxLenCounter == 0) {
    StopSquare1Sfx();
  }
}

static inline void sq2_stop(void) {
  // Inlined: EmptySfx2Buffer
  Square2SoundBuffer = SOUND_SQ2_NONE;
  StopSquare2Sfx();
}

static inline void sq2_dec_len(void) {
  // Inlined: DecrementSfx2Length
  Squ2_SfxLenCounter -= 1;
  if (Squ2_SfxLenCounter == 0) {
    sq2_stop();
  }
}

static inline void noise_dec_len(void) {
  // Inlined: DecrementSfx3Length
  Noise_SfxLenCounter -= 1;
  if (Noise_SfxLenCounter == 0) {
    apu_noise_vol(0xf0);

    if (SMB2J_ONLY) {
      apu_tri_linear(0);
    }

    NoiseSoundBuffer = SOUND_NOISE_NONE;
  }
}


// Combines: PlaySmallJump, ContinueSndJump
static inline void sound_sq1_jump_small(const bool started) {
  if (started) {
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DOWN(2, 7));
    sq1_playnote(NOTE_A_4);
    Squ1_SfxLenCounter = 0x28;
  }

  if (Squ1_SfxLenCounter == 0x25) {
    sq1_set_vol_sweep(PULSEWIDTH1 | PULSEVOL(15), SWEEP_DOWN(7, 6));
  } else if (Squ1_SfxLenCounter == 0x20) {
    sq1_set_vol_sweep(PULSEWIDTH1 | PULSEENV(8), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}

// Combines: PlayBigJump, ContinueSndJump
static inline void sound_sq1_jump_big(const bool started) {
  if (started) {
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DOWN(2, 7));
    sq1_playnote(NOTE_D_4);
    Squ1_SfxLenCounter = 0x28;
  }

  if (Squ1_SfxLenCounter == 0x25) {
    sq1_set_vol_sweep(PULSEWIDTH1 | PULSEVOL(15), SWEEP_DOWN(7, 6));
  } else if (Squ1_SfxLenCounter == 0x20) {
    sq1_set_vol_sweep(PULSEWIDTH1 | PULSEENV(8), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}

// Combines: PlayBump, ContinueBumpThrow
static inline void sound_sq1_bump(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 10;
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(14), SWEEP_DOWN(1, 3));
    sq1_playnote(NOTE_G_3);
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
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(14), SWEEP_UP(1, 4));
    sq1_playnote(NOTE_A_4);
  }

  apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(volumes[Squ1_SfxLenCounter - 1]));
  if (Squ1_SfxLenCounter == 6) {
    // NOTE_A_4 sets hi to 0x00
    // The below sets the period to 0x009e (F_5 + 13 cents on NTSC)
    apu_sq1_lo(0x9e);
  }

  sq1_dec_len();
}

// Combines: PlayFireballThrow, ContinueBumpThrow
static inline void sound_sq1_fireball(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 5;
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(14), SWEEP_UP(1, 1));
    sq1_playnote(NOTE_G_3);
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
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(15), SWEEP_UP(4, 3));
    sq1_playnote(NOTE_As4);
  } else {
    if (Squ1_SfxLenCounter == 8) {
      // NOTE_As4 sets hi to 0x00
      // The below sets the period to 0x00a0 (F_5 - 9 cents on NTSC)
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
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(10), SWEEP_DOWN(1, 1));
    sq1_playnote(NOTE_E_6);
  }

  sq1_dec_len();
}

// Combines: PlayFlagpoleSlide (no Continue variant)
static inline void sound_sq1_flagpole(const bool started) {
  if (started) {
    Squ1_SfxLenCounter = 0x40;
    sq1_playnote(NOTE_A_3);
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(9), SWEEP_UP(3, 4));
  }

  sq1_dec_len();
}


// Combines: PlayCoinGrab, Cont_CGrab_TTick/ContinueCGrabTTick
static inline void sound_sq2_coin(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x35;
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEENV(13), SWEEP_DISABLE);
    sq2_playnote(NOTE_B_5);
  }

  if (Squ2_SfxLenCounter == 0x30) {
    // NOTE_B_5 sets hi to 0x00
    // The below sets the period to 0x0054 (E_6 - 3 cents on NTSC)
    apu_sq2_lo(0x54);
  }

  sq2_dec_len();
}

// Combines: PlayTimerTick, Cont_CGrab_TTick/ContinueCGrabTTick
static inline void sound_sq2_timer_tick(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 6;
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(8), SWEEP_DISABLE);
    sq2_playnote(NOTE_B_5);
  }

  // Note: The original reuses the coin continuation sound,
  // which checks Squ2_SfxLenCounter == 0x30.
  // It's unreachable, so it's excluded.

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
    sq2_playnote(POWERUP_BLOCK_OR_VINE_NOTES[Sfx_SecondaryCounter >> 1]);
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
    sq2_playnote(POWERUP_BLOCK_OR_VINE_NOTES[Sfx_SecondaryCounter >> 1]);
  }
}

// Combines: PlayBlast, ContinueBlast
static inline void sound_sq2_kaboom(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x20;
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(1, 4));
    sq2_playnote(NOTE_D_3);
  }

  if (Squ2_SfxLenCounter == 0x18) {
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(1, 3));
    sq2_playnote(NOTE_D_4);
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
    sq2_set_vol_sweep(PULSEWIDTH1 | PULSEVOL(13), SWEEP_DISABLE);
    sq2_playnote(notes[idx - 1]);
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
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
    sq2_playnote(notes[idx - 1]);
  }

  sq2_dec_len();
}

// Combines: PlayBowserFall, ContinueBowserFall
static inline void sound_sq2_bowserfall(const bool started) {
  if (started) {
    Squ2_SfxLenCounter = 0x38;
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(4, 4));
    sq2_playnote(NOTE_D_4);
  }

  if (Squ2_SfxLenCounter == 8) {
    sq2_set_vol_sweep(PULSEWIDTH2 | PULSEVOL(15), SWEEP_DOWN(2, 4));
    sq2_playnote(NOTE_G_2);
  }

  sq2_dec_len();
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
    vol = get_WaterEventMusEnvData(WaterEventMusicEnvData_IntendedLength - 1);
  } else {
    vol = NOISEVOL(volumes[idx-1]);
  }

  // NES note: there's a check in the original SMB1 to jump to HandleSquare2Music if vol == 0.
  // This never happens in unmodified ROMs, so it's absent in this port.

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

  // Notes fluctuating near G_6
  static const u8 freq_data[6] = { 0x47, 0x49, 0x42, 0x4a, 0x43, 0x4b };
  apu_tri_lo(freq_data[Noise_SfxLenCounter - 1]);
  apu_tri_linear(0x18);
  apu_tri_hi(0x18);

  noise_dec_len();
}


#define START_SOUND(flags, flag, f) \
  if ((flags) & (flag)) { f(true); return; }

#define CONTINUE_SOUND(flags, flag, f) \
  if ((flags) & (flag)) { f(false); return; }


// SMB:f41b
// SM2MAIN:d3eb
// Signature: [] -> []
void Square1SfxHandler(void) {
  // The original game modified (bit-shifted) Square1SoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const enum SMB_sound_sq1 ssq = Square1SoundQueue;
  const enum SMB_sound_sq1 ssb = Square1SoundBuffer;

  if (ssq != SOUND_SQ1_NONE) {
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

  const enum SMB_sound_sq2 ssq = Square2SoundQueue;
  const enum SMB_sound_sq2 ssb = Square2SoundBuffer;

  CONTINUE_SOUND(ssb, SOUND_SQ2_1UP, sound_sq2_1up);

  if (ssq != SOUND_SQ2_NONE) {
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


// SMB:f667
// SM2MAIN:d677
// Signature: [] -> []
void NoiseSfxHandler(void) {
  // The original game modified (bit-shifted) NoiseSoundQueue to test the bits, but the caller resets the value to 0 anyway, so we ignore changing it here

  const enum SMB_sound_noise nsq = NoiseSoundQueue;
  const enum SMB_sound_noise nsb = NoiseSoundBuffer;

  if (SMB1_ONLY) {
    expect(sound_noise_is_valid_smb1(nsq));
    expect(sound_noise_is_valid_smb1(nsb));

    if (nsq != SOUND_NOISE_NONE) {
      NoiseSoundBuffer = nsq;
    }

    START_SOUND(nsq, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);
    START_SOUND(nsq, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);
    CONTINUE_SOUND(nsb, SOUND_NOISE_BRICKSHATTER, sound_noise_brickshatter);
    CONTINUE_SOUND(nsb, SOUND_NOISE_BOWSERFLAME, sound_noise_bowserflame);
  } else {
    // SMB2J's noise sound priority is a bit screwier for some reason

    expect(sound_noise_is_valid_smb2j(nsq));
    expect(sound_noise_is_valid_smb2j(nsb));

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
  }
}

// SMB:f4a7
// SM2MAIN:d477
// Signature: [] -> []
void StopSquare1Sfx(void) {
  Square1SoundBuffer = SOUND_SQ1_NONE;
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


// SMB:f64d
// SM2MAIN:d658
// Signature: [A, X] -> []
void PlayNoiseSfx(const u8 vol, const u8 noise_period) {
  apu_noise_vol(vol);
  apu_noise_lo(noise_period);
  apu_noise_hi(0x18);
  // Note: DecrementSfx3Length moved to caller
}


// SMB:f694
// SM2MAIN:d6d0
bool MusicHandler(void) {
  // Original signature: [] -> []

  if (EventMusicQueue != MUSIC_EVENT_NONE) {
    const enum SMB_musicevent emq = EventMusicQueue;
    LoadEventMusic(emq);
    FindEventMusicHeader(emq, 0);
    return true;
  }
  if (AreaMusicQueue != MUSIC_AREA_NONE) {
    // Inlined: LoadAreaMusic
    if (AreaMusicQueue == MUSIC_AREA_UNDERGROUND) {
      StopSquare1Sfx();
    }
    GroundMusicHeaderOfs = 0x10;
    HandleAreaMusicLoopB(AreaMusicQueue);
    return true;
  }
  if (EventMusicBuffer != MUSIC_EVENT_NONE || AreaMusicBuffer != MUSIC_AREA_NONE) {
    return true;
  }

  // Note: HandleSquare2Music tail call moved to caller
  // This was called conditionally, so a boolean return value indicates this.

  return false;
}

// SMB:f6a4
// SM2MAIN:d6e0
// Signature: [A] -> []
void LoadEventMusic(const enum SMB_musicevent music) {
  EventMusicBuffer = music;
  if (music == MUSIC_EVENT_DEATH) {
    StopSquare1Sfx();
    StopSquare2Sfx();
  }
  AreaMusicBuffer_Alt = AreaMusicBuffer;
  NoteLengthTblAdder = 0;
  AreaMusicBuffer = MUSIC_AREA_NONE;

  if (music == MUSIC_EVENT_TIMERUNNINGOUT) {
    // Make the music play faster!
    NoteLengthTblAdder = 8;
  }

  // Note: moved FindEventMusicHeader tail call to caller
}

// SMB:f6d4
// SM2MAIN:d710
// Signature: [A] -> []
void HandleAreaMusicLoopB(const enum SMB_musicarea music) {
  EventMusicBuffer = MUSIC_EVENT_NONE;
  AreaMusicBuffer = music;
  if (music != MUSIC_AREA_GROUND) {
    // Inlined: FindAreaMusicHeader
    MusicOffset_Square2 = 8;
    FindEventMusicHeader(music, 8);
    return;
  }
  GroundMusicHeaderOfs += 1;
  if (GroundMusicHeaderOfs != 0x32) {
    LoadHeader(GroundMusicHeaderOfs);
    return;
  }

  // The below code is inlined from a branch equivalent to calling:
  // HandleAreaMusicLoopB(1);

  EventMusicBuffer = MUSIC_EVENT_NONE;
  AreaMusicBuffer = MUSIC_AREA_GROUND;
  GroundMusicHeaderOfs = 0x12;
  LoadHeader(GroundMusicHeaderOfs);

  // Note: HandleSquare2Music tail call moved to caller
}

// SMB:f6f1
// SM2MAIN:d72d
// Signature: [A, Y] -> []
void FindEventMusicHeader(const u8 param_1, const u8 param_2) {
  // The second argument is either 0 or 8 in practice.

  assert_smb_crashbug(param_1 != 0, "An infinite loop would've occurred in the original game");


  // 1 to 16 (inclusive) in practice
  LoadHeader(param_2 + find_first_bit_position(param_1));

  // Note: HandleSquare2Music tail call moved to caller
}

// SMB:f6f5
// SM2MAIN:d731
// Signature: [Y] -> []
void LoadHeader(const u8 param_1) {
  // Get the offset of the header within the data

  const u8 off = get_MusicHeaderData(param_1 - 1);

  NoteLenLookupTblOfs  = get_MusicHeaderData(off);
  const u8 lo        = get_MusicHeaderData(off + 1);
  const u8 hi        = get_MusicHeaderData(off + 2);
  MusicOffset_Triangle = get_MusicHeaderData(off + 3);
  MusicOffset_Square1  = get_MusicHeaderData(off + 4);
  MusicOffset_Noise    = get_MusicHeaderData(off + 5);

  const u16 addr = (hi << 8) | lo;
  MusicData = rom_ptr(addr, 0);

  Squ2_NoteLenCounter = 1;
  Squ1_NoteLenCounter = 1;
  Tri_NoteLenCounter = 1;
  Noise_BeatLenCounter = 1;
  MusicOffset_Square2 = 0;
  AltRegContentFlag = false;
  apu_snd_chn(0xb);
  apu_snd_chn(0xf);
  NoiseDataLoopbackOfs = MusicOffset_Noise;

  // Note: HandleSquare2Music tail call moved to caller
}

static bool EndOfMusicData(void) {
  expect(musicevent_is_valid(EventMusicBuffer));

  if (EventMusicBuffer == MUSIC_EVENT_TIMERUNNINGOUT) {
    const enum SMB_musicarea music = AreaMusicBuffer_Alt;
    if (music != MUSIC_AREA_NONE) {
      HandleAreaMusicLoopB(music);
      return true;
    }
  } else if (EventMusicBuffer == MUSIC_EVENT_PRINCESS) {
    LoadEventMusic(MUSIC_EVENT_PRINCESS);
    FindEventMusicHeader(MUSIC_EVENT_PRINCESS, 0);
    return true;
  }

  expect(musicarea_is_valid(AreaMusicBuffer));

  const enum SMB_musicarea music = AreaMusicBuffer;

  if (music != MUSIC_AREA_NONE && music != MUSIC_AREA_SILENCE && music != MUSIC_AREA_PIPEINTRO) {
    HandleAreaMusicLoopB(music);
    return true;
  } else {
    AreaMusicBuffer = MUSIC_AREA_NONE;
    EventMusicBuffer = MUSIC_EVENT_NONE;
    apu_tri_linear(0);
    apu_sq1_vol(PULSEWIDTH2 | PULSEVOL(0));
    apu_sq2_vol(PULSEWIDTH2 | PULSEVOL(0));
    return false;
  }

  // Note: HandleSquare2Music tail call moved to caller
  // This was called conditionally, so a boolean return value indicates this.
}

// SMB:f73a
// SM2MAIN:d776
// Signature: [] -> []
void HandleSquare2Music(void) {
  // Note: some of this is moved to load_next_music_or_end()

  // Note: Moved HandleSquare1Music() tail call to caller

  Squ2_NoteLenCounter -= 1;
  if (Squ2_NoteLenCounter == 0) {
    u8 data = MusicData[MusicOffset_Square2++];
    if (data >= 0x80) {
      const struct_ay sVar4 = ProcessLengthData(data);
      Squ2_NoteLenBuffer = sVar4.a;
      data = MusicData[MusicOffset_Square2++];
    }
    if (Square2SoundBuffer == SOUND_SQ2_NONE) {
      // Note: the original checked if the low byte of the note period is 0.
      // This is the same as checking for a specific note.
      if (data != NOTE_none) {
        sq2_playnote(data);
        Squ2_EnvelopeDataCtrl = get_eventmusic_envelope_length();
        sq2_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
      } else {
        Squ2_EnvelopeDataCtrl = 0;
        sq2_set_vol_sweep(PULSEWIDTH0 | PULSEENV(4), SWEEP_DISABLE_QUIRK);
      }
    }
    Squ2_NoteLenCounter = Squ2_NoteLenBuffer;
  }

  const enum SMB_musicevent music = EventMusicBuffer;

  expect(musicevent_is_valid(music));

  if (Square2SoundBuffer == SOUND_SQ2_NONE && music != MUSIC_EVENT_STOP && music != MUSIC_EVENT_DEATH) {
    apu_sq2_vol(LoadEnvelopeData(Squ2_EnvelopeDataCtrl));
    apu_sq2_sweep(SWEEP_DISABLE);
    if (Squ2_EnvelopeDataCtrl != 0) {
      Squ2_EnvelopeDataCtrl -= 1;
    }
  }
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

    if (Square1SoundBuffer != SOUND_SQ1_NONE) {
      return;
    }

    // Note: the original checked if the low byte of the note period is 0.
    // This is the same as checking for a specific note.
    if ((data & 0x3e) != NOTE_none) {
      sq1_playnote(data & 0x3e);
      Squ1_EnvelopeDataCtrl = get_eventmusic_envelope_length();
      sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
    } else {
      Squ1_EnvelopeDataCtrl = 0;
      sq1_set_vol_sweep(PULSEWIDTH0 | PULSEENV(0), SWEEP_DISABLE_QUIRK);
    }
  }

  if (Square1SoundBuffer != SOUND_SQ1_NONE) {
    return;
  }

  expect(musicevent_is_valid(EventMusicBuffer));

  if (EventMusicBuffer != MUSIC_EVENT_STOP && EventMusicBuffer != MUSIC_EVENT_DEATH) {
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

  tri_playnote(bVar2);
  Tri_NoteLenCounter = Tri_NoteLenBuffer;

  expect(musicevent_is_valid(EventMusicBuffer));
  expect(musicarea_is_valid(AreaMusicBuffer));

  const enum SMB_musicevent em = EventMusicBuffer;
  const enum SMB_musicarea am = AreaMusicBuffer;

  const bool cond1 = em == MUSIC_EVENT_STOP || em == MUSIC_EVENT_DEATH || em == MUSIC_EVENT_NONE;
  const bool cond2 = am == MUSIC_AREA_CASTLE || am == MUSIC_AREA_WATER;

  if (!cond1 || cond2) {
    if (Tri_NoteLenBuffer >= 0x12){
      apu_tri_linear(0xff);
    } else if (EventMusicBuffer != MUSIC_EVENT_BOWSERVICTORY) {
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
  expect(musicarea_is_valid(AreaMusicBuffer));

  if (AreaMusicBuffer == MUSIC_AREA_CASTLE) {
    return;
  }
  if (AreaMusicBuffer == MUSIC_AREA_UNDERGROUND) {
    return;
  }
  if (AreaMusicBuffer == MUSIC_AREA_NONE) {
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

  sVar2.a = get_MusicLengthLookupTbl(offset);
  sVar2.y = offset;
  return sVar2;
}



// SMB:f8d8
// SM2MAIN:d914
static u8 get_eventmusic_envelope_length(void) {
  // Based on LoadControlRegs

  expect(musicarea_is_valid(AreaMusicBuffer));

  if (EventMusicBuffer == MUSIC_EVENT_BOWSERVICTORY) {
    return EndOfCastleMusicEnvData_IntendedLength;
  }

  switch (AreaMusicBuffer) {
  case MUSIC_AREA_NONE:
  case MUSIC_AREA_SILENCE:
  case MUSIC_AREA_WATER:
    return WaterEventMusicEnvData_IntendedLength;

  default:
    return AreaMusicEnvData_IntendedLength;
  }

  // Note: the original LoadControlRegs sets X and Y. This is moved to the caller.
}

// SMB:f8f4
// SM2MAIN:d930
// Signature: [Y] -> [A]
u8 LoadEnvelopeData(u8 idx) {
  // NES note: The array index regularly goes beyond what's likely their intended bounds.
  // Usually one item beyond.
  // When a square note starts, the envelope index is initialized by get_eventmusic_envelope_length, which sets it to the array's length.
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

  expect(musicevent_is_valid(EventMusicBuffer));
  expect(musicarea_is_valid(AreaMusicBuffer));

  if (EventMusicBuffer == MUSIC_EVENT_BOWSERVICTORY) {
    CAP_IDX_TO(EndOfCastleMusicEnvData_IntendedLength);
    return get_EndOfCastleMusicEnvData(idx);
  }

  switch (AreaMusicBuffer) {
  case MUSIC_AREA_NONE:
  case MUSIC_AREA_SILENCE:
  case MUSIC_AREA_WATER:
    CAP_IDX_TO(WaterEventMusicEnvData_IntendedLength);
    return get_WaterEventMusEnvData(idx);

  default:
    CAP_IDX_TO(AreaMusicEnvData_IntendedLength);
    return get_AreaMusicEnvData(idx);
  }

#undef CAP_IDX_TO
}

// Returns true if pausing is finished
static bool sound_pause(bool started) {
  if (started) {
      Squ1_SfxLenCounter = 0x2a;

      sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
      sq1_playnote(NOTE_E_6);
  }

  if (Squ1_SfxLenCounter == 0x24) {
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
    sq1_playnote(NOTE_C_6);
  } else if (Squ1_SfxLenCounter == 0x1e) {
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
    sq1_playnote(NOTE_E_6);
  } else if (Squ1_SfxLenCounter == 0x18) {
    sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(4), SWEEP_DISABLE);
    sq1_playnote(NOTE_C_6);
  }

  Squ1_SfxLenCounter -= 1;

  return Squ1_SfxLenCounter == 0;
}

static bool handle_pause(void) {
  if (!PauseModeFlag && PauseSoundQueue != 1) {
    return false;
  }

  if (PauseSoundBuffer != 0 || PauseSoundQueue != 0) {
    bool pause_sound_done = false;

    if (PauseSoundBuffer == 0) {
      PauseSoundBuffer = PauseSoundQueue;

      // Pause the music
      // Note: the original would set the value to exactly PauseSoundQueue.
      // This port tests with non-zero.
      PauseModeFlag = true;

      Square1SoundBuffer = SOUND_SQ1_NONE;
      Square2SoundBuffer = SOUND_SQ2_NONE;
      NoiseSoundBuffer = SOUND_NOISE_NONE;
      apu_snd_chn(0);
      apu_snd_chn(0xf);

      pause_sound_done = sound_pause(true);
    } else {
      pause_sound_done = sound_pause(false);
    }

    if (pause_sound_done) {
      apu_snd_chn(0);

      if (PauseSoundBuffer == 2) {
        // If we were unpausing, then unpause the music
        PauseModeFlag = false;
      }
      PauseSoundBuffer = 0;
    }
  }
  return true;
}

static bool load_next_music_or_end(void) {
  // Note: extracted from the original's HandleSquare2Music

  if (Squ2_NoteLenCounter == 1) {
    while (true) {
      if (MusicData[MusicOffset_Square2] != 0) {
        break;
      }

      Squ2_NoteLenCounter -= 1;
      MusicOffset_Square2 += 1;

      const bool play_music = EndOfMusicData();
      if (!play_music) {
        return false;
      }

      // This is always set after calling EndOfMusicData for the true case
      expect(Squ2_NoteLenCounter == 1);
      expect(MusicOffset_Square2 == 0);
    }
  }
  return true;
}

// SMB:f2d0
// SM2MAIN:d2a0
// Signature: [] -> []
void SoundEngine(void) {
  if (opermodetask_is_titlescreen()) {
    apu_snd_chn(0);
    return;
  }

  apu_framecounter_ctrl(0xff);
  apu_snd_chn(0xf);

  const bool pause_has_priority = handle_pause();

  if (!pause_has_priority) {
    Square1SfxHandler();
    Square2SfxHandler();
    NoiseSfxHandler();

    const bool play_music = MusicHandler();

    if (play_music) {
      const bool play_music_2 = load_next_music_or_end();
      if (play_music_2) {
        HandleSquare2Music();
        HandleSquare1Music();
        HandleTriangleMusic();
        HandleNoiseMusic();
      }
    }

    AreaMusicQueue = MUSIC_AREA_NONE;
    EventMusicQueue = MUSIC_EVENT_NONE;
  }

  // Inlined: SkipSoundSubroutines

  Square1SoundQueue = SOUND_SQ1_NONE;
  Square2SoundQueue = SOUND_SQ2_NONE;
  NoiseSoundQueue = SOUND_NOISE_NONE;
  PauseSoundQueue = 0;

  // Ramp up the DMC from 0x00 to 0x30 when playing ground or water music,
  // then back down from 0x30 to 0x00 otherwise.
  //
  // This effectively makes the triangle and noise channels quieter:
  // https://www.nesdev.org/wiki/APU_Mixer
  //
  // There's a formula for the mixer that explains this in technical detail:
  // https://www.slack.net/~ant/nes-emu/apu_ref.txt

  apu_dmc_raw(DAC_Counter);

  expect(musicarea_is_valid(AreaMusicBuffer));

  const bool ground_or_water_music = AreaMusicBuffer == MUSIC_AREA_GROUND || AreaMusicBuffer == MUSIC_AREA_WATER;

  if (ground_or_water_music) {
    if (DAC_Counter < 0x30) {
      DAC_Counter += 1;
    }
  } else {
    if (DAC_Counter > 0) {
      DAC_Counter -= 1;
    }
  }
}
