// The start of something magical! ✨

#include "interface.h"
#include "api.h"
#include "vars_redefs.h"
#include "consts.h"
#include "detectrom.h"


#include <string.h>

void smb1_Reset(void);
void smb1_NMI(void);

bool smb2j_load_file(struct SMB_state *state, int file_id);
void smb2j_Reset(void);
void smb2j_NMI(void);

void smb1_set_world_and_level(u8 world, u8 level);
void smb2j_set_world_and_level(u8 world, u8 level);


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

    sprites[i].tile.extra_type = TILE_TYPE_SPRITE;
    sprites[i].tile.extra_spriteidx = i;

    sprites[i].draw_behind = (attr & 0x20) != 0;
  }
}

static void draw_graphics(const struct sprite sprites[64]);

#ifdef THREAD_LOCAL_SMBSTATE
thread_local struct SMB_state *SMB_STATE;
#else
struct SMB_state *SMB_STATE;
#endif

static bool load_smb1(struct SMB_state *state) {
  struct SMB_assets *assets = state->opts.assets;

  if (!assets_read(assets, assets->smb1_prg_offset, state->rammem + 0x8000, 0x8000)) { return false; }

  if (!assets_read(assets, assets->smb1_chr_offset, state->chrrom, 0x2000)) { return false; }

  state->which_game = GAME_SMB1;
  update_pattern_tables(state);
  return true;
}


bool smb2j_load_file(struct SMB_state *state, const int file_id) {
  // offset, size, org, type
  // {SMB2J_FILE_CHAR1, 0x013C, 0x2000, 0x0000, TYPE_CHRRAM},
  // {SMB2J_FILE_CHAR2, 0x214D, 0x0040, 0x0760, TYPE_CHRRAM},
  if (file_id == SMB2J_FILE_SAVE) {
    // treat the save byte specially

    state->vars.GamesBeatenCount = smb2j_load_games_beaten();

    return true;
  }

  struct SMB_assets *assets = state->opts.assets;

  if (file_id == SMB2J_FILE_CHAR1) {
    const usize size = 0x2000;
    if (!assets_read(assets, assets->smb2j_char1_offset, state->chrrom, size)) {
      return false;
    }
    update_pattern_tables(state);
    return true;
  }

  if (file_id == SMB2J_FILE_CHAR2) {
    // Patch over the existing CHR
    const usize size = 0x40;
    const usize patch_offset = 0x0760;
    if (!assets_read(assets, assets->smb2j_char2_offset, state->chrrom + patch_offset, size)) {
      return false;
    }
    update_pattern_tables(state);
    return true;
  }

#define FILE_ENTRY(id, name, patch_offset, size) \
  if (file_id == id) { \
    if (!assets_read(assets, assets->name, state->rammem + patch_offset, size)) { \
      return false; \
    } \
    return true; \
  }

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

  FILE_ENTRY(SMB2J_FILE_MAIN,  smb2j_main_offset , 0x6000, 0x8000);
  FILE_ENTRY(SMB2J_FILE_DATA2, smb2j_data2_offset, 0xC470, 0x0E2F);
  FILE_ENTRY(SMB2J_FILE_DATA3, smb2j_data3_offset, 0xC5D0, 0x0CCF);
  FILE_ENTRY(SMB2J_FILE_DATA4, smb2j_data4_offset, 0xC2B4, 0x0F4C);

#undef FILE_ENTRY

  // No files matched. Fail.

  return false;
}

bool load_smb2j(struct SMB_state *state) {
  state->which_game = GAME_SMB2J;

  state->vars.PhysicsInstructionOpcode = 0x0e;
  state->vars.PiranhaPlantCompareOperand = 0x21;

  // Load these automatically
  smb2j_load_file(state, SMB2J_FILE_CHAR1);
  smb2j_load_file(state, SMB2J_FILE_MAIN);
  smb2j_load_file(state, SMB2J_FILE_SAVE);
  return true;
}

usize SMB_assets_size(void) { return sizeof(struct SMB_assets); }


static bool file_istream_read(void *userdata, usize offset, u8 *buf, usize size) {
  FILE *f = userdata;
  fseek(f, (long)offset, SEEK_SET);
  return fread(buf, size, 1, f) == 1;
}

static bool file_istream_size(void *userdata, usize *size) {
  FILE *f = userdata;

  // Get current cursor
  long prev = ftell(f);

  // Get length by seeking to end
  fseek(f, 0L, SEEK_END);
  long len = ftell(f);

  // Resume to previous cursor
  fseek(f, prev, SEEK_SET);

  *size = (usize)len;

  return true;
}

static bool file_istream_destroy(void *userdata) {
  FILE *f = userdata;
  fclose(f);
  return true;
}

const struct SMB_istream_class FILE_ISTREAM = {
  .read = file_istream_read,
  .size = file_istream_size,
  .destroy = file_istream_destroy,
};

bool SMB_assets_init_from_rom_file(struct SMB_assets *assets, const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    // could not open file
    return false;
  }

  return SMB_assets_init_from_rom_stream(assets, &FILE_ISTREAM, f);
}

static bool buffer_istream_read(void *userdata, usize offset, u8 *buf, usize size) {
  struct SMB_istream_buffer_obj *obj = userdata;

  usize remaining = obj->size - offset;

  if (remaining < size) {
    // Error. Reading would go past the buffer size
    return false;
  }

  memcpy(buf, obj->data + offset, size);

  return true;
}

static bool buffer_istream_size(void *userdata, usize *size) {
  struct SMB_istream_buffer_obj *obj = userdata;

  *size = obj->size;

  return true;
}

static bool buffer_istream_destroy(void *userdata) {
  (void)userdata;
  return true;
}

const struct SMB_istream_class BUFFER_ISTREAM = {
  .read = buffer_istream_read,
  .size = buffer_istream_size,
  .destroy = buffer_istream_destroy,
};

bool SMB_assets_init_from_rom_buffer(struct SMB_assets *assets, struct SMB_istream_buffer_obj *obj) {
  return SMB_assets_init_from_rom_stream(assets, &BUFFER_ISTREAM, obj);
}


bool SMB_assets_init_from_rom_stream(struct SMB_assets *assets, const struct SMB_istream_class *stream, void *userdata) {
  assets->stream = stream;
  assets->stream_userdata = userdata;

  struct detectrom_result result;

  if (!detectrom(stream, userdata, &result)) {
    return false;
  }

  assets->which_game = GAME_UNKNOWN;

  // The sizes are ignored from the result for now.

  if (result.which_game == GAME_SMB1) {
    assets->which_game = GAME_SMB1;
    assets->smb1_prg_offset = result.smb1_prg.offset;
    assets->smb1_chr_offset = result.smb1_chr.offset;
  }
  if (result.which_game == GAME_SMB2J) {
    assets->which_game = GAME_SMB2J;
    assets->smb2j_char1_offset = result.smb2j_char1.offset;
    assets->smb2j_char2_offset = result.smb2j_char2.offset;
    assets->smb2j_main_offset  = result.smb2j_main.offset;
    assets->smb2j_data2_offset = result.smb2j_data2.offset;
    assets->smb2j_data3_offset = result.smb2j_data3.offset;
    assets->smb2j_data4_offset = result.smb2j_data4.offset;
  }

  return true;
}

int SMB_assets_which_game(struct SMB_assets *assets) {
  return assets->which_game;
}

bool SMB_assets_fini(struct SMB_assets *assets) {
  if (assets->stream->destroy) {
    if (!assets->stream->destroy(assets->stream_userdata)) {
      // could not destroy the stream
      return false;
    }
  }

  return true;
}

usize SMB_state_size(void) { return sizeof(struct SMB_state); }

bool SMB_state_init(struct SMB_state *state, const struct SMB_state_options *opts) {
  SMB_STATE = state;

  memset(state, 0, sizeof(struct SMB_state));
  state->opts = *opts;
  state->start_on_world = 1;
  state->start_on_level = 1;

  for (int i = 0; i < 6; i++) {
    Actors[i].self_idx = i;
  }

  // Supports the quirk in GetMiscBoundBox()
  for (int i = 0; i < 9; i++) {
    Miscs[i].self_idx = i;
  }

  struct SMB_assets *assets = state->opts.assets;

  if (assets->which_game == GAME_SMB1) {
    if (!load_smb1(state)) {
      return false;
    }
  } else if (assets->which_game == GAME_SMB2J) {
    if (!load_smb2j(state)) {
      return false;
    }
  } else {
    return false;
  }

  return true;
}

void SMB_start_on_level(struct SMB_state *state, u8 world, u8 level) {
  state->start_on_world = world;
  state->start_on_level = level;
}

int SMB_which_game(const struct SMB_state *state) { return state->which_game; }

u8 *SMB_ppuram(struct SMB_state *state) { return state->ppuram; }

struct SMB_vars *SMB_get_vars(struct SMB_state *state) { return &state->vars; }

void SMB_tick(struct SMB_state *state) {
  // Set a global variable while it's being ticked
  SMB_STATE = state;

  struct sprite sprites[64];

  if (state->which_game == GAME_SMB1) {
    if (!state->reset_occurred) {
      smb1_Reset();
    }

    // The NES wrote to OAM registers to initiate copying sprites
    // $2003 = 0
    // $4014 = 2
    transfer_sprite_data(&sprites[0], &Sprite_Data[0]);
    smb1_NMI();

    if (!state->reset_occurred) {
      smb1_set_world_and_level(state->start_on_world - 1, state->start_on_level - 1);
      state->reset_occurred = true;
    }
  }

  if (state->which_game == GAME_SMB2J) {
    if (!state->reset_occurred) {
      smb2j_Reset();
    }

    // The NES wrote to OAM registers to initiate copying sprites
    // $2003 = 0
    // $4014 = 2
    transfer_sprite_data(&sprites[0], &Sprite_Data[0]);
    smb2j_NMI();

    if (!state->reset_occurred) {
      smb2j_set_world_and_level(state->start_on_world - 1, state->start_on_level - 1);
      state->reset_occurred = true;
    }
  }

  draw_graphics(&sprites[0]);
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
  tile.extra_type = TILE_TYPE_BG;
  tile.extra_bg.x = tilex;
  tile.extra_bg.y = tilex;

  draw_tile(tile);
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
      draw_tile(sprites[spriteidx].tile);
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
      draw_tile(sprites[spriteidx].tile);
    }
  }
}
