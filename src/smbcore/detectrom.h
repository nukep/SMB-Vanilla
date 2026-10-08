#ifndef SMBCORE_DETECTROM_H
#define SMBCORE_DETECTROM_H

#include "api.h"

struct detectrom_result {
  // One of: GAME_UNKNOWN, GAME_SMB1, GAME_SMB2J, ...
  int which_game;

  size_t smb1_prg_offset;
  size_t smb1_chr_offset;
  size_t smb2j_offset;
};

bool detectrom(const struct SMB_istream_class *s, void *stream_userdata, struct detectrom_result *result);

#endif
