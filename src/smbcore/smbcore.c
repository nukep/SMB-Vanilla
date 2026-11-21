// The start of something magical! ✨

#include "areadata.h"
#include "interface.h"
#include "api.h"
#include "consts.h"
#include "detectrom.h"
#include "io.h"


#include <string.h>

void smb1_Reset(void);
void smb1_NMI(void);

bool smb2j_load_file(struct SMB_state *state, int file_id);
void smb2j_Reset(void);
void smb2j_NMI(void);

void smb1_set_world_and_level(u16 world, u8 level);
void smb2j_set_world_and_level(u16 world, u8 level);

struct sprite {
  struct SMB_tile tile;
  bool draw_behind;
};

static inline void transfer_sprite_data(struct sprite sprites[64], const u8 *data) {
  for (int i = 0; i < 64; i++) {
    sprites[i].tile.y = data[i * 4 + 0] + 1;
    sprites[i].tile.tileidx = data[i * 4 + 1];
    u8 attr = data[i * 4 + 2];
    sprites[i].tile.x = data[i * 4 + 3];

    sprites[i].tile.paletteidx = (attr & 0x03) + 4;
    sprites[i].tile.flip_horz = (attr & 0x40) != 0;
    sprites[i].tile.flip_vert = (attr & 0x80) != 0;

    sprites[i].draw_behind = (attr & 0x20) != 0;
  }
}

static void draw_graphics(const struct sprite sprites[64]);

#ifdef THREAD_LOCAL_SMBSTATE
thread_local struct SMB_state *SMB_STATE;
#else
struct SMB_state *SMB_STATE;
#endif

#define LOADx(x, name, addr, sz) \
  romdata->consts.name.data = (romdata->loaded_rom_buffer + offset##x + ((addr) - org##x)); \
  romdata->consts.name.size = sz;

#define LOAD1(name, addr, sz) LOADx(1, name, addr, sz)
#define LOAD2(name, addr, sz) LOADx(2, name, addr, sz)
#define LOAD3(name, addr, sz) LOADx(3, name, addr, sz)
#define LOAD4(name, addr, sz) LOADx(4, name, addr, sz)


static void load_smb1_consts(struct SMB_romdata *romdata) {
  memset(&romdata->consts, 0, sizeof(romdata->consts));

  const usize EndOfCastleMusicEnvData_IntendedLength = 4;
  const usize AreaMusicEnvData_IntendedLength = 8;
  const usize WaterEventMusicEnvData_IntendedLength = 40;

  const usize offset1 = romdata->smb1_prg0_offset;
  const usize offset2 = romdata->smb1_prg1_offset;

  romdata->consts.rom = romdata->loaded_rom_buffer;

  romdata->consts.offset1 = offset1;
  romdata->consts.offset2 = offset2;

  if (romdata->fds) {
    const usize org1 = 0x6000;
    const usize org2 = 0xA000;

    romdata->consts.org1 = org1;
    romdata->consts.org2 = org2;

    LOAD1(VRAM_AddrTable_Low,               0x605f, 19);
    LOAD1(VRAM_AddrTable_High,              0x6072, 19);
    LOAD1(DemoActionData,                   0x6346, 21);
    LOAD1(DemoTimingData,                   0x635B, 22);
    LOAD1(WarpZoneNumbers,                  0x67F8, 12);
    LOAD1(HalfwayPageNybbles,               0x71C7, 16);
    LOAD1(StaircaseHeightData,              0x7AAF, 9);
    LOAD1(StaircaseRowData,                 0x7AB8, 9);
    LOAD1(AreaDataOfsLoopback,              0x7C00, 11);
    LOAD1(WorldAddrOffsets,                 0x7CBC, 8);
    LOAD1(AreaAddrOffsets,                  0x7CC4, 0x24);
    LOAD1(EnemyAddrHOffsets,                0x7CE8, 4);
    LOAD1(EnemyDataAddrLow,                 0x7CEC, 34);
    LOAD1(EnemyDataAddrHigh,                0x7D0E, 34);
    LOAD1(AreaDataHOffsets,                 0x7D30, 4);
    LOAD1(AreaDataAddrLow,                  0x7D34, 34);
    LOAD1(AreaDataAddrHigh,                 0x7D56, 34);
    LOAD1(Hidden1UpCoinAmts,                0x92CA, 8);

    LOAD2(LoopCmdWorldNumber,               0xA073, 11);
    LOAD2(LoopCmdPageNumber,                0xA07E, 11);
    LOAD2(LoopCmdYPosition,                 0xA089, 11);
    LOAD2(BowserIdentities,                 0xB73B, 8);
    LOAD2(EnemyGraphicsTable,               0xC742, 258);
    LOAD2(MusicHeaderData,                  0xD90D, 0xD9B8 - 0xD90D);
    LOAD2(MusicLengthLookupTbl,             0xDF66, 48);
    LOAD2(EndOfCastleMusicEnvData,          0xDF96, EndOfCastleMusicEnvData_IntendedLength+1);
    LOAD2(AreaMusicEnvData,                 0xDF9A, AreaMusicEnvData_IntendedLength+1);
    LOAD2(WaterEventMusEnvData,             0xDFA2, WaterEventMusicEnvData_IntendedLength+1);
  } else {
    const usize org1 = 0x8000;
    const usize org2 = 0xC000;

    romdata->consts.org1 = org1;
    romdata->consts.org2 = org2;

    LOAD1(VRAM_AddrTable_Low,               0x805A, 19);
    LOAD1(VRAM_AddrTable_High,              0x806D, 19);
    LOAD1(DemoActionData,                   0x8340, 21);
    LOAD1(DemoTimingData,                   0x8355, 22);
    LOAD1(WarpZoneNumbers,                  0x87F2, 12);
    LOAD1(HalfwayPageNybbles,               0x91BD, 16);
    LOAD1(StaircaseHeightData,              0x9AA5, 9);
    LOAD1(StaircaseRowData,                 0x9AAE, 9);
    LOAD1(AreaDataOfsLoopback,              0x9BF8, 11);
    LOAD1(WorldAddrOffsets,                 0x9CB4, 8);
    LOAD1(AreaAddrOffsets,                  0x9CBC, 0x24);
    LOAD1(EnemyAddrHOffsets,                0x9CE0, 4);
    LOAD1(EnemyDataAddrLow,                 0x9CE4, 34);
    LOAD1(EnemyDataAddrHigh,                0x9D06, 34);
    LOAD1(AreaDataHOffsets,                 0x9D28, 4);
    LOAD1(AreaDataAddrLow,                  0x9D2C, 34);
    LOAD1(AreaDataAddrHigh,                 0x9D4E, 34);
    LOAD1(Hidden1UpCoinAmts,                0xB2C2, 8);

    LOAD2(LoopCmdWorldNumber,               0xC06B, 11);
    LOAD2(LoopCmdPageNumber,                0xC076, 11);
    LOAD2(LoopCmdYPosition,                 0xC081, 11);
    LOAD2(BowserIdentities,                 0xD736, 8);
    LOAD2(EnemyGraphicsTable,               0xE73E, 258);
    LOAD2(MusicHeaderData,                  0xF90D, 0xF9B8 - 0xF90D);
    LOAD2(MusicLengthLookupTbl,             0xFF66, 48);
    LOAD2(EndOfCastleMusicEnvData,          0xFF96, EndOfCastleMusicEnvData_IntendedLength+1);
    LOAD2(AreaMusicEnvData,                 0xFF9A, AreaMusicEnvData_IntendedLength+1);
    LOAD2(WaterEventMusEnvData,             0xFFA2, WaterEventMusicEnvData_IntendedLength+1);
  }

  // The SMB1 title screen data is from CHRROM. Load from that.

  romdata->consts.Smb1TitleScreenGfxData.size = 0x13a;
  romdata->consts.Smb1TitleScreenGfxData.data = &romdata->loaded_rom_buffer[romdata->smb1_chr_offset + 0x1ec0];
}

static void load_smb2j_consts(struct SMB_romdata *romdata) {
  memset(&romdata->consts, 0, sizeof(romdata->consts));

  const usize EndOfCastleMusicEnvData_IntendedLength = 4;
  const usize AreaMusicEnvData_IntendedLength = 8;
  const usize WaterEventMusicEnvData_IntendedLength = 40;

  const usize offset1 = romdata->smb2j_main_offset;
  const usize offset2 = romdata->smb2j_data2_offset;
  const usize offset3 = romdata->smb2j_data3_offset;
  const usize offset4 = romdata->smb2j_data4_offset;

  const usize org1 = 0x6000;
  const usize org2 = 0xc470;
  const usize org3 = 0xc5d0;
  const usize org4 = 0xc2b4;

  romdata->consts.rom = romdata->loaded_rom_buffer;

  romdata->consts.offset1 = offset1;
  romdata->consts.offset2 = offset2;
  romdata->consts.offset3 = offset3;
  romdata->consts.offset4 = offset4;
  romdata->consts.org1 = org1;
  romdata->consts.org2 = org2;
  romdata->consts.org3 = org3;
  romdata->consts.org4 = org4;

  LOAD1(ThankYouMessage,                  0x6C3D, 20);
  LOAD1(MenuCursorTemplate,               0xC511, 7);
  LOAD1(TitleScreenGfxData,               0xC62B, 357);
  LOAD3(ThankYouMessageFinal,             0xC893, 24);
  LOAD3(HurrahMsg,                        0xC8D7, 20);

  LOAD1(VRAM_AddrTable,                   0x6060, 62);

  LOAD1(WarpZoneNumbers,                  0x670C, 11);

  LOAD1(HalfwayPageNybbles,               0x6FFD, 18);
  LOAD1(StaircaseHeightData,              0x78EC, 9);
  LOAD1(StaircaseRowData,                 0x78F5, 9);

  LOAD1(LoopCmdWorldNumber,               0x8C47, 12);
  LOAD1(LoopCmdPageNumber,                0x8C53, 12);
  LOAD1(LoopCmdYPosition,                 0x8C5F, 12);
  LOAD1(MultiLoopCount,                   0x8C6B, 12);

  LOAD1(BowserIdentities,                 0xA376, 9);

  LOAD1(EnemyGraphicsTable,               0xB3ED, 258);

  // These differ between SM2MAIN and SM2DATA4
  // TODO - these lengths are likely the maximums of both w1-4 and w5-8. check them.
  LOAD1(WorldAddrOffsets,                 0xC357, 9);
  LOAD1(AreaAddrOffsets,                  0xC360, 0x28);
  LOAD1(EnemyAddrHOffsets,                0xC394, 4);
  LOAD1(EnemyDataAddrs,                   0xC398, 104);
  LOAD1(AreaDataHOffsets,                 0xC400, 4);
  LOAD1(AreaDataAddrs,                    0xC404, 106);

  LOAD4(WorldAddrOffsets_wAtoD,           0xC357, 9);
  LOAD4(AreaAddrOffsets_wAtoD,            0xC360, 0x28);
  LOAD4(EnemyAddrHOffsets_wAtoD,          0xC372, 4);
  LOAD4(EnemyDataAddrs_wAtoD,             0xC376, 42);
  LOAD4(AreaDataHOffsets_wAtoD,           0xC3A0, 4);
  LOAD4(AreaDataAddrs_wAtoD,              0xC3A4, 42);

  LOAD4(AtoDHalfwayPages,                 0xC3CE, 8);

  LOAD1(AreaDataOfsLoopback,              0xC388, 12);
  LOAD1(MenuCursorTiles,                  0xC518, 3);
  LOAD1(DemoActionData,                   0xC530, 17);
  LOAD1(DemoTimingData,                   0xC541, 18);
  LOAD1(PlayerNameMario,                  0xC5EB, 5);
  LOAD1(PlayerNameLuigi,                  0xC5F0, 5);

  LOAD1(MusicHeaderData,                  0xD949, 0xD9EF - 0xD949);

  LOAD1(MusicLengthLookupTbl,             0xDF66, 48);

  LOAD1(EndOfCastleMusicEnvData,          0xDF96, EndOfCastleMusicEnvData_IntendedLength+1);
  LOAD1(AreaMusicEnvData,                 0xDF9A, AreaMusicEnvData_IntendedLength+1);
  LOAD1(WaterEventMusEnvData,             0xDFA2, WaterEventMusicEnvData_IntendedLength+1);

  LOAD3(EndPlayerName_Mario,              0xC84E, 5);
  LOAD3(EndPlayerName_Luigi,              0xC853, 5);
  LOAD3(ModTableData,                     0xCF86, 32);
  LOAD3(MusicHeaderData_smb2jalt,         0xCFFA, 59);
  LOAD3(VictoryMusEnvData,                0xD23C, 17);
  LOAD3(WaveformEntries,                  0xD24C, 18);
  LOAD3(AltSound_MusicLengthLookupTbl,    0xD28F, 16);
}

#undef LOADx
#undef LOAD1
#undef LOAD2
#undef LOAD3
#undef LOAD4

const u8* SMB_state_rom_ptr(struct SMB_state *state, u16 addr, u8 filenum) {
  // TODO - holy crap, this is terrible.
  // Thankfully, this is temporary.

  struct SMB_consts *consts = state->opts.consts;

  if (!consts) {
    return nullptr;
  }

  expect(consts->rom);

  if (state->opts.which_game == GAME_SMB1) {
    if (addr >= consts->org2 && addr < consts->org2 + 0x4000) {
      return &consts->rom[addr - consts->org2 + consts->offset2];
    }

    if (addr >= consts->org1 && addr < consts->org1 + 0x4000) {
      return &consts->rom[addr - consts->org1 + consts->offset1];
    }
  } else if (state->opts.which_game == GAME_SMB2J) {
    /* File address ranges, and diagram:
     *
     * SM2MAIN  [6000,e000)
     * SM2DATA2 [c470,d29f)
     * SM2DATA3 [c5d0,d29f)
     * SM2DATA4 [c2b4,d200)
     * SM2SAVE  [d29f,d2a0)   (1 byte)
     *
     * [ SM2MAIN                        )
     *             [ SM2DATA2     )
     *                 [ SM2DATA3 )
     *          [ SM2DATA4   )
     *                            [S)
     *
     * Note: S is SM2SAVE
     */

    if (filenum == 0) {
      // SM2MAIN only

      return &consts->rom[addr - consts->org1 + consts->offset1];
    }

    if (filenum == 1) {
      // SM2MAIN + SM2DATA2

      if (addr >= 0xc470 && addr < 0xd29f) {
        // SM2DATA2
        return &consts->rom[addr - consts->org2 + consts->offset2];
      }

      // SM2MAIN
      return &consts->rom[addr - consts->org1 + consts->offset1];
    }

    if (filenum == 2) {
      // SM2MAIN + SM2DATA3
      // We don't know if SM2DATA2 or SM2DATA4 was loaded before SM2DATA3,
      // so there's an ambiguity in [c2b4, c5d0)
      expect(!(addr >= 0xc2b4 && addr < 0xc5d0));

      if (addr >= 0xc5d0 && addr < 0xd29f) {
        // SM2DATA3
        return &consts->rom[addr - consts->org3 + consts->offset3];
      }

      // SM2MAIN
      return &consts->rom[addr - consts->org1 + consts->offset1];
    }

    if (filenum == 3) {
      if (addr >= 0xc2b4 && addr < 0xd200) {
        // SM2DATA4
        return &consts->rom[addr - consts->org4 + consts->offset4];
      }

      // SM2MAIN
      return &consts->rom[addr - consts->org1 + consts->offset1];
    }

  }

  trace_tmp("invalid rom_ptr: %02X:%04X", filenum, addr);

  return nullptr;
}

bool SMB_state_load_area_from_areapointer(struct SMB_state *state, struct SMB_area *dest, u16 world, u8 area, u8 area_pointer) {
  SMB_STATE = state;

  bool smb1 = state->opts.which_game == GAME_SMB1;
  bool smb2j = state->opts.which_game == GAME_SMB2J;
  bool smb2j_hardworlds = smb2j && world >= 0x100;

  if (!smb1 && !smb2j) {
    return false;
  }

  const u8 area_type = (area_pointer & 0x60) >> 5;
  const u8 loffset = area_pointer & 0x1f;

  u8 lo, hi;

  if (smb1) {
    const u8 off = CONSTDATA(EnemyAddrHOffsets, area_type) + loffset;
    lo = CONSTDATA(EnemyDataAddrLow, off);
    hi = CONSTDATA(EnemyDataAddrHigh, off);
  } else {
    if (!smb2j_hardworlds) {
      const u8 off = (CONSTDATA(EnemyAddrHOffsets, area_type) + loffset) * 2;
      lo = CONSTDATA(EnemyDataAddrs, off);
      hi = CONSTDATA(EnemyDataAddrs, off + 1);
    } else {
      const u8 off = (CONSTDATA(EnemyAddrHOffsets_wAtoD, area_type) + loffset) * 2;
      lo = CONSTDATA(EnemyDataAddrs_wAtoD, off);
      hi = CONSTDATA(EnemyDataAddrs_wAtoD, off + 1);
    }
  }

  const u16 enemy_data_addr = (hi << 8) | lo;

  if (smb1) {
    const u8 off = CONSTDATA(AreaDataHOffsets, area_type) + loffset;
    lo = CONSTDATA(AreaDataAddrLow, off);
    hi = CONSTDATA(AreaDataAddrHigh, off);
  } else {
    if (!smb2j_hardworlds) {
      const u8 off = (CONSTDATA(AreaDataHOffsets, area_type) + loffset) * 2;
      lo = CONSTDATA(AreaDataAddrs, off);
      hi = CONSTDATA(AreaDataAddrs, off + 1);
    } else {
      const u8 off = (CONSTDATA(AreaDataHOffsets_wAtoD, area_type) + loffset) * 2;
      lo = CONSTDATA(AreaDataAddrs_wAtoD, off);
      hi = CONSTDATA(AreaDataAddrs_wAtoD, off + 1);
    }
  }

  u8 filenum = 0;
  if (smb2j) {
    if (smb2j_hardworlds) {
      // Hard worlds
      filenum = 3;
    } else if (world == 8) {
      // Fantasy Word 9
      filenum = 2;
    } else if (world >= 4) {
      // Worlds 4-8
      filenum = 1;
    }
  }

  const u16 area_data_addr = (hi << 8) | lo;

  // TODO - user areatype_deserialize
  dest->area_type = area_type;
  dest->area_pointer = area_pointer;
  dest->area_loffset = loffset;
  dest->intermission = area_pointer == 0x29;
  dest->area_data = rom_ptr(area_data_addr, filenum);
  dest->enemy_data = rom_ptr(enemy_data_addr, filenum);

  dest->num_objects = 0;
  dest->objects = nullptr;

  parse_areadata(dest, dest->area_data);

  return true;
}

SMB_BOOLFUNC bool SMB_state_load_area(struct SMB_state *state, struct SMB_area *dest, u16 world_number, u8 area_number) {
  // SMB2J hard worlds start at 0x100 (for this port)

  SMB_STATE = state;

  bool smb1 = state->opts.which_game == GAME_SMB1;
  bool smb2j = state->opts.which_game == GAME_SMB2J;
  bool smb2j_hardworlds = smb2j && world_number >= 0x100;

  if (!smb1 && !smb2j) {
    return false;
  }

  u8 area_pointer;

  if (!smb2j_hardworlds) {
    area_pointer = CONSTDATA(AreaAddrOffsets, (u8)(CONSTDATA(WorldAddrOffsets, world_number) + area_number));
  } else {
    area_pointer = CONSTDATA(AreaAddrOffsets_wAtoD, (u8)(CONSTDATA(WorldAddrOffsets_wAtoD, world_number - 0x100) + area_number));
  }

  return SMB_state_load_area_from_areapointer(state, dest, world_number, area_number, area_pointer);
}

SMB_BOOLFUNC bool SMB_state_load_music_pattern(struct SMB_state *state, struct SMB_music_pattern *dest, u8 pattern_number) {
  return true;
}



static bool load_smb1(struct SMB_state *state) {
  // if (!romdata_read(romdata, romdata->smb1_chr_offset, state->chrrom, 0x2000)) { return false; }
  //
  // update_pattern_tables(state);
  return true;
}


bool smb2j_load_file(struct SMB_state *state, const int file_id) {
  if (file_id == SMB2J_FILE_SAVE) {
    // treat the save byte specially

    state->vars.GamesBeatenCount = smb2j_load_games_beaten();

    return true;
  }

  return true;
}

bool load_smb2j(struct SMB_state *state) {
  state->vars.PhysicsInstructionOpcode = 0x0e;
  state->vars.PiranhaPlantCompareOperand = 0x21;

  // Load these automatically
  smb2j_load_file(state, SMB2J_FILE_CHAR1);
  smb2j_load_file(state, SMB2J_FILE_MAIN);
  smb2j_load_file(state, SMB2J_FILE_SAVE);

  return true;
}

usize SMB_romdata_sizeof(void) { return sizeof(struct SMB_romdata); }

struct istream_file_obj {
  FILE *file;
  usize size;
};

static bool file_istream_read(void *userdata, usize offset, u8 *buf, usize size) {
  struct istream_file_obj *obj = userdata;
  FILE *f = obj->file;
  fseek(f, (long)offset, SEEK_SET);
  return fread(buf, size, 1, f) == 1;
}

static usize file_istream_size(void *userdata) {
  struct istream_file_obj *obj = userdata;
  return obj->size;
}

static void file_istream_destroy(void *userdata) {
  struct istream_file_obj *obj = userdata;
  FILE *f = obj->file;
  fclose(f);
  free(obj);
}

const struct SMB_istream_class FILE_ISTREAM = {
  .read = file_istream_read,
  .size = file_istream_size,
  .destroy = file_istream_destroy,
};

bool SMB_istream_file(struct SMB_istream *stream, const char *path) {
  FILE *f = nullptr;
  struct istream_file_obj *obj = nullptr;

  f = fopen(path, "rb");

  if (!f) {
    goto error;
  }

  // Get current cursor
  long prev = ftell(f);

  if (prev < 0) { goto error; }

  // Get length by seeking to end
  if (fseek(f, 0L, SEEK_END) < 0) { goto error; }

  long len = ftell(f);

  if (len < 0) { goto error; }

  // Resume to previous cursor
  if (fseek(f, prev, SEEK_SET) < 0) { goto error; }

  obj = malloc(sizeof(struct istream_file_obj));

  if (!obj) { goto error; }

  obj->file = f;
  obj->size = (usize)len;

  stream->stream_class = &FILE_ISTREAM;
  stream->stream_userdata = obj;

  return true;

error:
  if (obj) {
    free(obj);
  }

  if (f) {
    fclose(f);
  }

  return false;
}

bool SMB_romdata_init_from_file(struct SMB_romdata *romdata, const char *path) {
  struct SMB_istream stream;

  if (!SMB_istream_file(&stream, path)) {
    return false;
  }

  return SMB_romdata_init_from_stream(romdata, &stream);
}

struct istream_buffer_obj {
  const u8 *data;
  usize size;
};

static bool buffer_istream_read(void *userdata, usize offset, u8 *buf, usize size) {
  struct istream_buffer_obj *obj = userdata;

  usize remaining = obj->size - offset;

  if (remaining < size) {
    // Error. Reading would go past the buffer size
    return false;
  }

  memcpy(buf, obj->data + offset, size);

  return true;
}

static usize buffer_istream_size(void *userdata) {
  struct istream_buffer_obj *obj = userdata;

  return obj->size;
}

static void buffer_istream_destroy(void *userdata) {
  struct istream_buffer_obj *obj = userdata;
  free(obj);
}

const struct SMB_istream_class BUFFER_ISTREAM = {
  .read = buffer_istream_read,
  .size = buffer_istream_size,
  .destroy = buffer_istream_destroy,
};

bool SMB_istream_buffer(struct SMB_istream *stream, const u8 *buf, usize size) {
  struct istream_buffer_obj *obj = malloc(sizeof(struct istream_buffer_obj));

  if (!obj) {
    return false;
  }

  obj->data = buf;
  obj->size = size;

  stream->stream_class = &BUFFER_ISTREAM;
  stream->stream_userdata = obj;

  return true;
}

bool SMB_romdata_init_from_buffer(struct SMB_romdata *romdata, const u8 *buf, usize size) {
  struct SMB_istream stream;

  if (!SMB_istream_buffer(&stream, buf, size)) {
    return false;
  }

  return SMB_romdata_init_from_stream(romdata, &stream);
}


bool SMB_romdata_init_from_stream(struct SMB_romdata *romdata, const struct SMB_istream *stream) {
  memset(romdata, 0, sizeof(struct SMB_romdata));

  romdata->stream = *stream;

  struct SMB_detectrom_result result;

  if (!SMB_detectrom(stream, &result)) {
    SMB_romdata_deinit(romdata);
    return false;
  }

  if (result.game_variant == GAMEVARIANT_UNKNOWN) {
    SMB_romdata_deinit(romdata);
    return false;
  }

  if (result.game_variant == GAMEVARIANT_SMB1_PAL) {
    // PAL is unsupported right now
    SMB_romdata_deinit(romdata);
    return false;
  }

  romdata->which_game = GAME_UNKNOWN;

  switch (result.game_variant) {
  case GAMEVARIANT_SMB1_FDS:
  case GAMEVARIANT_SMB2J:
    romdata->fds = true;
    break;

  default:
    romdata->fds = false;
    break;
  }

  // The sizes are ignored from the result for now.

  if (result.which_game == GAME_SMB1) {
    romdata->which_game = GAME_SMB1;
    romdata->smb1_prg0_offset = result.smb1_prg0.offset;
    romdata->smb1_prg1_offset = result.smb1_prg1.offset;
    romdata->smb1_chr_offset = result.smb1_chr.offset;
  }
  if (result.which_game == GAME_SMB2J) {
    romdata->which_game = GAME_SMB2J;
    romdata->smb2j_char1_offset = result.smb2j_char1.offset;
    romdata->smb2j_char2_offset = result.smb2j_char2.offset;
    romdata->smb2j_main_offset  = result.smb2j_main.offset;
    romdata->smb2j_data2_offset = result.smb2j_data2.offset;
    romdata->smb2j_data3_offset = result.smb2j_data3.offset;
    romdata->smb2j_data4_offset = result.smb2j_data4.offset;
  }

  return true;
}

enum SMB_gamekind SMB_romdata_which_game(struct SMB_romdata *romdata) {
  return romdata->which_game;
}

struct SMB_consts *SMB_romdata_get_consts(struct SMB_romdata *romdata) {
  // Lazy-load the ROM contents

  if (!romdata->loaded_rom_buffer) {
    if (romdata->which_game == GAME_UNKNOWN) {
      return nullptr;
    }

    // Read the entire ROM into memory

    usize size = SMB_istream_size(&romdata->stream);

    u8 *buf = malloc(size);

    if (!buf) {
      return nullptr;
    }

    if (!SMB_istream_read(&romdata->stream, 0, buf, size)) {
      free(buf);
      return nullptr;
    }

    romdata->loaded_rom_buffer = buf;

    switch (romdata->which_game) {
    case GAME_SMB1:
      load_smb1_consts(romdata);
      break;

    case GAME_SMB2J:
      load_smb2j_consts(romdata);
      break;

    case GAME_UNKNOWN:
      // Handled earlier
      unreachable();
    }

  }

  return &romdata->consts;
}

// Decode from the NES 2bpp format to a sparser-but-easier-to-understand 8bpp format
static void decode_chrrom_patterns(struct SMB_pattern *patterns, const u8 *chrrom, usize num_patterns) {
  for (usize tileidx = 0; tileidx < num_patterns; tileidx++) {
    struct SMB_pattern *t = patterns + tileidx;
    const u8 *buf = chrrom + tileidx * 0x10;
    for (int i = 0; i < 8; i++) {
      for (int j = 0; j < 8; j++) {
        const u8 hibit = (buf[i + 8] >> (7 - j)) & 1;
        const u8 lobit = (buf[i + 0] >> (7 - j)) & 1;
        t->pixel[i][j] = (hibit << 1) | lobit;
      }
    }
  }
}

const struct SMB_patternlist * SMB_romdata_get_patternlist(struct SMB_romdata *romdata) {
  static const struct SMB_patternlist empty = {
    .num_patterns = 0,
    .patterns = nullptr
  };

  // Lazy-load the patterns, cache it and return the result

  if (romdata->loaded_patterns) {
    return romdata->loaded_patterns;
  }

  struct SMB_patternlist *p = malloc(sizeof(struct SMB_patternlist));

  u8 *buf = malloc(0x100 * 16);
  struct SMB_pattern *patterns = nullptr;

  if (!buf) { goto error; }

  if (romdata->which_game == GAME_SMB1) {
    const usize num_patterns = 0x200;
    patterns = malloc(sizeof(struct SMB_pattern) * num_patterns);

    if (!patterns) { goto error; }

    if (!SMB_istream_read(&romdata->stream, romdata->smb1_chr_offset + 0x000 * 16, buf, 0x100 * 16)) { goto error; }
    decode_chrrom_patterns(patterns + 0x000, buf, 0x100);

    if (!SMB_istream_read(&romdata->stream, romdata->smb1_chr_offset + 0x100 * 16, buf, 0x100 * 16)) { goto error; }
    decode_chrrom_patterns(patterns + 0x100, buf, 0x100);

    p->num_patterns = num_patterns;
    p->patterns = patterns;
  } else {
    // Plus 4, for the princess at the end
    const usize num_patterns = 0x204;
    patterns = malloc(sizeof(struct SMB_pattern) * num_patterns);

    if (!patterns) { goto error; }

    if (!SMB_istream_read(&romdata->stream, romdata->smb2j_char1_offset + 0x0000, buf, 0x100 * 16)) { goto error; }
    decode_chrrom_patterns(patterns + 0x000, buf, 0x100);

    if (!SMB_istream_read(&romdata->stream, romdata->smb2j_char1_offset + 0x1000, buf, 0x100 * 16)) { goto error; }
    decode_chrrom_patterns(patterns + 0x100, buf, 0x100);

    if (!SMB_istream_read(&romdata->stream, romdata->smb2j_char2_offset, buf, 0x4 * 16)) { goto error; }
    decode_chrrom_patterns(patterns + 0x200, buf, 0x4);

    p->num_patterns = num_patterns;
    p->patterns = patterns;
  }

  free(buf);

  romdata->loaded_patterns = p;
  return p;

error:
  if (patterns) {
    free(patterns);
  }

  if (buf) {
    free(buf);
  }

  return &empty;
}

void SMB_romdata_deinit(struct SMB_romdata *romdata) {
  if (romdata->loaded_patterns) {
    // Explicitly casting to non-const, just to free it
    free((struct SMB_pattern*)romdata->loaded_patterns->patterns);

    free(romdata->loaded_patterns);
  }

  if (romdata->loaded_rom_buffer) {
    free(romdata->loaded_rom_buffer);
    romdata->loaded_rom_buffer = nullptr;
  }

  if (romdata->stream.stream_class) {
    SMB_istream_destroy(&romdata->stream);
  }
}

usize SMB_state_sizeof(void) { return sizeof(struct SMB_state); }

bool SMB_state_init(struct SMB_state *state) {
  SMB_STATE = state;

  memset(state, 0, sizeof(struct SMB_state));

  state->started = false;
  state->start_on_world = 1;
  state->start_on_level = 1;

  for (int i = 0; i < 6; i++) {
    state->vars.Actors[i].self_idx = i;
  }

  // Supports the quirk in GetMiscBoundBox()
  for (int i = 0; i < 9; i++) {
    state->vars.Miscs[i].self_idx = i;
  }

  return true;
}

void SMB_state_deinit(struct SMB_state *state) {
  // do nothing
}

struct SMB_state_options * SMB_state_get_opts(struct SMB_state *state) {
  return &state->opts;
}

void SMB_start_on_level(struct SMB_state *state, u8 world, u8 level) {
  state->start_on_world = world;
  state->start_on_level = level;
}

enum SMB_gamekind SMB_which_game(const struct SMB_state *state) { return state->opts.which_game; }

u8 *SMB_ppuram(struct SMB_state *state) { return state->ppuram; }

struct SMB_vars *SMB_get_vars(struct SMB_state *state) { return &state->vars; }

void SMB_state_set_buttons(struct SMB_state *state, const struct SMB_buttons *buttons) {
  state->buttons = *buttons;
}

bool SMB_tick(struct SMB_state *state) {
  // Set a global variable while it's being ticked
  SMB_STATE = state;

  struct sprite sprites[64];

  if (!state->started) {
    if (state->opts.which_game == GAME_SMB1) {
      if (!load_smb1(state)) {
        return false;
      }
    } else if (state->opts.which_game == GAME_SMB2J) {
      if (!load_smb2j(state)) {
        return false;
      }
    } else {
      return false;
    }

    state->started = true;
  }

  if (state->opts.which_game == GAME_SMB1) {
    if (!state->reset_occurred) {
      smb1_Reset();
    }

    // The NES wrote to OAM registers to initiate copying sprites
    // $2003 = 0
    // $4014 = 2
    transfer_sprite_data(&sprites[0], &state->vars.Sprite_Data[0]);
    smb1_NMI();

    if (!state->reset_occurred) {
      smb1_set_world_and_level(state->start_on_world - 1, state->start_on_level - 1);
      state->reset_occurred = true;
    }
  }

  if (state->opts.which_game == GAME_SMB2J) {
    if (!state->reset_occurred) {
      smb2j_Reset();
    }

    // The NES wrote to OAM registers to initiate copying sprites
    // $2003 = 0
    // $4014 = 2
    transfer_sprite_data(&sprites[0], &state->vars.Sprite_Data[0]);

    // Workaround: replace door sprites with princess tile patterns when the ending is loaded
    // This should be moved in the sprite drawing logic in the game once the Sprite_Data variable is dropped

    if (state->vars.Sm2Data3Loaded) {
      for (int i = 0; i < 64; i++) {
        const u8 idx = sprites[i].tile.tileidx;

        if (idx >= 0x76 && idx <= 0x79) {
          sprites[i].tile.tileidx = idx - 0x76 + 0x200;
        }
      }
    }

    smb2j_NMI();

    if (!state->reset_occurred) {
      smb2j_set_world_and_level(state->start_on_world - 1, state->start_on_level - 1);
      state->reset_occurred = true;
    }
  }

  draw_graphics(&sprites[0]);

  return true;
}

static inline void draw_nametable_tile(int x, int y, u16 ppu_offset, int tilex,
                                       int tiley) {
  int j = tilex;
  int i = tiley;
  int off = i * 32 + j;
  u32 tileidx = PPURAM(ppu_offset + off) + 0x100;
  // Find which part of the pallete to use
  // Look it up in the attribute table

  u8 a = PPURAM(ppu_offset + 0x03c0 + (i / 4) * 8 + (j / 4));
  a >>= ((j / 2) % 2) * 2;
  a >>= ((i / 2) % 2) * 4;
  a &= 0x03;
  int paletteidx = a;

  struct SMB_tile tile;
  tile.x = x;
  tile.y = y;
  tile.tileidx = tileidx;
  tile.paletteidx = paletteidx;
  tile.flip_horz = false;
  tile.flip_vert = false;

  draw_tile(&tile);
}

static inline void draw_nametable_rect(int x, int y, u16 ppu_offset, int fromx,
                                       int fromy, int tox, int toy) {
  for (int i = fromy; i < toy; i++) {
    for (int j = fromx; j < tox; j++) {
      draw_nametable_tile(x + (j - fromx) * 8, y + (i - fromy) * 8, ppu_offset, j, i);
    }
  }
}

void draw_graphics(const struct sprite sprites[64]) {
  // The palette can change even if the screen is off (the background color, namely)
  update_palette();

  if (!PPU_STATE.screen_on) {
    return;
  }
  if (!can_draw_tile()) {
    return;
  }

  for (int spriteidx = 64-1; spriteidx >= 0; spriteidx--) {
    if (sprites[spriteidx].draw_behind) {
      draw_tile(&sprites[spriteidx].tile);
    }
  }

  const u16 scroll_x = PPU_STATE.scroll_x;

  // Status bar
  draw_nametable_rect(0, 0, 0x2000, 0, 0, 32, 4);

  int scroll_off = -(scroll_x % 256);
  int scroll_nametable = scroll_x / 256;

  if (scroll_nametable == 0) {
    draw_nametable_rect(scroll_off, 32, 0x2000, 0, 4, 32, 30);
    draw_nametable_rect(256 + scroll_off, 32, 0x2400, 0, 4, 32, 30);
  } else {
    draw_nametable_rect(scroll_off, 32, 0x2400, 0, 4, 32, 30);
    draw_nametable_rect(256 + scroll_off, 32, 0x2000, 0, 4, 32, 30);
  }

  for (int spriteidx = 64-1; spriteidx >= 0; spriteidx--) {
    if (!sprites[spriteidx].draw_behind) {
      draw_tile(&sprites[spriteidx].tile);
    }
  }
}
