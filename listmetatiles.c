
#define SMB1_MODE

#ifndef SMB1_MODE
#define SMB2J_MODE
#endif

#include <stdio.h>

#define unreachable() printf("oh no\n");

enum SMB_metatile {
  MT_0 = 0,
  MT_BLACK,

  MT_BUSH_L,
  MT_BUSH_M,
  MT_BUSH_R,

  MT_MOUNTAIN_L,
  MT_MOUNTAIN_DOTS_1,
  MT_MOUNTAIN_TOP,
  MT_MOUNTAIN_R,
  MT_MOUNTAIN_DOTS_2,
  MT_MOUNTAIN_GREEN,

  MT_BRIDGE_RAILING,

  MT_BOWSERBRIDGE_CHAIN,
  MT_TREE_TALL_1,
  MT_TREE_SHORT,
  MT_TREE_TALL_2,

  // 10
  MT_PIPE_VERT_WARP_TL,
  MT_PIPE_VERT_WARP_TR,
  MT_PIPE_VERT_DECO_TL,
  MT_PIPE_VERT_DECO_TR,
  MT_PIPE_VERT_UNDER_L,
  MT_PIPE_VERT_UNDER_R,

  // 16
  MT_TREELEDGE_L,
  MT_TREELEDGE_M,
  MT_TREELEDGE_R,

#ifdef SMB1_MODE
  MT_MUSHROOMLEDGE_L,
  MT_MUSHROOMLEDGE_M,
  MT_MUSHROOMLEDGE_R,
#endif

  // 1c/19
  MT_PIPE_SIDEWAYS_TL,
  MT_PIPE_SIDEWAYS_MIDDLE_T,

  // top of connnected pipe (as found at the beginning of 1-2 before Mario goes to underground)
  // 1e/1b
  MT_PIPE_CONNECTED_T,
  MT_PIPE_SIDEWAYS_BL,
  MT_PIPE_SIDEWAYS_MIDDLE_B,
  MT_PIPE_CONNECTED_B,

  // 22/1f
  MT_CORAL,

  MT_SPECIAL_BLOCKHIT,

  MT_FLAGPOLE_T,
  MT_FLAGPOLE_M,

  MT_SPECIAL_VINE,

#define METATILE_LAST_BEFORE_0x40 MT_SPECIAL_VINE

  // no metatiles from here until 0x40

  MT_ROPE_VERT = 0x40,        // |
  MT_PULLEY_ROPE_HORZ,        // --
  MT_PULLEY_ROPE_TL,          // |-
  MT_PULLEY_ROPE_TR,          // -|
  MT_ROPE_NONE,

  MT_CASTLE_TOP,
  MT_CASTLE_WINDOW_L,
  MT_CASTLE_BRICK,
  MT_CASTLE_WINDOW_R,
  MT_CASTLE_NOTCH,
  MT_CASTLE_DOOR_T,
  MT_CASTLE_DOOR_B,

  MT_TREELEDGE_TRUNK,

  MT_FENCE,
  MT_TREE_TRUNK,

#ifdef SMB1_MODE
  MT_MUSHROOMLEDGE_STEM_T,
  MT_MUSHROOMLEDGE_STEM_UNDER,
#endif

  // MT_BRICK_2 has a white outline on the top
  // 51/4f
  MT_BRICK_2,
  MT_BRICK,
  MT_BRICK_UNUSED,

#ifdef SMB1_MODE
  MT_STONE,
#endif

  // 55/52
  MT_BRICK_2_POWERUP,
#ifdef SMB2J_MODE
  MT_BRICK_2_POISONSHROOM,
#endif
  MT_BRICK_2_VINE,
  MT_BRICK_2_STAR,
  MT_BRICK_2_COINS,
  MT_BRICK_2_1UP,

  // 5a/58
  MT_BRICK_POWERUP,
#ifdef SMB2J_MODE
  MT_BRICK_POISONSHROOM,
#endif
  MT_BRICK_VINE,
  MT_BRICK_STAR,
  MT_BRICK_COINS,
  MT_BRICK_1UP,

  // 5f/5e
  MT_HIDDEN_1COIN,
  MT_HIDDEN_1UP,
#ifdef SMB2J_MODE
  MT_HIDDEN_POISONSHROOM,
  MT_HIDDEN_POWERUP,
#endif

  // 61/62
  MT_STAIR_BLOCK,

  // 62/63
  MT_CASTLE_INSIDE_WALL,
  MT_BRIDGE_BLOCK,

  MT_BULLETBILL_CANNON_T,
  MT_BULLETBILL_CANNON_BODY,
  MT_BULLETBILL_CANNON_B,

  MT_JUMPSPRING_T,
  MT_JUMPSPRING_B,

  // 69/6a
  MT_UNDERWATER_GROUND,
#ifdef SMB2J_MODE
  MT_STONE,
#endif

  MT_unk18,

  // 6b/6d
  MT_WATERPIPE_T,
  MT_WATERPIPE_B,

  // 6d/6f. Might be residual code
  MT_FLAGBALL,

#define METATILE_LAST_BEFORE_0x80 MT_FLAGBALL

  // no metatiles from here until 0x80

  MT_CLOUD_TL=0x80,
  MT_CLOUD_TM,
  MT_CLOUD_TR,
  MT_CLOUD_BL,
  MT_CLOUD_BM,
  MT_CLOUD_BR,

  MT_WATER_TOP,
  MT_WATER_BLANK,

  MT_CLOUD_BLOCK,
  MT_BOWSERBRIDGE_BLOCK,

#define METATILE_LAST_BEFORE_0xC0 MT_BOWSERBRIDGE_BLOCK

#ifdef SMB2J_MODE
  MT_CLOUDLEDGE_L,
  MT_CLOUDLEDGE_M,
  MT_CLOUDLEDGE_R,

#  undef METATILE_LAST_BEFORE_0xC0
#  define METATILE_LAST_BEFORE_0xC0 MT_CLOUDLEDGE_R
#endif

  // no metatiles from here until 0xc0

  MT_QUESTIONBLOCK_COIN = 0xc0,

  MT_QUESTIONBLOCK_POWERUP,
#ifdef SMB2J_MODE
  MT_QUESTIONBLOCK_POISONSHROOM,
#endif

  // c2/c3
  MT_COIN,
  MT_COIN_UNDERWATER,
  MT_BLOCK_EMPTY,   // appears as a used coin block
  MT_AXE,

#define METATILE_LAST MT_AXE
};

typedef unsigned char u8;


static u8 metatile_to_palette(enum SMB_metatile mt) {
  switch (mt) {
  case MT_0: return 0;
  case MT_BLACK: return 0;
  case MT_BOWSERBRIDGE_CHAIN: return 0;
  case MT_BRIDGE_RAILING: return 0;
  case MT_BUSH_L: return 0;
  case MT_BUSH_M: return 0;
  case MT_BUSH_R: return 0;
  case MT_CORAL: return 0;
  case MT_FLAGPOLE_M: return 0;
  case MT_FLAGPOLE_T: return 0;
  case MT_MOUNTAIN_DOTS_1: return 0;
  case MT_MOUNTAIN_DOTS_2: return 0;
  case MT_MOUNTAIN_GREEN: return 0;
  case MT_MOUNTAIN_L: return 0;
  case MT_MOUNTAIN_R: return 0;
  case MT_MOUNTAIN_TOP: return 0;
#ifdef SMB1_MODE
  case MT_MUSHROOMLEDGE_L: return 0;
  case MT_MUSHROOMLEDGE_M: return 0;
  case MT_MUSHROOMLEDGE_R: return 0;
#endif
  case MT_PIPE_CONNECTED_B: return 0;
  case MT_PIPE_CONNECTED_T: return 0;
  case MT_PIPE_SIDEWAYS_BL: return 0;
  case MT_PIPE_SIDEWAYS_MIDDLE_B: return 0;
  case MT_PIPE_SIDEWAYS_MIDDLE_T: return 0;
  case MT_PIPE_SIDEWAYS_TL: return 0;
  case MT_PIPE_VERT_DECO_TL: return 0;
  case MT_PIPE_VERT_DECO_TR: return 0;
  case MT_PIPE_VERT_UNDER_L: return 0;
  case MT_PIPE_VERT_UNDER_R: return 0;
  case MT_PIPE_VERT_WARP_TL: return 0;
  case MT_PIPE_VERT_WARP_TR: return 0;
  case MT_SPECIAL_BLOCKHIT: return 0;
  case MT_SPECIAL_VINE: return 0;
  case MT_TREELEDGE_L: return 0;
  case MT_TREELEDGE_M: return 0;
  case MT_TREELEDGE_R: return 0;
  case MT_TREE_SHORT: return 0;
  case MT_TREE_TALL_1: return 0;
  case MT_TREE_TALL_2: return 0;
  case MT_BRICK_1UP: return 1;
  case MT_BRICK_2_1UP: return 1;
  case MT_BRICK_2_COINS: return 1;
#ifdef SMB2J_MODE
  case MT_BRICK_2_POISONSHROOM: return 1;
#endif
  case MT_BRICK_2_POWERUP: return 1;
  case MT_BRICK_2: return 1;
  case MT_BRICK_2_STAR: return 1;
  case MT_BRICK_2_VINE: return 1;
  case MT_BRICK_COINS: return 1;
#ifdef SMB2J_MODE
  case MT_BRICK_POISONSHROOM: return 1;
#endif
  case MT_BRICK_POWERUP: return 1;
  case MT_BRICK: return 1;
  case MT_BRICK_STAR: return 1;
  case MT_BRICK_UNUSED: return 1;
  case MT_BRICK_VINE: return 1;
  case MT_BRIDGE_BLOCK: return 1;
  case MT_BULLETBILL_CANNON_BODY: return 1;
  case MT_BULLETBILL_CANNON_B: return 1;
  case MT_BULLETBILL_CANNON_T: return 1;
  case MT_CASTLE_BRICK: return 1;
  case MT_CASTLE_DOOR_B: return 1;
  case MT_CASTLE_DOOR_T: return 1;
  case MT_CASTLE_INSIDE_WALL: return 1;
  case MT_CASTLE_NOTCH: return 1;
  case MT_CASTLE_TOP: return 1;
  case MT_CASTLE_WINDOW_L: return 1;
  case MT_CASTLE_WINDOW_R: return 1;
  case MT_FENCE: return 1;
  case MT_FLAGBALL: return 1;
  case MT_HIDDEN_1COIN: return 1;
  case MT_HIDDEN_1UP: return 1;
#ifdef SMB2J_MODE
  case MT_HIDDEN_POISONSHROOM: return 1;
  case MT_HIDDEN_POWERUP: return 1;
#endif
  case MT_JUMPSPRING_B: return 1;
  case MT_JUMPSPRING_T: return 1;
#ifdef SMB1_MODE
  case MT_MUSHROOMLEDGE_STEM_T: return 1;
  case MT_MUSHROOMLEDGE_STEM_UNDER: return 1;
#endif
  case MT_PULLEY_ROPE_HORZ: return 1;
  case MT_PULLEY_ROPE_TL: return 1;
  case MT_PULLEY_ROPE_TR: return 1;
  case MT_ROPE_NONE: return 1;
  case MT_ROPE_VERT: return 1;
  case MT_STAIR_BLOCK: return 1;
  case MT_STONE: return 1;
  case MT_TREELEDGE_TRUNK: return 1;
  case MT_TREE_TRUNK: return 1;
  case MT_UNDERWATER_GROUND: return 1;
  case MT_unk18: return 1;
  case MT_WATERPIPE_B: return 1;
  case MT_WATERPIPE_T: return 1;
  case MT_BOWSERBRIDGE_BLOCK: return 2;
  case MT_CLOUD_BLOCK: return 2;
  case MT_CLOUD_BL: return 2;
  case MT_CLOUD_BM: return 2;
  case MT_CLOUD_BR: return 2;
#ifdef SMB2J_MODE
  case MT_CLOUDLEDGE_L: return 2;
  case MT_CLOUDLEDGE_M: return 2;
  case MT_CLOUDLEDGE_R: return 2;
#endif
  case MT_CLOUD_TL: return 2;
  case MT_CLOUD_TM: return 2;
  case MT_CLOUD_TR: return 2;
  case MT_WATER_BLANK: return 2;
  case MT_WATER_TOP: return 2;
  case MT_AXE: return 3;
  case MT_BLOCK_EMPTY: return 3;
  case MT_COIN: return 3;
  case MT_COIN_UNDERWATER: return 3;
  case MT_QUESTIONBLOCK_COIN: return 3;
#ifdef SMB2J_MODE
  case MT_QUESTIONBLOCK_POISONSHROOM: return 3;
#endif
  case MT_QUESTIONBLOCK_POWERUP: return 3;

  default: unreachable();
  }
}

static void metatile_to_bgtiles(const enum SMB_metatile mt, u8 *palette, u8 *tl, u8 *tr, u8 *bl, u8 *br) {
  // Inlined from MetatileGraphics_Low/High

  *palette = metatile_to_palette(mt);

#define TILES(m, a,b,c,d) case m: { *tl = a; *bl = b; *tr = c; *br = d; return; }

  switch (mt) {
  TILES(MT_0,                             0x24, 0x24, 0x24, 0x24);
  TILES(MT_BLACK,                         0x27, 0x27, 0x27, 0x27);
  TILES(MT_BUSH_L,                        0x24, 0x24, 0x24, 0x35);
  TILES(MT_BUSH_M,                        0x36, 0x25, 0x37, 0x25);
  TILES(MT_BUSH_R,                        0x24, 0x38, 0x24, 0x24);
  TILES(MT_MOUNTAIN_L,                    0x24, 0x30, 0x30, 0x26);
  TILES(MT_MOUNTAIN_DOTS_1,               0x26, 0x26, 0x34, 0x26);
  TILES(MT_MOUNTAIN_TOP,                  0x24, 0x31, 0x24, 0x32);
  TILES(MT_MOUNTAIN_R,                    0x33, 0x26, 0x24, 0x33);
  TILES(MT_MOUNTAIN_DOTS_2,               0x34, 0x26, 0x26, 0x26);
  TILES(MT_MOUNTAIN_GREEN,                0x26, 0x26, 0x26, 0x26);
  TILES(MT_BRIDGE_RAILING,                0x24, 0xC0, 0x24, 0xC0);
  TILES(MT_BOWSERBRIDGE_CHAIN,            0x24, 0x7F, 0x7F, 0x24);
  TILES(MT_TREE_TALL_1,                   0xB8, 0xBA, 0xB9, 0xBB);
  TILES(MT_TREE_SHORT,                    0xB8, 0xBC, 0xB9, 0xBD);
  TILES(MT_TREE_TALL_2,                   0xBA, 0xBC, 0xBB, 0xBD);
  TILES(MT_PIPE_VERT_WARP_TL,             0x60, 0x64, 0x61, 0x65);
  TILES(MT_PIPE_VERT_WARP_TR,             0x62, 0x66, 0x63, 0x67);
  TILES(MT_PIPE_VERT_DECO_TL,             0x60, 0x64, 0x61, 0x65);
  TILES(MT_PIPE_VERT_DECO_TR,             0x62, 0x66, 0x63, 0x67);
  TILES(MT_PIPE_VERT_UNDER_L,             0x68, 0x68, 0x69, 0x69);
  TILES(MT_PIPE_VERT_UNDER_R,             0x26, 0x26, 0x6A, 0x6A);
  TILES(MT_TREELEDGE_L,                   0x4B, 0x4C, 0x4D, 0x4E);
  TILES(MT_TREELEDGE_M,                   0x4D, 0x4F, 0x4D, 0x4F);
  TILES(MT_TREELEDGE_R,                   0x4D, 0x4E, 0x50, 0x51);
  TILES(MT_PIPE_SIDEWAYS_TL,              0x86, 0x8A, 0x87, 0x8B);
  TILES(MT_PIPE_SIDEWAYS_MIDDLE_T,        0x88, 0x8C, 0x88, 0x8C);
  TILES(MT_PIPE_CONNECTED_T,              0x89, 0x8D, 0x69, 0x69);
  TILES(MT_PIPE_SIDEWAYS_BL,              0x8E, 0x91, 0x8F, 0x92);
  TILES(MT_PIPE_SIDEWAYS_MIDDLE_B,        0x26, 0x93, 0x26, 0x93);
  TILES(MT_PIPE_CONNECTED_B,              0x90, 0x94, 0x69, 0x69);
  TILES(MT_CORAL,                         0xA4, 0xE9, 0xEA, 0xEB);
  TILES(MT_SPECIAL_BLOCKHIT,              0x24, 0x24, 0x24, 0x24);
  TILES(MT_FLAGPOLE_T,                    0x24, 0x2F, 0x24, 0x3D);
  TILES(MT_FLAGPOLE_M,                    0xA2, 0xA2, 0xA3, 0xA3);
  TILES(MT_SPECIAL_VINE,                  0x24, 0x24, 0x24, 0x24);
  TILES(MT_ROPE_VERT,                     0xA2, 0xA2, 0xA3, 0xA3);
  TILES(MT_PULLEY_ROPE_HORZ,              0x99, 0x24, 0x99, 0x24);
  TILES(MT_PULLEY_ROPE_TL,                0x24, 0xA2, 0x3E, 0x3F);
  TILES(MT_PULLEY_ROPE_TR,                0x5B, 0x5C, 0x24, 0xA3);
  TILES(MT_ROPE_NONE,                     0x24, 0x24, 0x24, 0x24);
  TILES(MT_CASTLE_TOP,                    0x9D, 0x47, 0x9E, 0x47);
  TILES(MT_CASTLE_WINDOW_L,               0x47, 0x47, 0x27, 0x27);
  TILES(MT_CASTLE_BRICK,                  0x47, 0x47, 0x47, 0x47);
  TILES(MT_CASTLE_WINDOW_R,               0x27, 0x27, 0x47, 0x47);
  TILES(MT_CASTLE_NOTCH,                  0xA9, 0x47, 0xAA, 0x47);
  TILES(MT_CASTLE_DOOR_T,                 0x9B, 0x27, 0x9C, 0x27);
  TILES(MT_CASTLE_DOOR_B,                 0x27, 0x27, 0x27, 0x27);
  TILES(MT_TREELEDGE_TRUNK,               0x52, 0x52, 0x52, 0x52);
  TILES(MT_FENCE,                         0x80, 0xA0, 0x81, 0xA1);
  TILES(MT_TREE_TRUNK,                    0xBE, 0xBE, 0xBF, 0xBF);
  TILES(MT_BRICK_2,                       0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK,                         0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_UNUSED,                  0x45, 0x47, 0x45, 0x47);
  TILES(MT_STONE,                         0xB4, 0xB6, 0xB5, 0xB7);
  TILES(MT_BRICK_2_POWERUP,               0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_VINE,                  0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_STAR,                  0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_COINS,                 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_1UP,                   0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_POWERUP,                 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_VINE,                    0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_STAR,                    0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_COINS,                   0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_1UP,                     0x47, 0x47, 0x47, 0x47);
  TILES(MT_HIDDEN_1COIN,                  0x24, 0x24, 0x24, 0x24);
  TILES(MT_HIDDEN_1UP,                    0x24, 0x24, 0x24, 0x24);
  TILES(MT_STAIR_BLOCK,                   0xAB, 0xAC, 0xAD, 0xAE);
  TILES(MT_CASTLE_INSIDE_WALL,            0x5D, 0x5E, 0x5D, 0x5E);
  TILES(MT_BRIDGE_BLOCK,                  0xC1, 0x24, 0xC1, 0x24);
  TILES(MT_BULLETBILL_CANNON_T,           0xC6, 0xC8, 0xC7, 0xC9);
  TILES(MT_BULLETBILL_CANNON_BODY,        0xCA, 0xCC, 0xCB, 0xCD);
  TILES(MT_BULLETBILL_CANNON_B,           0x2A, 0x2A, 0x40, 0x40);
  TILES(MT_JUMPSPRING_T,                  0x24, 0x24, 0x24, 0x24);
  TILES(MT_JUMPSPRING_B,                  0x24, 0x47, 0x24, 0x47);
  TILES(MT_UNDERWATER_GROUND,             0x82, 0x83, 0x84, 0x85);
  TILES(MT_unk18,                         0x24, 0x47, 0x24, 0x47);
  TILES(MT_WATERPIPE_T,                   0x86, 0x8A, 0x87, 0x8B);
  TILES(MT_WATERPIPE_B,                   0x8E, 0x91, 0x8F, 0x92);
  TILES(MT_FLAGBALL,                      0x24, 0x2F, 0x24, 0x3D);
  TILES(MT_CLOUD_TL,                      0x24, 0x24, 0x24, 0x35);
  TILES(MT_CLOUD_TM,                      0x36, 0x25, 0x37, 0x25);
  TILES(MT_CLOUD_TR,                      0x24, 0x38, 0x24, 0x24);
  TILES(MT_CLOUD_BL,                      0x24, 0x24, 0x39, 0x24);
  TILES(MT_CLOUD_BM,                      0x3A, 0x24, 0x3B, 0x24);
  TILES(MT_CLOUD_BR,                      0x3C, 0x24, 0x24, 0x24);
  TILES(MT_WATER_TOP,                     0x41, 0x26, 0x41, 0x26);
  TILES(MT_WATER_BLANK,                   0x26, 0x26, 0x26, 0x26);
  TILES(MT_CLOUD_BLOCK,                   0xB0, 0xB1, 0xB2, 0xB3);
  TILES(MT_BOWSERBRIDGE_BLOCK,            0x77, 0x79, 0x77, 0x79);
  TILES(MT_QUESTIONBLOCK_COIN,            0x53, 0x55, 0x54, 0x56);
  TILES(MT_QUESTIONBLOCK_POWERUP,         0x53, 0x55, 0x54, 0x56);
  TILES(MT_COIN,                          0xA5, 0xA7, 0xA6, 0xA8);
  TILES(MT_COIN_UNDERWATER,               0xC2, 0xC4, 0xC3, 0xC5);
  TILES(MT_BLOCK_EMPTY,                   0x57, 0x59, 0x58, 0x5A);
  TILES(MT_AXE,                           0x7B, 0x7D, 0x7C, 0x7E);

#ifdef SMB1_MODE
  TILES(MT_MUSHROOMLEDGE_L,               0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_MUSHROOMLEDGE_M,               0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_MUSHROOMLEDGE_R,               0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_MUSHROOMLEDGE_STEM_T,          0x75, 0xBA, 0x76, 0xBB);
  TILES(MT_MUSHROOMLEDGE_STEM_UNDER,      0xBA, 0xBA, 0xBB, 0xBB);
#endif
#ifdef SMB2J_MODE
  TILES(MT_BRICK_2_POISONSHROOM,          0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_POISONSHROOM,            0x47, 0x47, 0x47, 0x47);
  TILES(MT_HIDDEN_POISONSHROOM,           0x24, 0x24, 0x24, 0x24);
  TILES(MT_HIDDEN_POWERUP,                0x24, 0x24, 0x24, 0x24);
  TILES(MT_CLOUDLEDGE_L,                  0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_CLOUDLEDGE_M,                  0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_CLOUDLEDGE_R,                  0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_QUESTIONBLOCK_POISONSHROOM,    0x53, 0x55, 0x54, 0x56);
#endif

#undef TILES

  default: unreachable();
  }
}

static void checkimpl(const char *name, enum SMB_metatile mt) {
  u8 palette, a,b,c,d;

  metatile_to_bgtiles(mt, &palette, &a, &b, &c, &d);

  printf("TILES(%-32s, %d, 0x%02X, 0x%02X, 0x%02X, 0x%02X);\n", name, palette, a,b,c,d);
}

#define CHECK(x) checkimpl(#x, x);

int main() {
CHECK(MT_0)
CHECK(MT_BLACK)
CHECK(MT_BUSH_L)
CHECK(MT_BUSH_M)
CHECK(MT_BUSH_R)
CHECK(MT_MOUNTAIN_L)
CHECK(MT_MOUNTAIN_DOTS_1)
CHECK(MT_MOUNTAIN_TOP)
CHECK(MT_MOUNTAIN_R)
CHECK(MT_MOUNTAIN_DOTS_2)
CHECK(MT_MOUNTAIN_GREEN)
CHECK(MT_BRIDGE_RAILING)
CHECK(MT_BOWSERBRIDGE_CHAIN)
CHECK(MT_TREE_TALL_1)
CHECK(MT_TREE_SHORT)
CHECK(MT_TREE_TALL_2)
CHECK(MT_PIPE_VERT_WARP_TL)
CHECK(MT_PIPE_VERT_WARP_TR)
CHECK(MT_PIPE_VERT_DECO_TL)
CHECK(MT_PIPE_VERT_DECO_TR)
CHECK(MT_PIPE_VERT_UNDER_L)
CHECK(MT_PIPE_VERT_UNDER_R)
CHECK(MT_TREELEDGE_L)
CHECK(MT_TREELEDGE_M)
CHECK(MT_TREELEDGE_R)
CHECK(MT_PIPE_SIDEWAYS_TL)
CHECK(MT_PIPE_SIDEWAYS_MIDDLE_T)
CHECK(MT_PIPE_CONNECTED_T)
CHECK(MT_PIPE_SIDEWAYS_BL)
CHECK(MT_PIPE_SIDEWAYS_MIDDLE_B)
CHECK(MT_PIPE_CONNECTED_B)
CHECK(MT_CORAL)
CHECK(MT_SPECIAL_BLOCKHIT)
CHECK(MT_FLAGPOLE_T)
CHECK(MT_FLAGPOLE_M)
CHECK(MT_SPECIAL_VINE)
CHECK(MT_ROPE_VERT)
CHECK(MT_PULLEY_ROPE_HORZ)
CHECK(MT_PULLEY_ROPE_TL)
CHECK(MT_PULLEY_ROPE_TR)
CHECK(MT_ROPE_NONE)
CHECK(MT_CASTLE_TOP)
CHECK(MT_CASTLE_WINDOW_L)
CHECK(MT_CASTLE_BRICK)
CHECK(MT_CASTLE_WINDOW_R)
CHECK(MT_CASTLE_NOTCH)
CHECK(MT_CASTLE_DOOR_T)
CHECK(MT_CASTLE_DOOR_B)
CHECK(MT_TREELEDGE_TRUNK)
CHECK(MT_FENCE)
CHECK(MT_TREE_TRUNK)
CHECK(MT_BRICK_2)
CHECK(MT_BRICK)
CHECK(MT_BRICK_UNUSED)
CHECK(MT_STONE)
CHECK(MT_BRICK_2_POWERUP)
CHECK(MT_BRICK_2_VINE)
CHECK(MT_BRICK_2_STAR)
CHECK(MT_BRICK_2_COINS)
CHECK(MT_BRICK_2_1UP)
CHECK(MT_BRICK_POWERUP)
CHECK(MT_BRICK_VINE)
CHECK(MT_BRICK_STAR)
CHECK(MT_BRICK_COINS)
CHECK(MT_BRICK_1UP)
CHECK(MT_HIDDEN_1COIN)
CHECK(MT_HIDDEN_1UP)
CHECK(MT_STAIR_BLOCK)
CHECK(MT_CASTLE_INSIDE_WALL)
CHECK(MT_BRIDGE_BLOCK)
CHECK(MT_BULLETBILL_CANNON_T)
CHECK(MT_BULLETBILL_CANNON_BODY)
CHECK(MT_BULLETBILL_CANNON_B)
CHECK(MT_JUMPSPRING_T)
CHECK(MT_JUMPSPRING_B)
CHECK(MT_UNDERWATER_GROUND)
CHECK(MT_unk18)
CHECK(MT_WATERPIPE_T)
CHECK(MT_WATERPIPE_B)
CHECK(MT_FLAGBALL)
CHECK(MT_CLOUD_TL)
CHECK(MT_CLOUD_TM)
CHECK(MT_CLOUD_TR)
CHECK(MT_CLOUD_BL)
CHECK(MT_CLOUD_BM)
CHECK(MT_CLOUD_BR)
CHECK(MT_WATER_TOP)
CHECK(MT_WATER_BLANK)
CHECK(MT_CLOUD_BLOCK)
CHECK(MT_BOWSERBRIDGE_BLOCK)
CHECK(MT_QUESTIONBLOCK_COIN)
CHECK(MT_QUESTIONBLOCK_POWERUP)
CHECK(MT_COIN)
CHECK(MT_COIN_UNDERWATER)
CHECK(MT_BLOCK_EMPTY)
CHECK(MT_AXE)

#ifdef SMB1_MODE
CHECK(MT_MUSHROOMLEDGE_L)
CHECK(MT_MUSHROOMLEDGE_M)
CHECK(MT_MUSHROOMLEDGE_R)
CHECK(MT_MUSHROOMLEDGE_STEM_T)
CHECK(MT_MUSHROOMLEDGE_STEM_UNDER)
#endif

#ifdef SMB2J_MODE
CHECK(MT_BRICK_2_POISONSHROOM)
CHECK(MT_BRICK_POISONSHROOM)
CHECK(MT_HIDDEN_POISONSHROOM)
CHECK(MT_HIDDEN_POWERUP)
CHECK(MT_CLOUDLEDGE_L)
CHECK(MT_CLOUDLEDGE_M)
CHECK(MT_CLOUDLEDGE_R)
CHECK(MT_QUESTIONBLOCK_POISONSHROOM)
#endif

return 0;
}
