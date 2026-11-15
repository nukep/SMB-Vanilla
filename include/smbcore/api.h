#ifndef SMBCORE_API_H
#define SMBCORE_API_H

#include "base_public.h"
#include "consts.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_UNKNOWN 0
#define GAME_SMB1 1
#define GAME_SMB2J 2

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
  u32 tileidx;
  u8 paletteidx;
  bool flip_horz;
  bool flip_vert;
  i32 x;
  i32 y;
};

struct SMB_pattern {
  // Each pixel is the value 0, 1, 2, or 3.
  u8 pixel[8][8];
};

struct SMB_patternlist {
  usize num_patterns;
  const struct SMB_pattern *patterns;
};

struct SMB_istream_class {
  // Reads `size` bytes into `buf`, by reading the stream at address `offset`.
  // Returns true if successful, false on error
  bool (*read)(void *userdata, usize offset, u8 *buf, usize size);

  // Gets the size of the stream, by setting it to `size`.
  // Returns true if successful, false on error
  bool (*size)(void *userdata, usize *size);

  // Destroys the userdata of the stream
  // Returns true if successful, false on error
  bool (*destroy)(void *userdata);
};

struct SMB_romdata;

struct SMB_romdata *SMB_romdata_create_from_file(const char *path);
SMB_BOOLFUNC bool SMB_romdata_destroy(struct SMB_romdata *romdata);

usize SMB_romdata_sizeof(void);
SMB_BOOLFUNC bool SMB_romdata_init_from_file(struct SMB_romdata *romdata, const char *path);
SMB_BOOLFUNC bool SMB_romdata_init_from_buffer(struct SMB_romdata *romdata, u8 *buf, usize size);
SMB_BOOLFUNC bool SMB_romdata_init_from_stream(struct SMB_romdata *romdata, const struct SMB_istream_class *stream, void *userdata);
int SMB_romdata_which_game(struct SMB_romdata *romdata);
struct SMB_consts *SMB_romdata_get_consts(struct SMB_romdata *romdata);
const struct SMB_patternlist * SMB_romdata_get_patternlist(struct SMB_romdata *romdata);
SMB_BOOLFUNC bool SMB_romdata_deinit(struct SMB_romdata *romdata);

struct SMB_state_options {
  // This is a reference. The caller manages this object.
  struct SMB_consts *consts;

  int which_game;

  void *userdata;

  u8 (*smb2j_load_games_beaten)(void *userdata);
  bool (*smb2j_save_games_beaten)(void *userdata, u8 games_beaten);

  void (*update_palette)(void *userdata, const u8 *palette_indices);
  void (*draw_tile)(void *userdata, const struct SMB_tile *tile);

  void (*apu_write_register)(void *userdata, u16 addr, u8 data);
  void (*apu_end_frame)(void *userdata);
};

struct SMB_area;
struct SMB_music_pattern;
struct SMB_state;

usize SMB_state_sizeof(void);

SMB_BOOLFUNC bool SMB_state_init(struct SMB_state *state);
void SMB_state_deinit(struct SMB_state *state);
struct SMB_state_options * SMB_state_get_opts(struct SMB_state *state);
int SMB_which_game(const struct SMB_state *state);
void SMB_start_on_level(struct SMB_state *state, u8 world, u8 level);
SMB_BOOLFUNC bool SMB_tick(struct SMB_state *state);
u8 *SMB_ppuram(struct SMB_state *state);
struct SMB_vars *SMB_get_vars(struct SMB_state *state);

void SMB_state_set_buttons(struct SMB_state *state, const struct SMB_buttons *buttons);

const u8* SMB_state_rom_ptr(struct SMB_state *state, u16 addr, u8 filenum);

SMB_BOOLFUNC bool SMB_state_load_area(struct SMB_state *state, struct SMB_area *dest, u16 world, u8 area);
SMB_BOOLFUNC bool SMB_state_load_area_from_areapointer(struct SMB_state *state, struct SMB_area *dest, u16 world, u8 area, u8 area_pointer);

SMB_BOOLFUNC bool SMB_state_load_music_pattern(struct SMB_state *state, struct SMB_music_pattern *dest, u8 pattern_number);


struct SMB_vars;

SMB_BOOLFUNC bool SMB_deserialize_vars_from_nes(struct SMB_vars *vars, u8 *buf, usize len, int which_game);

SMB_API_CREATEDESTROY(SMB_state, (), (obj))

#ifdef __cplusplus
}
#endif

#endif
