// Have an bunch of unsorted "utility" functions here until they find a better home
// These should all be static-inline

#ifndef SMBCORE_UTIL_H
#define SMBCORE_UTIL_H

#include "ctx.h"
#include "types.h"

// See Testrunner_Smb2jMemoryTainted for details
static inline void TESTRUNNER_TAINTSMB2JMEMORY(void) {
#ifdef SMB2J_MODE
  Testrunner_Smb2jMemoryTainted = true;
#endif
}

// See Testrunner_Smb2jMemoryTainted for details
static inline void TESTRUNNER_UNTAINTSMB2JMEMORY(void) {
#ifdef SMB2J_MODE
  Testrunner_Smb2jMemoryTainted = false;
#endif
}

static inline int SPROFF_TO_SPRIDX(u8 offset) {
  expect(offset % 4 == 0);

  return offset/4;
}

enum SMB_sprite_flags {
  SPRITE_FLAGS_NONE = 0,
  SPRITE_FLAGS_DRAWBEHIND = 1,
  SPRITE_FLAGS_FLIPHORZ = 2,
  SPRITE_FLAGS_FLIPVERT = 4,
  SPRITE_FLAGS_FLIP180 = SPRITE_FLAGS_FLIPHORZ | SPRITE_FLAGS_FLIPVERT
};

static inline void draw_sprite(int sprite_id, int x, int y, u8 tile, u8 palette, u8 flags) {
  u8 attr = 0;
  if (flags & SPRITE_FLAGS_DRAWBEHIND) { attr |= 0x20; };
  if (flags & SPRITE_FLAGS_FLIPHORZ) { attr |= 0x40; };
  if (flags & SPRITE_FLAGS_FLIPVERT) { attr |= 0x80; };
  attr |= palette & 3;

  Sprite_Data[sprite_id*4 + 0] = y;
  Sprite_Data[sprite_id*4 + 1] = tile;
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

static inline void draw_bgtile(u16 x, u16 y, enum SMB_tilebg tile) {
  u16 ppu_addr;

  x = x % 64;

  if (x < 32) {
    ppu_addr = PPU_ADDR_NT0_XY(x, y);
  } else {
    ppu_addr = PPU_ADDR_NT1_XY(x - 32, y);
  }

  u8 *buf = drawlist_alloc(ppu_addr, false, 1);
  buf[0] = tile;
}

static inline void draw_text(u16 x, u16 y, const char *s) {
  unsigned int count = 0;

  for (const char *cur = s; *cur != 0; cur++) {
    count += 1;
  }

  u16 ppu_addr;

  x = x % 64;

  if (x < 32) {
    ppu_addr = PPU_ADDR_NT0_XY(x, y);
  } else {
    ppu_addr = PPU_ADDR_NT1_XY(x - 32, y);
  }

  u8 *items = drawlist_alloc(ppu_addr, false, count);

  for (unsigned int i = 0; i < count; i++) {
    items[i] = char_to_tile(s[i]);
  }
}

static inline bool is_vram1_empty(void) {
  return VRAM_Buffer1[0] == 0;
}

static inline void set_palette_bg_all(u8 bg,
                                      u8 pal0_1, u8 pal0_2, u8 pal0_3,
                                      u8 pal1_1, u8 pal1_2, u8 pal1_3,
                                      u8 pal2_1, u8 pal2_2, u8 pal2_3,
                                      u8 pal3_1, u8 pal3_2, u8 pal3_3)
{
  u8 *buf = drawlist_alloc(0x3f00, false, 16);

  buf[0*4 + 0] = bg;
  buf[0*4 + 1] = pal0_1;
  buf[0*4 + 2] = pal0_2;
  buf[0*4 + 3] = pal0_3;

  buf[1*4 + 0] = bg;
  buf[1*4 + 1] = pal1_1;
  buf[1*4 + 2] = pal1_2;
  buf[1*4 + 3] = pal1_3;

  buf[2*4 + 0] = bg;
  buf[2*4 + 1] = pal2_1;
  buf[2*4 + 2] = pal2_2;
  buf[2*4 + 3] = pal2_3;

  buf[3*4 + 0] = bg;
  buf[3*4 + 1] = pal3_1;
  buf[3*4 + 2] = pal3_2;
  buf[3*4 + 3] = pal3_3;
}

static inline void set_palette_bg3(u8 bg, u8 pal1, u8 pal2, u8 pal3) {
  u8 *buf = drawlist_alloc(0x3f0c, false, 4);

  buf[0*4 + 0] = bg;
  buf[0*4 + 1] = pal1;
  buf[0*4 + 2] = pal2;
  buf[0*4 + 3] = pal3;
}

static inline void set_palette_spr0(u8 bg, u8 pal1, u8 pal2, u8 pal3) {
  u8 *buf = drawlist_alloc(0x3f10, false, 4);

  buf[0*4 + 0] = bg;
  buf[0*4 + 1] = pal1;
  buf[0*4 + 2] = pal2;
  buf[0*4 + 3] = pal3;
}

static inline void set_bgtile_attr(u16 x, u16 y, u8 tl, u8 tr, u8 bl, u8 br) {
  u8 xpos = x % 64;
  u8 ypos = y;
  if (xpos < 32) {
    DRAW_BGTILES(PPU_ADDR_NT0_XY_ATTR(xpos, ypos),
                 PPU_NT_ATTR(tl, tr, bl, br));
  } else {
    DRAW_BGTILES(PPU_ADDR_NT1_XY_ATTR(xpos - 32, ypos),
                 PPU_NT_ATTR(tl, tr, bl, br));
  }
}

static inline void set_bgtile_attrs_nt0(u8 attr) {
  // This sets every nametable attribute except for the last one
  // (the last two 16x16 tiles in the nametable do not have its palette set)
  // It's not an issue in practice, because it gets overwritten by the area drawing code

  DRAW_BGTILES_RLE(PPU_ADDR_NT0_XY_ATTR(0, 0), 0x3f, PPU_NT_ATTR(attr, attr, attr, attr));
}

static inline void draw_top_statusbar(void) {
  // Specialized from WriteGameText, TopStatusBarLine

#ifdef SMB1_MODE
  const bool set_name_to_luigi = NumberOfPlayers != 0 && (CurrentPlayer & 1) != 0;
#endif
#ifdef SMB2J_MODE
  // NES note: On the original SMB2J, PatchPlayerNamePal overwrites the buffer containing the text "MARIO".
  // This port checks a variable.

  const bool set_name_to_luigi = PatchCurrentPlayer != 0;
#endif


  if (!set_name_to_luigi) {
    draw_text(3, 2, "MARIO");
  } else {
    draw_text(3, 2, "LUIGI");
  }

  draw_text(18, 2, "WORLD  TIME");

  // 0 for the score's ones digit, then the coins indicator
  DRAW_BGTILES(PPU_ADDR_NT0_XY(8, 3),
             BGTILE_0, BGTILE_BLANK_0, BGTILE_BLANK_0,
             BGTILE_STATUS_COIN, BGTILE_MULTIPLY);

  set_bgtile_attrs_nt0(2);

  // Set the coin status to the coin palette
  set_bgtile_attr(8, 0,
                  2, 2,
                  2, 3);
}

static inline void draw_world_lives(void) {
  // Specialized from WriteGameText, WorldLivesDisplay

  const u8 lives = NumberofLives + 1;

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

#ifdef SMB2J_MODE
  if (HardWorldFlag) {
    // Worlds A-D
    const u8 world_letter = WorldNumber % 4;
    world_tile = (enum SMB_tilebg)(BGTILE_A + world_letter);
  }
#endif

  // x ##
  DRAW_BGTILES(PPU_ADDR_NT0_XY(13, 14),
             BGTILE_BLANK_0, BGTILE_BLANK_0, BGTILE_MULTIPLY, BGTILE_BLANK_0,
             lives_tens_tile, lives_ones_tile,
             BGTILE_BLANK_0);

  // WORLD #-#
  DRAW_BGTILES(PPU_ADDR_NT0_XY(11, 10),
             BGTILE_W, BGTILE_O, BGTILE_R, BGTILE_L, BGTILE_D,
             BGTILE_BLANK_0,
             world_tile, BGTILE_DASH, level_tile);

  DRAW_BGTILES_RLE(PPU_ADDR_NT0_XY(12, 16), 7, BGTILE_BLANK_0);

  set_bgtile_attr(16, 12,
                  2, 2,
                  3, 2);
}

static inline void draw_timeup(void) {
  // Specialized from WriteGameText, TwoPlayerTimeUp/OnePlayerTimeUp/TimeUp

#ifdef SMB1_MODE
  if (NumberOfPlayers != 0) {
    // Print player name

    bool luigi = (CurrentPlayer & 1) != 0;

    if (OperMode != OM_UNK_3) {
      luigi = !luigi;
    }

    if (!luigi) {
      draw_text(13, 14, "MARIO");
    } else {
      draw_text(13, 14, "LUIGI");
    }
  }
#endif

  draw_text(12, 16, "TIME UP");
}

static inline void draw_gameover(void) {
  // Specialized from WriteGameText, TwoPlayerGameOver/OnePlayerGameOver/GameOver

#ifdef SMB1_MODE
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
#endif

#ifdef SMB2J_MODE
  draw_text(11, 11, "GAME OVER");

  draw_text(11, 15, "CONTINUE");
  DRAW_BGTILES_RLE(PPU_ADDR_NT0_XY(12, 16), 7, BGTILE_BLANK_0);
  draw_text(11, 18, "RETRY");
#endif
}

// temporary checks until the arrays are properly bounds-checkable
// TODO: look into separating out the backing arrays

#define expect_is_enemyoff(x) expect((x) < 6)
#define expect_is_fireballoff(x) expect((x) < 2)
#define expect_is_blockoff(x) expect((x) < 4)
#define expect_is_miscoff(x) expect((x) < 9)
#define expect_is_bubbleoff(x) expect((x) < 3)
#define expect_is_powerupoff(x) expect((x) == 5)

static inline bool is_opermodetask_valid(void) {
  switch (OperMode) {
  case OM_UNK_0: return OperMode_Task < _OMT_0_NUM;
  case OM_UNK_1: return OperMode_Task < _OMT_1_NUM;
  case OM_UNK_2:
#ifdef SMB2J_MODE
    if (WorldNumber == 7) { return OperMode_Task < _OMT_2_W8SMB2J_NUM; }
#endif
    return OperMode_Task < _OMT_2_NUM;
  case OM_UNK_3: return OperMode_Task < _OMT_3_NUM;
  default: return false;
  }
}

static inline struct SMB_actor *actors_get_first_empty_slot_nonpowerup(void) {
  for (int i = 0; i < 5; i++) {
    if (!actor_is_active(&Actors[i])) {
      return &Actors[i];
    }
  }

  return NULL;
}

static inline struct SMB_actor *actors_get_first_empty_slot(void) {
  for (int i = 0; i < 6; i++) {
    if (!actor_is_active(&Actors[i])) {
      return &Actors[i];
    }
  }

  return NULL;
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
  const u16 ppuaddr = PPU_ADDR_NT0_XY(xpos, ypos);

  u8 *buf = drawlist_alloc(ppuaddr, false, length);

  for (int i = 0; i < length; i++) {
    buf[i] = number_to_tile(digits[i]);
  }

  return buf;
}

// Specialized from OutputNumbers
static inline void draw_top_score_digits(void) {
  const u8 xpos = ssw(16, 15);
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

#ifdef SMB1_MODE
// Specialized from OutputNumbers
static inline void draw_player2_score_digits(void) {
  draw_player_score_digits_helper(&ScoreDigits_Player2[0]);
}

// Specialized from OutputNumbers
static inline void draw_player2_coin_digits(void) {
  draw_player_coin_digits_helper(&CoinDigits_Player2[0]);
}
#endif

// Specialized from OutputNumbers
static inline void draw_timer_digits(void) {
  const u8 xpos = 26;
  const u8 ypos = 3;
  const u8 length = 3;

  // Draw the last 3 digits of TimerDigits
  draw_digits(xpos, ypos, &TimerDigits[3], length);
}


#endif
