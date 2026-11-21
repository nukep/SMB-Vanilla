#include "base.h"
#include "consts.h"
#include "ctx.h"
#include "tiles.h"
#include "types.h"
#include "util.h"
#include "vars.h"
#include "vars_redefs.h"


static void RenderAreaGraphics(const u16 cursor_x);
static void RenderAttributeTables(const u16 cursor_x);
static void AreaParserCore(void);
static void ProcessAreaData(void);
static void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1);
static void areaobject_dispatch(const enum SMB_areaobject_kind idx);
static void AlterAreaAttributes(void);
static void ScrollLockObject_Warp(void);
static void TreeLedge(void);
static void NoUnder(const enum SMB_metatile mt, const u8 param_2);
static void PulleyRopeObject(void);
static void CastleObject(void);
static void WaterPipe(void);
static void IntroPipe(void);
static void ExitPipe(void);
static void VerticalPipe(void);
static void Hole_Water(void);
static void QuestionBlockRow_High(void);
static void QuestionBlockRow_Low(void);
static void Bridge_High(void);
static void Bridge_Middle(void);
static void Bridge_Low(void);
static void FlagBalls_Residual(void);
static void FlagpoleObject(void);
static void EndlessRope(void);
static void BalancePlatRope(void);
static void RowOfCoins(void);
static void EmptyBlock(void);
static void RowOfBricks(void);
static void RowOfSolidBlocks(void);
static void ColumnOfBricks(void);
static void ColumnOfSolidBlocks(void);
static void BulletBillCannon(void);
static void StaircaseObject(void);
static void Jumpspring(void);
static void Hole_Empty(void);
static void RenderUnderPart(const enum SMB_metatile mt, const u8 mt_y, const u8 param_3);

static void MushroomLedge(void);    // SMB1 only
static void CloudLedge(void);       // SMB2J only

static void UpsideDownPipe_High(void);
static void UpsideDownPipe_Low(void);
static void WindOn(void);
static void WindOff(void);

static u8 THEOFFSET;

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
  AREASTYLEOBJECT_UNK_0,
  AREASTYLEOBJECT_UNK_1,
  AREASTYLEOBJECT_UNK_2,
};

static u8 read_areadata(int counter, u32 offset) {
  u8 val = AreaData[offset];
  // printf("  %02d: AreaData[%d] = %02X\n", counter, offset, val);
  return val;
}

static u8 areaobjoffbuffer(void) {
  return AreaObjOffsetBuffer[THEOFFSET];
}

static u8 read_areadata_y(void) {
  // From GetLrgObjAttrib
  return read_areadata(8, areaobjoffbuffer()) & 0xf;
}

static u8 read_lrgobj1(void) {
  // From GetLrgObjAttrib
  return read_areadata(7, (u8)(areaobjoffbuffer() + 1)) & 0xf;
}

static u8 read_areadata_fullvalue(void) {
  // From GetLrgObjAttrib
  return read_areadata(7, (u8)(areaobjoffbuffer() + 1));
}

static u8 areaobjlen(void) {
  return AreaObjectLength[THEOFFSET];
}

static bool areaobjlen_flag(void) {
  return AreaObjectLength[THEOFFSET] & 0x80;
}

static u8 mushroomledgehalflen(void) {
  return MushroomLedgeHalfLen[THEOFFSET];
}

// SMB:9baf
// SM2MAIN:79f0
// Signature: [X, Y] -> []
// Also known as: ChkLrgObjFixedLength
// Also used in standalone ChkLrgObjLength calls
static void areaobjlen_setifflag(const u8 value) {
  if (areaobjlen_flag()) {
    AreaObjectLength[THEOFFSET] = value;
  }
}

static void areaobjlen_decifnoflag(const u32 off) {
  if ((AreaObjectLength[off] & 0x80) == 0) {
    AreaObjectLength[off] -= 1;
  }
}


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

  // SMB1 only
  TILES(MT_MUSHROOMLEDGE_L,               0, 0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_MUSHROOMLEDGE_M,               0, 0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_MUSHROOMLEDGE_R,               0, 0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_MUSHROOMLEDGE_STEM_T,          1, 0x75, 0xBA, 0x76, 0xBB);
  TILES(MT_MUSHROOMLEDGE_STEM_UNDER,      1, 0xBA, 0xBA, 0xBB, 0xBB);

  // SMB2J only
  TILES(MT_BRICK_2_POISONSHROOM,          1, 0x45, 0x47, 0x45, 0x47);
  TILES(MT_BRICK_POISONSHROOM,            1, 0x47, 0x47, 0x47, 0x47);
  TILES(MT_HIDDEN_POISONSHROOM,           1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_HIDDEN_POWERUP,                1, 0x24, 0x24, 0x24, 0x24);
  TILES(MT_CLOUDLEDGE_L,                  2, 0x6B, 0x70, 0x2C, 0x2D);
  TILES(MT_CLOUDLEDGE_M,                  2, 0x6C, 0x71, 0x6D, 0x72);
  TILES(MT_CLOUDLEDGE_R,                  2, 0x6E, 0x73, 0x6F, 0x74);
  TILES(MT_QUESTIONBLOCK_POISONSHROOM,    3, 0x53, 0x55, 0x54, 0x56);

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

static void parse_areadata(struct SMB_area *area, const u8 *areadata) {
  area->timer = 0;
  area->player_entrance_ctrl = 0;
  area->background_scenery = 0;
  area->foreground_scenery = 0;
  area->background_color_ctrl = 0;
  area->style = 0;
  area->cloud_type_override = false;
  area->terrain_ctrl = 0;
  area->num_objects = 0;
  area->objects = nullptr;

  const u8 area_data_0 = *areadata++;
  // gg ppp fff

  const u8 area_data_1 = *areadata++;
  // aa bb tttt

  const u8 gg = area_data_0 >> 6;
  const u8 ppp = (area_data_0 & 0x38) >> 3;
  const u8 fff = area_data_0 & 7;

  const u8 aa = area_data_1 >> 6;
  const u8 bb = (area_data_1 & 0x30) >> 4;
  const u8 tttt = area_data_1 & 0xf;

  area->timer = gg;
  area->player_entrance_ctrl = ppp;

  if (fff >= 4) {
    area->foreground_scenery = 0;
    area->background_color_ctrl = fff;
  } else {
    area->foreground_scenery = fff;
  }

  area->terrain_ctrl = tttt;
  area->background_scenery = bb;

  if (aa == 3) {
    area->style = 0;
    area->cloud_type_override = true;
  } else {
    area->style = aa;
  }

  usize num_objects = 0;

  for (const u8 *tmp_data = areadata; *tmp_data != 0xfd; tmp_data += 2) {
    num_objects += 1;
  }

  struct SMB_areaobject *objects = malloc(num_objects * sizeof(struct SMB_areaobject));

  for (usize i = 0; i < num_objects; i++) {
    const u8 data0 = *areadata++;
    const u8 data1 = *areadata++;

    areaobject_deserialize(&objects[i], data0, data1);
  }

  area->num_objects = num_objects;
  area->objects = objects;
}

// SMB:9508
// SM2MAIN:7319
// Signature: [] -> []
void ProcessAreaData(void) {
  while (true) {
    bool behind_area_parser_flag;
    for (int objoff = 2; objoff >= 0; objoff--) {
      THEOFFSET = objoff;
      // Note: BehindAreaParserFlag is optimized away. It's only used in this function and DecodeAreaData
      behind_area_parser_flag = false;

      bool decode = true;

      if (areaobjlen_flag()) {
        const u8 data0 = read_areadata(3, AreaDataOffset);

        if (data0 != 0xfd) {
          const u8 data1 = read_areadata(2, AreaDataOffset + 1);

          struct SMB_areaobject pseudo;
          areaobject_deserialize(&pseudo, data0 & 0xf, data1);
          const enum SMB_areaobject_kind idx = pseudo.kind;

          if (!AreaObjectPageSel) {
            if (data1 & 0x80) {
              AreaObjectPageSel = true;
              AreaObjectPageLoc += 1;
            } else if (idx == AO_GOTOPAGE) {
              AreaObjectPageSel = true;
              AreaObjectPageLoc = data1 & 0x1f;
              decode = false;
            }
          }

          if (idx == AO_ALTERAREAATTRIBUTES && BackloadingFlag) {

          } else {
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

        const u8 off = areaobjlen_flag() ? AreaDataOffset : areaobjoffbuffer();

        const u8 data0 = read_areadata(4, off);

        if (data0 != 0xfd) {
          const u16 obj_x = AreaObjectPageLoc*256 + (data0 & 0xf0);

          // Bit 7 is never used
          const u8 data1 = read_areadata(5, off + 1) & 0x7f;

          struct SMB_areaobject pseudo;
          areaobject_deserialize(&pseudo, data0 & 0xf, data1);
          const enum SMB_areaobject_kind idx = pseudo.kind;

          if (idx != AO_GOTOPAGE) {
            // Inlined: DecodeAreaData

            expect(idx != AO_INVALID);

            if (idx == AO_LOOP) {
              LoopCommand += 1;
            }

            bool dispatch = true;

            if (areaobjlen_flag()) {
              if (BackloadingFlag) {
                if ((obj_x >> 8) == (AreaDrawCursorRight_X >> 8)) {
                  BackloadingFlag = false;

                  // ChkLength
                  areaobjlen_decifnoflag(0);

                  return;
                }

                dispatch = idx == AO_ALTERAREAATTRIBUTES;
              } else {
                dispatch = obj_x == AreaDrawCursorRight_X;
              }
            }

            if (dispatch) {
              if (areaobjlen_flag()) {
                AreaObjOffsetBuffer[THEOFFSET] = AreaDataOffset;
                AreaDataOffset += 2;
                AreaObjectPageSel = false;
              }

              areaobject_dispatch(idx);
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
      areaobjlen_decifnoflag(THEOFFSET);
    }

    if (!behind_area_parser_flag && !BackloadingFlag) {
      return;
    }
  }
}

void areaobject_deserialize(struct SMB_areaobject *obj, const u8 data0, const u8 data1) {
  obj->kind = AO_INVALID;
  obj->mt_x = data0 >> 4;
  obj->mt_y = data0 & 0xf;
  obj->next_page = (data1 & 0x80) != 0;

  poison_u8(obj->attr);

  obj->attr = data1 & 0x7f;
  const u8 mt_y = obj->mt_y;

  if (mt_y < 0xc) {

    switch ((data1 >> 4) & 7) {
    case 0: {
      // _000 ____
      // Attribute-less objects

      enum SMB_areaobject_kind kind = AO_INVALID;

      if (SMB1_ONLY) {
        switch (data1 & 0xf) {
        case 0x0: kind = AO_QB_POWERUP; break;
        case 0x1: kind = AO_QB_1COIN; break;
        case 0x2: kind = AO_QB_HIDDENCOIN; break;
        case 0x3: kind = AO_QB_HIDDEN1UP; break;
        case 0x4: kind = AO_BRICK_POWERUP; break;
        case 0x5: kind = AO_BRICK_VINE; break;
        case 0x6: kind = AO_BRICK_STAR; break;
        case 0x7: kind = AO_BRICK_COINS; break;
        case 0x8: kind = AO_BRICK_1UP; break;
        case 0x9: kind = AO_WATERPIPE; break;
        case 0xa: kind = AO_EMPTYBLOCK; break;
        case 0xb: kind = AO_JUMPSPRING; break;

        // items after this point are not encountered normally,
        // but are here as an edge case

        case 0xc: kind = AO_INTROPIPE; break;
        case 0xd: kind = AO_FLAGPOLEOBJECT; break;
        case 0xe: kind = AO_BRIDGEAXE; break;
        case 0xf: kind = AO_BRIDGECHAIN; break;
        }
      } else {
        switch (data1 & 0xf) {
        case 0x0: kind = AO_QB_POWERUP; break;
        case 0x1: kind = AO_QB_POISONSHROOM; break;
        case 0x2: kind = AO_QB_1COIN; break;
        case 0x3: kind = AO_QB_HIDDENCOIN; break;
        case 0x4: kind = AO_QB_HIDDEN1UP; break;
        case 0x5: kind = AO_QB_HIDDENPOISONSHROOM; break;
        case 0x6: kind = AO_QB_HIDDENPOWERUP; break;
        case 0x7: kind = AO_BRICK_POWERUP; break;
        case 0x8: kind = AO_BRICK_POISONSHROOM; break;
        case 0x9: kind = AO_BRICK_VINE; break;
        case 0xa: kind = AO_BRICK_STAR; break;
        case 0xb: kind = AO_BRICK_COINS; break;
        case 0xc: kind = AO_BRICK_1UP; break;
        case 0xd: kind = AO_WATERPIPE; break;
        case 0xe: kind = AO_EMPTYBLOCK; break;
        case 0xf: kind = AO_JUMPSPRING; break;
        }
      }

      obj->kind = kind;
      break;
    }

    case 1:
      obj->kind = AO_AREASTYLE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_ROWOFBRICKS;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_ROWOFSOLIDBLOCKS;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_ROWOFCOINS;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_COLUMNOFBRICKS;
      obj->attr = data1 & 0x7f;
      break;
    case 6:
      obj->kind = AO_COLUMNOFSOLIDBLOCKS;
      obj->attr = data1 & 0x7f;
      break;
    case 7:
      obj->kind = AO_VERTICALPIPE;
      obj->attr = data1 & 0x7f;
      break;
    }

  } else if (mt_y == 0xc) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_HOLE;
      obj->attr = data1 & 0x7f;
      break;
    case 1:
      obj->kind = AO_PULLEYROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_BRIDGE_HIGH;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_BRIDGE_MIDDLE;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_BRIDGE_LOW;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_HOLE_WATER;
      obj->attr = data1 & 0x7f;
      break;
    case 6:
      obj->kind = AO_QUESTIONBLOCKROW_HIGH;
      obj->attr = data1 & 0x7f;
      break;
    case 7:
      obj->kind = AO_QUESTIONBLOCKROW_LOW;
      obj->attr = data1 & 0x7f;
      break;
    }

  } else if (mt_y == 0xd) {

    enum SMB_areaobject_kind kind = AO_INVALID;

    if ((data1 & 0x40) == 0) {
      kind = AO_GOTOPAGE;
    } else {
      switch (data1 & 0x3f) {
        case 0x00: kind = AO_INTROPIPE; break;
        case 0x01: kind = AO_FLAGPOLEOBJECT; break;
        case 0x02: kind = AO_BRIDGEAXE; break;
        case 0x03: kind = AO_BRIDGECHAIN; break;
        case 0x04: kind = AO_BRIDGEBLOCK; break;
        case 0x05: kind = AO_SCROLLLOCK_WARP; break;
        case 0x06: kind = AO_SCROLLLOCK; break;
        case 0x07: kind = AO_SCROLLLOCK; break;
        case 0x08: kind = AO_FLYING_CHEEPCHEEPS; break;
        case 0x09: kind = AO_BULLETBILLS_OR_CHEEPCHEEPS; break;
        case 0x0a: kind = AO_STOPFRENZY; break;
        case 0x0b: kind = AO_LOOP; break;
      }

      if (SMB1_ONLY) {
        switch (data1 & 0x3f) {
          // not encountered normally, but here as an edge case
          case 0x0c: kind = AO_ALTERAREAATTRIBUTES_GLITCH; break;
        }
      } else {
        switch (data1 & 0x3f) {
          case 0x0c: kind = AO_WINDON; break;
          case 0x0d: kind = AO_WINDOFF; break;
                     // not encountered normally, but here as an edge case
          case 0x0e: kind = AO_ALTERAREAATTRIBUTES_GLITCH; break;
        }
      }
    }

    obj->kind = kind;

  } else if (mt_y == 0xe) {

    obj->kind = AO_ALTERAREAATTRIBUTES;

  } else if (mt_y == 0xf) {

    switch ((data1 >> 4) & 7) {
    case 0:
      obj->kind = AO_ENDLESSROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 1:
      obj->kind = AO_BALANCEPLATROPE;
      obj->attr = data1 & 0x7f;
      break;
    case 2:
      obj->kind = AO_CASTLEOBJECT;
      obj->attr = data1 & 0x7f;
      break;
    case 3:
      obj->kind = AO_STAIRCASEOBJECT;
      obj->attr = data1 & 0x7f;
      break;
    case 4:
      obj->kind = AO_EXITPIPE;
      obj->attr = data1 & 0x7f;
      break;
    case 5:
      obj->kind = AO_FLAGBALLS;
      obj->attr = data1 & 0x7f;
      break;
    }

    if (SMB1_ONLY) {
      switch ((data1 >> 4) & 7) {
      // items after this point are not encountered normally,
      // but are here as an edge case
      case 6:
        obj->kind = AO_QB_POWERUP;
        obj->attr = data1 & 0x7f;
        break;
      case 7:
        obj->kind = AO_QB_1COIN;
        obj->attr = data1 & 0x7f;
        break;
      }
    } else {
      switch ((data1 >> 4) & 7) {
      case 6:
        obj->kind = AO_UPSIDEDOWNPIPE_HIGH;
        obj->attr = data1 & 0x7f;
        break;
      case 7:
        obj->kind = AO_UPSIDEDOWNPIPE_LOW;
        obj->attr = data1 & 0x7f;
        break;
      }
    }

  }
}

static inline void decodeareadata_unk1(void) {
  const u8 param_1 = AreaStyle;

  if (param_1 == AREASTYLEOBJECT_UNK_0) {
    TreeLedge();
    return;
  }

  if (param_1 == AREASTYLEOBJECT_UNK_1) {
    if (SMB1_ONLY) {
      MushroomLedge();
    } else {
      CloudLedge();
    }
    return;
  }

  if (param_1 == AREASTYLEOBJECT_UNK_2) {
    BulletBillCannon();
    return;
  }

  jmpengine_overflow(param_1);
}

void areaobject_dispatch(const enum SMB_areaobject_kind idx) {
  switch (idx) {
  case AO_VERTICALPIPE: {
    VerticalPipe();
    return;
  }
  case AO_AREASTYLE: {
    // Inlined: AreaStyleObject
    decodeareadata_unk1();
    return;
  }
  case AO_ROWOFBRICKS: {
    RowOfBricks();
    return;
  }
  case AO_ROWOFSOLIDBLOCKS: {
    RowOfSolidBlocks();
    return;
  }
  case AO_ROWOFCOINS: {
    RowOfCoins();
    return;
  }
  case AO_COLUMNOFBRICKS: {
    ColumnOfBricks();
    return;
  }
  case AO_COLUMNOFSOLIDBLOCKS: {
    ColumnOfSolidBlocks();
    return;
  }
  case AO_HOLE: {
    Hole_Empty();
    return;
  }
  case AO_PULLEYROPE: {
    PulleyRopeObject();
    return;
  }
  case AO_BRIDGE_HIGH: {
    Bridge_High();
    return;
  }
  case AO_BRIDGE_MIDDLE: {
    Bridge_Middle();
    return;
  }
  case AO_BRIDGE_LOW: {
    Bridge_Low();
    return;
  }
  case AO_HOLE_WATER: {
    Hole_Water();
    return;
  }
  case AO_QUESTIONBLOCKROW_HIGH: {
    QuestionBlockRow_High();
    return;
  }
  case AO_QUESTIONBLOCKROW_LOW: {
    QuestionBlockRow_Low();
    return;
  }
  case AO_ENDLESSROPE: {
    EndlessRope();
    return;
  }
  case AO_BALANCEPLATROPE: {
    BalancePlatRope();
    return;
  }
  case AO_CASTLEOBJECT: {
    CastleObject();
    return;
  }
  case AO_STAIRCASEOBJECT: {
    StaircaseObject();
    return;
  }
  case AO_EXITPIPE: {
    ExitPipe();
    return;
  }
  case AO_FLAGBALLS: {
    FlagBalls_Residual();
    return;
  }
  case AO_UPSIDEDOWNPIPE_HIGH: {
    UpsideDownPipe_High();
    return;
  }
  case AO_UPSIDEDOWNPIPE_LOW: {
    UpsideDownPipe_Low();
    return;
  }
  case AO_QB_POWERUP: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_QUESTIONBLOCK_POWERUP, read_areadata_y(), 0);
    return;
  }
  case AO_QB_POISONSHROOM: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_QUESTIONBLOCK_POISONSHROOM, read_areadata_y(), 0);
    return;
  }
  case AO_QB_1COIN: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_QUESTIONBLOCK_COIN, read_areadata_y(), 0);
    return;
  }
  case AO_QB_HIDDENCOIN: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_HIDDEN_1COIN, read_areadata_y(), 0);
    return;
  }
  case AO_QB_HIDDEN1UP: {
    // Inlined: Hidden1UpBlock
    if (Hidden1UpFlag) {
      Hidden1UpFlag = false;
      // NES note: SMB2J indeed selects a star block for non-ground areas. Likely an oversight. Ultimately unused in official ROMs, though.
      const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_HIDDEN_1UP : SMB1_2J_SWITCH(MT_BRICK_2_1UP, MT_BRICK_2_STAR);
      RenderUnderPart(mt, read_areadata_y(), 0);
    }
    return;
  }
  case AO_QB_HIDDENPOISONSHROOM: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_HIDDEN_POISONSHROOM, read_areadata_y(), 0);
    return;
  }
  case AO_QB_HIDDENPOWERUP: {
    // Inlined: QuestionBlock
    RenderUnderPart(MT_HIDDEN_POWERUP, read_areadata_y(), 0);
    return;
  }
  case AO_BRICK_POWERUP: {
    // Inlined: BrickWithItem
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_POWERUP : MT_BRICK_POWERUP;
    RenderUnderPart(mt, read_areadata_y(), 0);
    return;
  }
  case AO_BRICK_POISONSHROOM: {
    // Inlined: BrickWithItem
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_POISONSHROOM : MT_BRICK_POISONSHROOM;
    RenderUnderPart(mt, read_areadata_y(), 0);

    return;
  }
  case AO_BRICK_VINE: {
    // Inlined: BrickWithItem
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_VINE : MT_BRICK_VINE;
    RenderUnderPart(mt, read_areadata_y(), 0);
    return;
  }
  case AO_BRICK_STAR: {
    // Inlined: BrickWithItem
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_STAR : MT_BRICK_STAR;
    RenderUnderPart(mt, read_areadata_y(), 0);

    return;
  }
  case AO_BRICK_COINS: {
    // Inlined: BrickWithCoins
    BrickCoinTimerFlag = false;
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_COINS : MT_BRICK_COINS;
    RenderUnderPart(mt, read_areadata_y(), 0);
    return;
  }
  case AO_BRICK_1UP: {
    // Inlined: BrickWithItem
    const enum SMB_metatile mt = AreaType == AREA_GROUND ? MT_BRICK_2_1UP : MT_BRICK_1UP;
    RenderUnderPart(mt, read_areadata_y(), 0);
    return;
  }
  case AO_WATERPIPE: {
    WaterPipe();
    return;
  }
  case AO_EMPTYBLOCK: {
    EmptyBlock();
    return;
  }
  case AO_JUMPSPRING: {
    Jumpspring();
    return;
  }
  case AO_INTROPIPE: {
    IntroPipe();
    return;
  }
  case AO_FLAGPOLEOBJECT: {
    FlagpoleObject();
    return;
  }
  case AO_BRIDGEAXE: {
    // Inlined: AxeObj
    VRAM_Buffer_AddrCtrl = ADDRCTRL_BOWSERPALETTEDATA;
    RenderUnderPart(MT_AXE, 6, 0);
    return;
  }
  case AO_BRIDGECHAIN: {
    // Inlined: ChainObj
    RenderUnderPart(MT_BOWSERBRIDGE_CHAIN, 7, 0);
    return;
  }
  case AO_BRIDGEBLOCK: {
    // Inlined: CastleBridgeObj
    areaobjlen_setifflag(0xc);
    RenderUnderPart(MT_BOWSERBRIDGE_BLOCK, 8, 0);
    return;
  }
  case AO_SCROLLLOCK_WARP: {
    ScrollLockObject_Warp();
    return;
  }
  case AO_SCROLLLOCK: {
    // Inlined: ScrollLockObject
    ScrollLock ^= 1;
    return;
  }
  case AO_FLYING_CHEEPCHEEPS: {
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
  case AO_BULLETBILLS_OR_CHEEPCHEEPS: {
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
  case AO_STOPFRENZY: {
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
  case AO_LOOP: {
    // NES note: goes to "LoopCmdE" (a no-op)
    return;
  }
  case AO_WINDON: {
    WindOn();
    return;
  }
  case AO_WINDOFF: {
    WindOff();
    return;
  }
  case AO_ALTERAREAATTRIBUTES_GLITCH:
  case AO_ALTERAREAATTRIBUTES: {
    AlterAreaAttributes();
    return;
  }
  default:
    jmpengine_overflow(idx);
    break;
  }
}


// SMB:96c5
// SM2MAIN:74e6
void AlterAreaAttributes(void) {
  expect(areaobjoffbuffer() % 2 == 0);

  const u8 bVar1 = read_areadata(6, areaobjoffbuffer() + 1);
  if ((bVar1 & 0x40) == 0) {
    TerrainControl = bVar1 & 0xf;
    BackgroundScenery = (bVar1 & 0x30) >> 4;
  } else if ((bVar1 & 7) < 4) {
    ForegroundScenery = bVar1 & 3;
  } else {
    ForegroundScenery = 0;
    BackgroundColorCtrl = bVar1 & 7;
  }
}


// SMB:974c
// SM2MAIN:75a3
void TreeLedge(void) {
  const u8 mt_y = read_areadata_y();

  if (areaobjlen() == 0) {
    NoUnder(MT_TREELEDGE_R, mt_y);
    return;
  }

  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());

    if (AreaDrawCursorRight_X >= 16) {
      NoUnder(MT_TREELEDGE_L, mt_y);
      return;
    }
  }

  MetatileBuffer[mt_y] = MT_TREELEDGE_M;
  RenderUnderPart(MT_TREELEDGE_TRUNK, mt_y + 1, 0xf);
}


// SMB:97b0
// SM2MAIN:75fc
// Signature: [A, r07] -> []
void NoUnder(const enum SMB_metatile mt, const u8 param_2) {
  RenderUnderPart(mt, param_2, 0);
}


// SMB:97ba
// SM2MAIN:7606
void PulleyRopeObject(void) {
  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());
    MetatileBuffer[0] = MT_PULLEY_ROPE_TL;
  } else if (areaobjlen() != 0) {
    MetatileBuffer[0] = MT_PULLEY_ROPE_HORZ;
  } else {
    MetatileBuffer[0] = MT_PULLEY_ROPE_TR;
  }
}


// SMB:9806
// SM2MAIN:7652
void CastleObject(void) {
  const u8 value = read_lrgobj1();
  const u8 start_at_y = value;
  areaobjlen_setifflag(4);

  const u8 j = areaobjlen();

  expect(j < 5);

  // value is which y to start drawing the castle. it's 0 or 6.
  // shorter castles (in X-1 and X-2 levels) don't draw the bottom
  expect(value < 11);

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
void WaterPipe(void) {
  const u8 mt_y = read_areadata_y();
  MetatileBuffer[mt_y] = MT_WATERPIPE_T;
  MetatileBuffer[mt_y + 1] = MT_WATERPIPE_B;
}


// SMB:9882
// SM2MAIN:76ce
void IntroPipe(void) {
  areaobjlen_setifflag(3);

  // Inlined: RenderSidewaysPipe
  // Note: Simplified

  const u8 bVar2 = areaobjlen();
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
void ExitPipe(void) {
  areaobjlen_setifflag(3);
  const u8 value = read_lrgobj1();

  // Inlined: RenderSidewaysPipe

  const u8 bVar2 = areaobjlen();
  expect(bVar2 <= 3);

  expect(value >= 1);
  expect(value < 13);

  const bool left_side = (bVar2 % 2) != 0;

  if (bVar2 < 2) {
    const enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;
    RenderUnderPart(under_metatile, 0, value - 2);
    MetatileBuffer[value - 1] = left_side ? MT_PIPE_CONNECTED_T : MT_PIPE_VERT_UNDER_R;
    MetatileBuffer[value - 0] = left_side ? MT_PIPE_CONNECTED_B : MT_PIPE_VERT_UNDER_R;
  } else {
    MetatileBuffer[value - 1] = left_side ? MT_PIPE_SIDEWAYS_TL : MT_PIPE_SIDEWAYS_MIDDLE_T;
    MetatileBuffer[value - 0] = left_side ? MT_PIPE_SIDEWAYS_BL : MT_PIPE_SIDEWAYS_MIDDLE_B;
  }
}


// SMB:98e5
// SM2MAIN:7731
void VerticalPipe(void) {
  // Inlined: GetPipeHeight
  areaobjlen_setifflag(1);
  const u8 mt_y = read_areadata_y();
  const u8 fullvalue = read_areadata_fullvalue();
  const u8 length = fullvalue & 0x7;

  const bool decorative = (fullvalue & 0x08) == 0;

  const u8 len = areaobjlen();

  expect(len < 2);

  const bool left_side = len != 0;

  bool check = areaobjlen() != 0;

  if (SMB1_ONLY) {
    if (AreaNumber == 0 && WorldNumber == 0) {
      check = false;
    }
  }

  if (check) {
    struct SMB_actor *actor = actors_get_first_empty_slot_nonpowerup();

    if (actor) {
      // Inlined: SetupPiranhaPlant
      actor->x = AreaDrawCursorRight_X + 8;
      actor->y = 0x0100 + (mt_y + MT_Y_TOP_MARGIN) * 16;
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

  MetatileBuffer[mt_y] = top_metatile;
  RenderUnderPart(under_metatile, mt_y + 1, length - 1);
}


// SMB:9957
// SM2MAIN:779e
void Hole_Water(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[10] = MT_WATER_TOP;
  RenderUnderPart(MT_WATER_BLANK, 0xb, 1);
}


// SMB:9968
// SM2MAIN:77af
void QuestionBlockRow_High(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[3] = MT_QUESTIONBLOCK_COIN;
}


// SMB:996b
// SM2MAIN:77b2
void QuestionBlockRow_Low(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[7] = MT_QUESTIONBLOCK_COIN;
}


// SMB:9979
// SM2MAIN:77c0
void Bridge_High(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[6] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 7, 0);
}


// SMB:997c
// SM2MAIN:77c3
void Bridge_Middle(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[7] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 8, 0);
}


// SMB:997f
// SM2MAIN:77c6
void Bridge_Low(void) {
  areaobjlen_setifflag(read_lrgobj1());
  MetatileBuffer[9] = MT_BRIDGE_RAILING;
  RenderUnderPart(MT_BRIDGE_BLOCK, 10, 0);
}


// SMB:9994
// SM2MAIN:77db
void FlagBalls_Residual(void) {
  RenderUnderPart(MT_FLAGBALL, 2, read_lrgobj1());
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
void BalancePlatRope(void) {
  RenderUnderPart(MT_ROPE_NONE, 1, 0xf);
  RenderUnderPart(MT_ROPE_VERT, 1, read_lrgobj1());
}


// SMB:99f2
// SM2MAIN:7839
void RowOfCoins(void) {
  const enum SMB_metatile mt = AreaType != AREA_WATER ? MT_COIN : MT_COIN_UNDERWATER;
  const u8 mt_y = read_areadata_y();
  areaobjlen_setifflag(read_lrgobj1());
  RenderUnderPart(mt, mt_y, 0);
}


// SMB:9a19
// SM2MAIN:7860
void EmptyBlock(void) {
  RenderUnderPart(MT_BLOCK_EMPTY, read_areadata_y(), 0);
}


// SMB:9a2e
// SM2MAIN:7875
void RowOfBricks(void) {
  expect(is_areatype_valid(AreaType));
  u8 bVar1 = AreaType;
  if (CloudTypeOverride) {
    bVar1 = 4;
  }
  static const enum SMB_metatile metatiles[5] = { MT_CORAL, MT_BRICK_2, MT_BRICK, MT_BRICK, MT_CLOUD_BLOCK };
  const enum SMB_metatile mt = metatiles[bVar1];
  const u8 mt_y = read_areadata_y();
  areaobjlen_setifflag(read_lrgobj1());
  RenderUnderPart(mt, mt_y, 0);
}


// SMB:9a3e
// SM2MAIN:7885
void RowOfSolidBlocks(void) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_UNDERWATER_GROUND, MT_STAIR_BLOCK, MT_STAIR_BLOCK, MT_CASTLE_INSIDE_WALL };
  const enum SMB_metatile mt = metatiles[AreaType];
  const u8 mt_y = read_areadata_y();
  areaobjlen_setifflag(read_lrgobj1());
  RenderUnderPart(mt, mt_y, 0);
}


// SMB:9a50
// SM2MAIN:7897
void ColumnOfBricks(void) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_CORAL, MT_BRICK_2, MT_BRICK, MT_BRICK };
  const enum SMB_metatile mt = metatiles[AreaType];
  RenderUnderPart(mt, read_areadata_y(), read_lrgobj1());
}


// SMB:9a59
// SM2MAIN:78a0
void ColumnOfSolidBlocks(void) {
  expect(is_areatype_valid(AreaType));
  static const enum SMB_metatile metatiles[4] = { MT_UNDERWATER_GROUND, MT_STAIR_BLOCK, MT_STAIR_BLOCK, MT_CASTLE_INSIDE_WALL };
  const enum SMB_metatile mt = metatiles[AreaType];
  RenderUnderPart(mt, read_areadata_y(), read_lrgobj1());
}


// SMB:9a69
// SM2MAIN:78b0
void BulletBillCannon(void) {
  const u8 mt_y = read_areadata_y();
  const u8 value = read_lrgobj1();

  MetatileBuffer[mt_y] = MT_BULLETBILL_CANNON_T;
  if ((u8)(value - 1) < 0x80) {
    MetatileBuffer[(u8)(mt_y + 1)] = MT_BULLETBILL_CANNON_BODY;
    const u8 bVar2 = value - 2;
    if (bVar2 < 0x80) {
      RenderUnderPart(MT_BULLETBILL_CANNON_B, mt_y + 2, bVar2);
    }
  }

  Cannons[Cannon_Or_Whirlpool_Offset].y = (mt_y + MT_Y_TOP_MARGIN) * 16;
  Cannons[Cannon_Or_Whirlpool_Offset].x = AreaDrawCursorRight_X;

  Cannon_Or_Whirlpool_Offset += 1;
  if (Cannon_Or_Whirlpool_Offset > 5) {
    Cannon_Or_Whirlpool_Offset = 0;
  }
}


// SMB:9ab7
// SM2MAIN:78fe
void StaircaseObject(void) {
  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());
    StaircaseControl = 9;
  }
  StaircaseControl -= 1;
  RenderUnderPart(MT_STAIR_BLOCK, get_StaircaseRowData(StaircaseControl), get_StaircaseHeightData(StaircaseControl));
}


// SMB:9ad3
// SM2MAIN:791a
void Jumpspring(void) {
  const u8 mt_y = read_areadata_y();

  struct SMB_actor *jumpspring = actors_get_first_empty_slot_nonpowerup();

  if (!jumpspring) {
    if (SMB2J_ONLY) {
      return;
    }

    // If there are too many actors, this is the powerup slot
    jumpspring = &Actors[5];
  }

  jumpspring->x = AreaDrawCursorRight_X;
  jumpspring->y = 0x0100 + (mt_y + MT_Y_TOP_MARGIN) * 16;
  jumpspring->jumpspring_fixed_y = (mt_y + MT_Y_TOP_MARGIN) * 16;

  // Original incremented the value
  expect_weak(!actor_is_active(jumpspring));
  actor_activate(jumpspring, A_JUMPSPRING);

  MetatileBuffer[mt_y] = MT_JUMPSPRING_T;
  MetatileBuffer[mt_y + 1] = MT_JUMPSPRING_B;
}


// SMB:9b41
// SM2MAIN:798a
void Hole_Empty(void) {
  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());
    if (AreaType == AREA_WATER) {
      u16 x = AreaDrawCursorRight_X;

      x -= 0x10;

      Whirlpool_X(Cannon_Or_Whirlpool_Offset) = x;

      Whirlpool_Length(Cannon_Or_Whirlpool_Offset) = (areaobjlen() + 2) * 0x10;

      Cannon_Or_Whirlpool_Offset += 1;
      if (Cannon_Or_Whirlpool_Offset >= 5) {
        Cannon_Or_Whirlpool_Offset = 0;
      }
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

    if (SMB1_ONLY) {
      if (existing_mt == MT_MUSHROOMLEDGE_M) {
        draw_metatile = false;
      }

      if (mt == MT_MUSHROOMLEDGE_STEM_UNDER && existing_mt == MT_STONE) {
        draw_metatile = false;
      }
    } else {
      if (existing_mt == MT_CLOUDLEDGE_M) {
        draw_metatile = false;
      }
    }

    if (existing_mt >= MT_QUESTIONBLOCK_POWERUP) {
        draw_metatile = false;
    }

    // Note: implements `existing_mt > 0xc0`
    switch (existing_mt) {
    case MT_QUESTIONBLOCK_POWERUP:
    case MT_QUESTIONBLOCK_POISONSHROOM:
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

  const u8 area_data_0 = read_areadata(9, 0);
  // gg ppp fff

  const u8 area_data_1 = read_areadata(10, 1);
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
  if (SMB1_ONLY) {
    if (WorldNumber == 0) {
      WarpZoneControl = 4;
    } else if (AreaType != AREA_GROUND) {
      WarpZoneControl = 5;
    } else {
      WarpZoneControl = 6;
    }
    draw_warpzone_smb1(WarpZoneControl - 4);
  } else {
    WarpZoneControl = ScrollLockObject_Warp_smb2j_impl();
    // Bit 7 is always set, so toggle it.
    draw_warpzone_smb2j(WarpZoneControl ^ 0x80);
  }

  KillEnemies(A_PIRANHA_PLANT);
  ScrollLock ^= 1;
}


// SMB:9778
void MushroomLedge(void) {
  const u8 mt_y = read_areadata_y();

  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());
    MushroomLedgeHalfLen[THEOFFSET] = areaobjlen() >> 1;
    NoUnder(MT_MUSHROOMLEDGE_L, mt_y);
    return;
  }

  if (areaobjlen() == 0) {
    NoUnder(MT_MUSHROOMLEDGE_R, mt_y);
    return;
  }

  MetatileBuffer[mt_y] = MT_MUSHROOMLEDGE_M;

  // Draw the stem under the mushroom ledge

  if (areaobjlen() == mushroomledgehalflen()) {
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


// SM2MAIN:75cf
void CloudLedge(void) {
  // Note: This is mostly the same as SMB1's MushroomLedge, but without the stem.
  // SMB2J replaced it with a cloud ledge.

  const u8 mt_y = read_areadata_y();

  if (areaobjlen_flag()) {
    areaobjlen_setifflag(read_lrgobj1());
    MushroomLedgeHalfLen[THEOFFSET] = areaobjlen() >> 1;
    NoUnder(MT_CLOUDLEDGE_L, mt_y);
    return;
  }

  if (areaobjlen() == 0) {
    NoUnder(MT_CLOUDLEDGE_R, mt_y);
    return;
  }

  MetatileBuffer[mt_y] = MT_CLOUDLEDGE_M;
}


static inline void UpsideDownPipe_impl(const u8 mt_y) {
  // Inlined: GetPipeHeight
  areaobjlen_setifflag(1);
  const u8 value = read_lrgobj1() & 0x7;
  const u8 len = areaobjlen();

  if (len != 0) {
    struct SMB_actor *actor = actors_get_first_empty_slot_nonpowerup();

    if (actor) {
      // Inlined: SetupPiranhaPlant
      actor->x = AreaDrawCursorRight_X + 8;
      actor->y = 0x0100 + (mt_y + MT_Y_TOP_MARGIN) * 16;
      actor_activate(actor, A_PIRANHA_PLANT_SMB2J);
      InitPiranhaPlant(actor);

      const u8 cVar1 = value * 0x10 + (actor->y & 0xff);
      const u8 bVar2 = cVar1 - 10;
      set_16_lo(&actor->y, bVar2);

      actor->piranha_plant_down_y = bVar2;
      actor->piranha_plant_up_y = cVar1 + 0xe;
      actor->piranha_plant_move_flag += 1;
    }
  }

  // value is 0..7, and mt_y is 1 or 4

  expect(len < 2);

  const bool left_side = len % 2 != 0;

  const enum SMB_metatile top_metatile   = left_side ? MT_PIPE_VERT_WARP_TL : MT_PIPE_VERT_WARP_TR;
  const enum SMB_metatile under_metatile = left_side ? MT_PIPE_VERT_UNDER_L : MT_PIPE_VERT_UNDER_R;

  RenderUnderPart(under_metatile, mt_y, value - 1);
  if (value > 0) {
    MetatileBuffer[mt_y + value] = top_metatile;
  } else {
    MetatileBuffer[mt_y + 1] = top_metatile;
  }
}

// SM2DATA2+SM2DATA4:c470
void UpsideDownPipe_High(void) {
  UpsideDownPipe_impl(1);
}


// SM2DATA2+SM2DATA4:c475
void UpsideDownPipe_Low(void) {
  UpsideDownPipe_impl(4);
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

