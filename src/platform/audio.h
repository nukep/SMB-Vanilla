#ifndef AUDIO_H
#define AUDIO_H

#include "smbcore/base_public.h"

#ifdef __cplusplus
extern "C" {
#endif

struct SMB_audio;

SMB_BOOLFUNC bool SMB_audio_init(struct SMB_audio *audio, i32 samplerate, i32 maxlatency_ms);
void SMB_audio_deinit(struct SMB_audio *audio);
usize SMB_audio_sizeof();
void SMB_audio_write_register(struct SMB_audio *audio, u16 addr, u8 data);
void SMB_audio_end_frame(struct SMB_audio *audio);

// Allocates and initializes a SMB_audio object.
// Returns a valid pointer, or nullptr if it failed.
static inline struct SMB_audio *SMB_audio_create(i32 samplerate, i32 maxlatency_ms){
  SMB_API_CREATE_IMPL(SMB_audio, (obj, samplerate, maxlatency_ms))
}

// Deinitializes and frees a SMB_audio object.
// If the object is nullptr, it does nothing.
static inline void SMB_audio_destroy(struct SMB_audio *obj){
  SMB_API_DESTROY_IMPL(SMB_audio)
}

#ifdef __cplusplus
}
#endif

#endif
