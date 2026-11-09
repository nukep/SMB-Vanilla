#ifndef SMBCORE_DRAWLIST_H
#define SMBCORE_DRAWLIST_H

#include "vars_redefs.h"

// Draw vertically
#define DRAW_FLAG_VERTICAL 0x80

// Run-length encoding
#define DRAW_FLAG_RLE 0x40

#define PPU_NT_ATTR(topleft, topright, bottomleft, bottomright) \
  (((bottomright)<<6) | ((bottomleft)<<4) | ((topright)<<2) | (topleft))

static inline u16 ppu_addr_xy(u16 x, u16 y) {
  x = x % 64;
  y = y % 32;

  if (x < 32) {
    return 0x2000 | (y*32) | (x);
  } else {
    return 0x2400 | (y*32) | (x - 32);
  }
}

static inline u16 ppu_addr_xy_attr(u16 x, u16 y) {
  x = x % 64;
  y = y % 32;

  if (x < 32) {
    return 0x23C0 | ((y/4)*8) | (x/4);
  } else {
    return 0x27C0 | ((y/4)*8) | ((x - 32)/4);
  }
}


static inline u8 *drawlist_alloc(u16 ppu_addr, bool vertical, u16 count) {
  const u8 flags = (vertical ? DRAW_FLAG_VERTICAL : 0);
  const u8 vramoff = VRAM_Buffer1_Offset;

  VRAM_Buffer1[vramoff + 0] = ppu_addr >> 8;
  VRAM_Buffer1[vramoff + 1] = ppu_addr & 0xff;
  VRAM_Buffer1[vramoff + 2] = flags | (count & 0x3f);
  VRAM_Buffer1[vramoff + 3 + count] = 0;
  VRAM_Buffer1_Offset += 3 + count;

  return &VRAM_Buffer1[vramoff + 3];
}

static inline u8 *drawlist_priority_alloc(u16 ppu_addr, bool vertical, u16 count) {
  VRAM_Buffer_AddrCtrl = ADDRCTRL_VRAM_BUFFER2;

  const u8 flags = (vertical ? DRAW_FLAG_VERTICAL : 0);
  const u8 vramoff = VRAM_Buffer2_Offset;

  VRAM_Buffer2[vramoff + 0] = ppu_addr >> 8;
  VRAM_Buffer2[vramoff + 1] = ppu_addr & 0xff;
  VRAM_Buffer2[vramoff + 2] = flags | (count & 0x3f);
  VRAM_Buffer2[vramoff + 3 + count] = 0;
  VRAM_Buffer2_Offset += 3 + count;

  return &VRAM_Buffer2[vramoff + 3];
}

static inline void drawlist_add_rle(u16 ppu_addr, bool vertical, u16 count, u8 value) {
  const u8 flags = DRAW_FLAG_RLE | (vertical ? DRAW_FLAG_VERTICAL : 0);
  const u8 vramoff = VRAM_Buffer1_Offset;
  VRAM_Buffer1[vramoff + 0] = ppu_addr >> 8;
  VRAM_Buffer1[vramoff + 1] = ppu_addr & 0xff;
  VRAM_Buffer1[vramoff + 2] = flags | (count & 0x3f);
  VRAM_Buffer1[vramoff + 3] = value;
  VRAM_Buffer1[vramoff + 4] = 0;
  VRAM_Buffer1_Offset += 4;
}

// Allocates a drawlist item that draws `count` background tiles.
// Returns a buffer of `count` items. The caller should assign each item to a background tile.
static inline u8* drawlist_bgtiles_alloc(u16 x, u16 y, u16 count) {
  return drawlist_alloc(ppu_addr_xy(x, y), false, count);
}

// Allocates a drawlist item that draws `count` background tiles, vertically.
// Returns a buffer of `count` items. The caller should assign each item to a background tile.
static inline u8* drawlist_bgtiles_alloc_vertical(u16 x, u16 y, u16 count) {
  return drawlist_alloc(ppu_addr_xy(x, y), true, count);
}

static inline u8* drawlist_priority_bgtiles_alloc(u16 x, u16 y, u16 count) {
  return drawlist_priority_alloc(ppu_addr_xy(x, y), false, count);
}

static inline u8* drawlist_priority_bgtiles_alloc_vertical(u16 x, u16 y, u16 count) {
  return drawlist_priority_alloc(ppu_addr_xy(x, y), true, count);
}

static inline void drawlist_set_bgtile(u16 x, u16 y, enum SMB_tilebg tile) {
  u8 *buf = drawlist_bgtiles_alloc(x, y, 1);
  buf[0] = tile;
}

static inline void drawlist_set_bgtiles_rle(u16 x, u16 y, u16 count, u8 value) {
  drawlist_add_rle(ppu_addr_xy(x, y), false, count, value);
}

static inline void drawlist_set_attr_rle(u16 x, u16 y, u16 count, u8 attr) {
  drawlist_add_rle(ppu_addr_xy_attr(x, y), false, count, PPU_NT_ATTR(attr, attr, attr, attr));
}

static inline void drawlist_set_attrs(u16 x, u16 y, u8 tl, u8 tr, u8 bl, u8 br) {
  u8 *buf = drawlist_alloc(ppu_addr_xy_attr(x, y), false, 1);
  buf[0] = PPU_NT_ATTR(tl, tr, bl, br);
}

static inline void drawlist_priority_set_attr(u16 x, u16 y, u8 tl, u8 tr, u8 bl, u8 br) {
  u8 *buf = drawlist_priority_alloc(ppu_addr_xy_attr(x, y), false, 1);
  buf[0] = PPU_NT_ATTR(tl, tr, bl, br);
}

static inline void drawlist_set_attr_nt0(u8 attr) {
  // This sets every nametable attribute except for the last one
  // (the last two 16x16 tiles in the nametable do not have its palette set)
  // It's not an issue in practice, because it gets overwritten by the area drawing code

  drawlist_set_attr_rle(0, 0, 0x3f,  attr);
}


static inline bool drawlist_is_empty(void) {
  return VRAM_Buffer1[0] == 0;
}

static inline void drawlist_set_palette_bg_all(
    u8 bg,
    u8 pal0_1, u8 pal0_2, u8 pal0_3,
    u8 pal1_1, u8 pal1_2, u8 pal1_3,
    u8 pal2_1, u8 pal2_2, u8 pal2_3,
    u8 pal3_1, u8 pal3_2, u8 pal3_3
) {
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

static inline void drawlist_set_palette_bg3(u8 bg, u8 pal1, u8 pal2, u8 pal3) {
  u8 *buf = drawlist_alloc(0x3f0c, false, 4);

  buf[0*4 + 0] = bg;
  buf[0*4 + 1] = pal1;
  buf[0*4 + 2] = pal2;
  buf[0*4 + 3] = pal3;
}

static inline void drawlist_set_palette_spr0(u8 bg, u8 pal1, u8 pal2, u8 pal3) {
  u8 *buf = drawlist_alloc(0x3f10, false, 4);

  buf[0*4 + 0] = bg;
  buf[0*4 + 1] = pal1;
  buf[0*4 + 2] = pal2;
  buf[0*4 + 3] = pal3;
}

static inline void draw_text(u16 x, u16 y, const char *s) {
  u16 count = 0;

  for (const char *cur = s; *cur != 0; cur++) {
    count += 1;
  }

  u8 *items = drawlist_bgtiles_alloc(x, y, count);

  for (u16 i = 0; i < count; i++) {
    items[i] = char_to_tile(s[i]);
  }
}


#endif
