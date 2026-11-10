#ifndef SMBCORE_DETECTROM_H
#define SMBCORE_DETECTROM_H

#include "api.h"

struct SMB_istream;

struct SMB_detectrom_result_slice {
  usize offset;
  usize size;
};

struct SMB_detectrom_result {
  // One of: GAME_UNKNOWN, GAME_SMB1, GAME_SMB2J, ...
  enum SMB_gamekind which_game;

  bool fds;

  struct SMB_detectrom_result_slice smb1_prg0;
  struct SMB_detectrom_result_slice smb1_prg1;
  struct SMB_detectrom_result_slice smb1_chr;

  struct SMB_detectrom_result_slice smb2j_char1;
  struct SMB_detectrom_result_slice smb2j_char2;
  struct SMB_detectrom_result_slice smb2j_main;
  struct SMB_detectrom_result_slice smb2j_data2;
  struct SMB_detectrom_result_slice smb2j_data3;
  struct SMB_detectrom_result_slice smb2j_data4;
};

bool SMB_detectrom(const struct SMB_istream *stream, struct SMB_detectrom_result *result);

#endif
