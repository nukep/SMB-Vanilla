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

SMB_API_CREATEDESTROY(SMB_audio, (i32 samplerate, i32 maxlatency_ms), (obj, samplerate, maxlatency_ms));

#ifdef __cplusplus
}
#endif

#endif
