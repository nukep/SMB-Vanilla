#include "ctx.h"
#include "interface.h"
#include "vars_redefs.h"

#undef MusicLengthLookupTbl
#undef MusicHeaderData

#define MusicLengthLookupTbl AltSound_MusicLengthLookupTbl
#define MusicHeaderData AltSound_MusicHeaderData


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


static void NextPattern(void);
static void HandleSquare2Music(void);
static void HandleSquare1Music(void);
static void HandleTriangleMusic(void);
static void HandleFDSMusic(void);
static void HandleNoiseMusic(void);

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
    apu_sq1_vol(VictoryMusicEnvData[Squ1_EnvelopeDataCtrl]);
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

  NoteLengthTableAdder  = MusicHeaderData[off - 11];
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
    ContinueMusic();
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
