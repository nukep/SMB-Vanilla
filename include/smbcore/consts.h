#ifndef SMBCORE_CONSTS_H
#define SMBCORE_CONSTS_H

#include "base_public.h"

struct SMB_consts_boundedarray {
  const u8 *data;
  usize size;
};

struct SMB_consts_boundedarray_mutable {
  u8 *data;
  usize size;
};

struct SMB_consts {
  // Temporary, used for rom_ptr() lookups
  const u8 *rom;

  // Temporary, used for rom_ptr() lookups
  usize offset1, offset2, offset3, offset4;
  usize org1, org2, org3, org4;

  struct SMB_consts_boundedarray VRAM_AddrTable_Low;
  struct SMB_consts_boundedarray VRAM_AddrTable_High;
  struct SMB_consts_boundedarray DemoActionData;
  struct SMB_consts_boundedarray DemoTimingData;
  struct SMB_consts_boundedarray WarpZoneNumbers;

  struct SMB_consts_boundedarray HalfwayPageNybbles;
  struct SMB_consts_boundedarray StaircaseHeightData;
  struct SMB_consts_boundedarray StaircaseRowData;
  struct SMB_consts_boundedarray AreaDataOfsLoopback;

  struct SMB_consts_boundedarray WorldAddrOffsets;
  struct SMB_consts_boundedarray AreaAddrOffsets;
  struct SMB_consts_boundedarray EnemyAddrHOffsets;
  struct SMB_consts_boundedarray EnemyDataAddrLow;
  struct SMB_consts_boundedarray EnemyDataAddrHigh;
  struct SMB_consts_boundedarray EnemyDataAddrs;    // smb2j
  struct SMB_consts_boundedarray AreaDataHOffsets;
  struct SMB_consts_boundedarray AreaDataAddrLow;
  struct SMB_consts_boundedarray AreaDataAddrHigh;
  struct SMB_consts_boundedarray AreaDataAddrs;     // smb2j

  // smb2j worlds a-d
  struct SMB_consts_boundedarray WorldAddrOffsets_wAtoD;
  struct SMB_consts_boundedarray AreaAddrOffsets_wAtoD;
  struct SMB_consts_boundedarray EnemyAddrHOffsets_wAtoD;
  struct SMB_consts_boundedarray EnemyDataAddrs_wAtoD;
  struct SMB_consts_boundedarray AreaDataHOffsets_wAtoD;
  struct SMB_consts_boundedarray AreaDataAddrs_wAtoD;
  struct SMB_consts_boundedarray AtoDHalfwayPages;

  struct SMB_consts_boundedarray Hidden1UpCoinAmts;

  struct SMB_consts_boundedarray LoopCmdWorldNumber;
  struct SMB_consts_boundedarray LoopCmdPageNumber;
  struct SMB_consts_boundedarray LoopCmdYPosition;

  struct SMB_consts_boundedarray BowserIdentities;

  struct SMB_consts_boundedarray EnemyGraphicsTable;

  struct SMB_consts_boundedarray MusicHeaderData;
  struct SMB_consts_boundedarray MusicLengthLookupTbl;

  struct SMB_consts_boundedarray EndOfCastleMusicEnvData;
  struct SMB_consts_boundedarray AreaMusicEnvData;
  struct SMB_consts_boundedarray WaterEventMusEnvData;

  // comes from CHR ROM
  struct SMB_consts_boundedarray Smb1TitleScreenGfxData;


  // SMB2J only

  // VRAM addr ctrl memory
  struct SMB_consts_boundedarray_mutable ThankYouMessage;
  struct SMB_consts_boundedarray_mutable MenuCursorTemplate;
  struct SMB_consts_boundedarray_mutable TitleScreenGfxData;
  struct SMB_consts_boundedarray_mutable ThankYouMessageFinal;
  struct SMB_consts_boundedarray_mutable HurrahMsg;

  struct SMB_consts_boundedarray VRAM_AddrTable;

  struct SMB_consts_boundedarray MultiLoopCount;

  struct SMB_consts_boundedarray MenuCursorTiles;
  struct SMB_consts_boundedarray PlayerNameMario;
  struct SMB_consts_boundedarray PlayerNameLuigi;

  struct SMB_consts_boundedarray EndPlayerName_Mario;
  struct SMB_consts_boundedarray EndPlayerName_Luigi;
  struct SMB_consts_boundedarray ModTableData;
  struct SMB_consts_boundedarray MusicHeaderData_smb2jalt;
  struct SMB_consts_boundedarray VictoryMusEnvData;
  struct SMB_consts_boundedarray WaveformEntries;
  struct SMB_consts_boundedarray AltSound_MusicLengthLookupTbl;
};

// Actor kinds for SMB1 and SMB2J.
// Note: Enum values do not match original games.
enum SMB_actor_kind {
  A_GREEN_KOOPA,
  A_RED_KOOPA_GREENLIKE,        // red, but falls off ledges
  A_BUZZY_BEETLE,
  A_RED_KOOPA,
  A_GREEN_KOOPA_GLITCH,         // SMB1 only. stays in place
  A_PIRANHA_PLANT_UPSIDEDOWN,   // SMB2J only.
  A_HAMMER_BRO,
  A_GOOMBA,
  A_BLOOBER,
  A_BULLET_BILL,
  A_GREEN_PARATROOPA_INPLACE,   // flies in place (doesn't move)
  A_CHEEPCHEEP_GRAY,
  A_CHEEPCHEEP_RED,
  A_PODOBOO,
  A_PIRANHA_PLANT,
  A_GREEN_PARATROOPA,           // hops horizontally
  A_RED_PARATROOPA,             // flies vertically
  A_GREEN_PARATROOPA_HORIZONTAL,
  A_LAKITU,
  A_SPINY,
  A_UNK_0x13,                   // corrupted graphics
  A_FLYING_CHEEPCHEEP,
  A_BOWSER_FLAME,
  A_FIREWORKS,
  A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY,
  A_STOP_FRENZY,
  A_UNK_0x19,
  A_UNK_0x1A,
  A_FIREBAR_1,
  A_FIREBAR_2,
  A_FIREBAR_3,
  A_FIREBAR_4,
  A_FIREBAR_5,
  A_FIREBAR_6,
  A_FIREBAR_7,
  A_FIREBAR_8,
  A_UNK_0x23,
  A_LARGEPLATFORM_BALANCE,
  A_LARGEPLATFORM_Y_MOVING,
  A_LARGEPLATFORM_LIFT1,
  A_LARGEPLATFORM_LIFT2,
  A_LARGEPLATFORM_X_MOVING,
  A_LARGEPLATFORM_DROP,
  A_LARGEPLATFORM_RIGHT,
  A_SMALLPLATFORM_1,
  A_SMALLPLATFORM_2,
  A_BOWSER,
  A_POWERUP,
  A_VINE,
  A_FLAGPOLE,
  A_STARFLAG,
  A_JUMPSPRING,
  A_BULLET_BILL_CANNON,
  A_WARPZONE,
  A_RETAINER,
  A_UNK_0x36,

  A_INVALID
};


enum SMB_playerstate {
  PLAYERSTATE_ONGROUND,
  PLAYERSTATE_JUMPINGORSWIMMING,
  PLAYERSTATE_FALLING,
  PLAYERSTATE_CLIMBING,
};

enum SMB_playerstatus {
  PLAYERSTATUS_SMALL,
  PLAYERSTATUS_BIG,
  PLAYERSTATUS_FIREFLOWER,
};

enum SMB_powerup {
  POWERUP_MUSHROOM,
  POWERUP_FIREFLOWER,
  POWERUP_STAR,
  POWERUP_1UP,
  POWERUP_POISONSHROOM,   // SMB2J only
};

enum SMB_block_state {
  BLOCK_STATE_NONE = 0x00,
  BLOCK_STATE_BUMPED_2 = 0x01,
  BLOCK_STATE_SHATTERED_2 = 0x02,
  BLOCK_STATE_BUMPED_1 = 0x11,
  BLOCK_STATE_SHATTERED_1 = 0x12,
};


// Metatile kinds for SMB1 and SMB2J.
// Note: Enum values do not match original games.
enum SMB_metatile {
  MT_INVALID,               // If the serialized metatile is less than value 0xC0. This is used by glitches.
  MT_INVALID_AFTER_0xC0,    // If the serialized metatile is value 0xC0 or greater. This is used by glitches.

  MT_0,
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

  MT_PIPE_VERT_WARP_TL,
  MT_PIPE_VERT_WARP_TR,
  MT_PIPE_VERT_DECO_TL,
  MT_PIPE_VERT_DECO_TR,
  MT_PIPE_VERT_UNDER_L,
  MT_PIPE_VERT_UNDER_R,

  MT_TREELEDGE_L,
  MT_TREELEDGE_M,
  MT_TREELEDGE_R,

  MT_PIPE_SIDEWAYS_TL,
  MT_PIPE_SIDEWAYS_MIDDLE_T,

  MT_PIPE_CONNECTED_T,   // top of connnected pipe (as found at the beginning of 1-2 before Mario goes to underground)
  MT_PIPE_SIDEWAYS_BL,
  MT_PIPE_SIDEWAYS_MIDDLE_B,
  MT_PIPE_CONNECTED_B,

  MT_CORAL,

  MT_SPECIAL_BLOCKHIT,

  MT_FLAGPOLE_T,
  MT_FLAGPOLE_M,

  MT_SPECIAL_VINE,

  MT_ROPE_VERT,               // |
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

  // MT_BRICK_2 has a white outline on the top
  MT_BRICK_2,
  MT_BRICK,
  MT_BRICK_UNUSED,

  MT_STONE,

  MT_BRICK_2_POWERUP,
  MT_BRICK_2_VINE,
  MT_BRICK_2_STAR,
  MT_BRICK_2_COINS,
  MT_BRICK_2_1UP,
  MT_BRICK_2_POISONSHROOM,    // SMB2J only

  MT_BRICK_POWERUP,
  MT_BRICK_VINE,
  MT_BRICK_STAR,
  MT_BRICK_COINS,
  MT_BRICK_1UP,
  MT_BRICK_POISONSHROOM,      // SMB2J only

  MT_HIDDEN_1COIN,
  MT_HIDDEN_1UP,
  MT_HIDDEN_POISONSHROOM,     // SMB2J only
  MT_HIDDEN_POWERUP,          // SMB2J only

  MT_STAIR_BLOCK,

  MT_CASTLE_INSIDE_WALL,
  MT_BRIDGE_BLOCK,

  MT_BULLETBILL_CANNON_T,
  MT_BULLETBILL_CANNON_BODY,
  MT_BULLETBILL_CANNON_B,

  MT_JUMPSPRING_T,
  MT_JUMPSPRING_B,

  MT_UNDERWATER_GROUND,

  MT_unk18,

  MT_WATERPIPE_T,
  MT_WATERPIPE_B,
  MT_FLAGBALL,    // Not used. Might be a residual metatile

  MT_CLOUD_TL,
  MT_CLOUD_TM,
  MT_CLOUD_TR,
  MT_CLOUD_BL,
  MT_CLOUD_BM,
  MT_CLOUD_BR,

  MT_WATER_TOP,
  MT_WATER_BLANK,

  MT_CLOUD_BLOCK,
  MT_BOWSERBRIDGE_BLOCK,

  MT_QUESTIONBLOCK_COIN,

  MT_QUESTIONBLOCK_POWERUP,
  MT_QUESTIONBLOCK_POISONSHROOM,  // SMB2J only

  MT_COIN,
  MT_COIN_UNDERWATER,
  MT_BLOCK_EMPTY,   // appears as a used coin block
  MT_AXE,

  MT_MUSHROOMLEDGE_L,             // SMB1 only
  MT_MUSHROOMLEDGE_M,             // SMB1 only
  MT_MUSHROOMLEDGE_R,             // SMB1 only
  MT_MUSHROOMLEDGE_STEM_T,        // SMB1 only
  MT_MUSHROOMLEDGE_STEM_UNDER,    // SMB1 only

  MT_CLOUDLEDGE_L,                // SMB2J only
  MT_CLOUDLEDGE_M,                // SMB2J only
  MT_CLOUDLEDGE_R,                // SMB2J only
};

// Tilesprite kinds for SMB1 and SMB2J.
// Note: Enum values do not match original games.
enum SMB_tilesprite {
  STILE_PLAYER__0x00,
  STILE_PLAYER__0x01,
  STILE_PLAYER__0x02,
  STILE_PLAYER__0x03,
  STILE_PLAYER__0x04,
  STILE_PLAYER__0x05,
  STILE_PLAYER__0x06,
  STILE_PLAYER__0x07,
  STILE_PLAYER__0x08,
  STILE_PLAYER__0x09,
  STILE_PLAYER__0x0a,
  STILE_PLAYER__0x0b,
  STILE_PLAYER__0x0c,
  STILE_PLAYER__0x0d,
  STILE_PLAYER__0x0e,
  STILE_PLAYER__0x0f,
  STILE_PLAYER__0x10,
  STILE_PLAYER__0x11,
  STILE_PLAYER__0x12,
  STILE_PLAYER__0x13,
  STILE_PLAYER__0x14,
  STILE_PLAYER__0x15,
  STILE_PLAYER__0x16,
  STILE_PLAYER__0x17,
  STILE_PLAYER__0x18,
  STILE_PLAYER__0x19,
  STILE_PLAYER__0x1a,
  STILE_PLAYER__0x1b,
  STILE_PLAYER__0x1c,
  STILE_PLAYER__0x1d,
  STILE_PLAYER__0x1e,
  STILE_PLAYER__0x1f,
  STILE_PLAYER__0x20,
  STILE_PLAYER__0x21,
  STILE_PLAYER__0x22,
  STILE_PLAYER__0x23,
  STILE_PLAYER__0x24,
  STILE_PLAYER__0x25,
  STILE_PLAYER__0x26,
  STILE_PLAYER__0x27,
  STILE_PLAYER__0x28,
  STILE_PLAYER__0x29,
  STILE_PLAYER__0x2a,
  STILE_PLAYER__0x2b,
  STILE_PLAYER__0x2c,
  STILE_PLAYER__0x2d,
  STILE_PLAYER__0x2e,
  STILE_PLAYER__0x2f,
  STILE_PLAYER__0x30,
  STILE_PLAYER__0x31,
  STILE_PLAYER__0x32,
  STILE_PLAYER__0x33,
  STILE_PLAYER__0x34,
  STILE_PLAYER__0x35,
  STILE_PLAYER__0x36,
  STILE_PLAYER__0x37,
  STILE_PLAYER__0x38,
  STILE_PLAYER__0x39,
  STILE_PLAYER__0x3a,
  STILE_PLAYER__0x3b,
  STILE_PLAYER__0x3c,
  STILE_PLAYER__0x3d,
  STILE_PLAYER__0x3e,
  STILE_PLAYER__0x3f,
  STILE_PLAYER__0x40,
  STILE_PLAYER__0x41,
  STILE_PLAYER__0x42,
  STILE_PLAYER__0x43,
  STILE_PLAYER__0x44,
  STILE_PLAYER__0x45,
  STILE_PLAYER__0x46,
  STILE_PLAYER__0x47,
  STILE_PLAYER__0x48,
  STILE_PLAYER__0x49,
  STILE_PLAYER__0x4a,
  STILE_PLAYER__0x4b,
  STILE_PLAYER__0x4c,
  STILE_PLAYER__0x4d,
  STILE_PLAYER__0x4e,
  STILE_PLAYER__0x4f,

  STILE_SCORE_00,

  STILE_BOWSER_FLAME_0,
  STILE_BOWSER_FLAME_1,
  STILE_BOWSER_FLAME_2,

  STILE_FLAG_TL,
  STILE_FLAG_TR,
  STILE_FLAG_BL,
  STILE_FLAG_BR,

  STILE_PLAYER__0x58,
  STILE_PLAYER__0x59,
  STILE_PLAYER__0x5a,

  STILE_PLATFORM,

  STILE_PLAYER__0x5c,
  STILE_PLAYER__0x5d,
  STILE_PLAYER__0x5e,
  STILE_PLAYER__0x5f,

  STILE_JUMPING_COIN_0,
  STILE_JUMPING_COIN_1,
  STILE_JUMPING_COIN_2,
  STILE_JUMPING_COIN_3,

  STILE_FIREBALL_0,
  STILE_FIREBALL_1,

  STILE_EXPLOSION_2,
  STILE_EXPLOSION_1,
  STILE_EXPLOSION_0,

  STILE_KOOPA_0,
  STILE_KOOPA_1,
  STILE_KOOPA_2,
  STILE_KOOPA_3,
  STILE_KOOPA_4,
  STILE_KOOPA_5,
  STILE_KOOPA_6,
  STILE_GOOMBA_0,
  STILE_GOOMBA_1,
  STILE_GOOMBA_2,
  STILE_GOOMBA_3,

  STILE_BUBBLE,
  STILE_BALL,

  STILE_MUSHROOM_TL,
  STILE_MUSHROOM_TR,
  STILE_MUSHROOM_BL,
  STILE_MUSHROOM_BR,

  STILE_PRINCESS_0,
  STILE_PRINCESS_1,

  STILE_PRINCESS_OR_DOOR_0,
  STILE_PRINCESS_OR_DOOR_1,
  STILE_PRINCESS_OR_DOOR_2,
  STILE_PRINCESS_OR_DOOR_3,

  STILE_LEAF_0,
  STILE_LEAF_1,

  STILE_UNK_0x7c,
  STILE_UNK_0x7d,

  STILE_FLAGPOLE_FLAG_TRIANGLE,
  STILE_FLAGPOLE_FLAG_SKULL,

  STILE_HAMMER_HEAD,
  STILE_HAMMER_HANDLE,
  STILE_HAMMER_HEAD_ROTATED,
  STILE_HAMMER_HANDLE_ROTATED,

  STILE_BRICK_CHUNK,
  STILE_BRICK_T,
  STILE_BRICK,

  STILE_BLOCK_EMPTY,

  STILE_UNK_0x88,
  STILE_UNK_0x89,
  STILE_UNK_0x8a,
  STILE_UNK_0x8b,
  STILE_UNK_0x8c,

  STILE_STAR_T,

  STILE_SPINY_EGG_0,
  STILE_SPINY_EGG_1,

  STILE_PLAYER__0x90,
  STILE_PLAYER__0x91,
  STILE_PLAYER__0x92,
  STILE_PLAYER__0x93,

  STILE_SPINY_EGG_2,
  STILE_SPINY_EGG_3,

  STILE_SPINY_0,
  STILE_SPINY_1,
  STILE_SPINY_2,
  STILE_SPINY_3,
  STILE_SPINY_4,
  STILE_SPINY_5,
  STILE_SPINY_6,
  STILE_SPINY_7,

  STILE_PLAYER__0x9e,
  STILE_PLAYER__0x9f,

  STILE_UNK_0xa0,
  STILE_UNK_0xa1,
  STILE_UNK_0xa2,
  STILE_UNK_0xa3,
  STILE_UNK_0xa4,
  STILE_UNK_0xa5,
  STILE_UNK_0xa6,
  STILE_UNK_0xa7,
  STILE_UNK_0xa8,
  STILE_UNK_0xa9,
  STILE_UNK_0xaa,
  STILE_UNK_0xab,
  STILE_UNK_0xac,
  STILE_UNK_0xad,
  STILE_UNK_0xae,
  STILE_UNK_0xaf,
  STILE_UNK_0xb0,
  STILE_UNK_0xb1,
  STILE_UNK_0xb2,
  STILE_UNK_0xb3,
  STILE_UNK_0xb4,
  STILE_UNK_0xb5,
  STILE_UNK_0xb6,
  STILE_UNK_0xb7,
  STILE_UNK_0xb8,
  STILE_UNK_0xb9,
  STILE_UNK_0xba,
  STILE_UNK_0xbb,
  STILE_UNK_0xbc,
  STILE_UNK_0xbd,
  STILE_UNK_0xbe,
  STILE_UNK_0xbf,
  STILE_UNK_0xc0,
  STILE_UNK_0xc1,
  STILE_UNK_0xc2,
  STILE_UNK_0xc3,
  STILE_UNK_0xc4,
  STILE_UNK_0xc5,
  STILE_UNK_0xc6,
  STILE_UNK_0xc7,
  STILE_UNK_0xc8,
  STILE_UNK_0xc9,
  STILE_UNK_0xca,
  STILE_UNK_0xcb,
  STILE_UNK_0xcc,
  STILE_UNK_0xcd,
  STILE_UNK_0xce,
  STILE_UNK_0xcf,
  STILE_UNK_0xd0,
  STILE_UNK_0xd1,
  STILE_UNK_0xd2,
  STILE_UNK_0xd3,
  STILE_UNK_0xd4,
  STILE_UNK_0xd5,

  STILE_FIREFLOWER_T,
  STILE_UNK_0xd7,

  STILE_PRINCESS_2,
  STILE_FIREFLOWER_B,
  STILE_PRINCESS_3,
  STILE_PRINCESS_4,

  STILE_UNK_0xdc,
  STILE_UNK_0xdd,
  STILE_UNK_0xde,
  STILE_UNK_0xdf,

  STILE_VINE_T,
  STILE_VINE,

  STILE_UNK_0xe2,
  STILE_UNK_0xe3,

  STILE_STAR_B,

  STILE_UNK_0xe5,
  STILE_UNK_0xe6,
  STILE_UNK_0xe7,
  STILE_UNK_0xe8,
  STILE_UNK_0xe9,
  STILE_UNK_0xea,
  STILE_UNK_0xeb,
  STILE_UNK_0xec,
  STILE_UNK_0xed,
  STILE_UNK_0xee,
  STILE_UNK_0xef,
  STILE_UNK_0xf0,
  STILE_UNK_0xf1,
  STILE_UNK_0xf2,
  STILE_UNK_0xf3,
  STILE_UNK_0xf4,
  STILE_UNK_0xf5,

  STILE_SCORE_10,
  STILE_SCORE_20,
  STILE_SCORE_40,
  STILE_SCORE_50,
  STILE_SCORE_80,
  STILE_SCORE_0,

  STILE_BLANK,

  STILE_SCORE_1UP_0,
  STILE_SCORE_1UP_1,

  STILE_SPRITE0TEST
};


enum SMB_gameroutine {
  GR_INIT,
  GR_VINEAUTOCLIMB,
  GR_SIDEEXITPIPEENTRY,
  GR_VERTICALPIPEENTRY,
  GR_FLAGPOLESLIDE,
  GR_ENDLEVEL,
  GR_LOSELIFE,
  GR_ENTRANCE,
  GR_CONTROL,
  GR_CHANGESIZE,
  GR_INJURYBLINK,
  GR_DEATH,
  GR_FIREFLOWER,
};

enum SMB_sound_sq1 {
  SOUND_SQ1_JUMP_SMALL      = 0x80,
  SOUND_SQ1_FLAGPOLE        = 0x40,
  SOUND_SQ1_FIREBALL        = 0x20,
  SOUND_SQ1_PIPE_OR_INJURY  = 0x10,
  SOUND_SQ1_KICK            = 0x08,
  SOUND_SQ1_SWIM_OR_SQUISH  = 0x04,
  SOUND_SQ1_BUMP            = 0x02,
  SOUND_SQ1_JUMP_BIG        = 0x01,
  SOUND_SQ1_NONE            = 0
};

enum SMB_sound_sq2 {
  SOUND_SQ2_BOWSERFALL      = 0x80,
  SOUND_SQ2_1UP             = 0x40,
  SOUND_SQ2_POWERUP_GRAB    = 0x20,
  SOUND_SQ2_TIMER_TICK      = 0x10,
  SOUND_SQ2_KABOOM          = 0x08,
  SOUND_SQ2_VINE            = 0x04,
  SOUND_SQ2_POWERUP_BLOCK   = 0x02,
  SOUND_SQ2_COIN            = 0x01,
  SOUND_SQ2_NONE            = 0
};

enum SMB_sound_noise {
  SOUND_NOISE_SKID           = 0x80,   // SMB2J only
  SOUND_NOISE_WIND           = 0x04,   // SMB2J only
  SOUND_NOISE_BOWSERFLAME    = 0x02,
  SOUND_NOISE_BRICKSHATTER   = 0x01,
  SOUND_NOISE_NONE           = 0
};

enum SMB_musicevent {
  MUSIC_EVENT_STOP           = 0x80,
  MUSIC_EVENT_TIMERUNNINGOUT = 0x40,
  MUSIC_EVENT_LEVELEND       = 0x20,
  MUSIC_EVENT_BOWSERVICTORY  = 0x08,
  MUSIC_EVENT_PRINCESS       = 0x04,
  MUSIC_EVENT_GAMEOVER       = 0x02,
  MUSIC_EVENT_DEATH          = 0x01,
  MUSIC_EVENT_NONE           = 0
};

enum SMB_musicarea {
  MUSIC_AREA_SILENCE     = 0x80,
  MUSIC_AREA_STAR        = 0x40,
  MUSIC_AREA_PIPEINTRO   = 0x20,
  MUSIC_AREA_CLOUD       = 0x10,
  MUSIC_AREA_CASTLE      = 0x08,
  MUSIC_AREA_UNDERGROUND = 0x04,
  MUSIC_AREA_WATER       = 0x02,
  MUSIC_AREA_GROUND      = 0x01,
  MUSIC_AREA_NONE        = 0
};

#define MUSIC_AREA_SMB2JENDING MUSIC_AREA_GROUND

enum SMB_starflagtask {
  STARFLAGTASK_INIT,
  STARFLAGTASK_GETFIREWORKSCOUNT,
  STARFLAGTASK_POINTS,
  STARFLAGTASK_RAISEFLAG,
  STARFLAGTASK_WAIT,
  STARFLAGTASK_NEXTLEVEL
};

enum SMB_areatype {
  AREA_WATER,
  AREA_GROUND,
  AREA_UNDERGROUND,
  AREA_CASTLE
};

enum SMB_opermode {
  OM_TITLESCREEN,
  OM_GAME,
  OM_VICTORY,
  OM_GAMEOVER,
};

// Note: Enum values do not match original games.
enum SMB_opermodetask {
  OMT_TITLESCREEN_INIT,
  OMT_TITLESCREEN_SR,
  OMT_TITLESCREEN_GAMESETUP,
  OMT_TITLESCREEN_MENU,
  OMT_TITLESCREEN_DISKINIT,   // SMB2J only. would come directly before OMT_TITLESCREEN_INIT
  OMT_TITLESCREEN_LOADAREAS,  // SMB2J only. would come directly after OMT_TITLESCREEN_MENU

  OMT_GAME_INIT,
  OMT_GAME_SR,
  OMT_GAME_GAMESETUP,
  OMT_GAME_CORE,
  OMT_GAME_LOADAREAS,         // SMB2J only. would come directly before OMT_GAME_INIT

  OMT_VICTORY_BRIDGECOLLAPSE,
  OMT_VICTORY_SETUP,
  OMT_VICTORY_PLAYERWALK,
  OMT_VICTORY_MESSAGES,
  OMT_VICTORY_END,
  OMT_VICTORY_POINTS,         // SMB2J only. would come directly after OMT_VICTORY_MESSAGES

  // SMB2J World 8 ending
  OMT_VICTORY_SMB2J_INIT,
  OMT_VICTORY_SMB2J_ATDOOR,
  OMT_VICTORY_SMB2J_LOAD,
  OMT_VICTORY_SMB2J_SR,
  OMT_VICTORY_SMB2J_MESSAGES,
  OMT_VICTORY_SMB2J_POINTS,
  OMT_VICTORY_SMB2J_1UPS,
  OMT_VICTORY_SMB2J_FADETOBLUE,
  OMT_VICTORY_SMB2J_ERASELIVES,
  OMT_VICTORY_SMB2J_TOADS,
  OMT_VICTORY_SMB2J_END,

  OMT_GAMEOVER_INIT,
  OMT_GAMEOVER_SR,
  OMT_GAMEOVER_END,
};

// Note: Enum values do not match original games.
enum SMB_screenroutinetask {
  SRT_INIT,
  SRT_SETUPINTERMEDIATE,
  SRT_STATUSBARTOP,
  SRT_STATUSBARBOTTOM,
  SRT_TIMEUP,
  SRT_HIDESPRITES1,
  SRT_INTERMEDIATE,
  SRT_HIDESPRITES2,
  SRT_AREACOLUMN,
  SRT_AREAPALETTE,
  SRT_BGPALETTE,
  SRT_ALTPALETTE,
  SRT_TITLESCREEN,
  SRT_MUSHROOMICON,
  SRT_TOPSCORE,

  SRT_WORLD9MESSAGES,   // SMB2J only. would come directly after SRT_INTERMEDIATE

  // SMB2J World 8 ending
  SRT_SMB2J_SCREENPALETTE,
  SRT_SMB2J_STATUSBARTOP,
  SRT_SMB2J_STATUSBARBOTTOM,
  SRT_SMB2J_FINALROOM,
  SRT_SMB2J_AREAPALETTE,
  SRT_SMB2J_BGPALETTE,
  SRT_SMB2J_PRINCESS,
};

enum SMB_vram_addrctrl {
  ADDRCTRL_VRAM_BUFFER1 = 0,
  ADDRCTRL_WATERPALETTEDATA,
  ADDRCTRL_GROUNDPALETTEDATA,
  ADDRCTRL_UNDERGROUNDPALETTEDATA,
  ADDRCTRL_CASTLEPALETTEDATA,
  ADDRCTRL_TITLESCREENGFXDATA,

  ADDRCTRL_VRAM_BUFFER2,
  ADDRCTRL_VRAM_BUFFER2_unused,

  ADDRCTRL_BOWSERPALETTEDATA,
  ADDRCTRL_DAYSNOWPALETTEDATA,
  ADDRCTRL_NIGHTSNOWPALETTEDATA,
  ADDRCTRL_MUSHROOMPALETTEDATA,

  ADDRCTRL_SMB1_THANKYOUMARIO = 12,
  ADDRCTRL_SMB1_THANKYOULUIGI,
  ADDRCTRL_SMB1_BUTOURPRINCESSISINANOTHERCASTLE,
  ADDRCTRL_SMB1_YOURQUESTISOVER,
  ADDRCTRL_SMB1_WEPRESENTYOUANEWQUEST,
  ADDRCTRL_SMB1_PUSHBUTTONB,
  ADDRCTRL_SMB1_TOSELECTAWORLD,

  ADDRCTRL_SMB2J_THANKYOUMESSAGE = 12,
  ADDRCTRL_SMB2J_BUTOURPRINCESSISINANOTHERCASTLE,
  ADDRCTRL_SMB2J_UNUSEDATTRIBDATA,

  ADDRCTRL_SMB2J_FINALROOMPALETTE,
  ADDRCTRL_SMB2J_THANKYOUMESSAGEFINAL,
  ADDRCTRL_SMB2J_PEACEISPAVED,
  ADDRCTRL_SMB2J_WITHKINGDOMSAVED,
  ADDRCTRL_SMB2J_HURRAH,
  ADDRCTRL_SMB2J_OURONLYHERO,
  ADDRCTRL_SMB2J_THISENDSYOURTRIP,
  ADDRCTRL_SMB2J_OFALONGFRIENDSHIP,
  ADDRCTRL_SMB2J_POINTSADDED,
  ADDRCTRL_SMB2J_FOREACHPLAYERLEFT,

  ADDRCTRL_SMB2J_DISKERRORMAIN,     // note: unused in this port
  ADDRCTRL_SMB2J_DISKSCREENPALETTE,
  ADDRCTRL_SMB2J_PRINCESSPEACHSROOM,

  ADDRCTRL_SMB2J_MENUCURSORTEMPLATE,

  ADDRCTRL_SMB2J_FANTASYWORLD9,
  ADDRCTRL_SMB2J_SUPERPLAYER,
};


enum SMB_areaobject_kind {
  AO_VERTICALPIPE,
  AO_LEDGE_OR_CANNON,
  AO_ROWOFBRICKS,
  AO_ROWOFSOLIDBLOCKS,
  AO_ROWOFCOINS,
  AO_COLUMNOFBRICKS,
  AO_COLUMNOFSOLIDBLOCKS,
  AO_VERTICALPIPE_DECORATIVE,
  AO_HOLE,
  AO_PULLEYROPE,
  AO_BRIDGE_HIGH,
  AO_BRIDGE_MIDDLE,
  AO_BRIDGE_LOW,
  AO_HOLE_WATER,
  AO_QUESTIONBLOCKROW_HIGH,
  AO_QUESTIONBLOCKROW_LOW,
  AO_ENDLESSROPE,
  AO_BALANCEPLATROPE,
  AO_CASTLEOBJECT,
  AO_STAIRCASEOBJECT,
  AO_EXITPIPE,
  AO_FLAGBALLS,
  AO_QB_POWERUP,
  AO_QB_1COIN,
  AO_QB_HIDDENCOIN,
  AO_QB_HIDDEN1UP,
  AO_BRICK_POWERUP,
  AO_BRICK_VINE,
  AO_BRICK_STAR,
  AO_BRICK_COINS,
  AO_BRICK_1UP,
  AO_WATERPIPE,
  AO_EMPTYBLOCK,
  AO_JUMPSPRING,
  AO_INTROPIPE,
  AO_FLAGPOLEOBJECT,
  AO_BRIDGEAXE,
  AO_BRIDGECHAIN,
  AO_BRIDGEBLOCK,
  AO_SCROLLLOCK_WARP,
  AO_SCROLLLOCK,
  AO_FLYING_CHEEPCHEEPS,
  AO_BULLETBILLS_OR_CHEEPCHEEPS,
  AO_STOPFRENZY,
  AO_LOOP,
  AO_ALTERAREAATTRIBUTES,
  AO_ALTERAREAATTRIBUTES_GLITCH,

  AO_GOTOPAGE,
  AO_GOTOPAGE_GLITCH,

  // SMB2J only
  AO_UPSIDEDOWNPIPE_HIGH,
  AO_UPSIDEDOWNPIPE_LOW,
  AO_QB_POISONSHROOM,
  AO_QB_HIDDENPOISONSHROOM,
  AO_QB_HIDDENPOWERUP,
  AO_BRICK_POISONSHROOM,
  AO_WINDON,
  AO_WINDOFF,

  AO_INVALID
};

static inline const char * SMB_areaobject_kind_to_str(const enum SMB_areaobject_kind kind) {
#define TOSTR(kind) case kind: return #kind;

  switch (kind) {
  TOSTR(AO_VERTICALPIPE)
  TOSTR(AO_LEDGE_OR_CANNON)
  TOSTR(AO_ROWOFBRICKS)
  TOSTR(AO_ROWOFSOLIDBLOCKS)
  TOSTR(AO_ROWOFCOINS)
  TOSTR(AO_COLUMNOFBRICKS)
  TOSTR(AO_COLUMNOFSOLIDBLOCKS)
  TOSTR(AO_VERTICALPIPE_DECORATIVE)
  TOSTR(AO_HOLE)
  TOSTR(AO_PULLEYROPE)
  TOSTR(AO_BRIDGE_HIGH)
  TOSTR(AO_BRIDGE_MIDDLE)
  TOSTR(AO_BRIDGE_LOW)
  TOSTR(AO_HOLE_WATER)
  TOSTR(AO_QUESTIONBLOCKROW_HIGH)
  TOSTR(AO_QUESTIONBLOCKROW_LOW)
  TOSTR(AO_ENDLESSROPE)
  TOSTR(AO_BALANCEPLATROPE)
  TOSTR(AO_CASTLEOBJECT)
  TOSTR(AO_STAIRCASEOBJECT)
  TOSTR(AO_EXITPIPE)
  TOSTR(AO_FLAGBALLS)
  TOSTR(AO_QB_POWERUP)
  TOSTR(AO_QB_1COIN)
  TOSTR(AO_QB_HIDDENCOIN)
  TOSTR(AO_QB_HIDDEN1UP)
  TOSTR(AO_BRICK_POWERUP)
  TOSTR(AO_BRICK_VINE)
  TOSTR(AO_BRICK_STAR)
  TOSTR(AO_BRICK_COINS)
  TOSTR(AO_BRICK_1UP)
  TOSTR(AO_WATERPIPE)
  TOSTR(AO_EMPTYBLOCK)
  TOSTR(AO_JUMPSPRING)
  TOSTR(AO_INTROPIPE)
  TOSTR(AO_FLAGPOLEOBJECT)
  TOSTR(AO_BRIDGEAXE)
  TOSTR(AO_BRIDGECHAIN)
  TOSTR(AO_BRIDGEBLOCK)
  TOSTR(AO_SCROLLLOCK_WARP)
  TOSTR(AO_SCROLLLOCK)
  TOSTR(AO_FLYING_CHEEPCHEEPS)
  TOSTR(AO_BULLETBILLS_OR_CHEEPCHEEPS)
  TOSTR(AO_STOPFRENZY)
  TOSTR(AO_LOOP)
  TOSTR(AO_ALTERAREAATTRIBUTES)
  TOSTR(AO_ALTERAREAATTRIBUTES_GLITCH)

  TOSTR(AO_GOTOPAGE)
  TOSTR(AO_GOTOPAGE_GLITCH)

  TOSTR(AO_UPSIDEDOWNPIPE_HIGH)
  TOSTR(AO_UPSIDEDOWNPIPE_LOW)
  TOSTR(AO_QB_POISONSHROOM)
  TOSTR(AO_QB_HIDDENPOISONSHROOM)
  TOSTR(AO_QB_HIDDENPOWERUP)
  TOSTR(AO_BRICK_POISONSHROOM)
  TOSTR(AO_WINDON)
  TOSTR(AO_WINDOFF)

  TOSTR(AO_INVALID)
  }

#undef TOSTR
}

struct SMB_areaobject_verticalpipe {
  u8 length;
  bool decorative;
};

struct SMB_areaobject_alterarea {
  bool change_terrain;
  u8 terrain_ctrl;
  u8 background_scenery;
  u8 foreground_scenery;
  u8 background_color_ctrl;
};

struct SMB_areaobject {
  enum SMB_areaobject_kind kind;

  u16 mt_x;
  u16 mt_y;

  // A tagged union
  union {
    u8 length;
    struct SMB_areaobject_verticalpipe verticalpipe;
    struct SMB_areaobject_alterarea alterarea;
  };
};

enum SMB_area_actorobject_kind {
  AOA_ACTOR,
  AOA_JUMP,
  AOA_GOTOPAGE,   // Outside of parsing, this is used to handle likely unintentional behavior in the actor loop code
};

struct SMB_area_actorobject {
  enum SMB_area_actorobject_kind kind;

  u16 x;
  u16 y;

  union {
    struct {
      enum SMB_actor_kind actor_kind;
      bool hardmode;
      u8 num_actors;
      u16 group_y;
    };

    struct {
      u8 world_number;
      u8 entrance_page;
      u8 area_pointer;
    };

    struct {
      u8 pageloc;
    };
  };
};

struct SMB_area {
  // Old fields

  u8 area_type;
  u8 area_loffset;
  bool intermission;
  const u8 *area_data;
  const u8 *actor_data;

  // New fields

  u8 timer;
  u8 player_entrance_ctrl;
  u8 background_scenery;
  u8 foreground_scenery;
  u8 background_color_ctrl;
  u8 style;
  bool cloud_type_override;
  u8 terrain_ctrl;

  usize num_objects;
  struct SMB_areaobject *objects;

  usize num_actorobjects;
  struct SMB_area_actorobject *actorobjects;
};


// SMB2J file identifiers

#define SMB2J_FILE_SAVE 0
#define SMB2J_FILE_MAIN 1
#define SMB2J_FILE_DATA2 2
#define SMB2J_FILE_DATA3 3
#define SMB2J_FILE_DATA4 4
#define SMB2J_FILE_CHAR1 5
#define SMB2J_FILE_CHAR2 6




#endif
