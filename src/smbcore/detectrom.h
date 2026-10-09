#ifndef SMBCORE_DETECTROM_H
#define SMBCORE_DETECTROM_H

#include "api.h"

struct detectrom_result_slice {
  size_t offset;
  size_t length;
};

struct detectrom_result {
  // One of: GAME_UNKNOWN, GAME_SMB1, GAME_SMB2J, ...
  int which_game;

  struct detectrom_result_slice smb1_prg;
  struct detectrom_result_slice smb1_chr;

  struct detectrom_result_slice smb2j_char1;
  struct detectrom_result_slice smb2j_char2;
  struct detectrom_result_slice smb2j_main;
  struct detectrom_result_slice smb2j_data2;
  struct detectrom_result_slice smb2j_data3;
  struct detectrom_result_slice smb2j_data4;
};

bool detectrom(const struct SMB_istream_class *s, void *stream_userdata, struct detectrom_result *result);

#endif
