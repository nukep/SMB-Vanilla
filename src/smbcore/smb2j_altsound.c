#include "ctx.h"
#include "interface.h"
#include "vars_redefs.h"

#undef MusicLengthLookupTbl
#undef MusicHeaderData

#define MusicLengthLookupTbl AltSound_MusicLengthLookupTbl
#define MusicHeaderData AltSound_MusicHeaderData
#define MusicHeaderOffsetData AltSound_MusicHeaderOffsetData


#undef MusicData
#undef MusicOffset_Noise
#undef MusicOffset_Square1
#undef MusicOffset_Square2
#undef MusicOffset_Triangle
#undef NoiseDataLoopbackOfs
#undef Noise_BeatLenCounter
#undef NoteLengthTblAdder
#undef Squ1_EnvelopeDataCtrl
#undef Squ1_NoteLenCounter
#undef Squ2_EnvelopeDataCtrl
#undef Squ2_NoteLenBuffer
#undef Squ2_NoteLenCounter
#undef Tri_NoteLenBuffer
#undef Tri_NoteLenCounter


#define MusicData                        VAR(MusicData_smb2jalt)
#define MusicOffset_Noise                VAR(MusicOffset_Noise_smb2jalt)
#define MusicOffset_Square1              VAR(MusicOffset_Square1_smb2jalt)
#define MusicOffset_Square2              VAR(MusicOffset_Square2_smb2jalt)
#define MusicOffset_Triangle             VAR(MusicOffset_Triangle_smb2jalt)
#define NoiseDataLoopbackOfs             VAR(NoiseDataLoopbackOfs_smb2jalt)
#define Noise_BeatLenCounter             VAR(Noise_BeatLenCounter_smb2jalt)
#define NoteLengthTblAdder               VAR(NoteLengthTblAdder_smb2jalt)
#define Squ1_EnvelopeDataCtrl            VAR(Squ1_EnvelopeDataCtrl_smb2jalt)
#define Squ1_NoteLenCounter              VAR(Squ1_NoteLenCounter_smb2jalt)
#define Squ2_EnvelopeDataCtrl            VAR(Squ2_EnvelopeDataCtrl_smb2jalt)
#define Squ2_NoteLenBuffer               VAR(Squ2_NoteLenBuffer_smb2jalt)
#define Squ2_NoteLenCounter              VAR(Squ2_NoteLenCounter_smb2jalt)
#define Tri_NoteLenBuffer                VAR(Tri_NoteLenBuffer_smb2jalt)
#define Tri_NoteLenCounter               VAR(Tri_NoteLenCounter_smb2jalt)

#define FDSSND_VolumeEnvData      VAR(FDSSND_VolumeEnvData)
#define FDSSND_SweepModData       VAR(FDSSND_SweepModData)
#define FDSSND_LenCounter         VAR(FDSSND_LenCounter)
#define FDSSND_LenBuffer          VAR(FDSSND_LenBuffer)
#define FDSSND_MasterEnvTimer     VAR(FDSSND_MasterEnvTimer)
#define FDSSND_ModTableNumber     VAR(FDSSND_ModTableNumber)
#define FDSSND_MasterEnvSet       VAR(FDSSND_MasterEnvSet)
#define FDSSND_VolumeEnvTimer     VAR(FDSSND_VolumeEnvTimer)
#define FDSSND_VolumeEnvOffset    VAR(FDSSND_VolumeEnvOffset)
#define FDSSND_SweepModTimer      VAR(FDSSND_SweepModTimer)
#define FDSSND_SweepModOffset     VAR(FDSSND_SweepModOffset)
#define AltMusicBuffer            VAR(AltMusicBuffer)
#define WaveformID                VAR(WaveformID)
#define PatternNumber             VAR(PatternNumber)
#define MusicOffset_FDSSND        VAR(MusicOffset_FDSSND)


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

static void NextPattern(void);
static void HandleSquare2Music(void);
static void HandleSquare1Music(void);
static void HandleTriangleMusic(void);
static void HandleFDSMusic(void);
static void HandleNoiseMusic(void);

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

// SMB:f381
// SM2MAIN:d351
// Signature: [X, Y] -> []
void Dump_Squ1_Regs(const u8 volume, const u8 sweep) {
  apu_sq1_sweep(sweep);
  apu_sq1_vol(volume);
}

// SMB:f38b
// SM2MAIN:d35b
// Signature: [A] -> [A]
u8 SetFreq_Squ1(const u8 note) {
  return Dump_Freq_Regs(note, 0);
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


static struct_ay ProcessLengthData(const u8 param_1) {
  u8 offset;

  struct_ay sVar2;

  offset = (param_1 & 7) + NoteLengthTblAdder;

  sVar2.a = MusicLengthLookupTbl[offset];
  sVar2.y = offset;
  return sVar2;
}

static struct_ay LengthDecoder(const u8 param_1) {
  // Given the bitfield: abcdefgh
  // computes the value: 00000hab

  return ProcessLengthData(((param_1 << 2)&0x04) | ((param_1 >> 6)&0x03));
}

static void StopMusic(void) {
  AltMusicBuffer = 0;
  apu_tri_linear(0);
  MusicData = 0;
  MusicOffset_Square2 = 0;
  MusicOffset_Square1 = 0;
  MusicOffset_Triangle = 0;
  MusicOffset_Noise = 0;
  apu_sq1_vol(0x90);
  apu_sq2_vol(0x90);
  fdssnd_volumectrl(0x80);

  // a = 0x80;
}

static void HandleSquare2Music(void) {
  Squ2_NoteLenCounter -= 1;
  if (Squ2_NoteLenCounter == 0) {
    u8 data = MusicData[MusicOffset_Square2++];
    if (data == 0) {
      // Inlined: EndPattern
      u8 a = AltMusicBuffer;
      if (a != 0) {
        NextPattern();
        return;
      }
      StopMusic();
      return;
    }
    if (data >= 0x80) {
      // Squ2LengthHandler
      const struct_ay sVar4 = ProcessLengthData(data);
      Squ2_NoteLenBuffer = sVar4.a;
      data = MusicData[MusicOffset_Square2++];
    }
    // Sq2NoteHandler
    if (Square2SoundBuffer == 0) {
      const u8 sVar5 = SetFreq_Squ2(data);

      if (sVar5 != 0) {
        // Rest
        Squ2_EnvelopeDataCtrl = 0x10;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(0x82);
        apu_sq2_sweep(0x7f);
      } else {
        Squ2_EnvelopeDataCtrl = sVar5;
        // Inlined: Dump_Sq2_Regs
        apu_sq2_vol(PULSEWIDTH0 | PULSEENV(4));
        apu_sq2_sweep(data);
      }
    }
    Squ2_NoteLenCounter = Squ2_NoteLenBuffer;
  }
  // MiscSqu2MusicTasks
  if (Square2SoundBuffer == 0) {
    // NoDecEnv1
    apu_sq2_vol(VictoryMusEnvData[Squ2_EnvelopeDataCtrl]);
    if (Squ2_EnvelopeDataCtrl != 0) {
      Squ2_EnvelopeDataCtrl -= 1;
    }
  }

  HandleSquare1Music();
  HandleTriangleMusic();
  HandleFDSMusic();
  HandleNoiseMusic();
}

void HandleSquare1Music(void) {
  // Note: Moved HandleTriangleMusic() tail call to caller

  if (MusicOffset_Square1 == 0) {
    return;
  }

  Squ1_NoteLenCounter -= 1;
  if (Squ1_NoteLenCounter == 0) {

    u8 data = MusicData[MusicOffset_Square1++];
    struct_ay sVar6 = LengthDecoder(data);
    Squ1_NoteLenCounter = sVar6.a;

    const u8 sVar5 = SetFreq_Squ1(data & 0x3e);
    if (sVar5 != 0) {
      Squ1_EnvelopeDataCtrl = 0x10;
      Dump_Squ1_Regs(0x82, 0x7f);
    } else {
      const u8 y = data & 0x3e;
      Squ1_EnvelopeDataCtrl = 0;
      Dump_Squ1_Regs(PULSEWIDTH0 | PULSEENV(0), y);
    }
  }

  // MiscSqu1MusicTasks

  if ((EventMusicBuffer & 0x91) == 0) {
    // NoDecEnv2
    apu_sq1_vol(VictoryMusEnvData[Squ1_EnvelopeDataCtrl]);
    if (Squ1_EnvelopeDataCtrl != 0) {
      Squ1_EnvelopeDataCtrl -= 1;
    }
  }
  // DeathMAltReg (old)

  apu_sq1_sweep(SWEEP_DISABLE);
}

void HandleTriangleMusic(void) {
  u8 bVar2;
  struct_ay sVar3;

  // Note: Moved HandleNoiseMusic() tail call to caller

  if (MusicOffset_Triangle == 0) {
    return;
  }

  Tri_NoteLenCounter -= 1;
  if (Tri_NoteLenCounter != 0) {
    return;
  }

  bVar2 = MusicData[MusicOffset_Triangle++];
  if (bVar2 >= 0x80) {
    sVar3 = ProcessLengthData(bVar2);
    Tri_NoteLenBuffer = sVar3.a;
    bVar2 = MusicData[MusicOffset_Triangle++];
  }

  if (bVar2 == 0) {
    apu_tri_linear(0);
    return;
  }

  // TriNoteHandler
  SetFreq_Tri(bVar2);
  Tri_NoteLenCounter = Tri_NoteLenBuffer;
  if (Tri_NoteLenBuffer >= 0x12){
    // LongN
    apu_tri_linear(0xff);
  } else {
    apu_tri_linear(0x18);
  }
}

// Signature: [A] -> [A]
static u8 SetFreq_FDS(u8 a) {
  u8 x = 0x80;
  fdssnd_freqhigh(0x80);
  u8 y = a;
  a = FDSFreqLookupTbl[y];
  fdssnd_freqhigh(a);
  a = FDSFreqLookupTbl[y+1];
  fdssnd_freqlow(a);

  return a;
}

// Signature: [] -> ?
static void GetModulationTable(void) {
  u8 a,x,y;
  u8 r02;
  a = 0x80;
  fdssnd_modfreqhigh(a);
  a = 0x00;
  fdssnd_sweepbias(a);
  x = 0x20;
  y = FDSSND_ModTableNumber;
  r02 = y;

MTableL:
  a = r02;
  a >>= 1;
  y = a;
  a = ModTableData[y];
  if (r02 & 1) {
    goto OddT;
  }

  a >>= 4;
OddT:
  a &= 0xf;
  fdssnd_modtblappend(a);
  r02 += 1;
  x -= 1;
  if (x != 0) {
    goto MTableL;
  }
}

static void HandleFDSMusic(void) {
  u8 a, x, y;
  a = MusicOffset_FDSSND;
  if (a == 0) { return; }

  a = FDSSND_LenCounter;
  if (a - 2 != 0) {
    goto RunFDSChannel;
  }
  a = 0x00;
  fdssnd_volumectrl(0);

RunFDSChannel:
  FDSSND_LenCounter -= 1;
  if (FDSSND_LenCounter != 0) {
    goto FDSSND_EnvModRun;
  }
  y = MusicOffset_FDSSND;
  MusicOffset_FDSSND += 1;
  a = MusicData[y];
  if (a < 0x80) {
    goto FDSSND_NoteHandler;
  }
  struct_ay result = ProcessLengthData(a);
  FDSSND_LenBuffer = result.a;
  y = MusicOffset_FDSSND;
  MusicOffset_FDSSND += 1;
  a = MusicData[y];

FDSSND_NoteHandler:
  y = SetFreq_FDS(a);
  if (y != 0) {
    goto FDSSND_EnvModStart;
  }
  x = 0x80;
  fdssnd_volumectrl(0x80);
  goto InitialEnvData;

FDSSND_EnvModStart:
  GetModulationTable();
  y = FDSSND_MasterEnvSet;

InitialEnvData:
  FDSSND_MasterEnvTimer = y;
  y = 0x00;
  FDSSND_VolumeEnvOffset = 0x00;
  FDSSND_SweepModOffset = 0x00;
  a = FDSSND_VolumeEnvData[y];
  fdssnd_volumectrl(a);
  a = FDSSND_SweepModData[y];
  fdssnd_sweepctrl(a);
  a = 0x00;
  fdssnd_sweepbias(0x00);
  y += 1;
  a = FDSSND_VolumeEnvData[y];
  FDSSND_VolumeEnvTimer = a;
  a = FDSSND_SweepModData[y];
  FDSSND_SweepModTimer = a;
  FDSSND_VolumeEnvOffset = y;
  FDSSND_SweepModOffset = y;
  a = FDSSND_LenBuffer;
  FDSSND_LenCounter = a;

FDSSND_EnvModRun:
  a = FDSSND_MasterEnvTimer;
  if (a == 0) {
    return;
  }
  FDSSND_MasterEnvTimer -= 1;
  FDSSND_VolumeEnvTimer -= 1;
  if (FDSSND_VolumeEnvTimer != 0) {
    goto SweepModCtrl;
  }

VolumeEnvCtrl:
  FDSSND_VolumeEnvOffset += 1;
  y = FDSSND_VolumeEnvOffset;
  a = FDSSND_VolumeEnvData[y];
  if (a < 0x80) {
    goto VolumeEnvTiming;
  }
  fdssnd_volumectrl(a);
  goto VolumeEnvCtrl;

VolumeEnvTiming:
  fdssnd_volumectrl(a);
  y += 1;
  a = FDSSND_VolumeEnvData[y];
  FDSSND_VolumeEnvTimer = a;
  FDSSND_VolumeEnvOffset = y;

SweepModCtrl:
  FDSSND_SweepModTimer -= 1;
  if (FDSSND_SweepModTimer != 0) {
    return;
  }
  FDSSND_SweepModOffset += 1;
  y = FDSSND_SweepModOffset;
  a = FDSSND_SweepModData[y];
  fdssnd_sweepctrl(a);
  y += 1;
  a = FDSSND_SweepModData[y];
  fdssnd_modfreqlow(a);
  y += 1;
  a = FDSSND_SweepModData[y];
  fdssnd_modfreqhigh(a);
  y += 1;
  a = FDSSND_SweepModData[y];
  FDSSND_SweepModTimer = a;
  FDSSND_SweepModOffset = y;
}

void HandleNoiseMusic(void) {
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

  const struct_ay sVar3 = LengthDecoder(data);

  Noise_BeatLenCounter = sVar3.a;

  u8 vol;
  u8 noise_period;
  u8 length_counter;

  if ((data & 0x3e) != 0) {
    vol = NOISEVOL(12);
    noise_period = 3;
    length_counter = 0x18;
  } else {
    vol = data & 0x3e;
    noise_period = data;
    length_counter = sVar3.y;
  }

  // a = vol
  // x = noise_period
  // y = length_counter

  // Inlined: PlayBeat
  apu_noise_vol(vol);
  apu_noise_lo(noise_period);
  apu_noise_hi(length_counter);
}

static void GetWaveformData(const u8 *WaveformData) {
  u8 a;
  fdssnd_waveenablewr(0x80);
  fdssnd_waveram(0, 0);
  u8 y = 0x00;
  u8 x = 0x3f;

GWDLoop:
  a = WaveformData[y];
  fdssnd_waveram(y+1, a);
  y += 1;
  if (y == 0x20) {
    goto SetWMVol;
  }
  fdssnd_waveram(x, a);
  x -= 1;
  if (x != 0) {
    goto GWDLoop;
  }

SetWMVol:

  a = AltMusicBuffer & 0x40;
  if (a == 0) {
    a = 0x03;
  } else {
    a = 0x00;
  }
  fdssnd_waveenablewr(a);
}

static void ProcessWaveformData(const u8 r01) {
  u8 a = r01;
  if (r01 == 0) {
    return;
  }

  u8 y = 0;
  bool c = 0;

FindHeader:

  y += 1;

  c = a & 1;
  a >>= 1;
  if (!c) {
    goto FindHeader;
  }

  y = WaveformHeaderOffsets[y-1];

  u8 lo = WaveformHeaderData[y-2];
  u8 hi = WaveformHeaderData[y-1];

  const u8 *WaveformData = rom_ptr((hi << 8) | lo);

  FDSSND_MasterEnvSet = WaveformHeaderData[y];

  lo = WaveformHeaderData[y+1];
  hi = WaveformHeaderData[y+2];
  FDSSND_VolumeEnvData = rom_ptr((hi << 8) | lo);

  lo = WaveformHeaderData[y+3];
  hi = WaveformHeaderData[y+4];
  FDSSND_SweepModData = rom_ptr((hi << 8) | lo);

  FDSSND_ModTableNumber = WaveformHeaderData[y+5];
  a = WaveformHeaderData[y+5];

  GetWaveformData(WaveformData);

  a = 2;
  fdssnd_waveenablewr(2);
}

static void LoadPatternHeader(const u8 y) {
  // Get the offset of the header within the data

  const u8 off = MusicHeaderOffsetData[y - 1];

  NoteLengthTblAdder = MusicHeaderData[off - 11];
  const u8 lo        = MusicHeaderData[off - 10];
  const u8 hi        = MusicHeaderData[off - 9];
  MusicOffset_Triangle = MusicHeaderData[off - 8];
  MusicOffset_Square1  = MusicHeaderData[off - 7];
  MusicOffset_Noise    = MusicHeaderData[off - 6];

  const u16 addr = (hi << 8) | lo;
  MusicData = rom_ptr(addr);

  MusicOffset_FDSSND = MusicHeaderData[off - 5];
  WaveformID = MusicHeaderData[off - 4];
  u8 r01 = WaveformID;
  ProcessWaveformData(r01);

  Squ2_NoteLenCounter = 1;
  Squ1_NoteLenCounter = 1;
  Tri_NoteLenCounter = 1;
  Noise_BeatLenCounter = 1;
  FDSSND_LenCounter = 1;
  MusicOffset_Square2 = 0;
  apu_snd_chn(0xb);
  apu_snd_chn(0xf);
  NoiseDataLoopbackOfs = MusicOffset_Noise;
  HandleSquare2Music();
}

static void NextPattern(void) {
  PatternNumber += 1;
  u8 y = PatternNumber;
  if (PatternNumber != 0xc) {
    LoadPatternHeader(PatternNumber);
    return;
  }
  StopMusic();
}

static void PlayMusic(u8 a) {
  u8 y = 0;
  PatternNumber = 0;
  AltMusicBuffer = a;

  NextPattern();
}

static void AltMusicHandler(void) {
  u8 a = AreaMusicQueue;
  if (a != 0) {
    PlayMusic(a);
    return;
  }
  a = AltMusicBuffer;
  if (a != 0) {
    // Inlined: ContinueMusic
    HandleSquare2Music();
  }
}

static void RunAltSoundRoutines(void) {
  apu_framecounter_ctrl(0xff);
  apu_snd_chn(0xf);
  Square2SfxHandler();
  AltMusicHandler();
  AreaMusicQueue = 0;
  Square2SoundQueue = 0;
}

// SM2DATA3:cc5f
// Signature: [] -> []
void AlternateSoundEngine(void) {
  if (GamePauseStatus != 0) {
    fdssnd_volumectrl(0x80);
    apu_snd_chn(0x40);
    return;
  }

  RunAltSoundRoutines();

}
