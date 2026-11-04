#include "ctx.h"
#include "sound.h"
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

#define MusicData                        MusicData_smb2jalt
#define MusicOffset_Noise                MusicOffset_Noise_smb2jalt
#define MusicOffset_Square1              MusicOffset_Square1_smb2jalt
#define MusicOffset_Square2              MusicOffset_Square2_smb2jalt
#define MusicOffset_Triangle             MusicOffset_Triangle_smb2jalt
#define NoiseDataLoopbackOfs             NoiseDataLoopbackOfs_smb2jalt
#define Noise_BeatLenCounter             Noise_BeatLenCounter_smb2jalt
#define NoteLengthTblAdder               NoteLengthTblAdder_smb2jalt
#define Squ1_EnvelopeDataCtrl            Squ1_EnvelopeDataCtrl_smb2jalt
#define Squ1_NoteLenCounter              Squ1_NoteLenCounter_smb2jalt
#define Squ2_EnvelopeDataCtrl            Squ2_EnvelopeDataCtrl_smb2jalt
#define Squ2_NoteLenBuffer               Squ2_NoteLenBuffer_smb2jalt
#define Squ2_NoteLenCounter              Squ2_NoteLenCounter_smb2jalt
#define Tri_NoteLenBuffer                Tri_NoteLenBuffer_smb2jalt
#define Tri_NoteLenCounter               Tri_NoteLenCounter_smb2jalt


static void HandleSquare2Music(void);
static void HandleSquare1Music(void);
static void HandleTriangleMusic(void);
static void HandleFDSMusic(void);
static void HandleNoiseMusic(void);

static bool NextPattern(void);
static struct_ay LengthDecoder(const u8 param_1);
static struct_ay ProcessLengthData(const u8 param_1);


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
}

static bool load_next_music_or_end(void) {
  // Note: extracted from the original's HandleSquare2Music, and AltMusicHandler

  if (AreaMusicQueue != 0) {
    PatternNumber = 0;
    AltMusicBuffer = AreaMusicQueue;

    const bool play_music = NextPattern();
    if (!play_music) {
      return false;
    }
  }

  if (Squ2_NoteLenCounter == 1) {
    while (true) {
      if (MusicData[MusicOffset_Square2] != 0) {
        break;
      }

      Squ2_NoteLenCounter -= 1;
      MusicOffset_Square2 += 1;
      // Inlined: EndPattern

      if (AltMusicBuffer != 0) {
        const bool play_music = NextPattern();
        if (play_music) {
          // This is always set after calling NextPattern for the true case
          expect(Squ2_NoteLenCounter == 1);
          expect(MusicOffset_Square2 == 0);
          continue;
        }
      }

      return false;
    }
  }

  return true;
}

static void LoadHeader(const u8 y) {
  // also known as LoadPatternHeader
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

  // Note: HandleSquare2Music tail call moved to caller
}

static void HandleSquare2Music(void) {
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
    if (Square2SoundBuffer == 0) {
      // Note: the original checked if the low byte of the note period is 0.
      // This is the same as checking for a specific note.
      if (data != NOTE_none) {
        sq2_playnote(data);
        Squ2_EnvelopeDataCtrl = 0x10;
        sq2_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
      } else {
        Squ2_EnvelopeDataCtrl = 0;
        sq2_set_vol_sweep(PULSEWIDTH0 | PULSEENV(4), SWEEP_DISABLE_QUIRK);
      }
    }
    Squ2_NoteLenCounter = Squ2_NoteLenBuffer;
  }

  if (Square2SoundBuffer == 0) {
    apu_sq2_vol(VictoryMusEnvData[Squ2_EnvelopeDataCtrl]);
    if (Squ2_EnvelopeDataCtrl != 0) {
      Squ2_EnvelopeDataCtrl -= 1;
    }
  }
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

    // Note: the original checked if the low byte of the note period is 0.
    // This is the same as checking for a specific note.
    if ((data & 0x3e) != NOTE_none) {
      sq1_playnote(data & 0x3e);
      Squ1_EnvelopeDataCtrl = 0x10;
      sq1_set_vol_sweep(PULSEWIDTH2 | PULSEENV(2), SWEEP_DISABLE);
    } else {
      Squ1_EnvelopeDataCtrl = 0;
      sq1_set_vol_sweep(PULSEWIDTH0 | PULSEENV(0), SWEEP_DISABLE_QUIRK);
    }
  }

  if ((EventMusicBuffer & 0x91) == 0) {
    apu_sq1_vol(VictoryMusEnvData[Squ1_EnvelopeDataCtrl]);
    if (Squ1_EnvelopeDataCtrl != 0) {
      Squ1_EnvelopeDataCtrl -= 1;
    }
  }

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

  tri_playnote(bVar2);
  Tri_NoteLenCounter = Tri_NoteLenBuffer;
  if (Tri_NoteLenBuffer >= 0x12){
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
  if (a >= 0x80) {
    struct_ay result = ProcessLengthData(a);
    FDSSND_LenBuffer = result.a;
    y = MusicOffset_FDSSND;
    MusicOffset_FDSSND += 1;
    a = MusicData[y];
  }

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

  // Inlined: PlayBeat
  apu_noise_vol(vol);
  apu_noise_lo(noise_period);
  apu_noise_hi(length_counter);
}

static struct_ay LengthDecoder(const u8 param_1) {
  // Given the bitfield: abcdefgh
  // computes the value: 00000hab

  return ProcessLengthData(((param_1 << 2)&0x04) | ((param_1 >> 6)&0x03));
}

static struct_ay ProcessLengthData(const u8 param_1) {
  u8 offset;

  struct_ay sVar2;

  offset = (param_1 & 7) + NoteLengthTblAdder;

  sVar2.a = MusicLengthLookupTbl[offset];
  sVar2.y = offset;
  return sVar2;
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

static bool NextPattern(void) {
  PatternNumber += 1;
  if (PatternNumber != 0xc) {
    LoadHeader(PatternNumber);
    return true;
  }

  return false;

  // Note: HandleSquare2Music and StopMusic tail call moved to caller
  // This was called conditionally, so a boolean return value indicates this.
}

// SM2DATA3:cc5f
// Signature: [] -> []
void AlternateSoundEngine(void) {
  if (GamePauseStatus != 0) {
    fdssnd_volumectrl(0x80);
    apu_snd_chn(0x40);
    return;
  }

  apu_framecounter_ctrl(0xff);
  apu_snd_chn(0xf);
  Square2SfxHandler();

  if (AreaMusicQueue != 0 || AltMusicBuffer != 0) {
    const bool play_music = load_next_music_or_end();

    if (play_music) {
      HandleSquare2Music();
      HandleSquare1Music();
      HandleTriangleMusic();
      HandleFDSMusic();
      HandleNoiseMusic();
    } else {
      StopMusic();
    }
  }

  AreaMusicQueue = 0;
  Square2SoundQueue = 0;
}
