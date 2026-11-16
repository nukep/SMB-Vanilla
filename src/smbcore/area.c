#include "consts.h"
#include "ctx.h"
#include "tiles.h"
#include "types.h"
#include "util.h"
#include "vars.h"


static void RenderAreaGraphics(const u16 cursor_x);
static void RenderAttributeTables(const u16 cursor_x);
static void AreaParserCore(void);
static void ProcessAreaData(void);
static u8 decode_area_data_to_idx(const u8 data0, const u8 data1);
static void decode_area_data_dispatch(const u8 objoff, const u8 idx);
static void AlterAreaAttributes(u8 param_1);
static void ScrollLockObject_Warp(void);
static void TreeLedge(u8 param_1);
static void NoUnder(const enum SMB_metatile mt, const u8 param_2);
static void PulleyRopeObject(u8 param_1);
static void CastleObject(u8 param_1);
static void WaterPipe(u8 param_1);
static void IntroPipe(u8 param_1);
static void ExitPipe(u8 param_1);
static void VerticalPipe(u8 param_1, bool decorative);
static struct_yr06r07 GetPipeHeight(u8 param_1);
static void Hole_Water(u8 param_1);
static void QuestionBlockRow_High(u8 param_1);
static void QuestionBlockRow_Low(u8 param_1);
static void Bridge_High(u8 param_1);
static void Bridge_Middle(u8 param_1);
static void Bridge_Low(u8 param_1);
static void FlagBalls_Residual(u8 param_1);
static void FlagpoleObject(void);
static void EndlessRope(void);
static void BalancePlatRope(u8 param_1);
static void RowOfCoins(u8 param_1);
static void EmptyBlock(u8 param_1);
static void RowOfBricks(u8 param_1);
static void RowOfSolidBlocks(u8 param_1);
static void ColumnOfBricks(u8 param_1);
static void ColumnOfSolidBlocks(u8 param_1);
static void BulletBillCannon(u8 param_1);
static void StaircaseObject(u8 param_1);
static void Jumpspring(u8 param_1);
static void Hole_Empty(u8 param_1);
static void RenderUnderPart(const enum SMB_metatile mt, const u8 mt_y, const u8 param_3);
static struct_ycr07 ChkLrgObjLength(u8 param_1);
static void ChkLrgObjFixedLength(u8 param_1, u8 param_2);
static struct_yr07 GetLrgObjAttrib(u8 param_1);

#ifdef SMB1_MODE
static void MushroomLedge(u8 param_1);
#endif
#ifdef SMB2J_MODE
static void CloudLedge(u8 param_1);
#endif

#ifdef SMB2J_MODE
static void UpsideDownPipe_High(u8 param_1);
static void UpsideDownPipe_Low(u8 param_1);
static void WindOn(void);
static void WindOff(void);
#endif

enum {
  AREAPARSERTASKS_UNK_0,
  AREAPARSERTASKS_UNK_1,
  AREAPARSERTASKS_UNK_2,
  AREAPARSERTASKS_UNK_3,
  AREAPARSERTASKS_UNK_4,
  AREAPARSERTASKS_UNK_5,
  AREAPARSERTASKS_UNK_6,
  AREAPARSERTASKS_UNK_7,
};

enum {
  DECODEAREADATA_UNK_0,
  DECODEAREADATA_UNK_1,
  DECODEAREADATA_UNK_2,
  DECODEAREADATA_UNK_3,
  DECODEAREADATA_UNK_4,
  DECODEAREADATA_UNK_5,
  DECODEAREADATA_UNK_6,
  DECODEAREADATA_UNK_7,
  DECODEAREADATA_UNK_8,
  DECODEAREADATA_UNK_9,
  DECODEAREADATA_UNK_10,
  DECODEAREADATA_UNK_11,
  DECODEAREADATA_UNK_12,
  DECODEAREADATA_UNK_13,
  DECODEAREADATA_UNK_14,
  DECODEAREADATA_UNK_15,
  DECODEAREADATA_UNK_16,
  DECODEAREADATA_UNK_17,
  DECODEAREADATA_UNK_18,
  DECODEAREADATA_UNK_19,
  DECODEAREADATA_UNK_20,
  DECODEAREADATA_UNK_21,
#ifdef SMB2J_MODE
  DECODEAREADATA_UNK_47,
  DECODEAREADATA_UNK_48,
#endif
  DECODEAREADATA_UNK_22,
#ifdef SMB2J_MODE
  DECODEAREADATA_UNK_49,
#endif
  DECODEAREADATA_UNK_23,
  DECODEAREADATA_UNK_24,

  DECODEAREADATA_UNK_25,
#ifdef SMB2J_MODE
  DECODEAREADATA_UNK_50,
  DECODEAREADATA_UNK_51,
#endif
  DECODEAREADATA_UNK_26,

#ifdef SMB2J_MODE
  DECODEAREADATA_UNK_52,
#endif
  DECODEAREADATA_UNK_27,
  DECODEAREADATA_UNK_28,
  DECODEAREADATA_UNK_29,
  DECODEAREADATA_UNK_30,

  DECODEAREADATA_UNK_31,
  DECODEAREADATA_UNK_32,
  DECODEAREADATA_UNK_33,
  DECODEAREADATA_UNK_34,
  DECODEAREADATA_UNK_35,
  DECODEAREADATA_UNK_36,
  DECODEAREADATA_UNK_37,
  DECODEAREADATA_UNK_38,
  DECODEAREADATA_UNK_39,
  DECODEAREADATA_UNK_40,
  DECODEAREADATA_UNK_41,
  DECODEAREADATA_UNK_42,
  DECODEAREADATA_UNK_43,
  DECODEAREADATA_UNK_44,
  DECODEAREADATA_UNK_45,
#ifdef SMB2J_MODE
  DECODEAREADATA_UNK_53,
  DECODEAREADATA_UNK_54,
#endif
  DECODEAREADATA_UNK_46,
};

enum {
  AREASTYLEOBJECT_UNK_0,
  AREASTYLEOBJECT_UNK_1,
  AREASTYLEOBJECT_UNK_2,
};


static void metatile_to_bgtiles(const enum SMB_metatile mt, u8 *palette, u8 *tl, u8 *tr, u8 *bl, u8 *br) {
  // Inlined from MetatileGraphics_Low/High
  // Palette is the 2 high bits of the original metatile encodings

#define TILES(m, p,a,b,c,d) case m: { *palette = p, *tl = a; *bl = b; *tr = c; *br = d; return; }

  switch (mt) {
  TILES(MT_0,                             0, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_BLACK,                         0, 0x27, 0x27, 0x27, 0x27);
  TILES(MT_BUSH_L,                        0, 0x24, 0x24, 0x24, 0x35);
  TILES(MT_BUSH_M,                        0, 0x36, 0x25, 0x37, 0x25);
  TILES(MT_BUSH_R,                        0, 0x24, 0x38, 0x24, 0x24);
  TILES(MT_MOUNTAIN_L,                    0, 0x24, 0x30, 0x30, 0x26);
  TILES(MT_MOUNTAIN_DOTS_1,               0, 0x26, 0x26, 0x34, 0x26);
  TILES(MT_MOUNTAIN_TOP,                  0, 0x24, 0x31, 0x24, 0x32);
  TILES(MT_MOUNTAIN_R,                    0, 0x33, 0x26, 0x24, 0x33);
  TILES(MT_MOUNTAIN_DOTS_2,               0, 0x34, 0x26, 0x26, 0x26);
  TILES(MT_MOUNTAIN_GREEN,                0, 0x26, 0x26, 0x26, 0x26);
  TILES(MT_BRIDGE_RAILING,                0, 0x24, 0xC0, 0x24, 0xC0);
  TILES(MT_BOWSERBRIDGE_CHAIN,            0, 0x24, 0x7F, 0x7F, 0x24);
  TILES(MT_TREE_TALL_1,                   0, 0xB8, 0xBA, 0xB9, 0xBB);
  TILES(MT_TREE_SHORT,                    0, 0xB8, 0xBC, 0xB9, 0xBD);
  TILES(MT_TREE_TALL_2,                   0, 0xBA, 0xBC, 0xBB, 0xBD);
  TILES(MT_PIPE_VERT_WARP_TL,             0, 0x60, 0x64, 0x61, 0x65);
  TILES(MT_PIPE_VERT_WARP_TR,             0, 0x62, 0x66, 0x63, 0x67);
  TILES(MT_PIPE_VERT_DECO_TL,             0, 0x60, 0x64, 0x61, 0x65);
  TILES(MT_PIPE_VERT_DECO_TR,             0, 0x62, 0x66, 0x63, 0x67);
  TILES(MT_PIPE_VERT_UNDER_L,             0, 0x68, 0x68, 0x69, 0x69);
  TILES(MT_PIPE_VERT_UNDER_R,             0, 0x26, 0x26, 0x6A, 0x6A);
  TILES(MT_TREELEDGE_L,                   0, 0x4B, 0x4C, 0x4D, 0x4E);
  TILES(MT_TREELEDGE_M,                   0, 0x4D, 0x4F, 0x4D, 0x4F);
  TILES(MT_TREELEDGE_R,                   0, 0x4D, 0x4E, 0x50, 0x51);
  TILES(MT_PIPE_SIDEWAYS_TL,              0, 0x86, 0x8A, 0x87, 0x8B);
  TILES(MT_PIPE_SIDEWAYS_MIDDLE_T,        0, 0x88, 0x8C, 0x88, 0x8C);
  TILES(MT_PIPE_CONNECTED_T,              0, 0x89, 0x8D, 0x69, 0x69);
  TILES(MT_PIPE_SIDEWAYS_BL,              0, 0x8E, 0x91, 0x8F, 0x92);
  TILES(MT_PIPE_SIDEWAYS_MIDDLE_B,        0, 0x26, 0x93, 0x26, 0x93);
  TILES(MT_PIPE_CONNECTED_B,              0, 0x90, 0x94, 0x69, 0x69);
  TILES(MT_CORAL,                         0, 0xA4, 0xE9, 0xEA, 0xEB);
  TILES(MT_SPECIAL_BLOCKHIT,              0, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_FLAGPOLE_T,                    0, 0x24, 0x2F, 0x24, 0x3D);
  TILES(MT_FLAGPOLE_M,                    0, 0xA2, 0xA2, 0xA3, 0xA3);
  TILES(MT_SPECIAL_VINE,                  0, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_ROPE_VERT,                     1, 0xA2, 0xA2, 0xA3, 0xA3);
  TILES(MT_PULLEY_ROPE_HORZ,              1, 0x99, 0x24, 0x99, 0x24);
  TILES(MT_PULLEY_ROPE_TL,                1, 0x24, 0xA2, 0x3E, 0x3F);
  TILES(MT_PULLEY_ROPE_TR,                1, 0x5B, 0x5C, 0x24, 0xA3);
  TILES(MT_ROPE_NONE,                     1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_CASTLE_TOP,                    1, 0x9D, 0x47, 0x9E, 0x47);
  TILES(MT_CASTLE_WINDOW_L,               1, 0x47, 0x47, 0x27, 0x27);
  TILES(MT_CASTLE_BRICK,                  1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_CASTLE_WINDOW_R,               1, 0x27, 0x27, 0x47, 0x47);
  TILES(MT_CASTLE_NOTCH,                  1, 0xA9, 0x47, 0xAA, 0x47);
  TILES(MT_CASTLE_DOOR_T,                 1, 0x9B, 0x27, 0x9C, 0x27);
  TILES(MT_CASTLE_DOOR_B,                 1, 0x27, 0x27, 0x27, 0x27);
  TILES(MT_TREELEDGE_TRUNK,               1, 0x52, 0x52, 0x52, 0x52);
  TILES(MT_FENCE,                         1, 0x80, 0xA0, 0x81, 0xA1);
  TILES(MT_TREE_TRUNK,                    1, 0xBE, 0xBE, 0xBF, 0xBF);
  TILES(MT_BRICK_2,                       1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK,                         1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_UNUSED,                  1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_STONE,                         1, 0xB4, 0xB6, 0xB5, 0xB7);
  TILES(MT_BRICK_2_POWERUP,               1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_VINE,                  1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_STAR,                  1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_COINS,                 1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_2_1UP,                   1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_POWERUP,                 1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_VINE,                    1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_STAR,                    1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_COINS,                   1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_BRICK_1UP,                     1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_HIDDEN_1COIN,                  1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_HIDDEN_1UP,                    1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_STAIR_BLOCK,                   1, 0xAB, 0xAC, 0xAD, 0xAE);
  TILES(MT_CASTLE_INSIDE_WALL,            1, 0x5D, 0x5E, 0x5D, 0x5E);
  TILES(MT_BRIDGE_BLOCK,                  1, 0xC1, 0x24, 0xC1, 0x24);
  TILES(MT_BULLETBILL_CANNON_T,           1, 0xC6, 0xC8, 0xC7, 0xC9);
  TILES(MT_BULLETBILL_CANNON_BODY,        1, 0xCA, 0xCC, 0xCB, 0xCD);
  TILES(MT_BULLETBILL_CANNON_B,           1, 0x2A, 0x2A, 0x40, 0x40);
  TILES(MT_JUMPSPRING_T,                  1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_JUMPSPRING_B,                  1, 0x24, 0x47, 0x24, 0x47);
  TILES(MT_UNDERWATER_GROUND,             1, 0x82, 0x83, 0x84, 0x85);
  TILES(MT_unk18,                         1, 0x24, 0x47, 0x24, 0x47);
  TILES(MT_WATERPIPE_T,                   1, 0x86, 0x8A, 0x87, 0x8B);
  TILES(MT_WATERPIPE_B,                   1, 0x8E, 0x91, 0x8F, 0x92);
  TILES(MT_FLAGBALL,                      1, 0x24, 0x2F, 0x24, 0x3D);
  TILES(MT_CLOUD_TL,                      2, 0x24, 0x24, 0x24, 0x35);
  TILES(MT_CLOUD_TM,                      2, 0x36, 0x25, 0x37, 0x25);
  TILES(MT_CLOUD_TR,                      2, 0x24, 0x38, 0x24, 0x24);
  TILES(MT_CLOUD_BL,                      2, 0x24, 0x24, 0x39, 0x24);
  TILES(MT_CLOUD_BM,                      2, 0x3A, 0x24, 0x3B, 0x24);
  TILES(MT_CLOUD_BR,                      2, 0x3C, 0x24, 0x24, 0x24);
  TILES(MT_WATER_TOP,                     2, 0x41, 0x26, 0x41, 0x26);
  TILES(MT_WATER_BLANK,                   2, 0x26, 0x26, 0x26, 0x26);
  TILES(MT_CLOUD_BLOCK,                   2, 0xB0, 0xB1, 0xB2, 0xB3);
  TILES(MT_BOWSERBRIDGE_BLOCK,            2, 0x77, 0x79, 0x77, 0x79);
  TILES(MT_QUESTIONBLOCK_COIN,            3, 0x53, 0x55, 0x54, 0x56);
  TILES(MT_QUESTIONBLOCK_POWERUP,         3, 0x53, 0x55, 0x54, 0x56);
  TILES(MT_COIN,                          3, 0xA5, 0xA7, 0xA6, 0xA8);
  TILES(MT_COIN_UNDERWATER,               3, 0xC2, 0xC4, 0xC3, 0xC5);
  TILES(MT_BLOCK_EMPTY,                   3, 0x57, 0x59, 0x58, 0x5A);
  TILES(MT_AXE,                           3, 0x7B, 0x7D, 0x7C, 0x7E);

#ifdef SMB1_MODE
  TILES(MT_MUSHROOMLEDGE_L,               0, 0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_MUSHROOMLEDGE_M,               0, 0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_MUSHROOMLEDGE_R,               0, 0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_MUSHROOMLEDGE_STEM_T,          1, 0x75, 0xBA, 0x76, 0xBB);
  TILES(MT_MUSHROOMLEDGE_STEM_UNDER,      1, 0xBA, 0xBA, 0xBB, 0xBB);
#endif

#ifdef SMB2J_MODE
  TILES(MT_BRICK_2_POISONSHROOM,          1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_POISONSHROOM,            1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_HIDDEN_POISONSHROOM,           1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_HIDDEN_POWERUP,                1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_CLOUDLEDGE_L,                  2, 0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_CLOUDLEDGE_M,                  2, 0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_CLOUDLEDGE_R,                  2, 0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_QUESTIONBLOCK_POISONSHROOM,    3, 0x53, 0x55, 0x54, 0x56);
#endif

  default: unreachable();
  }
#undef TILES
}

// SMB:88ae
// SM2MAIN:678b
void RenderAreaGraphics(const u16 cursor_x) {
  // Original Signature: [] -> []
  // Updated with a parameter for where to render

  const bool left_side = cursor_x % 16 < 8;
  const bool even_column = cursor_x % 32 < 16;

  const u16 x = cursor_x / 8;
  const u16 y = MT_Y_TOP_MARGIN * 2;

  u8 *buf = drawlist_priority_bgtiles_alloc_vertical(x, y, 13*2);

  for (int i = 0; i < 13; i++) {
    const bool even_row = i % 2 == 0;

    u8 tl, tr, bl, br, palette;

    const enum SMB_metatile mt = MetatileBuffer[i];

    metatile_to_bgtiles(mt, &palette, &tl, &tr, &bl, &br);

    if (left_side) {
      buf[i*2 + 0] = tl;
      buf[i*2 + 1] = bl;
    } else {
      buf[i*2 + 0] = tr;
      buf[i*2 + 1] = br;
    }

    u8 shift_by = 0;
    if (!even_row) {
      shift_by += 4;
    }
    if (!even_column) {
      shift_by += 2;
    }

    AttributeBuffer[i/2] |= palette << shift_by;
  }

  // Note: Increment of area draw cursor moved to caller
}


// SMB:896a
// SM2MAIN:6847
void RenderAttributeTables(u16 cursor_x) {
  // Original signature: [] -> []
  // Updated with a parameter for where to render

  const u16 x = cursor_x / 8;
  const u16 y = MT_Y_TOP_MARGIN * 2;

  for (int i = 0; i < 7; i++) {
    const u8 v = AttributeBuffer[i];
    const u8 tl = (v) & 0x3;
    const u8 tr = (v >> 2) & 0x3;
    const u8 bl = (v >> 4) & 0x3;
    const u8 br = (v >> 6) & 0x3;

    drawlist_priority_set_attr(x, y + i*4, tl, tr, bl, br);

    AttributeBuffer[i] = 0;
  }
}


void AreaParserTaskHandler_all(void) {
  // Inlines 8 calls of AreaParserTaskHandler
  // Runs through all the tasks

  expect(AreaParserTaskNum == 0);

  AreaParserCore();
  RenderAreaGraphics(AreaDrawCursorRight_X);
  RenderAreaGraphics(AreaDrawCursorRight_X + 8);
  AreaDrawCursorRight_X += 16;

  AreaParserCore();
  RenderAreaGraphics(AreaDrawCursorRight_X);
  RenderAreaGraphics(AreaDrawCursorRight_X + 8);
  AreaDrawCursorRight_X += 16;

  RenderAttributeTables(AreaDrawCursorRight_X - 32);
}

// SMB:92b0
// SM2MAIN:70c1
// Signature: [] -> []
void AreaParserTaskHandler(void) {
  // UpdScrollVar always calls this 1 time per frame, or 0 times per frame

  // Note: Some TAS runs will overflow the VRAM_Buffer1 buffer, which affects this one.
  // This is rare, but it doesn't affect functionality. At worst, it creates visual glitches.
  // Example: https://tasvideos.org/1330M (no noticable visual glitches)
  // This port corrects it.

  reset_and_init_vram2();

  if (AreaParserTaskNum == 0) {
    AreaParserTaskNum = 8;
  }

  const u8 param_1 = AreaParserTaskNum - 1;

  if (param_1 >= 8) {
    jmpengine_overflow(param_1);
  }

  if (param_1 == AREAPARSERTASKS_UNK_7) {
    AreaParserCore();
  }
  if (param_1 == AREAPARSERTASKS_UNK_6) {
    RenderAreaGraphics(AreaDrawCursorRight_X);
  }
  if (param_1 == AREAPARSERTASKS_UNK_5) {
    RenderAreaGraphics(AreaDrawCursorRight_X + 8);
  }
  if (param_1 == AREAPARSERTASKS_UNK_4) {
    AreaDrawCursorRight_X += 16;
  }
  if (param_1 == AREAPARSERTASKS_UNK_3) {
    AreaParserCore();
  }
  if (param_1 == AREAPARSERTASKS_UNK_2) {
    RenderAreaGraphics(AreaDrawCursorRight_X);
  }
  if (param_1 == AREAPARSERTASKS_UNK_1) {
    RenderAreaGraphics(AreaDrawCursorRight_X + 8);
  }
  if (param_1 == AREAPARSERTASKS_UNK_0) {
    AreaDrawCursorRight_X += 16;
    RenderAttributeTables(AreaDrawCursorRight_X - 32);
  }

  AreaParserTaskNum -= 1;
}


// SMB:93fc
// SM2MAIN:720d
// Signature: [] -> []
void AreaParserCore(void) {
  if (BackloadingFlag) {
    ProcessAreaData();
  }

  for (int i = 0; i < 13; i++) {
    MetatileBuffer[i] = MT_0;
  }

  static const u8 backscenery_lookup[3][3][16] = {
    // clouds
    {
      { 0x93, 0x00, 0x00, 0x11, 0x12, 0x12, 0x13, 0x00,
        0x00, 0x51, 0x52, 0x53, 0x00, 0x00, 0x00, 0x00, },
      { 0x00, 0x00, 0x01, 0x02, 0x02, 0x03, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x91, 0x92, 0x93, 0x00, },
      { 0x00, 0x00, 0x00, 0x51, 0x52, 0x53, 0x41, 0x42,
        0x43, 0x00, 0x00, 0x00, 0x00, 0x00, 0x91, 0x92, },
    },

    // mountains and bushes
    {
      { 0x97, 0x87, 0x88, 0x89, 0x99, 0x00, 0x00, 0x00,
        0x11, 0x12, 0x13, 0xa4, 0xa5, 0xa5, 0xa5, 0xa6, },
      { 0x97, 0x98, 0x99, 0x01, 0x02, 0x03, 0x00, 0xa4,
        0xa5, 0xa6, 0x00, 0x11, 0x12, 0x12, 0x12, 0x13, },
      { 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x02, 0x03,
        0x00, 0xa4, 0xa5, 0xa5, 0xa6, 0x00, 0x00, 0x00, },
    },

    // trees and fences
    {
      { 0x11, 0x12, 0x12, 0x13, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x9c, 0x00, 0x8b, 0xaa, 0xaa, },
      { 0xaa, 0xaa, 0x11, 0x12, 0x13, 0x8b, 0x00, 0x9c,
        0x9c, 0x00, 0x00, 0x01, 0x02, 0x03, 0x11, 0x12, },
      { 0x12, 0x13, 0x00, 0x00, 0x00, 0x00, 0xaa, 0xaa,
        0x9c, 0xaa, 0x00, 0x8b, 0x00, 0x01, 0x02, 0x03, },
    }
  };

  static const enum SMB_metatile backscenery_metatiles[][3] = {
    // Cloud
    { MT_CLOUD_TL, MT_CLOUD_BL, MT_0 },
    { MT_CLOUD_TM, MT_CLOUD_BM, MT_0 },
    { MT_CLOUD_TR, MT_CLOUD_BR, MT_0 },

    // Bush
    { MT_BUSH_L, MT_0, MT_0 },
    { MT_BUSH_M, MT_0, MT_0 },
    { MT_BUSH_R, MT_0, MT_0 },

    // Mountain
    { MT_0, MT_MOUNTAIN_L, MT_MOUNTAIN_DOTS_1 },
    { MT_MOUNTAIN_TOP, MT_MOUNTAIN_DOTS_1, MT_MOUNTAIN_GREEN },
    { MT_0, MT_MOUNTAIN_R, MT_MOUNTAIN_DOTS_2 },

    // Fence
    { MT_FENCE, MT_0, MT_0 },

    // Tall tree
    { MT_TREE_TALL_1, MT_TREE_TALL_2, MT_TREE_TRUNK },

    // Short tree
    { MT_TREE_SHORT, MT_TREE_TRUNK, MT_TREE_TRUNK },
  };

  expect(BackgroundScenery <= 3);
  expect(ForegroundScenery <= 3);

  if (BackgroundScenery != 0) {
    // NES note: In the original, if the page location is > 0x82, it breaks a loop that calculates modulo 3.
    // This port fixes it. Keeping the old glitchy behavior isn't worth it.
    // This glitch is impractical if not impossible to execute in unmodified ROMs,
    // but is still potentially achievable in modified levels.
    //
    // In practice, CurrentPageLoc only goes up to 24 in unmodified ROMs without jumping over the flagpole.
    // It takes between 4 to 5 time units to travel 1 page location by running.
    // To get from page 24 to 0x82, the player would travel 106 pages.
    // If the player ran nonstop from page 24 to 0x82, it would take between 424 to 530 time units.

    const u8 back_scenery_data = backscenery_lookup[BackgroundScenery - 1][(AreaDrawCursorRight_X >> 8) % 3][(AreaDrawCursorRight_X / 16) % 16];

    if (back_scenery_data != 0) {
      const u8 type = back_scenery_data & 0xf;
      const u8 mt_y = back_scenery_data >> 4;

      expect(type >= 1);
      expect(type <= 12);

      for (int i = 0; i < 3; i++) {
        if (mt_y+i == 11) {
          break;
        }
        MetatileBuffer[mt_y + i] = backscenery_metatiles[type-1][i];
      }
    }
  }

  static const enum SMB_metatile forescenery_metatiles[3][13] = {
    // in water
    { MT_WATER_TOP,
      MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK, MT_WATER_BLANK,
      MT_UNDERWATER_GROUND,
      MT_UNDERWATER_GROUND, },

    // wall
    { MT_0, MT_0, MT_0, MT_0, MT_0, MT_CASTLE_TOP, MT_CASTLE_BRICK, MT_CASTLE_BRICK, MT_CASTLE_BRICK, MT_CASTLE_BRICK, MT_CASTLE_BRICK,
      MT_0, MT_0, },

    // over water. also lava.
    { MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_0, MT_WATER_TOP, MT_WATER_BLANK, },
  };

  if (ForegroundScenery != 0) {
    for (int i = 0; i < 13; i++) {
      const enum SMB_metatile metatile = forescenery_metatiles[ForegroundScenery - 1][i];
      if (metatile != MT_0) {
        MetatileBuffer[i] = metatile;
      }
    }
  }

  static const enum SMB_metatile terrain_metatiles[4] = {
    MT_UNDERWATER_GROUND, MT_STONE, MT_BRICK, MT_CASTLE_INSIDE_WALL
  };

  expect(is_areatype_valid(AreaType));

  // RendTerr
  {
    enum SMB_metatile mt = terrain_metatiles[AreaType];

    if (CloudTypeOverride) {
      mt = MT_CLOUD_BLOCK;
    }

    // Special exception for water levels in world 8
    if ((AreaType == AREA_WATER) && (WorldNumber == 7)) {
      mt = MT_CASTLE_INSIDE_WALL;
    }

    expect(TerrainControl < 16);

    static const u16 terrain_renderbits[16] = {
      0b0000000000000000,
      0b0001100000000000,
      0b0001100000000001,
      0b0001100000000111,
      0b0001100000001111,
      0b0001100011111111,
      0b0001111100000001,
      0b0001111100000111,
      0b0001111100001111,
      0b0001111110000001,
      0b0000000000000001,
      0b0001111110001111,
      0b0001111111110001,
      0b0001100011111001,
      0b0001100011110001,
      0b0001111111111111,
    };

    // a 13-bit bitfield
    u16 bits = terrain_renderbits[TerrainControl];

    if (CloudTypeOverride) {
      // Render 0-7, and 11
      bits &= 0x08ff;
    }

    for (int j = 0; j < 13; j++) {
      if ((AreaType == AREA_UNDERGROUND) && (j >= 11)) {
        // For underground levels, replace the ground
        mt = MT_STONE;
      }

      if ((bits & (1 << j)) != 0) {
        MetatileBuffer[j] = mt;
      }
    }
  }

  // RendBBuf

  ProcessAreaData();

  // Inlined: GetBlockBufferAddr

  const u16 mt_x = (AreaDrawCursorRight_X / 16) % 32;

  for (int i = 0; i < 13; i++) {
    const enum SMB_metatile mt = MetatileBuffer[i];

    if (metatile_is_decorative(mt)) {
      set_metatile(mt_x, i, MT_0);
    } else {
      set_metatile(mt_x, i, mt);
    }
  }
}


// SMB:9508
// SM2MAIN:7319
// Signature: [] -> []
void ProcessAreaData(void) {
  while (true) {
    bool behind_area_parser_flag;
    for (int objoff = 2; objoff >= 0; objoff--) {
      // Note: BehindAreaParserFlag is optimized away. It's only used in this function and DecodeAreaData
      behind_area_parser_flag = false;

      bool decode = true;

      if (AreaObjectLength[objoff] >= 0x80) {
        if (AreaData[AreaDataOffset] != 0xfd) {
          const u8 data1 = AreaData[AreaDataOffset + 1];
          const u8 first_nibble = AreaData[AreaDataOffset] & 0xf;

          if (!AreaObjectPageSel) {
            if (data1 & 0x80) {
              AreaObjectPageSel = true;
              AreaObjectPageLoc += 1;
            } else if ((first_nibble == 0xd) && ((data1 & 0x40) == 0)) {
              AreaObjectPageSel = true;
              AreaObjectPageLoc = data1 & 0x1f;
              decode = false;
            }
          }

          if (first_nibble != 0xe || !BackloadingFlag) {
            if ((AreaDrawCursorRight_X >> 8) > AreaObjectPageLoc) {
              // SetBehind
              behind_area_parser_flag = true;
              decode = false;
            }
          }
        }
      }

      if (decode) {
        // RdyDecode

        const u8 off = AreaObjectLength[objoff] >= 0x80 ? AreaDataOffset : AreaObjOffsetBuffer[objoff];

        const u8 data0 = AreaData[off];

        if (data0 != 0xfd) {
          // Bit 7 is never used
          const u8 data1 = AreaData[(u8)(off + 1)] & 0x7f;

          if ((data0 & 0xf) == 0xd && (data1 & 0x40) == 0) {

          } else {
            // Inlined: DecodeAreaData

            const u8 idx = decode_area_data_to_idx(data0 & 0xf, data1);

            if (idx == DECODEAREADATA_UNK_45) {
              LoopCommand += 1;
            }

            if (AreaObjectLength[objoff] < 0x80) {
              decode_area_data_dispatch(objoff, idx);
            } else if (AreaObjectPageLoc == (AreaDrawCursorRight_X >> 8)) {
              if (BackloadingFlag) {
                BackloadingFlag = false;

                // ChkLength
                if (AreaObjectLength[0] < 0x80) {
                  AreaObjectLength[0] -= 1;
                }

                return;
              } else if ((data0 >> 4) == (AreaDrawCursorRight_X / 16) % 16) {
                AreaObjOffsetBuffer[objoff] = AreaDataOffset;
                decode_area_data_dispatch(objoff, idx);
                AreaDataOffset += 2;
                AreaObjectPageSel = false;
              }
            } else if ((data0 & 0xf) == 0xe && BackloadingFlag) {
              AreaObjOffsetBuffer[objoff] = AreaDataOffset;
              decode_area_data_dispatch(objoff, idx);
              AreaDataOffset += 2;
              AreaObjectPageSel = false;
            }
          }
        }
      } else {
        // NextAObj
        // inlined: IncAreaObjOffset
        AreaDataOffset += 2;
        AreaObjectPageSel = false;
      }

      // ChkLength
      if (AreaObjectLength[objoff] < 0x80) {
        AreaObjectLength[objoff] -= 1;
      }
    }

    if (!behind_area_parser_flag && !BackloadingFlag) {
      return;
    }
  }
}

u8 decode_area_data_to_idx(const u8 data0, const u8 data1) {
  u8 idx;

  switch (data0) {
  case 0xc:
    switch ((data1 >> 4) & 7) {
    case 0: idx = DECODEAREADATA_UNK_8; break;
    case 1: idx = DECODEAREADATA_UNK_9; break;
    case 2: idx = DECODEAREADATA_UNK_10; break;
    case 3: idx = DECODEAREADATA_UNK_11; break;
    case 4: idx = DECODEAREADATA_UNK_12; break;
    case 5: idx = DECODEAREADATA_UNK_13; break;
    case 6: idx = DECODEAREADATA_UNK_14; break;
    case 7: idx = DECODEAREADATA_UNK_15; break;
    }
    break;

  case 0xd:
    switch (data1 & 0x3f) {
    case 0x00: idx = DECODEAREADATA_UNK_34; break;
    case 0x01: idx = DECODEAREADATA_UNK_35; break;
    case 0x02: idx = DECODEAREADATA_UNK_36; break;
    case 0x03: idx = DECODEAREADATA_UNK_37; break;
    case 0x04: idx = DECODEAREADATA_UNK_38; break;
    case 0x05: idx = DECODEAREADATA_UNK_39; break;
    case 0x06: idx = DECODEAREADATA_UNK_40; break;
    case 0x07: idx = DECODEAREADATA_UNK_41; break;
    case 0x08: idx = DECODEAREADATA_UNK_42; break;
    case 0x09: idx = DECODEAREADATA_UNK_43; break;
    case 0x0a: idx = DECODEAREADATA_UNK_44; break;
    case 0x0b: idx = DECODEAREADATA_UNK_45; break;

#ifdef SMB1_MODE
    // not encountered normally, but here as an edge case
    case 0x0c: idx = DECODEAREADATA_UNK_46; break;
#endif

#ifdef SMB2J_MODE
    case 0x0c: idx = DECODEAREADATA_UNK_53; break;
    case 0x0d: idx = DECODEAREADATA_UNK_54; break;
    // not encountered normally, but here as an edge case
    case 0x0e: idx = DECODEAREADATA_UNK_46; break;
#endif

    default: jmpengine_overflow(DECODEAREADATA_UNK_34 + (data1 & 0x3f)); break;
    }
    break;

  case 0xe:
    idx = DECODEAREADATA_UNK_46;
    break;

  case 0xf:
    switch ((data1 >> 4) & 7) {
    case 0: idx = DECODEAREADATA_UNK_16; break;
    case 1: idx = DECODEAREADATA_UNK_17; break;
    case 2: idx = DECODEAREADATA_UNK_18; break;
    case 3: idx = DECODEAREADATA_UNK_19; break;
    case 4: idx = DECODEAREADATA_UNK_20; break;
    case 5: idx = DECODEAREADATA_UNK_21; break;

    // items after this point are not encountered normally,
    // but are here as an edge case

#ifdef SMB1_MODE
    case 6: idx = DECODEAREADATA_UNK_22; break;
    case 7: idx = DECODEAREADATA_UNK_23; break;
#endif
#ifdef SMB2J_MODE
    case 6: idx = DECODEAREADATA_UNK_47; break;
    case 7: idx = DECODEAREADATA_UNK_48; break;
#endif
    }
    break;

  default:
    if ((data1 & 0x70) == 0) {
#ifdef SMB1_MODE
      switch (data1 & 0xf) {
      case 0x0: idx = DECODEAREADATA_UNK_22; break;
      case 0x1: idx = DECODEAREADATA_UNK_23; break;
      case 0x2: idx = DECODEAREADATA_UNK_24; break;
      case 0x3: idx = DECODEAREADATA_UNK_25; break;
      case 0x4: idx = DECODEAREADATA_UNK_26; break;
      case 0x5: idx = DECODEAREADATA_UNK_27; break;
      case 0x6: idx = DECODEAREADATA_UNK_28; break;
      case 0x7: idx = DECODEAREADATA_UNK_29; break;
      case 0x8: idx = DECODEAREADATA_UNK_30; break;
      case 0x9: idx = DECODEAREADATA_UNK_31; break;
      case 0xa: idx = DECODEAREADATA_UNK_32; break;
      case 0xb: idx = DECODEAREADATA_UNK_33; break;

      // items after this point are not encountered normally,
      // but are here as an edge case

      case 0xc: idx = DECODEAREADATA_UNK_34; break;
      case 0xd: idx = DECODEAREADATA_UNK_35; break;
      case 0xe: idx = DECODEAREADATA_UNK_36; break;
      case 0xf: idx = DECODEAREADATA_UNK_37; break;
      }
#endif
#ifdef SMB2J_MODE
      switch (data1 & 0xf) {
      case 0x0: idx = DECODEAREADATA_UNK_22; break;
      case 0x1: idx = DECODEAREADATA_UNK_49; break;
      case 0x2: idx = DECODEAREADATA_UNK_23; break;
      case 0x3: idx = DECODEAREADATA_UNK_24; break;
      case 0x4: idx = DECODEAREADATA_UNK_25; break;
      case 0x5: idx = DECODEAREADATA_UNK_50; break;
      case 0x6: idx = DECODEAREADATA_UNK_51; break;
      case 0x7: idx = DECODEAREADATA_UNK_26; break;
      case 0x8: idx = DECODEAREADATA_UNK_52; break;
      case 0x9: idx = DECODEAREADATA_UNK_27; break;
      case 0xa: idx = DECODEAREADATA_UNK_28; break;
      case 0xb: idx = DECODEAREADATA_UNK_29; break;
      case 0xc: idx = DECODEAREADATA_UNK_30; break;
      case 0xd: idx = DECODEAREADATA_UNK_31; break;
      case 0xe: idx = DECODEAREADATA_UNK_32; break;
      case 0xf: idx = DECODEAREADATA_UNK_33; break;
      }
#endif
    } else {
      switch ((data1 >> 4) & 7) {
      case 0: unreachable(); break;
      case 1: idx = DECODEAREADATA_UNK_1; break;
      case 2: idx = DECODEAREADATA_UNK_2; break;
      case 3: idx = DECODEAREADATA_UNK_3; break;
      case 4: idx = DECODEAREADATA_UNK_4; break;
      case 5: idx = DECODEAREADATA_UNK_5; break;
      case 6: idx = DECODEAREADATA_UNK_6; break;
      case 7:
        idx = (data1 & 0x78) == 0x78 ? DECODEAREADATA_UNK_0 : DECODEAREADATA_UNK_7;
        break;
      }
    }
    break;
  }

  return idx;
}

static inline void decodeareadata_unk1(const u8 objoff) {
  const u8 param_1 = AreaStyle;

  if (param_1 == AREASTYLEOBJECT_UNK_0) {
    TreeLedge(objoff);
    return;
  }

  if (param_1 == AREASTYLEOBJECT_UNK_1) {
#ifdef SMB1_MODE
    MushroomLedge(objoff);
#endif
#ifdef SMB2J_MODE
    CloudLedge(objoff);
#endif
    return;
  }

  if (param_1 == AREASTYLEOBJECT_UNK_2) {
    BulletBillCannon(objoff);
    return;
  }

  jmpengine_overflow(param_1);
}

void decode_area_data_dispatch(const u8 objoff, const u8 idx) {
  if (idx == DECODEAREADATA_UNK_0) {
    VerticalPipe(objoff, false);
    return;
  }
  if (idx == DECODEAREADATA_UNK_1) {
    // Inlined: AreaStyleObject
    decodeareadata_unk1(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_2) {
    RowOfBricks(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_3) {
    RowOfSolidBlocks(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_4) {
    RowOfCoins(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_5) {
    ColumnOfBricks(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_6) {
    ColumnOfSolidBlocks(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_7) {
    VerticalPipe(objoff, true);
    return;
  }
  if (idx == DECODEAREADATA_UNK_8) {
    Hole_Empty(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_9) {
    PulleyRopeObject(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_10) {
    Bridge_High(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_11) {
    Bridge_Middle(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_12) {
    Bridge_Low(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_13) {
    Hole_Water(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_14) {
    QuestionBlockRow_High(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_15) {
    QuestionBlockRow_Low(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_16) {
    EndlessRope();
    return;
  }
  if (idx == DECODEAREADATA_UNK_17) {
    BalancePlatRope(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_18) {
    CastleObject(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_19) {
    StaircaseObject(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_20) {
    ExitPipe(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_21) {
    FlagBalls_Residual(objoff);
    return;
  }
#ifdef SMB2J_MODE
  if (idx == DECODEAREADATA_UNK_47) {
    UpsideDownPipe_High(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_48) {
    UpsideDownPipe_Low(objoff);
    return;
  }
#endif
  if (idx == DECODEAREADATA_UNK_22) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_QUESTIONBLOCK_POWERUP, sVar2.r07, 0);
    }
    return;
  }
#ifdef SMB2J_MODE
  if (idx == DECODEAREADATA_UNK_49) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_QUESTIONBLOCK_POISONSHROOM, sVar2.r07, 0);
    }
    return;
  }
#endif
  if (idx == DECODEAREADATA_UNK_23) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_QUESTIONBLOCK_COIN, sVar2.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_24) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_HIDDEN_1COIN, sVar2.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_25) {
    // Inlined: Hidden1UpBlock
    if (Hidden1UpFlag) {
      Hidden1UpFlag = false;
      // NES note: SMB2J indeed selects a star block for non-ground areas. Likely an oversight. Ultimately unused in official ROMs, though.
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_HIDDEN_1UP : ssw(MT_BRICK_2_1UP, MT_BRICK_2_STAR);
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
#ifdef SMB2J_MODE
  if (idx == DECODEAREADATA_UNK_50) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_HIDDEN_POISONSHROOM, sVar2.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_51) {
    // Inlined: QuestionBlock
    {
      const struct_yr07 sVar2 = GetLrgObjAttrib(objoff);
      RenderUnderPart(MT_HIDDEN_POWERUP, sVar2.r07, 0);
    }
    return;
  }
#endif
  if (idx == DECODEAREADATA_UNK_26) {
    // Inlined: BrickWithItem
    {
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_POWERUP : MT_BRICK_POWERUP;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
#ifdef SMB2J_MODE
  if (idx == DECODEAREADATA_UNK_52) {
    // Inlined: BrickWithItem
    {
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_POISONSHROOM : MT_BRICK_POISONSHROOM;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
#endif
  if (idx == DECODEAREADATA_UNK_27) {
    // Inlined: BrickWithItem
    {
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_VINE : MT_BRICK_VINE;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_28) {
    // Inlined: BrickWithItem
    {
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_STAR : MT_BRICK_STAR;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_29) {
    // Inlined: BrickWithCoins
    {
      BrickCoinTimerFlag = false;
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_COINS : MT_BRICK_COINS;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_30) {
    // Inlined: BrickWithItem
    {
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_1UP : MT_BRICK_1UP;
      const struct_yr07 sVar3 = GetLrgObjAttrib(objoff);
      RenderUnderPart(mt, sVar3.r07, 0);
    }
    return;
  }
  if (idx == DECODEAREADATA_UNK_31) {
    WaterPipe(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_32) {
    EmptyBlock(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_33) {
    Jumpspring(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_34) {
    IntroPipe(objoff);
    return;
  }
  if (idx == DECODEAREADATA_UNK_35) {
    FlagpoleObject();
    return;
  }
  if (idx == DECODEAREADATA_UNK_36) {
    // Inlined: AxeObj
    VRAM_Buffer_AddrCtrl = ADDRCTRL_BOWSERPALETTEDATA;
    RenderUnderPart(MT_AXE, 6, 0);
    return;
  }
  if (idx == DECODEAREADATA_UNK_37) {
    // Inlined: ChainObj
    RenderUnderPart(MT_BOWSERBRIDGE_CHAIN, 7, 0);
    return;
  }
  if (idx == DECODEAREADATA_UNK_38) {
    // Inlined: CastleBridgeObj
    ChkLrgObjFixedLength(objoff, 0xc);
    RenderUnderPart(MT_BOWSERBRIDGE_BLOCK, 8, 0);
    return;
  }
  if (idx == DECODEAREADATA_UNK_39) {
    ScrollLockObject_Warp();
    return;
  }
  if (idx == DECODEAREADATA_UNK_40) {
    // Inlined: ScrollLockObject
    ScrollLock ^= 1;
    return;
  }
  if (idx == DECODEAREADATA_UNK_41) {
    // Inlined: ScrollLockObject
    ScrollLock ^= 1;
    return;
  }
  if (idx == DECODEAREADATA_UNK_42) {
    // Inlined: AreaFrenzy

    for (int i = 0; i < 5; i++) {
      if (actor_is(&Actors[i], A_FLYING_CHEEPCHEEP)) {
        EnemyFrenzyQueue = FRENZYQUEUE_EMPTY;
        return;
      }
    }

    EnemyFrenzyQueue = A_FLYING_CHEEPCHEEP;
    return;
  }
  if (idx == DECODEAREADATA_UNK_43) {
    // Inlined: AreaFrenzy

    for (int i = 0; i < 5; i++) {
      if (actor_is(&Actors[i], A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY)) {
        EnemyFrenzyQueue = FRENZYQUEUE_EMPTY;
        return;
      }
    }

    EnemyFrenzyQueue = A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY;
    return;
  }
  if (idx == DECODEAREADATA_UNK_44) {
    // Inlined: AreaFrenzy

    for (int i = 0; i < 5; i++) {
      if (actor_is(&Actors[i], A_STOP_FRENZY)) {
        EnemyFrenzyQueue = FRENZYQUEUE_EMPTY;
        return;
      }
    }

    EnemyFrenzyQueue = A_STOP_FRENZY;
    return;
  }
  if (idx == DECODEAREADATA_UNK_45) {
    // NES note: goes to "LoopCmdE" (a no-op)
    return;
  }
#ifdef SMB2J_MODE
  if (idx == DECODEAREADATA_UNK_53) {
    WindOn();
    return;
  }
  if (idx == DECODEAREADATA_UNK_54) {
    WindOff();
    return;
  }
#endif
  if (idx == DECODEAREADATA_UNK_46) {
    AlterAreaAttributes(objoff);
    return;
  }
  jmpengine_overflow(idx);
}


// SMB:96c5
// SM2MAIN:74e6
// Signature: [X] -> []
void AlterAreaAttributes(const u8 param_1) {
  const u8 bVar1 = AreaData[(u8)(AreaObjOffsetBuffer[param_1] + 1)];
  if ((bVar1 & 0x40) == 0) {
    TerrainControl = bVar1 & 0xf;
    BackgroundScenery = (bVar1 & 0x30) >> 4;
  } else if ((bVar1 & 7) < 4) {
    ForegroundScenery = bVar1 & 7;
  } else {
    ForegroundScenery = 0;
    BackgroundColorCtrl = bVar1 & 7;
  }
}


// SMB:974c
// SM2MAIN:75a3
// Signature: [X] -> []
void TreeLedge(const u8 param_1) {
  const struct_yr07 sVar2 = GetLrgObjAttrib(param_1);
  const u8 bVar1 = sVar2.r07;

  const u8 areaobjlen = AreaObjectLength[param_1];
  if (areaobjlen == 0) {
    NoUnder(MT_TREELEDGE_R, bVar1);
    return;
  }

  if (areaobjlen >= 0x80) {
    AreaObjectLength[param_1] = sVar2.y;

    if (AreaDrawCursorRight_X >= 16) {
      NoUnder(MT_TREELEDGE_L, bVar1);
      return;
    }
  }

  MetatileBuffer[bVar1] = MT_TREELEDGE_M;
  RenderUnderPart(MT_TREELEDGE_TRUNK, bVar1 + 1, 0xf);
}


// SMB:97b0
// SM2MAIN:75fc
// Signature: [A, r07] -> []
void NoUnder(const enum SMB_metatile mt, const u8 param_2) {
  RenderUnderPart(mt, param_2, 0);
}


// SMB:97ba
// SM2MAIN:7606
// Signature: [X] -> []
void PulleyRopeObject(const u8 param_1) {
  const struct_ycr07 sVar2 = ChkLrgObjLength(param_1);
  if (sVar2.c) {
    MetatileBuffer[0] = MT_PULLEY_ROPE_TL;
  } else if (AreaObjectLength[param_1] != 0) {
    MetatileBuffer[0] = MT_PULLEY_ROPE_HORZ;
  } else {
    MetatileBuffer[0] = MT_PULLEY_ROPE_TR;
  }
}


// SMB:9806
// SM2MAIN:7652
// Signature: [X] -> []
void CastleObject(const u8 objoff) {
  // objoff is always 0,1,2
  expect(objoff <= 2);

  const struct_yr07 sVar5 = GetLrgObjAttrib(objoff);
  const u8 start_at_y = sVar5.y;
  ChkLrgObjFixedLength(objoff, 4);

  const u8 j = AreaObjectLength[objoff];

  expect(j < 5);

  // sVar5.y is which y to start drawing the castle. it's 0 or 6.
  // shorter castles (in X-1 and X-2 levels) don't draw the bottom
  expect(sVar5.y < 11);

#define _ MT_0
#define T MT_CASTLE_TOP
#define N MT_CASTLE_NOTCH
#define x MT_CASTLE_BRICK
#define D MT_CASTLE_DOOR_T
#define E MT_CASTLE_DOOR_B
#define L MT_CASTLE_WINDOW_L
#define R MT_CASTLE_WINDOW_R

  // Tiles are right-to-left
  static const enum SMB_metatile castle_metatiles[11][5] = {
    { _, T, T, T, _ },
    { _, R, x, L, _ },
    { T, N, N, N, T },
    { x, x, D, x, x },
    { x, x, E, x, x },

    { N, N, N, N, N },
    { x, D, x, D, x },
    { x, E, x, E, x },
    { x, x, x, x, x },
    { D, x, D, x, D },
    { E, x, E, x, E },
  };

#undef _
#undef T
#undef N
#undef x
#undef D
#undef E
#undef L
#undef R

  for (int i = start_at_y; i < 11; i++) {
    MetatileBuffer[i] = castle_metatiles[i - start_at_y][j];
  }

  if ((AreaDrawCursorRight_X >> 8) != 0) {
    if ((j == 1) || ((start_at_y == 0 && (j == 3)))) {
      // Put stopper block after the door
      // If it's a tall castle, ensure it's the first door

      MetatileBuffer[10] = MT_BRICK;
    } else if (j == 2) {
      struct SMB_actor *actor = actors_get_first_empty_slot_nonpowerup();

      // If there are too many actors, this is the powerup slot
      // Example: https://tasvideos.org/6280M at the end of World 2-1

      if (!actor) {
        actor = &Actors[5];
      }

      actor->x = AreaDrawCursorRight_X;
      actor->y = 0x0190;
      actor_activate(actor, A_STARFLAG);
    }
  }
}


// SMB:986f
// SM2MAIN:76bb
// Signature: [X] -> []
void WaterPipe(const u8 param_1) {
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  MetatileBuffer[sVar1.r07] = MT_WATERPIPE_T;
  MetatileBuffer[sVar1.r07 + 1] = MT_WATERPIPE_B;
}


// SMB:9882
// SM2MAIN:76ce
// Signature: [X] -> []
void IntroPipe(const u8 objoff) {
  // objoff is always 0,1,2
  expect(objoff <= 2);

  ChkLrgObjFixedLength(objoff, 3);

  // Inlined: RenderSidewaysPipe
  // Note: Simplified

  const u8 bVar2 = AreaObjectLength[objoff];
  expect(bVar2 <= 3);

  const bool left_side = (bVar2 % 2) != 0;

  if (bVar2 < 2) {
    const enum SMB_metatile top_metatile   = left_side ? MT_PIPE_VERT_WARP_TL : MT_PIPE_VERT_WARP_TR;
    const enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;

    RenderUnderPart(under_metatile, 0, 8);
    for (int i = 0; i < 7; i++) {
      MetatileBuffer[i] = MT_0;
    }
    MetatileBuffer[7] = top_metatile;
    MetatileBuffer[9] = left_side ? MT_PIPE_CONNECTED_T : MT_PIPE_VERT_UNDER_R;
    MetatileBuffer[10] = left_side ? MT_PIPE_CONNECTED_B : MT_PIPE_VERT_UNDER_R;
  } else {
    MetatileBuffer[9] = left_side ? MT_PIPE_SIDEWAYS_TL : MT_PIPE_SIDEWAYS_MIDDLE_T;
    MetatileBuffer[10] = left_side ? MT_PIPE_SIDEWAYS_BL : MT_PIPE_SIDEWAYS_MIDDLE_B;
  }
}


// SMB:98ab
// SM2MAIN:76f7
// Signature: [X] -> []
void ExitPipe(const u8 objoff) {
  // objoff is always 0,1,2
  expect(objoff <= 2);

  ChkLrgObjFixedLength(objoff, 3);
  const struct_yr07 sVar1 = GetLrgObjAttrib(objoff);

  // Inlined: RenderSidewaysPipe

  const u8 bVar2 = AreaObjectLength[objoff];
  expect(bVar2 <= 3);

  expect(sVar1.y >= 1);
  expect(sVar1.y < 13);

  const bool left_side = (bVar2 % 2) != 0;

  if (bVar2 < 2) {
    const enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;
    RenderUnderPart(under_metatile, 0, sVar1.y - 2);
    MetatileBuffer[sVar1.y - 1] = left_side ? MT_PIPE_CONNECTED_T : MT_PIPE_VERT_UNDER_R;
    MetatileBuffer[sVar1.y - 0] = left_side ? MT_PIPE_CONNECTED_B : MT_PIPE_VERT_UNDER_R;
  } else {
    MetatileBuffer[sVar1.y - 1] = left_side ? MT_PIPE_SIDEWAYS_TL : MT_PIPE_SIDEWAYS_MIDDLE_T;
    MetatileBuffer[sVar1.y - 0] = left_side ? MT_PIPE_SIDEWAYS_BL : MT_PIPE_SIDEWAYS_MIDDLE_B;
  }
}


// SMB:98e5
// SM2MAIN:7731
// Signature: [X, r00] -> []
void VerticalPipe(const u8 param_1, const bool decorative) {
  const struct_yr06r07 sVar5 = GetPipeHeight(param_1);
  const u8 bVar2 = sVar5.r07;
  const u8 bVar1 = sVar5.r06;

  expect(sVar5.y < 2);

  const bool left_side = sVar5.y != 0;

  bool check = AreaObjectLength[param_1] != 0;

#ifdef SMB1_MODE
  if (AreaNumber == 0 && WorldNumber == 0) {
    check = false;
  }
#endif

  if (check) {
    struct SMB_actor *actor = actors_get_first_empty_slot_nonpowerup();

    if (actor) {
      // Inlined: SetupPiranhaPlant
      actor->x = AreaDrawCursorRight_X + 8;
      actor->y = 0x0100 + (bVar2 + MT_Y_TOP_MARGIN) * 16;
      actor_activate(actor, A_PIRANHA_PLANT);
      InitPiranhaPlant(actor);
    }
  }

  enum SMB_metatile top_metatile   = left_side ? MT_PIPE_VERT_WARP_TL : MT_PIPE_VERT_WARP_TR;
  enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;

  if (decorative) {
    // This pipe doesn't go somewhere
    top_metatile = left_side ? MT_PIPE_VERT_DECO_TL : MT_PIPE_VERT_DECO_TR;
  }

  MetatileBuffer[bVar2] = top_metatile;
  RenderUnderPart(under_metatile, bVar2 + 1, bVar1 - 1);
}


// SMB:9939
// SM2MAIN:7761
// Signature: [X] -> [Y, r06, r07]
struct_yr06r07 GetPipeHeight(const u8 param_1) {
  ChkLrgObjFixedLength(param_1, 1);
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);

  struct_yr06r07 res;
  res.y = AreaObjectLength[param_1];
  res.r06 = sVar1.y & 0x7;
  res.r07 = sVar1.r07;
  return res;
}


// SMB:9957
// SM2MAIN:779e
// Signature: [X] -> []
void Hole_Water(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[10] = MT_WATER_TOP;
  RenderUnderPart(MT_WATER_BLANK, 0xb, 1);
}


// SMB:9968
// SM2MAIN:77af
// Signature: [X] -> []
void QuestionBlockRow_High(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[3] = MT_QUESTIONBLOCK_COIN;
}


// SMB:996b
// SM2MAIN:77b2
// Signature: [X] -> []
void QuestionBlockRow_Low(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[7] = MT_QUESTIONBLOCK_COIN;
}


// SMB:9979
// SM2MAIN:77c0
// Signature: [X] -> []
void Bridge_High(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[6] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 7, 0);
}


// SMB:997c
// SM2MAIN:77c3
// Signature: [X] -> []
void Bridge_Middle(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[7] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 8, 0);
}


// SMB:997f
// SM2MAIN:77c6
// Signature: [X] -> []
void Bridge_Low(const u8 param_1) {
  ChkLrgObjLength(param_1);
  MetatileBuffer[9] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 10, 0);
}


// SMB:9994
// SM2MAIN:77db
// Signature: [X] -> []
void FlagBalls_Residual(const u8 param_1) {
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  RenderUnderPart(MT_FLAGBALL, 2, sVar1.y);
}


// SMB:999e
// SM2MAIN:77e5
// Signature: [] -> []
void FlagpoleObject(void) {
  MetatileBuffer[0] = MT_FLAGPOLE_T;
  RenderUnderPart(MT_FLAGPOLE_M, 1, 8);
  MetatileBuffer[10] = MT_STAIR_BLOCK;

  u16 x = AreaDrawCursorRight_X;
  x -= 8;

  struct SMB_actor *flagpole = &Actors[5];

  flagpole->x = x;
  set_16_lo(&flagpole->y, 0x30);

  FlagpoleFNum_Y_f = 0xb000;

  // Original incremented the value
  expect_weak(!actor_is_active(flagpole));
  actor_activate(flagpole, A_FLAGPOLE);
}


// SMB:99d0
// SM2MAIN:7817
// Signature: [] -> []
void EndlessRope(void) {
  RenderUnderPart(MT_ROPE_VERT, 0, 0xf);
}


// SMB:99d7
// SM2MAIN:781e
// Signature: [X] -> []
void BalancePlatRope(const u8 param_1) {
  RenderUnderPart(MT_ROPE_NONE, 1, 0xf);
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  RenderUnderPart(MT_ROPE_VERT, 1, sVar1.y);
}


// SMB:99f2
// SM2MAIN:7839
// Signature: [X] -> []
void RowOfCoins(const u8 param_1) {
  const enum SMB_metatile mt = AreaType != AREA_WATER ? MT_COIN : MT_COIN_UNDERWATER;
  const struct_ycr07 sVar1 = ChkLrgObjLength(param_1);
  RenderUnderPart(mt, sVar1.r07, 0);
}


// SMB:9a19
// SM2MAIN:7860
// Signature: [X] -> []
void EmptyBlock(const u8 param_1) {
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  RenderUnderPart(MT_BLOCK_EMPTY, sVar1.r07, 0);
}


// SMB:9a2e
// SM2MAIN:7875
// Signature: [X] -> []
void RowOfBricks(const u8 param_1) {
  expect(is_areatype_valid(AreaType));
  u8 bVar1 = AreaType;
  if (CloudTypeOverride) {
    bVar1 = 4;
  }
  static const enum SMB_metatile metatiles[5] = { MT_CORAL, MT_BRICK_2, MT_BRICK, MT_BRICK, MT_CLOUD_BLOCK };
  const enum SMB_metatile mt = metatiles[bVar1];
  const struct_ycr07 sVar2 = ChkLrgObjLength(param_1);
  RenderUnderPart(mt, sVar2.r07, 0);
}


// SMB:9a3e
// SM2MAIN:7885
// Signature: [X] -> []
void RowOfSolidBlocks(const u8 param_1) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_UNDERWATER_GROUND, MT_STAIR_BLOCK, MT_STAIR_BLOCK, MT_CASTLE_INSIDE_WALL };
  const enum SMB_metatile mt = metatiles[AreaType];
  const struct_ycr07 sVar1 = ChkLrgObjLength(param_1);
  RenderUnderPart(mt, sVar1.r07, 0);
}


// SMB:9a50
// SM2MAIN:7897
// Signature: [X] -> []
void ColumnOfBricks(const u8 param_1) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_CORAL, MT_BRICK_2, MT_BRICK, MT_BRICK };
  const enum SMB_metatile mt = metatiles[AreaType];
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  RenderUnderPart(mt, sVar1.r07, sVar1.y);
}


// SMB:9a59
// SM2MAIN:78a0
// Signature: [X] -> []
void ColumnOfSolidBlocks(const u8 param_1) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_UNDERWATER_GROUND, MT_STAIR_BLOCK, MT_STAIR_BLOCK, MT_CASTLE_INSIDE_WALL };
  const enum SMB_metatile mt = metatiles[AreaType];
  const struct_yr07 sVar1 = GetLrgObjAttrib(param_1);
  RenderUnderPart(mt, sVar1.r07, sVar1.y);
}


// SMB:9a69
// SM2MAIN:78b0
// Signature: [X] -> []
void BulletBillCannon(const u8 param_1) {
  const struct_yr07 sVar3 = GetLrgObjAttrib(param_1);
  u8 bVar1 = sVar3.r07;
  MetatileBuffer[bVar1] = MT_BULLETBILL_CANNON_T;
  if ((u8)(sVar3.y - 1) < 0x80) {
    MetatileBuffer[(u8)(bVar1 + 1)] = MT_BULLETBILL_CANNON_BODY;
    const u8 bVar2 = sVar3.y - 2;
    if (bVar2 < 0x80) {
      RenderUnderPart(MT_BULLETBILL_CANNON_B, bVar1 + 2, bVar2);
    }
  }

  Cannons[Cannon_Or_Whirlpool_Offset].y = (bVar1 + MT_Y_TOP_MARGIN) * 16;
  Cannons[Cannon_Or_Whirlpool_Offset].x = AreaDrawCursorRight_X;

  Cannon_Or_Whirlpool_Offset += 1;
  if (Cannon_Or_Whirlpool_Offset > 5) {
    Cannon_Or_Whirlpool_Offset = 0;
  }
}


// SMB:9ab7
// SM2MAIN:78fe
// Signature: [X] -> []
void StaircaseObject(const u8 param_1) {
  const struct_ycr07 sVar1 = ChkLrgObjLength(param_1);
  if (sVar1.c) {
    StaircaseControl = 9;
  }
  StaircaseControl -= 1;
  RenderUnderPart(MT_STAIR_BLOCK, get_StaircaseRowData(StaircaseControl), get_StaircaseHeightData(StaircaseControl));
}


// SMB:9ad3
// SM2MAIN:791a
// Signature: [X] -> []
void Jumpspring(const u8 param_1) {
  const struct_yr07 sVar4 = GetLrgObjAttrib(param_1);
  const u8 bVar1 = sVar4.r07;

  struct SMB_actor *jumpspring = actors_get_first_empty_slot_nonpowerup();
  
  if (!jumpspring) {
#ifdef SMB2J_MODE
    return;
#endif

    // If there are too many actors, this is the powerup slot
    jumpspring = &Actors[5];
  }

  jumpspring->x = AreaDrawCursorRight_X;
  jumpspring->y = 0x0100 + (bVar1 + MT_Y_TOP_MARGIN) * 16;
  jumpspring->jumpspring_fixed_y = (bVar1 + MT_Y_TOP_MARGIN) * 16;

  // Original incremented the value
  expect_weak(!actor_is_active(jumpspring));
  actor_activate(jumpspring, A_JUMPSPRING);

  MetatileBuffer[bVar1] = MT_JUMPSPRING_T;
  MetatileBuffer[bVar1 + 1] = MT_JUMPSPRING_B;
}


// SMB:9b41
// SM2MAIN:798a
// Signature: [X] -> []
void Hole_Empty(const u8 param_1) {
  const struct_ycr07 sVar3 = ChkLrgObjLength(param_1);
  const u8 bVar2 = sVar3.y;
  if ((sVar3.c) && (AreaType == AREA_WATER)) {
    u16 x = AreaDrawCursorRight_X;

    x -= 0x10;

    Whirlpool_X(Cannon_Or_Whirlpool_Offset) = x;

    Whirlpool_Length(Cannon_Or_Whirlpool_Offset) = (bVar2 + 2) * 0x10;

    Cannon_Or_Whirlpool_Offset += 1;
    if (Cannon_Or_Whirlpool_Offset >= 5) {
      Cannon_Or_Whirlpool_Offset = 0;
    }
  }

  const enum SMB_metatile metatile = AreaType != AREA_WATER ? MT_0 : MT_WATER_BLANK;

  RenderUnderPart(metatile, 8, 0xf);
}


// SMB:9b7d
// SM2MAIN:79c6
// Signature: [A, X, Y] -> []
void RenderUnderPart(const enum SMB_metatile mt, const u8 mt_y, const u8 param_3) {
  // Note: Removed AreaObjectHeight global variable ($0735).
  // It's only ever used in this subroutine.
  //
  // Note: X is used as a return value in the original, which is an added metatile buffer index. It's removed in this port.
  // if param_3 <= 0x80, it would return (mt_y+param_3+1) or 13, whichever one is smallest
  // if param_3 > 0x80, it would return (mt_y+1) or 13, whichever one is smallest

  u8 j = mt_y;

  u8 count = param_3 + 1;

  if (param_3 > 0x80) {
    count = 1;
  }

  for (int i = 0; i < count; i++) {
    const enum SMB_metatile existing_mt = MetatileBuffer[j];

    bool draw_metatile = true;

    if (existing_mt == MT_TREELEDGE_M) {
        draw_metatile = false;
    }

#ifdef SMB1_MODE
    if (existing_mt == MT_MUSHROOMLEDGE_M) {
        draw_metatile = false;
    }

    if (mt == MT_MUSHROOMLEDGE_STEM_UNDER && existing_mt == MT_STONE) {
        draw_metatile = false;
    }
#endif

#ifdef SMB2J_MODE
    if (existing_mt == MT_CLOUDLEDGE_M) {
        draw_metatile = false;
    }
#endif

    if (existing_mt >= MT_QUESTIONBLOCK_POWERUP) {
        draw_metatile = false;
    }

    // Note: implements `existing_mt > 0xc0`
    switch (existing_mt) {
    case MT_QUESTIONBLOCK_POWERUP:
#ifdef SMB2J_MODE
    case MT_QUESTIONBLOCK_POISONSHROOM:
#endif
    case MT_COIN:
    case MT_COIN_UNDERWATER:
    case MT_BLOCK_EMPTY:
    case MT_AXE:
      draw_metatile = false;

    default: break;
    }

    if (metatile_is_invalid_after_0xc0(existing_mt)) {
      draw_metatile = false;
    }

    if (draw_metatile) {
      MetatileBuffer[j] = mt;
    }

    j += 1;

    if (j >= 13) {
      break;
    }
  }
}


// SMB:9bac
// SM2MAIN:79ed
// Signature: [X] -> [Y, C, r07]
struct_ycr07 ChkLrgObjLength(const u8 param_1) {
  struct_ycr07 sVar3;

  const struct_yr07 sVar4 = GetLrgObjAttrib(param_1);
  const u8 bVar1 = sVar4.r07;
  const u8 bVar2 = sVar4.y;
  sVar3.c = AreaObjectLength[param_1] >= 0x80;
  sVar3.y = bVar2;
  sVar3.r07 = bVar1;

  ChkLrgObjFixedLength(param_1, bVar2);

  return sVar3;
}


// SMB:9baf
// SM2MAIN:79f0
// Signature: [X, Y] -> []
void ChkLrgObjFixedLength(const u8 param_1, const u8 param_2) {
  if (AreaObjectLength[param_1] >= 0x80) {
    AreaObjectLength[param_1] = param_2;
  }
}


// SMB:9bbb
// SM2MAIN:79fc
// Signature: [X] -> [Y, r07]
struct_yr07 GetLrgObjAttrib(const u8 param_1) {
  struct_yr07 res;
  res.y = AreaData[(u8)(AreaObjOffsetBuffer[param_1] + 1)] & 0xf;
  res.r07 = AreaData[AreaObjOffsetBuffer[param_1]] & 0xf;
  return res;
}


// SMB:9c03
// SM2MAIN:c2a4
// Signature: [] -> []
void LoadAreaPointer(void) {
  expect(load_area(&LoadedArea, get_canonical_worldnumber(), AreaNumber));

  AreaType = areatype_deserialize(LoadedArea.area_type);
}


// SMB:9c22
// SM2MAIN:c2c3
// Signature: [] -> []
void GetAreaDataAddrs(void) {
  // Inlined: GetAreaType
  AreaType = areatype_deserialize(LoadedArea.area_type);
  AreaAddrsLOffset = LoadedArea.area_loffset;

  EnemyData = LoadedArea.enemy_data;
  AreaData = LoadedArea.area_data;

  const u8 area_data_0 = AreaData[0];
  // gg ppp fff

  const u8 area_data_1 = AreaData[1];
  // aa bb tttt

  const u8 gg = area_data_0 >> 6;
  const u8 ppp = (area_data_0 & 0x38) >> 3;
  const u8 fff = area_data_0 & 7;

  if (fff >= 4) {
    ForegroundScenery = 0;
    BackgroundColorCtrl = fff;
  } else {
    ForegroundScenery = fff;
  }
  PlayerEntranceCtrl = ppp;
  GameTimerSetting = gg;

  const u8 aa = area_data_1 >> 6;
  const u8 bb = (area_data_1 & 0x30) >> 4;
  const u8 tttt = area_data_1 & 0xf;

  TerrainControl = tttt;
  BackgroundScenery = bb;
  if (aa == 3) {
    AreaStyle = 0;
    CloudTypeOverride = true;
  } else {
    AreaStyle = aa;
  }

  AreaData += 2;
}


#ifdef SMB2J_MODE

static inline u8 ScrollLockObject_Warp_smb2j_impl(void) {
  if (HardWorldFlag) {
    // 121 = 0x100 - 0x87
    if (LevelNumber != 121) {
      return 0x87 + LevelNumber;
    }

    // NES note: Getting to this point would be a glitch in the original game.
    // The BNE instruction is meant to be unconditional.

    // The disassembly shows:
    //   LDA #$87
    //   CLC
    //   ADC LevelNumber
    //   BNE DumpWarpCtrl
  }

  if (!HardWorldFlag && WorldNumber == 0) {
    if (AreaType == AREA_GROUND) {
      return 0x81;
    }

    if (AreaAddrsLOffset == 0) {
      return 0x80;
    }

    return 0x82;
  }

  if (WorldNumber == 2) {
    return 0x83;
  }

  if (WorldNumber == 4) {
    if (AreaAddrsLOffset == 0xb) {
      return 0x84;
    }

    if (AreaType != AREA_GROUND) {
      return 0x85;
    }

    return 0x86;
  }

  return 0x87;
}

#endif


MAYBE_UNUSED static inline void draw_warpzone_smb1(const u8 offset) {
  // Specialized from WriteGameText, WarpZoneWelcome

  reset_and_init_vram1();

  draw_text(32 + 4, 12, "WELCOME TO WARP ZONE!");

  // Draw the warp zone numbers

  drawlist_set_bgtile(32 + 5 + 0,  17, number_to_tile(get_WarpZoneNumbers(offset * 4 + 0)));
  drawlist_set_bgtile(32 + 5 + 8,  17, number_to_tile(get_WarpZoneNumbers(offset * 4 + 1)));
  drawlist_set_bgtile(32 + 5 + 16, 17, number_to_tile(get_WarpZoneNumbers(offset * 4 + 2)));

  // Draw the attribute data

  drawlist_set_attr_rle(32 + 4, 12, 6,  2);
  drawlist_set_attr_rle(32 + 4, 16, 5,  2);
}

// SM2MAIN:675e
MAYBE_UNUSED static inline void draw_warpzone_smb2j(const u8 idx) {
  reset_and_init_vram1();

  draw_text(32 + 4, 12, "WELCOME TO WARP ZONE!");

  // Draw the warp zone number

  drawlist_set_bgtile(32 + 5 + 8,  17, number_to_tile(get_WarpZoneNumbers(idx)));

  // Draw the attribute data

  drawlist_set_attr_rle(32 + 4, 12, 6,  2);
  drawlist_set_attr_rle(32 + 4, 16, 5,  2);
}


// SMB:96f2
// SM2MAIN:7513
// Signature: [] -> []
void ScrollLockObject_Warp(void) {
#ifdef SMB1_MODE
  if (WorldNumber == 0) {
    WarpZoneControl = 4;
  } else if (AreaType != AREA_GROUND) {
    WarpZoneControl = 5;
  } else {
    WarpZoneControl = 6;
  }
  draw_warpzone_smb1(WarpZoneControl - 4);
#endif
#ifdef SMB2J_MODE
  WarpZoneControl = ScrollLockObject_Warp_smb2j_impl();
  // Bit 7 is always set, so toggle it.
  draw_warpzone_smb2j(WarpZoneControl ^ 0x80);
#endif
  KillEnemies(A_PIRANHA_PLANT);
  ScrollLock ^= 1;
}


#ifdef SMB1_MODE
// SMB:9778
// Signature: [X] -> []
void MushroomLedge(const u8 param_1) {
  const struct_ycr07 sVar4 = ChkLrgObjLength(param_1);
  const u8 mt_y = sVar4.r07;
  if (sVar4.c) {
    MushroomLedgeHalfLen[param_1] = AreaObjectLength[param_1] >> 1;
    NoUnder(MT_MUSHROOMLEDGE_L, mt_y);
    return;
  }

  const u8 areaobjlen = AreaObjectLength[param_1];
  if (areaobjlen == 0) {
    NoUnder(MT_MUSHROOMLEDGE_R, mt_y);
    return;
  }

  MetatileBuffer[mt_y] = MT_MUSHROOMLEDGE_M;

  // Draw the stem under the mushroom ledge

  const u8 bVar1 = MushroomLedgeHalfLen[param_1];
  if (areaobjlen == bVar1) {
    // Right under the mushroom
    MetatileBuffer[(u8)(mt_y + 1)] = MT_MUSHROOMLEDGE_STEM_T;

    // Bug workaround: In SMB1 World 4-3, the mushroom ledges attempt to draw the stems at y = 13 and beyond.
    // This would access Miscs[0].hammerenemy_offset, which in this level is always either 0 or the stem metatile.
    // There are no hammer bros in that level, but setting this ensures RAM tests pass.
    if (mt_y + 2 == 13) {
      // 0x50 is the original value for MT_MUSHROOMLEDGE_STEM_UNDER
      Miscs[0].hammerenemy_offset = 0x50;
      return;
    }

    // The rest of the stem
    RenderUnderPart(MT_MUSHROOMLEDGE_STEM_UNDER, mt_y + 2, 0xf);
  }
}
#endif


#ifdef SMB2J_MODE
// SM2MAIN:75cf
// Signature: [X] -> []
void CloudLedge(const u8 param_1) {
  // Note: This is mostly the same as SMB1's MushroomLedge, but without the stem.
  // SMB2J replaced it with a cloud ledge.

  const struct_ycr07 sVar4 = ChkLrgObjLength(param_1);
  const u8 bVar3 = sVar4.r07;
  if (sVar4.c) {
    MushroomLedgeHalfLen[param_1] = AreaObjectLength[param_1] >> 1;
    NoUnder(MT_CLOUDLEDGE_L, bVar3);
    return;
  }

  const u8 areaobjlen = AreaObjectLength[param_1];
  if (areaobjlen == 0) {
    NoUnder(MT_CLOUDLEDGE_R, bVar3);
    return;
  }

  MetatileBuffer[bVar3] = MT_CLOUDLEDGE_M;
}
#endif

#ifdef SMB2J_MODE


static inline void UpsideDownPipe_impl(const u8 objoff, const u8 val) {
  const struct_yr06r07 sVar6 = GetPipeHeight(objoff);
  const u8 bVar3 = sVar6.r06;

  if (AreaObjectLength[objoff] != 0) {
    struct SMB_actor *actor = actors_get_first_empty_slot_nonpowerup();

    if (actor) {
      // Inlined: SetupPiranhaPlant
      actor->x = AreaDrawCursorRight_X + 8;
      actor->y = 0x0100 + (val + MT_Y_TOP_MARGIN) * 16;
      actor_activate(actor, A_PIRANHA_PLANT_SMB2J);
      InitPiranhaPlant(actor);

      const u8 cVar1 = bVar3 * 0x10 + (actor->y & 0xff);
      const u8 bVar2 = cVar1 - 10;
      set_16_lo(&actor->y, bVar2);

      actor->piranha_plant_down_y = bVar2;
      actor->piranha_plant_up_y = cVar1 + 0xe;
      actor->piranha_plant_move_flag += 1;
    }
  }

  // bVar3 is 0..7, and val is 1 or 4

  expect(sVar6.y < 2);

  const bool left_side = sVar6.y % 2 != 0;

  const enum SMB_metatile top_metatile   = left_side ? MT_PIPE_VERT_WARP_TL : MT_PIPE_VERT_WARP_TR;
  const enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;

  RenderUnderPart(under_metatile, val, bVar3 - 1);
  if (bVar3 > 0) {
    MetatileBuffer[val + bVar3] = top_metatile;
  } else {
    MetatileBuffer[val + 1] = top_metatile;
  }
}

// SM2DATA2+SM2DATA4:c470
// Signature: [X] -> []
void UpsideDownPipe_High(const u8 objoff) {
  UpsideDownPipe_impl(objoff, 1);
}


// SM2DATA2+SM2DATA4:c475
// Signature: [X] -> []
void UpsideDownPipe_Low(const u8 objoff) {
  UpsideDownPipe_impl(objoff, 4);
}

// SM2DATA2+SM2DATA4:c5be
// Signature: [] -> []
void WindOn(void) {
  WindFlag = true;
}


// SM2DATA2+SM2DATA4:c5c2
// Signature: [] -> []
void WindOff(void) {
  WindFlag = false;
}

#endif
