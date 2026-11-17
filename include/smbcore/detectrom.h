#ifndef SMBCORE_DETECTROM_H
#define SMBCORE_DETECTROM_H

#include "api.h"

struct SMB_istream;

struct SMB_detectrom_result_slice {
  usize offset;
  usize size;
};

enum SMB_detectrom_gamevariant {
  GAMEVARIANT_UNKNOWN,
  GAMEVARIANT_SMB1_NTSC,
  GAMEVARIANT_SMB1_PAL,
  GAMEVARIANT_SMB1_FDS,
  GAMEVARIANT_SMB2J,
};

struct SMB_detectrom_result {
  // One of: GAME_UNKNOWN, GAME_SMB1, GAME_SMB2J, ...
  enum SMB_gamekind which_game;

  enum SMB_detectrom_gamevariant game_variant;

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

// Detects the rom from the stream, and sets the results in `result`.
// Returns true if it detected a ROM successfully (including if the ROM is unknown).
// Returns false if there were IO issues detecting the ROM.
SMB_BOOLFUNC bool SMB_detectrom(const struct SMB_istream *stream, struct SMB_detectrom_result *result);

#endif
