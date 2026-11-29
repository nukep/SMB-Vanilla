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
  set_opermodetask(name); \
  break; \
  case name

#define goto_task(name) \
  set_opermodetask(name); \
  break;

static inline void expect_omt_transition(enum SMB_opermodetask omt_from, enum SMB_opermodetask omt_to) {
  if (OperMode_Task == omt_to) {
    return;
  }

  expect(false);
}

static inline void expect_omt_transition_opt(enum SMB_opermodetask omt_from, enum SMB_opermodetask omt_to) {
  if (OperMode_Task == omt_to) {
    return;
  }
  if (OperMode_Task == omt_from) {
    return;
  }

  expect(false);
}

static inline void expect_omt_transition_opt2(enum SMB_opermodetask omt_from, enum SMB_opermodetask omt_to1, enum SMB_opermodetask omt_to2) {
  if (OperMode_Task == omt_to1) {
    return;
  }
  if (OperMode_Task == omt_to2) {
    return;
  }
  if (OperMode_Task == omt_from) {
    return;
  }

  expect(false);
}

static inline void expect_omt_transition_opt3(enum SMB_opermodetask omt_from, enum SMB_opermodetask omt_to1, enum SMB_opermodetask omt_to2, enum SMB_opermodetask omt_to3) {
  if (OperMode_Task == omt_to1) {
    return;
  }
  if (OperMode_Task == omt_to2) {
    return;
  }
  if (OperMode_Task == omt_to3) {
    return;
  }
  if (OperMode_Task == omt_from) {
    return;
  }

  warning("Unexpected transition: %d\n", OperMode_Task);

  expect(false);
}

static inline void expect_omt_transition_opt4(enum SMB_opermodetask omt_from, enum SMB_opermodetask omt_to1, enum SMB_opermodetask omt_to2, enum SMB_opermodetask omt_to3, enum SMB_opermodetask omt_to4) {
  if (OperMode_Task == omt_to1) {
    return;
  }
  if (OperMode_Task == omt_to2) {
    return;
  }
  if (OperMode_Task == omt_to3) {
    return;
  }
  if (OperMode_Task == omt_to4) {
    return;
  }
  if (OperMode_Task == omt_from) {
    return;
  }

  warning("Unexpected transition: %d\n", OperMode_Task);

  expect(false);
}

static inline bool opermodetask_is_titlescreen(void) {
  switch (OperMode_Task) {
  case OMT_TITLESCREEN_INIT:
  case OMT_TITLESCREEN_SR:
  case OMT_TITLESCREEN_GAMESETUP:
  case OMT_TITLESCREEN_MENU:
  case OMT_TITLESCREEN_DISKINIT:
  case OMT_TITLESCREEN_LOADAREAS:
  case SRT_TITLESCREEN_INIT:
  case SRT_TITLESCREEN_SETUPINTERMEDIATE:
  case SRT_TITLESCREEN_STATUSBARTOP:
  case SRT_TITLESCREEN_STATUSBARBOTTOM:
  case SRT_TITLESCREEN_TIMEUP:
  case SRT_TITLESCREEN_INTERMEDIATE:
  case SRT_TITLESCREEN_AREACOLUMN:
  case SRT_TITLESCREEN_AREAPALETTE:
  case SRT_TITLESCREEN_BGPALETTE:
  case SRT_TITLESCREEN_ALTPALETTE:
  case SRT_TITLESCREEN_TITLESCREEN:
  case SRT_TITLESCREEN_MUSHROOMICON:
  case SRT_TITLESCREEN_TOPSCORE:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_titlescreen_srt(void) {
  switch (OperMode_Task) {
  case SRT_TITLESCREEN_INIT:
  case SRT_TITLESCREEN_SETUPINTERMEDIATE:
  case SRT_TITLESCREEN_STATUSBARTOP:
  case SRT_TITLESCREEN_STATUSBARBOTTOM:
  case SRT_TITLESCREEN_TIMEUP:
  case SRT_TITLESCREEN_INTERMEDIATE:
  case SRT_TITLESCREEN_AREACOLUMN:
  case SRT_TITLESCREEN_AREAPALETTE:
  case SRT_TITLESCREEN_BGPALETTE:
  case SRT_TITLESCREEN_ALTPALETTE:
  case SRT_TITLESCREEN_TITLESCREEN:
  case SRT_TITLESCREEN_MUSHROOMICON:
  case SRT_TITLESCREEN_TOPSCORE:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_victory(void) {
  switch (OperMode_Task) {
  case OMT_VICTORY_BRIDGECOLLAPSE:
  case OMT_VICTORY_SETUP:
  case OMT_VICTORY_PLAYERWALK:
  case OMT_VICTORY_MESSAGES:
  case OMT_VICTORY_END:
  case OMT_VICTORY_POINTS:
  case OMT_VICTORY_SMB2J_INIT:
  case OMT_VICTORY_SMB2J_ATDOOR:
  case OMT_VICTORY_SMB2J_LOAD:
  case SRT_SMB2J_SCREENPALETTE:
  case SRT_SMB2J_STATUSBARTOP:
  case SRT_SMB2J_STATUSBARBOTTOM:
  case SRT_SMB2J_FINALROOM:
  case SRT_SMB2J_AREAPALETTE:
  case SRT_SMB2J_BGPALETTE:
  case SRT_SMB2J_PRINCESS:
  case OMT_VICTORY_SMB2J_MESSAGES:
  case OMT_VICTORY_SMB2J_POINTS:
  case OMT_VICTORY_SMB2J_1UPS:
  case OMT_VICTORY_SMB2J_FADETOBLUE:
  case OMT_VICTORY_SMB2J_ERASELIVES:
  case OMT_VICTORY_SMB2J_TOADS:
  case OMT_VICTORY_SMB2J_END:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_game(void) {
  switch (OperMode_Task) {
  case OMT_GAME_INIT:
  case OMT_GAME_SR:
  case OMT_GAME_GAMESETUP:
  case OMT_GAME_CORE:
  case OMT_GAME_LOADAREAS:
  case SRT_GAME_INIT:
  case SRT_GAME_SETUPINTERMEDIATE:
  case SRT_GAME_STATUSBARTOP:
  case SRT_GAME_STATUSBARBOTTOM:
  case SRT_GAME_TIMEUP:
  case SRT_GAME_HIDESPRITES1:
  case SRT_GAME_INTERMEDIATE:
  case SRT_GAME_HIDESPRITES2:
  case SRT_GAME_AREACOLUMN:
  case SRT_GAME_AREAPALETTE:
  case SRT_GAME_BGPALETTE:
  case SRT_GAME_ALTPALETTE:
  case SRT_GAME_TITLESCREEN:
  case SRT_GAME_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_game_srt(void) {
  switch (OperMode_Task) {
  case SRT_GAME_INIT:
  case SRT_GAME_SETUPINTERMEDIATE:
  case SRT_GAME_STATUSBARTOP:
  case SRT_GAME_STATUSBARBOTTOM:
  case SRT_GAME_TIMEUP:
  case SRT_GAME_HIDESPRITES1:
  case SRT_GAME_INTERMEDIATE:
  case SRT_GAME_HIDESPRITES2:
  case SRT_GAME_AREACOLUMN:
  case SRT_GAME_AREAPALETTE:
  case SRT_GAME_BGPALETTE:
  case SRT_GAME_ALTPALETTE:
  case SRT_GAME_TITLESCREEN:
  case SRT_GAME_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_gameover(void) {
  switch (OperMode_Task) {
  case OMT_GAMEOVER_INIT:
  case OMT_GAMEOVER_SR:
  case OMT_GAMEOVER_END:
  case SRT_GAMEOVER_INIT:
  case SRT_GAMEOVER_SETUPINTERMEDIATE:
  case SRT_GAMEOVER_STATUSBARTOP:
  case SRT_GAMEOVER_STATUSBARBOTTOM:
  case SRT_GAMEOVER_TIMEUP:
  case SRT_GAMEOVER_HIDESPRITES1:
  case SRT_GAMEOVER_INTERMEDIATE:
  case SRT_GAMEOVER_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline bool opermodetask_is_gameover_srt(void) {
  switch (OperMode_Task) {
  case SRT_GAMEOVER_INIT:
  case SRT_GAMEOVER_SETUPINTERMEDIATE:
  case SRT_GAMEOVER_STATUSBARTOP:
  case SRT_GAMEOVER_STATUSBARBOTTOM:
  case SRT_GAMEOVER_TIMEUP:
  case SRT_GAMEOVER_HIDESPRITES1:
  case SRT_GAMEOVER_INTERMEDIATE:
  case SRT_GAMEOVER_WORLD9MESSAGES:
    return true;

  default:
    return false;
  }
}

static inline void set_opermodetask(enum SMB_opermodetask opermodetask) {
  OperMode_Task = opermodetask;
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

static inline void draw_sprite(int sprite_id, int x, int y, enum SMB_tilesprite tile, u8 palette, u8 flags) {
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

      if (!opermodetask_is_gameover()) {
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
