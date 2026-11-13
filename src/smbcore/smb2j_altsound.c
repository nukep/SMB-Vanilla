#include "ctx.h"
#include "sound.h"
#include "interface.h"
#include "vars_redefs.h"

#undef get_MusicLengthLookupTbl

#define get_MusicLengthLookupTbl get_AltSound_MusicLengthLookupTbl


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
static void ProcessWaveformData(const u8 r01);

#define NUM_FDS_FREQ_LOOKUP 30

// Ranges from C#3 to C#6
//
// Missing notes:
// D#3, E_3, F#3, G_3, G#3, A_3
// C#4
// B_5
enum {
  FDSNOTE_Cs3 = 0x00,    // C#3
  FDSNOTE_D_3 = 0x02,    // D_3
  FDSNOTE_F_3 = 0x04,    // F_3
  FDSNOTE_As3 = 0x06,    // A#3
  FDSNOTE_B_3 = 0x08,    // B_3
  FDSNOTE_C_4 = 0x0A,    // C_4
  FDSNOTE_D_4 = 0x0C,    // D_4
  FDSNOTE_Ds4 = 0x0E,    // D#4
  FDSNOTE_E_4 = 0x10,    // E_4
  FDSNOTE_F_4 = 0x12,    // F_4
  FDSNOTE_Fs4 = 0x14,    // F#4
  FDSNOTE_G_4 = 0x16,    // G_4
  FDSNOTE_Gs4 = 0x18,    // G#4
  FDSNOTE_A_4 = 0x1A,    // A_4
  FDSNOTE_As4 = 0x1C,    // A#4
  FDSNOTE_B_4 = 0x1E,    // B_4
  FDSNOTE_C_5 = 0x20,    // C_5
  FDSNOTE_Cs5 = 0x22,    // C#5
  FDSNOTE_D_5 = 0x24,    // D_5
  FDSNOTE_Ds5 = 0x26,    // D#5
  FDSNOTE_E_5 = 0x28,    // E_5
  FDSNOTE_F_5 = 0x2A,    // F_5
  FDSNOTE_Fs5 = 0x2C,    // F#5
  FDSNOTE_G_5 = 0x2E,    // G_5
  FDSNOTE_Gs5 = 0x30,    // G#5
  FDSNOTE_A_5 = 0x32,    // A_5
  FDSNOTE_As5 = 0x34,    // A#5
  FDSNOTE_C_6 = 0x36,    // C_6
  FDSNOTE_Cs6 = 0x38,    // C#6
  FDSNOTE_none = 0x3A,
};

// From FDSFreqLookupTbl
static const u16 FDS_FREQ_LOOKUP[NUM_FDS_FREQ_LOOKUP] = {
    0x0144, 0x0158, 0x0199, 0x0222,
    0x0242, 0x0265, 0x02b0, 0x02d9,
    0x0304, 0x0332, 0x0363, 0x0396,
    0x03cd, 0x0407, 0x0444, 0x0485,
    0x04ca, 0x0513, 0x0560, 0x05b2,
    0x0608, 0x0664, 0x06c6, 0x072d,
    0x079a, 0x080e, 0x0888, 0x0995,
    0x0a26, 0x0000
};

static inline u16 fds_note_to_freq(const u8 fds_note) {
  // Based on SetFreq_FDS

  // These checks weren't in the original, but adding them for safety
  expect_weak((fds_note % 2) == 0);
  if ((fds_note % 2) != 0) {
    return 0;
  }
  if (fds_note >= NUM_FDS_FREQ_LOOKUP*2 - 1) {
    return 0;
  }
  const u8 offset = fds_note / 2;

  return FDS_FREQ_LOOKUP[offset];
}


static bool load_next_music_or_end(void) {
  // Note: extracted from the original's HandleSquare2Music, and AltMusicHandler

  if (AreaMusicQueue != MUSIC_AREA_NONE) {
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

      if (AltMusicBuffer != MUSIC_AREA_NONE) {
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

  const u8 off = get_MusicHeaderData_smb2jalt(y - 1);

  NoteLengthTblAdder = get_MusicHeaderData_smb2jalt(off);
  const u8 lo        = get_MusicHeaderData_smb2jalt(off + 1);
  const u8 hi        = get_MusicHeaderData_smb2jalt(off + 2);
  MusicOffset_Triangle = get_MusicHeaderData_smb2jalt(off + 3);
  MusicOffset_Square1  = get_MusicHeaderData_smb2jalt(off + 4);
  MusicOffset_Noise    = get_MusicHeaderData_smb2jalt(off + 5);

  const u16 addr = (hi << 8) | lo;
  MusicData = rom_ptr(addr, 2);

  MusicOffset_FDSSND = get_MusicHeaderData_smb2jalt(off + 6);

  const u8 waveform_id = get_MusicHeaderData_smb2jalt(off + 7);

  ProcessWaveformData(waveform_id);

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
    if (Square2SoundBuffer == SOUND_SQ2_NONE) {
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

  if (Square2SoundBuffer == SOUND_SQ2_NONE) {
    apu_sq2_vol(get_VictoryMusEnvData(Squ2_EnvelopeDataCtrl));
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

  expect(musicevent_is_valid(EventMusicBuffer));

  if (EventMusicBuffer != MUSIC_EVENT_STOP && EventMusicBuffer != MUSIC_EVENT_DEATH) {
    apu_sq1_vol(get_VictoryMusEnvData(Squ1_EnvelopeDataCtrl));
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

// Signature: [A] -> []
static void fds_playnote(const u8 fds_note) {
  // Based on SetFreq_FDS

  u16 freq = fds_note_to_freq(fds_note);

  fdssnd_freqhigh(0x80);
  fdssnd_freqhigh(freq >> 8);
  fdssnd_freqlow(freq & 0xff);
}

// Signature: [] -> ?
static void GetModulationTable(void) {
  fdssnd_modfreqhigh(0x80);
  fdssnd_sweepbias(0);

  // Should be an even number
  expect(FDSSND_ModTableNumber % 2 == 0);

  u8 n = FDSSND_ModTableNumber / 2;

  for (usize i = 0; i < 16; i++) {
    const u8 data = get_ModTableData(n + i);
    fdssnd_modtblappend(data >> 4);
    fdssnd_modtblappend(data & 0xf);
  }
}

static void HandleFDSMusic(void) {
  if (MusicOffset_FDSSND == 0) {
    return;
  }

  if (FDSSND_LenCounter == 2) {
    fdssnd_volumectrl(0);
  }

  FDSSND_LenCounter -= 1;
  if (FDSSND_LenCounter == 0) {
    u8 data = MusicData[MusicOffset_FDSSND++];
    if (data >= 0x80) {
      struct_ay result = ProcessLengthData(data);
      FDSSND_LenBuffer = result.a;
      data = MusicData[MusicOffset_FDSSND++];
    }

    // Note: the original checked if the low byte of the note frequency is 0.
    // This is the same as checking for a specific note.
    fds_playnote(data);

    if (data != FDSNOTE_none) {
      GetModulationTable();
      FDSSND_MasterEnvTimer = FDSSND_MasterEnvSet;
    } else {
      // This is never encountered in unmodified ROMs
      fdssnd_volumectrl(0x80);
      FDSSND_MasterEnvTimer = 0;
    }

    fdssnd_volumectrl(FDSSND_VolumeEnvData[0]);
    fdssnd_sweepctrl(FDSSND_SweepModData[0]);
    fdssnd_sweepbias(0);

    FDSSND_VolumeEnvTimer = FDSSND_VolumeEnvData[1];
    FDSSND_SweepModTimer = FDSSND_SweepModData[1];
    FDSSND_VolumeEnvOffset = 1;
    FDSSND_SweepModOffset = 1;
    FDSSND_LenCounter = FDSSND_LenBuffer;
  }

  if (FDSSND_MasterEnvTimer == 0) {
    return;
  }

  FDSSND_MasterEnvTimer -= 1;
  FDSSND_VolumeEnvTimer -= 1;
  if (FDSSND_VolumeEnvTimer == 0) {
    while (true) {
      FDSSND_VolumeEnvOffset += 1;
      u8 data = FDSSND_VolumeEnvData[FDSSND_VolumeEnvOffset];
      fdssnd_volumectrl(data);
      if (data < 0x80) {
        break;
      }
    }

    FDSSND_VolumeEnvOffset += 1;
    FDSSND_VolumeEnvTimer = FDSSND_VolumeEnvData[FDSSND_VolumeEnvOffset];
  }

  FDSSND_SweepModTimer -= 1;
  if (FDSSND_SweepModTimer != 0) {
    return;
  }

  FDSSND_SweepModOffset += 1;
  fdssnd_sweepctrl(FDSSND_SweepModData[FDSSND_SweepModOffset]);
  FDSSND_SweepModOffset += 1;
  fdssnd_modfreqlow(FDSSND_SweepModData[FDSSND_SweepModOffset]);
  FDSSND_SweepModOffset += 1;
  fdssnd_modfreqhigh(FDSSND_SweepModData[FDSSND_SweepModOffset]);
  FDSSND_SweepModOffset += 1;
  FDSSND_SweepModTimer = FDSSND_SweepModData[FDSSND_SweepModOffset];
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

  sVar2.a = get_MusicLengthLookupTbl(offset);
  sVar2.y = offset;
  return sVar2;
}

// Write the waveform data to FDS RAM
static void write_waveform(const u8 *waveform_data) {
  // Also known as GetWaveformData

  fdssnd_waveenablewr(0x80);

  // Write a symmetric wave

  fdssnd_waveram(0, 0);

  // Write from the outer offsets,:
  // 1 63 2 62 3 61 ... 31 33 32

  for (int i = 0; i < 31; i++) {
    const u8 a = waveform_data[i];
    fdssnd_waveram(i+1, a);
    fdssnd_waveram(63-i, a);
  }

  fdssnd_waveram(32, waveform_data[31]);

  // This is always the case. The check below might be leftover code.
  expect_weak((AltMusicBuffer & 0x40) == 0);

  if ((AltMusicBuffer & MUSIC_AREA_STAR) == 0) {
    fdssnd_waveenablewr(0x03);
  } else {
    fdssnd_waveenablewr(0x00);
  }
}

// Signature: [r01] -> []
static void ProcessWaveformData(const u8 waveform_id) {
  if (waveform_id == 0) {
    return;
  }

  // 0..7 inclusive
  const u8 header_offset = find_first_bit_position(waveform_id) - 1;

  const u8 data_offset = get_WaveformEntries(header_offset);

  u8 lo = get_WaveformEntries(data_offset);
  u8 hi = get_WaveformEntries(data_offset + 1);

  const u8 *waveform_data = rom_ptr((hi << 8) | lo, 2);

  FDSSND_MasterEnvSet = get_WaveformEntries(data_offset + 2);

  lo = get_WaveformEntries(data_offset + 3);
  hi = get_WaveformEntries(data_offset + 4);
  FDSSND_VolumeEnvData = rom_ptr((hi << 8) | lo, 2);

  lo = get_WaveformEntries(data_offset + 5);
  hi = get_WaveformEntries(data_offset + 6);
  FDSSND_SweepModData = rom_ptr((hi << 8) | lo, 2);

  FDSSND_ModTableNumber = get_WaveformEntries(data_offset + 7);
  // Should be an even number
  expect(FDSSND_ModTableNumber % 2 == 0);

  write_waveform(waveform_data);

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


static void StopMusic(void) {
  AltMusicBuffer = MUSIC_AREA_NONE;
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

  if (AreaMusicQueue != MUSIC_AREA_NONE || AltMusicBuffer != MUSIC_AREA_NONE) {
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

  AreaMusicQueue = MUSIC_AREA_NONE;
  Square2SoundQueue = SOUND_SQ2_NONE;
}
