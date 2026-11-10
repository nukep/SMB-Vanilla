#include "detectrom.h"
#include "interface.h"
#include "io.h"

#include <string.h>


static bool is_fds_verification_at(const struct SMB_istream *stream, usize offset) {
  static char fds_disk_verification[16] = {0x01, '*', 'N', 'I', 'N', 'T', 'E', 'N', 'D', 'O', '-', 'H', 'V', 'C', '*', 0x01};

  u8 headerbuf[16];
  if (!SMB_istream_read(stream, offset, headerbuf, 16)) { return false; }

  bool match = memcmp(headerbuf, fds_disk_verification, 16) == 0;
  return match;
}

bool SMB_detectrom(const struct SMB_istream *stream, struct SMB_detectrom_result *result) {
  u8 headerbuf[16];

  result->which_game = GAME_UNKNOWN;
  result->fds = false;

  if (!SMB_istream_read(stream, 0, headerbuf, 16)) {
    // Couldn't read. The file's probably smaller than this.
    // It was successful in identifying "unknown"
    return true;
  }

  bool has_ines_header = false;
  bool has_fds_header = false;

  if (headerbuf[0] == 'N' && headerbuf[1] == 'E' && headerbuf[2] == 'S' && headerbuf[3] == 0x1A) {
    has_ines_header = true;
  } else if (headerbuf[0] == 'F' && headerbuf[1] == 'D' && headerbuf[2] == 'S' && headerbuf[3] == 0x1A) {
    has_fds_header = true;
  }

  const bool has_header = has_ines_header | has_fds_header;

  // Populate both of these (for now!)
  // One set of results will be unused.
  bool set_smb1 = true;
  bool set_smb2j = true;

#define SET_SLICE(name, off, sz) \
  result->name.offset = off; \
  result->name.size = sz; \
  if (has_header) { result->name.offset += 0x10; }

  // FDS
  SET_SLICE(smb1_prg0, 0x214D, 0x4000);
  SET_SLICE(smb1_prg1, 0x615E, 0x4000);
  SET_SLICE(smb1_chr,  0x013C, 0x2000);
  result->which_game = GAME_SMB1;
  result->fds = true;
  return true;

  if (set_smb1) {
    SET_SLICE(smb1_prg0, 0x0000, 0x4000);
    SET_SLICE(smb1_prg1, 0x4000, 0x4000);
    SET_SLICE(smb1_chr, 0x8000, 0x2000);
  }

  if (set_smb2j) {
    SET_SLICE(smb2j_char1, 0x013C, 0x2000);
    SET_SLICE(smb2j_char2, 0x214D, 0x0040);
    SET_SLICE(smb2j_main , 0x219E, 0x8000);
    SET_SLICE(smb2j_data2, 0xA1AF, 0x0E2F);
    SET_SLICE(smb2j_data3, 0xAFEF, 0x0CCF);
    SET_SLICE(smb2j_data4, 0xBCCF, 0x0F4C);
  }

#undef SET_SLICE

  if (has_ines_header) {
    // Probably SMB1.
    result->which_game = GAME_SMB1;
  } else if (has_fds_header) {
    // Probably SMB2J. Could also be SMB1 on FDS.
    if (!is_fds_verification_at(stream, 0x0010)) {
      return false;
    }
    result->which_game = GAME_SMB2J;
    result->fds = true;
  } else {
    if (!is_fds_verification_at(stream, 0x0000)) {
      return false;
    }
    // Probably SMB2J. Could also be SMB1 on FDS.
    result->which_game = GAME_SMB2J;
    result->fds = true;
  }

  return true;
}

