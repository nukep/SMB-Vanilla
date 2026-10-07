#ifndef SMBCORE_API_H
#define SMBCORE_API_H

#include "base_public.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_SMB1 0
#define GAME_SMB2J 1

struct SMB_buttons {
  bool u : 1;
  bool d : 1;
  bool l : 1;
  bool r : 1;
  bool a : 1;
  bool b : 1;
  bool select : 1;
  bool start : 1;
};

#define TILE_TYPE_SPRITE 0
#define TILE_TYPE_BG 1

struct SMB_tile {
  int tileidx;
  int paletteidx;
  bool flip_horz;
  bool flip_vert;
  int x;
  int y;

  u8 extra_type;
  union {
  u8 extra_spriteidx;
  struct {
    u16 x;
    u16 y;
  } extra_bg;
  };
};

struct SMB_istream_class {
  // Reads `size` bytes of the stream into `buf`.
  // Returns true if successful, false on error
  bool (*read)(void *userdata, u8 *buf, size_t size);

  // Seeks the stream to the absolute offset (relative to the start)
  // Returns true if successful, false on error
  bool (*seek)(void *userdata, size_t offset);

  // Gets the size of the stream, by setting it to `size`.
  // Returns true if successful, false on error
  bool (*size)(void *userdata, size_t *size);

  // Destroys the userdata of the stream
  // Returns true if successful, false on error
  bool (*destroy)(void *userdata);
};

struct SMB_istream_buffer_obj {
  const u8 *data;
  size_t size;
  size_t cursor;
};

struct SMB_assets;

size_t SMB_assets_size(void);
bool SMB_assets_init_from_rom_file(struct SMB_assets *assets, const char *path);
bool SMB_assets_init_from_rom_buffer(struct SMB_assets *assets, struct SMB_istream_buffer_obj *obj);
bool SMB_assets_init_from_rom_stream(struct SMB_assets *assets, const struct SMB_istream_class *stream, void *userdata);
bool SMB_assets_is_valid(struct SMB_assets *assets);
int SMB_assets_which_game(struct SMB_assets *assets);
bool SMB_assets_fini(struct SMB_assets *assets);

struct SMB_state_options {
  // This is a reference. The caller must initialize and finalize this object.
  struct SMB_assets *assets;

  void *userdata;

  bool (*read_rom_bytes)(void *userdata, u8 *buf, size_t size);
  bool (*seek_rom)(void *userdata, size_t offset);
  u8 (*smb2j_load_games_beaten)(void *userdata);
  bool (*smb2j_save_games_beaten)(void *userdata, u8 games_beaten);

  void (*update_pattern_tables)(void *userdata, const u8 *chrrom);
  void (*update_palette)(void *userdata, const u8 *palette_indices);
  void (*draw_tile)(void *userdata, const struct SMB_tile tile);

  void (*apu_write_register)(void *userdata, u16 addr, u8 data);
  void (*apu_end_frame)(void *userdata);

  void (*joy1)(void *userdata, struct SMB_buttons *buttons);
  void (*joy2)(void *userdata, struct SMB_buttons *buttons);
};

struct SMB_state;

size_t SMB_state_size(void);
bool SMB_state_init(struct SMB_state *state, const struct SMB_state_options *opts);
int SMB_which_game(const struct SMB_state *state);
void SMB_start_on_level(struct SMB_state *state, u8 world, u8 level);
void SMB_tick(struct SMB_state *state);
u8 *SMB_ram(struct SMB_state *state);
u8 *SMB_ppuram(struct SMB_state *state);

// Syncs up internal data structures to match the contents of RAM.
// Call this after updating the RAM via SMB_ram().
void SMB_ram_finishwrite(struct SMB_state *state);

#ifdef __cplusplus
}
#endif

#endif
