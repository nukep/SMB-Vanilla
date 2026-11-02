#include "ctx.h"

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


static void EndPattern(void) {

}

static void HandleSquare2Music(void) {
  Squ2_NoteLenCounter -= 1;
  if (Squ2_NoteLenCounter == 0) {
    u8 data = MusicData[MusicOffset_Square2++];
    if (data == 0) {
      EndPattern();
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
  FDSSND_VolumeEnvData[0] = WaveformHeaderData[y+1];
  FDSSND_VolumeEnvData[1] = WaveformHeaderData[y+2];
  FDSSND_SweepModData[0] = WaveformHeaderData[y+3];
  FDSSND_SweepModData[1] = WaveformHeaderData[y+4];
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
