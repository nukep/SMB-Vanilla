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

static inline void reset_vram1(void) {
  VRAM_Buffer1_Offset = 0;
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

static inline void draw_bgtile(u16 x, u16 y, enum SMB_tilebg tile) {
  u16 ppu_addr;

  x = x % 64;

  if (x < 32) {
    ppu_addr = PPU_ADDR_NT0_XY(x, y);
  } else {
    ppu_addr = PPU_ADDR_NT1_XY(x - 32, y);
  }

  VRAM1_DRAW(ppu_addr, tile);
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

  u8 *items = vram_buffer1_alloc(ppu_addr, false, count);

  for (unsigned int i = 0; i < count; i++) {
    items[i] = char_to_tile(s[i]);
  }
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

static inline void draw_digits(const u8 xpos, const u8 ypos, const u8 *digits, const u8 length) {
  const u16 ppuaddr = PPU_ADDR_NT0_XY(xpos, ypos);

  // VRAM_Buffer1_Offset is not big enough to wraparound
  expect(VRAM_Buffer1_Offset < 256 - 3 - length);

  u8 off = VRAM_Buffer1_Offset;

  VRAM_Buffer1[off++] = ppuaddr >> 8;
  VRAM_Buffer1[off++] = ppuaddr & 0xff;
  VRAM_Buffer1[off++] = length;

  for (int i = 0; i < length; i++) {
    VRAM_Buffer1[off++] = digits[i];
  }

  VRAM_Buffer1[off] = 0;
  VRAM_Buffer1_Offset = off;
}

// Specialized from OutputNumbers
static inline void draw_top_score_digits(void) {
  const u8 xpos = ssw(16, 15);
  const u8 ypos = 23;
  const u8 length = 6;

  draw_digits(xpos, ypos, &ScoreDigits_Top[0], length);

  // Replace the leading 0 with a blank tile

  const u8 off = VRAM_Buffer1_Offset;
  if (VRAM_Buffer1[off - 6] == BGTILE_0) {
    VRAM_Buffer1[off - 6] = BGTILE_BLANK_0;
  }
}

static inline void draw_player_score_digits_helper(const u8 *digits) {
  const u8 xpos = 2;
  const u8 ypos = 3;
  const u8 length = 6;

  draw_digits(xpos, ypos, digits, length);

  // Replace the leading 0 with a blank tile

  const u8 off = VRAM_Buffer1_Offset;
  if (VRAM_Buffer1[off - 6] == BGTILE_0) {
    VRAM_Buffer1[off - 6] = BGTILE_BLANK_0;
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
