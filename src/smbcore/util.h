// Have an bunch of unsorted "utility" functions here until they find a better home
// These should all be static-inline

#ifndef SMBCORE_UTIL_H
#define SMBCORE_UTIL_H

#include "api.h"
#include "consts.h"
#include "ctx.h"
#include "types.h"
#include "vars_redefs.h"

#define expect_is_enemyoff(x) expect((x) < 6)
#define expect_is_powerupoff(x) expect((x) == 5)

#define next_task(name) \
  set_task(name); \
  break; \
  case name

#define goto_task(name) \
  set_task(name); \
  break;

static inline bool task_is_titlescreen(void) {
  switch (Task) {
  case TASK_TITLESCREEN_INIT:
  case TASK_TITLESCREEN_INIT2:
  case TASK_TITLESCREEN_GAMESETUP:
  case TASK_TITLESCREEN_MENU:
  case TASK_TITLESCREEN_DEMO:
  case TASK_TITLESCREEN_LOADAREAS:
  case TASK_TITLESCREEN_SR_INIT:
  case TASK_TITLESCREEN_SR_SETUPINTERMEDIATE:
  case TASK_TITLESCREEN_SR_STATUSBARTOP:
  case TASK_TITLESCREEN_SR_STATUSBARBOTTOM:
  case TASK_TITLESCREEN_SR_TIMEUP:
  case TASK_TITLESCREEN_SR_INTERMEDIATE:
  case TASK_TITLESCREEN_SR_AREACOLUMN:
  case TASK_TITLESCREEN_SR_AREAPALETTE:
  case TASK_TITLESCREEN_SR_BGPALETTE:
  case TASK_TITLESCREEN_SR_ALTPALETTE:
  case TASK_TITLESCREEN_SR_TITLESCREEN:
  case TASK_TITLESCREEN_SR_MUSHROOMICON:
  case TASK_TITLESCREEN_SR_TOPSCORE:
    return true;

  default:
    return false;
  }
}

static inline bool task_is_victory(void) {
  switch (Task) {
  case TASK_VICTORY_BRIDGECOLLAPSE:
  case TASK_VICTORY_SETUP:
  case TASK_VICTORY_PLAYERWALK:
  case TASK_VICTORY_MESSAGES:
  case TASK_VICTORY_END:
  case TASK_VICTORY_POINTS:
  case TASK_VICTORY_SMB2J_INIT:
  case TASK_VICTORY_SMB2J_ATDOOR:
  case TASK_VICTORY_SMB2J_LOAD:
  case TASK_VICTORY_SMB2J_SR_SCREENPALETTE:
  case TASK_VICTORY_SMB2J_SR_STATUSBARTOP:
  case TASK_VICTORY_SMB2J_SR_STATUSBARBOTTOM:
  case TASK_VICTORY_SMB2J_SR_FINALROOM:
  case TASK_VICTORY_SMB2J_SR_AREAPALETTE:
  case TASK_VICTORY_SMB2J_SR_BGPALETTE:
  case TASK_VICTORY_SMB2J_SR_PRINCESS:
  case TASK_VICTORY_SMB2J_MESSAGES:
  case TASK_VICTORY_SMB2J_POINTS:
  case TASK_VICTORY_SMB2J_1UPS:
  case TASK_VICTORY_SMB2J_FADETOBLUE:
  case TASK_VICTORY_SMB2J_ERASELIVES:
  case TASK_VICTORY_SMB2J_TOADS:
  case TASK_VICTORY_SMB2J_END:
    return true;

  default:
    return false;
  }
}

static inline bool task_is_game(void) {
  switch (Task) {
  case TASK_GAME_INIT:
  case TASK_GAME_INIT2:
  case TASK_GAME_GAMESETUP:
  case TASK_GAME_CORE:
  case TASK_GAME_SR_INIT:
  case TASK_GAME_SR_SETUPINTERMEDIATE:
  case TASK_GAME_SR_STATUSBARTOP:
  case TASK_GAME_SR_STATUSBARBOTTOM:
  case TASK_GAME_SR_TIMEUP:
  case TASK_GAME_SR_HIDESPRITES1:
  case TASK_GAME_SR_INTERMEDIATE:
  case TASK_GAME_SR_HIDESPRITES2:
  case TASK_GAME_SR_AREACOLUMN:
  case TASK_GAME_SR_AREAPALETTE:
  case TASK_GAME_SR_BGPALETTE:
  case TASK_GAME_SR_ALTPALETTE:
  case TASK_GAME_SR_TITLESCREEN:
  case TASK_GAME_SR_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline bool task_is_gameover(void) {
  switch (Task) {
  case TASK_GAMEOVER_INIT:
  case TASK_GAMEOVER_END:
  case TASK_GAMEOVER_SR_INIT:
  case TASK_GAMEOVER_SR_SETUPINTERMEDIATE:
  case TASK_GAMEOVER_SR_STATUSBARTOP:
  case TASK_GAMEOVER_SR_STATUSBARBOTTOM:
  case TASK_GAMEOVER_SR_TIMEUP:
  case TASK_GAMEOVER_SR_HIDESPRITES1:
  case TASK_GAMEOVER_SR_INTERMEDIATE:
  case TASK_GAMEOVER_SR_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline void set_task(enum SMB_task task) {
  Task = task;
}

static inline bool button_a(void) {
  return SavedJoypadBits1 & BUTTON_A;
}

static inline bool button_b(void) {
  return SavedJoypadBits1 & BUTTON_B;
}

static inline bool button_b_only(void) {
  return SavedJoypadBits1 == BUTTON_B;
}

static inline bool button_up(void) {
  return SavedJoypadBits1 & BUTTON_U;
}

static inline bool button_down(void) {
  return SavedJoypadBits1 & BUTTON_D;
}

static inline bool button_start(void) {
  return SavedJoypadBits1 & BUTTON_START;
}

static inline bool button_select(void) {
  return SavedJoypadBits1 & BUTTON_SELECT;
}

static inline bool button_select_only(void) {
  return SavedJoypadBits1 == BUTTON_SELECT;
}

static inline bool button_menu_activate(void) {
  const u8 buttons = SavedJoypadBits1;

  if (SMB1_ONLY) {
    // Either just the Start button, or just the A + Start button.
    return (buttons == BUTTON_START) || (buttons == (BUTTON_A | BUTTON_START));
  } else {
    // The Start button, with other buttons possibly pushed.
    return (buttons & BUTTON_START) != 0;
  }
}

// See Testrunner_Smb2jMemoryTainted for details
static inline void TESTRUNNER_TAINTSMB2JMEMORY(void) {
  if (SMB2J_ONLY) {
    Testrunner_Smb2jMemoryTainted = true;
  }
}

// See Testrunner_Smb2jMemoryTainted for details
static inline void TESTRUNNER_UNTAINTSMB2JMEMORY(void) {
  if (SMB2J_ONLY) {
    Testrunner_Smb2jMemoryTainted = false;
  }
}

static inline u16 get_canonical_worldnumber(void) {
  u16 world = WorldNumber;

  if (SMB2J_ONLY) {
    if (HardWorldFlag) {
      world += 0x100;
    }
  }

  return world;
}

static inline bool sound_noise_is_valid_smb1(const enum SMB_sound_noise noise) {
  const u8 v = (u8)noise;
  return (v & ~(SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0;
}

static inline bool sound_noise_is_valid_smb2j(const enum SMB_sound_noise noise) {
  const u8 v = (u8)noise;
  return (v & ~(SOUND_NOISE_SKID | SOUND_NOISE_WIND | SOUND_NOISE_BRICKSHATTER | SOUND_NOISE_BOWSERFLAME)) == 0;
}

static inline bool musicevent_is_valid(const enum SMB_musicevent music) {
  // Ensure they're mutually exclusive.
  // This is never used as actual bitflags
  return count_bits(music) <= 1 && music != 0x10;
}

static inline bool musicarea_is_valid(const enum SMB_musicarea music) {
  // Ensure they're mutually exclusive.
  // This is never used as actual bitflags
  return count_bits(music) <= 1;
}


SMB_BOOLFUNC static inline bool load_area(struct SMB_area *dest, u16 world, u8 area) {
  return SMB_state_load_area(SMB_STATE, dest, world, area);
}

SMB_BOOLFUNC static inline bool load_area_from_areapointer(struct SMB_area *dest, u16 world, u8 area, u8 area_pointer) {
  return SMB_state_load_area_from_areapointer(SMB_STATE, dest, world, area, area_pointer);
}

SMB_BOOLFUNC static inline bool load_music_pattern(struct SMB_music_pattern *dest, u8 pattern_number) {
  return SMB_state_load_music_pattern(SMB_STATE, dest, pattern_number);
}


enum SMB_sprite_flags {
  SPRITE_FLAGS_NONE = 0,
  SPRITE_FLAGS_DRAWBEHIND = 1,
  SPRITE_FLAGS_FLIPHORZ = 2,
  SPRITE_FLAGS_FLIPVERT = 4,
  SPRITE_FLAGS_FLIP180 = SPRITE_FLAGS_FLIPHORZ | SPRITE_FLAGS_FLIPVERT
};

static inline void draw_sprite_rel(int sprite_id, int x, int y, enum SMB_tilesprite tile, u8 palette, u8 flags) {
  u8 attr = 0;
  if (flags & SPRITE_FLAGS_DRAWBEHIND) { attr |= 0x20; };
  if (flags & SPRITE_FLAGS_FLIPHORZ) { attr |= 0x40; };
  if (flags & SPRITE_FLAGS_FLIPVERT) { attr |= 0x80; };
  attr |= palette & 3;

  Sprite_Data[sprite_id*4 + 0] = y;
  Sprite_Data[sprite_id*4 + 1] = tilesprite_serialize(tile);
  Sprite_Data[sprite_id*4 + 2] = attr;
  Sprite_Data[sprite_id*4 + 3] = x;
}

static inline void draw_sprite(int sprite_id, int x, int y, enum SMB_tilesprite tile, u8 palette, u8 flags) {
  x = (x & 0xff) - (ScreenLeft & 0xff);
  y = y & 0xff;
  draw_sprite_rel(sprite_id, x, y, tile, palette, flags);
}


static inline void hide_sprite(int sprite_id) {
  Sprite_Data[sprite_id*4 + 0] = SPRITE_Y_OFFSCREEN;
}

static inline void reset_and_init_vram1(void) {
  VRAM_Buffer1_Offset = 0;
  VRAM_Buffer1[0] = 0;
}

static inline void reset_and_init_vram2(void) {
  VRAM_Buffer2_Offset = 0;
  VRAM_Buffer2[0] = 0;
}

static inline void use_vram1(void) {
  VRAM_Buffer_AddrCtrl = ADDRCTRL_VRAM_BUFFER1;
}

static inline void reset_nametables(void) {
  // From InitializeNameTables

  // Inlined: WriteNTAddr

  // Fill the nametable with blank tiles
  for (int i = 0; i < 0x3C0; i++) {
    PPURAM(0x2400 + i) = BGTILE_BLANK_0;
  }
  // ... and clear the colors of all metatiles to the first palette
  for (int i = 0; i < 0x40; i++) {
    PPURAM(0x2400 + 0x3C0 + i) = 0x00;
  }

  // Inlined: WriteNTAddr

  // Fill the nametable with blank tiles
  for (int i = 0; i < 0x3C0; i++) {
    PPURAM(0x2000 + i) = BGTILE_BLANK_0;
  }
  // ... and clear the colors of all metatiles to the first palette
  for (int i = 0; i < 0x40; i++) {
    PPURAM(0x2000 + 0x3C0 + i) = 0x00;
  }
}

static inline void draw_top_statusbar(void) {
  // Specialized from WriteGameText, TopStatusBarLine

  bool set_name_to_luigi = false;

  if (SMB1_ONLY) {
    set_name_to_luigi = NumberOfPlayers != 0 && (CurrentPlayer & 1) != 0;
  } else {
    // NES note: On the original SMB2J, PatchPlayerNamePal overwrites the buffer containing the text "MARIO".
    // This port checks a variable.

    set_name_to_luigi = PatchCurrentPlayer != 0;
  }

  if (!set_name_to_luigi) {
    draw_text(3, 2, "MARIO");
  } else {
    draw_text(3, 2, "LUIGI");
  }

  draw_text(18, 2, "WORLD  TIME");

  // 0 for the score's ones digit, then the coins indicator
  u8 *buf = drawlist_bgtiles_alloc(8, 3, 5);
  buf[0] = BGTILE_0;
  buf[1] = BGTILE_BLANK_0;
  buf[2] = BGTILE_BLANK_0;
  buf[3] = BGTILE_STATUS_COIN;
  buf[4] = BGTILE_MULTIPLY;

  drawlist_set_attr_nt0(2);

  // Set the coin status to the coin palette
  drawlist_set_attrs(8, 0,
                  2, 2,
                  2, 3);
}

static inline void draw_world_lives(void) {
  // Specialized from WriteGameText, WorldLivesDisplay

  const u8 lives = (u8)(NumberofLives + 1);

  enum SMB_tilebg lives_tens_tile;
  enum SMB_tilebg lives_ones_tile;

  if (lives < 10) {
    // Draw the number of lives if under 10
    lives_tens_tile = BGTILE_BLANK_0;
    lives_ones_tile = number_to_tile(lives);
  } else {
    // Draw crown tile, then the number of lives
    lives_tens_tile = BGTILE_CROWN;
    lives_ones_tile = number_to_tile(lives - 10);
  }

  const u8 world = WorldNumber + 1;
  const u8 level = LevelNumber + 1;
  enum SMB_tilebg world_tile = number_to_tile(world);
  enum SMB_tilebg level_tile = number_to_tile(level);

  if (SMB2J_ONLY) {
    if (HardWorldFlag) {
      // Worlds A-D
      const u8 world_letter = WorldNumber % 4;
      world_tile = (enum SMB_tilebg)(BGTILE_A + world_letter);
    }
  }

  u8 *buf;

  // x ##
  buf = drawlist_bgtiles_alloc(13, 14, 7);
  buf[0] = BGTILE_BLANK_0;
  buf[1] = BGTILE_BLANK_0;
  buf[2] = BGTILE_MULTIPLY;
  buf[3] = BGTILE_BLANK_0;
  buf[4] = lives_tens_tile;
  buf[5] = lives_ones_tile;
  buf[6] = BGTILE_BLANK_0;

  // WORLD #-#
  buf = drawlist_bgtiles_alloc(11, 10, 9);
  buf[0] = BGTILE_W;
  buf[1] = BGTILE_O;
  buf[2] = BGTILE_R;
  buf[3] = BGTILE_L;
  buf[4] = BGTILE_D;
  buf[5] = BGTILE_BLANK_0;
  buf[6] = world_tile;
  buf[7] = BGTILE_DASH;
  buf[8] = level_tile;

  drawlist_set_bgtiles_rle(12, 16, 7, BGTILE_BLANK_0);

  drawlist_set_attrs(16, 12,
                     2, 2,
                     3, 2);
}

static inline void draw_timeup(void) {
  // Specialized from WriteGameText, TwoPlayerTimeUp/OnePlayerTimeUp/TimeUp

  if (SMB1_ONLY) {
    if (NumberOfPlayers != 0) {
      // Print player name

      bool luigi = (CurrentPlayer & 1) != 0;

      if (!task_is_gameover()) {
        luigi = !luigi;
      }

      if (!luigi) {
        draw_text(13, 14, "MARIO");
      } else {
        draw_text(13, 14, "LUIGI");
      }
    }
  }

  draw_text(12, 16, "TIME UP");
}

static inline void draw_gameover(void) {
  // Specialized from WriteGameText, TwoPlayerGameOver/OnePlayerGameOver/GameOver

  if (SMB1_ONLY) {
    if (NumberOfPlayers != 0) {
      // Print player name

      bool luigi = (CurrentPlayer & 1) != 0;

      if (!luigi) {
        draw_text(13, 14, "MARIO");
      } else {
        draw_text(13, 14, "LUIGI");
      }
    }

    draw_text(11, 16, "GAME OVER");
  } else {
    draw_text(11, 11, "GAME OVER");

    draw_text(11, 15, "CONTINUE");
    drawlist_set_bgtiles_rle(12, 16, 7, BGTILE_BLANK_0);
    draw_text(11, 18, "RETRY");
  }
}

static inline struct SMB_actor *actors_get_first_empty_slot_nonpowerup(void) {
  // Inlined: FindEmptyEnemySlot
  // The original sets the carry flag to 0 if it's found, 1 if not found

  for (int i = 0; i < 5; i++) {
    if (!actor_is_active(&Actors[i])) {
      return &Actors[i];
    }
  }

  return nullptr;
}

static inline struct SMB_actor *actors_get_first_empty_slot(void) {
  for (int i = 0; i < 6; i++) {
    if (!actor_is_active(&Actors[i])) {
      return &Actors[i];
    }
  }

  return nullptr;
}

static inline void add_to_digits(u8 *digits, u8 len, i32 amount) {
  // Digits are in big-endian order
  // (i.e. order of reading, so 246 is [2, 4, 6])
  //
  // A 32-bit value can hold up to 9 digits (999,999,999)

  expect(len <= 9);

  u32 value = 0;
  for (int i = 0; i < len; i++) {
    value = value*10 + digits[i];
  }

  value += (u32)amount;

  for (int i = 0; i < len; i++) {
    digits[len-i-1] = value % 10;
    value = value / 10;
  }
}

static inline void add_to_digits_6(u8 *digits, i32 amount) {
  add_to_digits(digits, 6, amount);
}

static inline u8 * draw_digits(const u8 xpos, const u8 ypos, const u8 *digits, const u8 length) {
  u8 *buf = drawlist_bgtiles_alloc(xpos, ypos, length);

  for (int i = 0; i < length; i++) {
    buf[i] = number_to_tile(digits[i]);
  }

  return buf;
}

// Specialized from OutputNumbers
static inline void draw_top_score_digits(void) {
  const u8 xpos = SMB1_2J_SWITCH(16, 15);
  const u8 ypos = 23;
  const u8 length = 6;

  u8 *buf = draw_digits(xpos, ypos, &ScoreDigits_Top[0], length);

  // Replace the leading 0 with a blank tile

  if (buf[0] == BGTILE_0) {
    buf[0] = BGTILE_BLANK_0;
  }
}

static inline void draw_player_score_digits_helper(const u8 *digits) {
  const u8 xpos = 2;
  const u8 ypos = 3;
  const u8 length = 6;

  u8 *buf = draw_digits(xpos, ypos, digits, length);

  // Replace the leading 0 with a blank tile

  if (buf[0] == BGTILE_0) {
    buf[0] = BGTILE_BLANK_0;
  }
}

static inline void draw_player_coin_digits_helper(const u8 *digits) {
  const u8 xpos = 13;
  const u8 ypos = 3;
  const u8 length = 2;

  draw_digits(xpos, ypos, digits+4, length);
}

// Specialized from OutputNumbers
static inline void draw_player1_score_digits(void) {
  draw_player_score_digits_helper(&ScoreDigits_Player1[0]);
}

// Specialized from OutputNumbers
static inline void draw_player1_coin_digits(void) {
  draw_player_coin_digits_helper(&CoinDigits_Player1[0]);
}

// Specialized from OutputNumbers
static inline void draw_player2_score_digits(void) {
  draw_player_score_digits_helper(&ScoreDigits_Player2[0]);
}

// Specialized from OutputNumbers
static inline void draw_player2_coin_digits(void) {
  draw_player_coin_digits_helper(&CoinDigits_Player2[0]);
}

// Specialized from OutputNumbers
static inline void draw_timer_digits(void) {
  const u8 xpos = 26;
  const u8 ypos = 3;
  const u8 length = 3;

  // Draw the last 3 digits of TimerDigits
  draw_digits(xpos, ypos, &TimerDigits[3], length);
}


#endif
