#include "detectrom.h"
#include "interface.h"
#include "io.h"

#include <string.h>


bool SMB_detectrom(const struct SMB_istream *stream, struct SMB_detectrom_result *result) {
  // We use landmarks in the ROM to detect which variant of the game it is.
  // That is, find specific byte patterns at specific locations.
  //
  // Hashes/checksums are not used because
  // 1) It requires picking and bundling an algorithm,
  // 2) ROM dumps are not always identical to each other, e.g. SM2SAVE in SMB2J could have any "games beaten" counter, depending on the disk's prior usage, and
  // 3) It's less flexibile for modded ROMs


#define LANDMARK(name, addr, ...) bool name; \
  { \
    static const u8 cmp[] = { __VA_ARGS__ }; \
    _Static_assert(sizeof(cmp) <= sizeof(tmpbuf), "Landmark must fit in tmpbuf"); \
    if (!SMB_istream_read(stream, addr + contents_offset, tmpbuf, sizeof(cmp))) { \
      return false; \
    } \
    name = memcmp(&tmpbuf[0], &cmp[0], sizeof(cmp)) == 0; \
  }

#define SET_SLICE(name, off, sz) \
  result->name.offset = off + contents_offset; \
  result->name.size = sz;


  // Temporary buffer for comparing the header and landmarks in the ROM
  u8 tmpbuf[16];

  usize contents_offset = 0;

  memset(result, 0, sizeof(struct SMB_detectrom_result));

  result->which_game = GAME_UNKNOWN;

  const usize raw_size = SMB_istream_size(stream);

  if (raw_size < 0xa000) {
    // Definitely not a valid ROM, because it's smaller than the combined PRG and CHR for any game
    // Return true, because it was successful in identifying "unknown"
    return true;
  }

  LANDMARK(has_ines_header, 0x0000, 'N', 'E', 'S', 0x1A);
  LANDMARK(has_fds_header,  0x0000, 'F', 'D', 'S', 0x1A);

  // If a header is present, offset all contents.
  // Affects future LANDMARK and SET_SLICE uses.
  if (has_ines_header || has_fds_header) {
    contents_offset = 0x10;
  }

  // Interrupt vectors. Present in both SMB1 NES NTSC and PAL.
  LANDMARK(smb1_nes_interrupt_vectors, 0x7ffa,  0x82, 0x80, 0x00, 0x80, 0xf0, 0xff);

  if (smb1_nes_interrupt_vectors) {
    // JMP SoundEngine  ($f2d0 for NTSC, $f2d1 for PAL)
    LANDMARK(smb1_nes_is_ntsc, 0x00e4,  0x20, 0xd0, 0xf2);
    LANDMARK(smb1_nes_is_pal,  0x00e4,  0x20, 0xd1, 0xf2);

    if (!smb1_nes_is_ntsc && !smb1_nes_is_pal) {
      // Unknown
      return true;
    }

    result->which_game = GAME_SMB1;
    result->game_variant = smb1_nes_is_ntsc ? GAMEVARIANT_SMB1_NTSC : GAMEVARIANT_SMB1_PAL;

    SET_SLICE(smb1_prg0, 0x0000, 0x4000);
    SET_SLICE(smb1_prg1, 0x4000, 0x4000);
    SET_SLICE(smb1_chr, 0x8000, 0x2000);

    return true;
  } else {
    // Not SMB1 NES
    // Probably FDS

    // The FDS disk names for SMB1 and SMB2J are "SMA" and "SMB" respectively.
    LANDMARK(sma_name, 0x0010,  0x53, 0x4d, 0x41);
    LANDMARK(smb_name, 0x0010,  0x53, 0x4d, 0x42);

    // FDS and QD (Quick Disk) formats differ slightly. QD includes CRC-16 checksums at the end of each block, and FDS omits them.
    // CRC checksums affect the offsets.
    // We correct to QD offsets by starting at 10 bytes, or 5 times 2 bytes:
    //   1 info block,
    //   1 file count block,
    //   2 for "KYODAKU" file (not named that for SMB1 FDS), and
    //   1 for the header of the current file

    if (sma_name) {
      // SMB1 FDS

      // Check the last PRG file header (PRG A000-DFFF).
      // Tells us if the file is FDS or QD (Quick Disk)

      LANDMARK(last_file_header_fds, 0x614d,  0x03, 0x03, 0x04, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0xA0, 0x00, 0x40, 0x00);
      LANDMARK(last_file_header_qd,  0x615d,  0x03, 0x03, 0x04, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0xA0, 0x00, 0x40, 0x00);

      if (!last_file_header_fds && !last_file_header_qd) {
        // Unknown
        return true;
      }

      const usize crc_size = last_file_header_qd ? 2 : 0;

      result->which_game = GAME_SMB1;
      result->game_variant = GAMEVARIANT_SMB1_FDS;

      SET_SLICE(smb1_chr,  0x013C + 5*crc_size, 0x2000);
      SET_SLICE(smb1_prg0, 0x214D + 7*crc_size, 0x4000);
      SET_SLICE(smb1_prg1, 0x615E + 9*crc_size, 0x4000);

      return true;
    } else if (smb_name) {
      // SMB2J

      // Check the last PRG file header (SM2DATA4, C2B4-D1FF).
      // Tells us if the file is FDS or QD (Quick Disk)

      LANDMARK(last_file_header_fds, 0xbcbe,  0x03, 0x06, 0x40, 0x53, 0x4D, 0x32, 0x44, 0x41, 0x54, 0x41, 0x34, 0xB4, 0xC2, 0x4C, 0x0F, 0x00);
      LANDMARK(last_file_header_qd,  0xbcda,  0x03, 0x06, 0x40, 0x53, 0x4D, 0x32, 0x44, 0x41, 0x54, 0x41, 0x34, 0xB4, 0xC2, 0x4C, 0x0F, 0x00);

      if (!last_file_header_fds && !last_file_header_qd) {
        // Unknown
        return true;
      }

      const usize crc_size = last_file_header_qd ? 2 : 0;

      result->which_game = GAME_SMB2J;
      result->game_variant = GAMEVARIANT_SMB2J;

      SET_SLICE(smb2j_char1, 0x013C + crc_size*5,  0x2000);
      SET_SLICE(smb2j_char2, 0x214D + crc_size*7,  0x0040);
      SET_SLICE(smb2j_main , 0x219E + crc_size*9,  0x8000);
      SET_SLICE(smb2j_data2, 0xA1AF + crc_size*11, 0x0E2F);
      SET_SLICE(smb2j_data3, 0xAFEF + crc_size*13, 0x0CCF);
      SET_SLICE(smb2j_data4, 0xBCCF + crc_size*15, 0x0F4C);

      return true;
    } else {
      // Unknown
      return true;
    }
  }

  // Unknown
  return true;

#undef SET_SLICE
#undef LANDMARK
}

