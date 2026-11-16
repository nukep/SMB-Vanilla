// Most of this file is C-style code.
// This is intentional, as to make this easier to port to pure C implemntations.
// Nes_Snd_Emu is a C++ library, so that's accessed the C++ way.


#include "audio.h"
#ifdef USE_SDL2
#  include <SDL.h>
#else
#  include <SDL3/SDL.h>
#endif
#include <stdio.h>

#include "nes_apu/Nes_Apu.h"
#ifdef USE_FDS_AUDIO
#include "nes_apu/Nes_Fds_Apu.h"
#endif


// The caller for NesAudioImpl assumes signed 16-bit samples,
// so let's assert that Nes_Snd_Emu indeed uses this.
static_assert(std::is_same_v<blip_sample_t, i16>,
              "blip_sample_t should be i16");

class NesAudioImpl {
private:
  Blip_Buffer _buf;

  // Note: apu references buf
  Nes_Apu _apu;

#ifdef USE_FDS_AUDIO
  Nes_Fds_Apu _fds_apu;
#endif

  blip_time_t _clock;
  int _frame;

  bool _valid;

  static int null_dmc_reader(int unused) {
    (void)unused;
    return 0x55;
  }

public:

  NesAudioImpl(i32 samplerate) : _clock(0), _frame(0), _valid(false) {
    _buf.clock_rate(1789773);
    std::error_condition error = _buf.set_sample_rate(samplerate);

    if (error) {
      printf("ERROR: %s\n", error.message().c_str());
      return;
    }

    _apu.dmc_reader = NesAudioImpl::null_dmc_reader;
    _apu.set_output(&_buf);

#ifdef USE_FDS_AUDIO
    _fds_apu.set_output(&_buf);
#endif

    _valid = true;
  }

  bool valid() const {
    return this->_valid;
  }

  void write_register(u16 addr, u8 data) {
    this->_apu.write_register(this->_clock, addr, data);
#ifdef USE_FDS_AUDIO
    this->_fds_apu.write(this->_clock, addr, data);
#endif

    // In the NES game, the clocks at which APU registers are written are more spread apart
    // and are sensitive to the logic of the sound engine.
    // But we're not too concerned about accurate sound emulation
    this->_clock += 4;
  }

  int end_frame_then_read_i16(i16 *out, usize count) {
    this->_clock = 0;

    // Toggle between 29780 and 29701 clocks per frame on NTSC
    // An average of 29780.5 clocks per frame
    this->_frame = (this->_frame + 1) % 2;
    blip_time_t frame_length = this->_frame == 0 ? 29780 : 29781;

    this->_apu.end_frame(frame_length);
#ifdef USE_FDS_AUDIO
    this->_fds_apu.end_frame(frame_length);
#endif
    this->_buf.end_frame(frame_length);

    return this->_buf.read_samples(out, count);
  }
};


struct SMB_audio {
  NesAudioImpl *nesaudio;

#ifdef USE_SDL2
  SDL_AudioDeviceID audio_device_id;
#else
  SDL_AudioStream *audio_stream;
#endif

  u64 max_samples_to_be_queued;
  i16 *readsamples_tmpbuf;
  usize readsamples_tmpbuf_count;
};


bool SMB_audio_init(struct SMB_audio *audio, i32 samplerate, i32 maxlatency_ms) {
  memset(audio, 0, sizeof(struct SMB_audio));

  audio->nesaudio = new NesAudioImpl(samplerate);

  if (!audio->nesaudio->valid()) {
    // There was an error initializing
    SMB_audio_deinit(audio);
    return false;
  }

  audio->max_samples_to_be_queued = ((u64)samplerate * maxlatency_ms / 1000);

  // should be enough for 60fps, but adding more for contingency
  audio->readsamples_tmpbuf_count = (samplerate * 2 / 60);
  audio->readsamples_tmpbuf = (i16*)malloc(audio->readsamples_tmpbuf_count * sizeof(i16));

#ifdef USE_SDL2
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
    printf("ERROR: %s\n", SDL_GetError());
    SMB_audio_deinit(audio);
    return false;
  }

  SDL_AudioSpec spec;
  spec.freq = samplerate;
  spec.format = AUDIO_S16SYS;
  spec.channels = 1;
  spec.silence = 0;
  spec.samples = 2048; // doesn't seem to matter with SDL_QueueAudio
  spec.size = 0;
  spec.callback = nullptr; // queueing audio with SDL_QueueAudio

  SDL_AudioDeviceID audio_device_id = SDL_OpenAudioDevice(0, 0, &spec, 0, 0);
  bool success = audio_device_id > 0;
  if (success) {
    audio->audio_device_id = audio_device_id;
    SDL_PauseAudioDevice(audio_device_id, false);
  } else {
    printf("ERROR: %s\n", SDL_GetError());
    SMB_audio_deinit(audio);
  }
  return success;
#else
  if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
    printf("ERROR: %s\n", SDL_GetError());
    SMB_audio_deinit(audio);
    return false;
  }

  SDL_AudioSpec spec;
  SDL_zero(spec);
  spec.freq = samplerate;
  spec.format = SDL_AUDIO_S16;
  spec.channels = 1;

  audio->audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
  if (!audio->audio_stream) {
    printf("ERROR: %s\n", SDL_GetError());
    SMB_audio_deinit(audio);
    return false;
  }
  SDL_ResumeAudioDevice(SDL_GetAudioStreamDevice(audio->audio_stream));
  return true;
#endif
}

void SMB_audio_deinit(struct SMB_audio *audio) {
  free(audio->readsamples_tmpbuf);

#ifdef USE_SDL2
  if (audio->audio_device_id > 0) {
    SDL_CloseAudioDevice(audio->audio_device_id);
  }
#else
  if (audio->audio_stream) {
    SDL_DestroyAudioStream(audio->audio_stream);
  }
#endif

  if (audio->nesaudio) {
    delete audio->nesaudio;
  }
}

usize SMB_audio_sizeof() {
  return sizeof(struct SMB_audio);
}

void SMB_audio_write_register(struct SMB_audio *audio, u16 addr, u8 data) {
  audio->nesaudio->write_register(addr, data);
}

void SMB_audio_end_frame(struct SMB_audio *audio) {
  i16 *buf = audio->readsamples_tmpbuf;
  usize buf_count = audio->readsamples_tmpbuf_count;

  int count = audio->nesaudio->end_frame_then_read_i16(buf, buf_count);

  // Only queue audio if too much isn't queued already.
  // If too much audio is queued, we have an audio overrun. Or informally: "audio lag".

#ifdef USE_SDL2
  u32 queued_bytes = SDL_GetQueuedAudioSize(audio->audio_device_id);
  bool too_much_queued = queued_bytes > (audio->max_samples_to_be_queued * sizeof(buf[0]));

  if (!too_much_queued) {
    if (SDL_QueueAudio(audio->audio_device_id, buf, count * sizeof(buf[0])) != 0) {
      printf("ERROR: %s\n", SDL_GetError());
    }
  }
#else
  int queued_bytes = SDL_GetAudioStreamQueued(audio->audio_stream);
  bool too_much_queued = queued_bytes > (int)(audio->max_samples_to_be_queued * sizeof(buf[0]));

  if (!too_much_queued) {
    if (!SDL_PutAudioStreamData(audio->audio_stream, buf, count * sizeof(buf[0]))) {
      printf("ERROR: %s\n", SDL_GetError());
    }
  }
#endif
}
