#include "base.h"
#include "ctx.h"
#include "types.h"
#include "vars.h"
#include "util.h"
#include "vars_redefs.h"

// From BoundingBoxCore
static const struct SMB_boundingbox BBOX_LOOKUP[12] = {
  { 2, 8, 14, 32 },
  { 3, 20, 13, 32 },
  { 2, 20, 14, 32 },
  { 2, 9, 14, 21 },
  { 0, 0, 24, 6 },
  { 0, 0, 32, 13 },
  { 0, 0, 48, 13 },
  { 0, 0, 8, 8 },
  { 6, 4, 10, 8 },
#ifdef SMB1_MODE
  { 3, 14, 13, 20 },
#endif
#ifdef SMB2J_MODE
  { 3, 14, 13, 22 },
#endif
  { 0, 2, 16, 21 },
  { 4, 4, 12, 28 },
};

// combines BoundingBoxCore and CheckRightScreenBBox
static void set_entity_boundingbox_helper(
    struct SMB_boundingbox *bbox,
    u16 x, u16 y,
    const struct SMB_boundingbox *bbox_offset,
    u16 x_quirk
) {
  bbox->tl_x = bbox_offset->tl_x + x - ScreenLeft;
  bbox->tl_y = bbox_offset->tl_y + y;
  bbox->br_x = bbox_offset->br_x + x - ScreenLeft;
  bbox->br_y = bbox_offset->br_y + y;

  // The code below clips the bounding box to the screen.
  // It's exactly how the original does it.

  // x_quirk = x, except for Misc entities

  const bool entity_on_right_side = x_quirk >= (u16)(ScreenLeft + 0x80);

  if (entity_on_right_side) {
    if (bbox->br_x < 0x80 && bbox->tl_x < 0x80) {
      bbox->tl_x = 0xff;
    }
    if (bbox->br_x < 0x80) {
      bbox->br_x = 0xff;
    }
  } else {
    if (bbox->tl_x >= 0xa0 && bbox->br_x >= 0x80) {
      bbox->br_x = 0;
    }
    if (bbox->tl_x >= 0xa0) {
      bbox->tl_x = 0;
    }
  }
}

static void set_player_boundingbox() {
  const u16 x = Player_X;
  const u16 y = Player_Y;

  expect(Player_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Player_Rel_YPos == (y & 0xff));

  // Inlined: BoundingBoxCore
  const u8 ctrl = Player_BoundBoxCtrl;

  const struct SMB_boundingbox *bbox_offset = &BBOX_LOOKUP[ctrl];
  struct SMB_boundingbox *bbox = &Player_BoundingBox;
  bbox->tl_x = bbox_offset->tl_x + x - ScreenLeft;
  bbox->tl_y = bbox_offset->tl_y + y;
  bbox->br_x = bbox_offset->br_x + x - ScreenLeft;
  bbox->br_y = bbox_offset->br_y + y;
}


// Returns true if the two bounding boxes overlap.
static bool boundingbox_overlaps(const struct SMB_boundingbox *a, const struct SMB_boundingbox *b) {
  // Matches the exact logic of the original's SprObjectCollisionCore.
  // The bounding boxes exist in a wraparound space (modulo 256), so boxes that wraparound the edges can overlap.
  // The X and Y axis both use the same logic.

  /*
  If A and B are within the screen:
      *------
      |    A|
      |   *------
      |___|_|  B|
          |     |
          |_____|

  If A is not within the screen (wraps-around):
  ----          *---
    A|          |A
   *------      |
  _|_|  B|      |___
   |     |
   |_____|
  */

  // This is _almost_ symmetrical, but not quite!

  const u8 a_tl_x = a->tl_x; const u8 a_tl_y = a->tl_y; const u8 a_br_x = a->br_x; const u8 a_br_y = a->br_y;
  const u8 b_tl_x = b->tl_x; const u8 b_tl_y = b->tl_y; const u8 b_br_x = b->br_x; const u8 b_br_y = b->br_y;

  const bool a_x_within = a_tl_x <= a_br_x;
  const bool b_x_within = b_tl_x <= b_br_x;

  const bool cx1 = a_tl_x <= b_tl_x || a_tl_x <= b_br_x || (!a_x_within && (a_br_x >= b_tl_x || !b_x_within));
  const bool cx2 = b_tl_x <= a_tl_x || b_tl_x <= a_br_x || (!b_x_within && (b_br_x >= a_tl_x));
  const bool cx = cx1 && cx2;

  const bool a_y_within = a_tl_y <= a_br_y;
  const bool b_y_within = b_tl_y <= b_br_y;

  const bool cy1 = a_tl_y <= b_tl_y || a_tl_y <= b_br_y || (!a_y_within && (a_br_y >= b_tl_y || !b_y_within));
  const bool cy2 = b_tl_y <= a_tl_y || b_tl_y <= a_br_y || (!b_y_within && (b_br_y >= a_tl_y));
  const bool cy = cy1 && cy2;

  return cx && cy;
}


static void add_gravity_helper(
    u16 *y, u8 *y_frac, i8 *speed, i8 *speed_frac,
    const bool do_subtract,
    const u8 add_by, const u8 sub_by, const i8 q
) {
  expect(q >= 0);

  add_16_8_frac(y, y_frac,
                *speed, *speed_frac);

  i16 v = LOAD_i16(*speed, *speed_frac);

  v += add_by;

  if ((i8)((v >> 8) - q) >= 0) {
    if ((v & 0xff) >= 128) {
      // Clamp the speed to a maximum value
      v = q << 8;
    }
  }

  if (do_subtract) {
    v -= sub_by;

    if ((i8)((v >> 8) + q) < 0) {
      if ((v & 0xff) < 128) {
        // Clamp the speed to a minimum value
        v = -(q << 8) + 255;
      }
    }
  }

  *speed = v >> 8;
  *speed_frac = v & 0xff;
}


static void imposegravity_player(const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &Player_Y, &Player_Y_frac,
    &Player_Y_Speed, &Player_Y_Speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_enemy(const u8 idx, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &Actors[idx].Enemy_Y, &Actors[idx].Enemy_Y_frac,
    &Actors[idx].Enemy_Y_Speed, &Actors[idx].Enemy_Y_Speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_fireball(const u8 idx, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &Fireballs[idx].Fireball_Y, &Fireballs[idx].Fireball_Y_frac,
    &Fireballs[idx].Fireball_Y_Speed, &Fireballs[idx].Fireball_Y_Speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_block(const u8 idx, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &Blocks[idx].Block_Y, &Blocks[idx].Block_Y_frac,
    &Blocks[idx].Block_Y_Speed, &Blocks[idx].Block_Y_Speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_misc(const u8 idx, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &Miscs[idx].Misc_Y, &Miscs[idx].Misc_Y_frac,
    &Miscs[idx].Misc_Y_Speed, &Miscs[idx].Misc_Y_Speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

// Custom feature for this port :)
void set_world_and_level(u8 world, u8 level) {
  // This hack only works in SMB1 right now
  // TODO: implement for SMB2J

#ifdef SMB1_MODE
  WorldNumber = world;
  LevelNumber = level;

  u8 off = 0;
  for (int i = 0; i < level; i++) {
    // skip "intermission" areas
    if (AreaAddrOffsets[WorldAddrOffsets[world] + off] == 0x29) {
      off += 1;
    }
    off += 1;
  }
  AreaNumber = off;
#endif
}

// Sets all variables that would be in page $0000 and $0100 to 0.
static void clear_zero_one_pages(void) {
  FrameCounter = 0;
  A_B_Buttons = BUTTON_NONE;
  Up_Down_Buttons = BUTTON_NONE;
  Left_Right_Buttons = BUTTON_NONE;
  PreviousA_B_Buttons = BUTTON_NONE;
  GameEngineSubroutine = GR_UNK_0;

  Player_MovingDir = 0;
  Player_X_Speed = 0;

  Player_X = 0;
  Player_Y = 0;

  Player_State = PLAYERSTATE_UNK_0;

  Player_Y_Speed = 0;

  PlayerFacingDir = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].Enemy_Flag = 0;
    Actors[i].Enemy_ID = A_GREEN_KOOPA;
    Actors[i].Enemy_State = 0;
    Actors[i].Enemy_MovingDir = 0;

    // Note: reuses same memory as BlooperMoveSpeed, CheepCheepMoveMFlag, ExplosionGfxCounter, FirebarSpinState_Low, Jumpspring_FixedYPos, LakituMoveSpeed, PiranhaPlant_Y_Speed, RedPTroopaCenterYPos, XMoveSecondaryCounter, YPlatformCenterYPos
    Actors[i].Enemy_X_Speed = 0;

    // Note: reuses same memory as BlooperMoveCounter, ExplosionTimerCounter, FirebarSpinState_High, LakituMoveDirection, PiranhaPlant_MoveFlag, XMovePrimaryCounter
    Actors[i].Enemy_Y_Speed = 0;

    Actors[i].Enemy_X = 0;
    Actors[i].Enemy_Y = 0;

    Actors[i].FloateyNum_Control = 0;
    Actors[i].FloateyNum_X_Pos = 0;
    Actors[i].FloateyNum_Y_Pos = 0;
    Actors[i].ShellChainCounter = 0;
    Actors[i].FloateyNum_Timer = 0;

    Actors[i].HammerBroJumpTimer = 0;
  }

  for (int i = 0; i < 2; i++) {
    Fireballs[i].Fireball_State = 0;
    Fireballs[i].FireballBouncingFlag = 0;
    Fireballs[i].Fireball_X_Speed = 0;
    Fireballs[i].Fireball_Y_Speed = 0;
    Fireballs[i].Fireball_X = 0;
    Fireballs[i].Fireball_Y = 0;
  }

  for (int i = 0; i < 4; i++) {
    Blocks[i].Block_State = 0;
    Blocks[i].Block_X_Speed = 0;
    Blocks[i].Block_Y_Speed = 0;
    Blocks[i].Block_X = 0;
    Blocks[i].Block_Y = 0;
  }

  for (int i = 0; i < 9; i++) {
    Miscs[i].Misc_State = 0;
    Miscs[i].Misc_X_Speed = 0;
    Miscs[i].Misc_Y_Speed = 0;
    Miscs[i].Misc_X = 0;
    Miscs[i].Misc_Y = 0;
  }

  for (int i = 0; i < 3; i++) {
    Bubbles[i].Bubble_X = 0;
    Bubbles[i].Bubble_Y = 0;
  }

  for (int i = 0; i < 5; i++) {
    // Note: reuses same memory as VictoryDestPageLoc, VictoryWalkControl
    FirebarSpinDirection[i] = 0;
  }

  PowerUpType = POWERUP_MUSHROOM;

  AreaData = 0;
  EnemyData = 0;
  MusicData = 0;

  rEF = 0;

  NoteLenLookupTblOfs = 0;
  Square1SoundBuffer = 0;
  Square2SoundBuffer = 0;
  NoiseSoundBuffer = 0;
  AreaMusicBuffer = 0;
  MusicOffset_Square2 = 0;
  MusicOffset_Square1 = 0;
  MusicOffset_Triangle = 0;
  PauseSoundQueue = 0;
  AreaMusicQueue = MUSIC_AREA_NONE;
  EventMusicQueue = MUSIC_EVENT_NONE;
  NoiseSoundQueue = SOUND_NOISE_NONE;
  Square2SoundQueue = SOUND_SQ2_NONE;
  Square1SoundQueue = SOUND_SQ1_NONE;
  VerticalFlipFlag = 0;
  FlagpoleFNum_Y_f = 0;
  FlagpoleScore = 0;
}

// Sets all variables that would be in page $0300 to 0.
static void clear_vram_page(void) {
  VRAM_Buffer1_Offset = 0;
  for (int i = 0; i < 0x340-0x301; i++) {
    VRAM_Buffer1[i] = 0;
  }
  VRAM_Buffer2_Offset = 0;
  for (int i = 0; i < 0x363-0x341; i++) {
    VRAM_Buffer2[i] = 0;
  }

  // There are some gaps that other variables do not touch. Very temporary.
  // This is only done for the sake of RAM tests.
  // TODO - remove, once VRAM is fully decoupled from RAM model
#define FILLGAP(a, b) for (int i = (a) - 0x341; i < (b) + 1 - 0x341; i++) { VRAM_Buffer2[i] = 0; }
  // Inclusive ranges
  FILLGAP(0x36b, 0x387);
  FILLGAP(0x38d, 0x397);
  FILLGAP(0x39c, 0x39c);
  FILLGAP(0x39e, 0x39f);
  FILLGAP(0x3a7, 0x3ac);
  FILLGAP(0x3b4, 0x3b7);
  FILLGAP(0x3bf, 0x3c3);
  FILLGAP(0x3cb, 0x3cf);
#undef FILLGAP

  BowserBodyControls = 0;
  BowserFeetCounter = 0;
  BowserMovementSpeed = 0;
  BowserOrigXPos = 0;
  BowserFlameTimerCtrl = 0;
  BowserFront_Offset = 0;
  BridgeCollapseOffset = 0;
  BowserGfxFlag = 0;
  for (int i = 0; i < 5; i++) {
    FirebarSpinSpeed[i] = 0;
  }
  VineFlagOffset = 0;
  VineHeight = 0;
  for (int i = 0; i < 2; i++) {
    VineObjOffset[i] = 0;
  }
  VineStart_Y_Position = 0;
  BalPlatformAlignment = 0;
  Platform_X_Scroll = 0;
  for (int i = 0; i < 5; i++) {
    // Note: reuses same memory as HammerThrowingTimer
    PlatformCollisionFlag[i] = 0;
  }
  Player_Rel_XPos = 0;
  Enemy_Rel_XPos = 0;
  Fireball_Rel_XPos = 0;
  Bubble_Rel_XPos = 0;
  Block_Rel_XPos = 0;
  Block_Rel_XPos_2 = 0;
  Misc_Rel_XPos = 0;

  Player_Rel_YPos = 0;
  Enemy_Rel_YPos = 0;
  Fireball_Rel_YPos = 0;
  Bubble_Rel_YPos = 0;
  Block_Rel_YPos = 0;
  Block_Rel_YPos_2 = 0;
  Misc_Rel_YPos = 0;

  Player_SprAttrib = 0;
  for (int i = 0; i < 6; i++) {
    Actors[i].Enemy_SprAttrib = 0;
  }

  Player_OffscreenBits = 0;
  Enemy_OffscreenBits = 0;
  FBall_OffscreenBits = 0;
  Bubble_OffscreenBits = 0;
  Block_OffscreenBits = 0;
  Misc_OffscreenBits = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].EnemyOffscrBitsMasked = 0;
  }
  for (int i = 0; i < 2; i++) {
    Block_Orig_YPos[i] = 0;
    Block_BBuf_Low[i]  = 0;
    Block_Metatile[i]  = 0;
    Block_PageLoc2[i]  = 0;
    Block_RepFlag[i]   = 0;
    Block_Orig_XPos[i] = 0;
  }
  BlockOffsetToggle = false;
  Block_ResidualCounter = 0;
  for (int i = 0; i < 7; i++) {
    AttributeBuffer[i] = 0;
  }
}

// Sets all variables that would be in page $0400 to 0.
static void clear_objects_page(void) {
  Player_X_frac = 0;
  Player_Y_frac = 0;
  Player_Y_Speed_frac = 0;

  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as RedPTroopaOrigXPos, YPlatformTopYPos
    Actors[i].Enemy_X_frac = 0;

    // Note: reuses same memory as BowserFlamePRandomOfs, PiranhaPlantUpYPos
    Actors[i].Enemy_Y_frac = 0;

    // Note: reuses same memory as CheepCheepOrigYPos, PiranhaPlantDownYPos
    Actors[i].Enemy_Y_Speed_frac = 0;
  }

  for (int i = 0; i < 2; i++) {
    Fireballs[i].Fireball_X_frac = 0;
    Fireballs[i].Fireball_Y_frac = 0;
    Fireballs[i].Fireball_Y_Speed_frac = 0;
  }

  for (int i = 0; i < 4; i++) {
    Blocks[i].Block_X_frac = 0;
    Blocks[i].Block_Y_frac = 0;
    Blocks[i].Block_Y_Speed_frac = 0;
  }

  for (int i = 0; i < 9; i++) {
    Miscs[i].Misc_X_frac = 0;
    Miscs[i].Misc_Y_frac = 0;
    Miscs[i].Misc_Y_Speed_frac = 0;
  }

  for (int i = 0; i < 3; i++) {
    Bubbles[i].Bubble_Y_frac = 0;
  }

  MaximumLeftSpeed = 0;
  MaximumRightSpeed = 0;

  Cannon_Or_Whirlpool_Offset = 0;
  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as Whirlpool_X, Whirlpool_Length, Whirlpool_Flag
    Cannons[i].Cannon_X = 0;
    Cannons[i].Cannon_Y = 0;
    Cannons[i].Cannon_Timer = 0;
  }

  BowserHitPoints = 0;
  StompChainCounter = 0;
  Player_CollisionBits = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].Enemy_CollisionBits = 0;
  }

  Player_BoundBoxCtrl = 0;
  Player_BoundingBox.tl_x = 0;
  Player_BoundingBox.tl_y = 0;
  Player_BoundingBox.br_x = 0;
  Player_BoundingBox.br_y = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].Enemy_BoundBoxCtrl = 0;
    Actors[i].Enemy_BoundingBox.tl_x = 0;
    Actors[i].Enemy_BoundingBox.tl_y = 0;
    Actors[i].Enemy_BoundingBox.br_x = 0;
    Actors[i].Enemy_BoundingBox.br_y = 0;
  }
  for (int i = 0; i < 2; i++) {
    Fireballs[i].Fireball_BoundBoxCtrl = 0;
    Fireballs[i].Fireball_BoundingBox.tl_x = 0;
    Fireballs[i].Fireball_BoundingBox.tl_y = 0;
    Fireballs[i].Fireball_BoundingBox.br_x = 0;
    Fireballs[i].Fireball_BoundingBox.br_y = 0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].Misc_BoundBoxCtrl = 0;
    Miscs[i].Misc_BoundingBox.tl_x = 0;
    Miscs[i].Misc_BoundingBox.tl_y = 0;
    Miscs[i].Misc_BoundingBox.br_x = 0;
    Miscs[i].Misc_BoundingBox.br_y = 0;
  }
}

static void clear_spritedata(void) {
  for (int i = 0; i < 0x100; i++) {
    Sprite_Data[i] = 0;
  }
}

static void clear_blockbuffers(void) {
  for (int i = 0; i < 0x1a0; i++) {
    Block_Buffers[i] = MT_0;
  }
}

// Sets all variables that would be in $6a0-$74b inclusive to 0.
static void clear_extra1(void) {
  BlockBufferColumnPos = 0;
  for (int i = 0; i < 13; i++) {
    MetatileBuffer[i] = 0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].HammerEnemyOffset = 0;
  }
  JumpCoinMiscOffset = 0;
  BrickCoinTimerFlag = false;
  for (int i = 0; i < 9; i++) {
    Miscs[i].Misc_Collision_Flag = false;
  }
  for (int i = 0; i < 4; i++) {
    Unused_0x6C7[i] = 0;
  }
  EnemyFrenzyBuffer = 0;
  SecondaryHardMode = false;
  EnemyFrenzyQueue = 0;
  FireballCounter = 0;
  DuplicateObj_Offset = 0;
  LakituReappearTimer = 0;
  NumberofGroupEnemies = 0;
  ColorRotateOffset = 0;
  WarpZoneControl = 0;
  FireworksCounter = 0;
  MultiLoopCorrectCntr = 0;
  MultiLoopPassCntr = 0;
  JumpspringForce = 0;
  MaxRangeFromOrigin = 0;
  BitMFilter = 0;
  ChangeAreaTimer = 0;
  SprShuffleAmtOffset = 0;

  for (int i = 0; i < 3; i++) {
    SprShuffleAmt[i] = 0;
  }

  Player_SprDataOffset = 0;
  for (int i = 0; i < 7; i++) {
    Enemy_SprDataOffset[i] = 0;
  }
  for (int i = 0; i < 2; i++) {
    Block_SprDataOffset[i] = 0;
  }
  for (int i = 0; i < 3; i++) {
    Bubbles[i].Bubble_SprDataOffset = 0;
  }
  for (int i = 0; i < 2; i++) {
    Fireballs[i].FBall_SprDataOffset = 0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].Misc_SprDataOffset = 0;
  }

  SavedJoypadBits1 = 0;
  SavedJoypadBits2 = 0;
  Player_X_Scroll = 0;
  Player_XSpeedAbsolute = 0;
  FrictionAdderHigh = 0;
  FrictionAdderLow = 0;
  RunningSpeed = 0;
  SwimmingFlag = false;
  Player_X_Speed_frac = 0;
  DiffToHaltJump = 0;
  JumpOrigin_Y = 0;
  VerticalForce = 0;
  VerticalForceDown = 0;
  PlayerChangeSizeFlag = false;
  PlayerAnimTimerSet = 0;
  PlayerAnimCtrl = 0;
  JumpspringAnimCtrl = 0;
  FlagpoleCollisionYPos = 0;
  PlayerEntranceCtrl = 0;
  FireballThrowingTimer = 0;
  DeathMusicLoaded = false;
  FlagpoleSoundQueue = 0;
  CrouchingFlag = false;
  GameTimerSetting = 0;
  DisableCollisionDet = false;
  DemoAction = 0;
  DemoActionTimer = 0;
  MsgCounter = 0;

  ScreenLeft = 0;
  ScreenRight = 0;

  ColumnSets = 0;
  AreaParserTaskNum = 0;
  CurrentNTAddr = 0;
  ScrollLock = 0;
  CurrentPageLoc = 0;
  CurrentColumnPos = 0;
  TerrainControl = 0;
  BackloadingFlag = false;
  AreaObjectPageLoc = 0;
  AreaObjectPageSel = false;
  AreaDataOffset = 0;
  for (int i = 0; i < 3; i++) {
    AreaObjOffsetBuffer[i] = 0;
    AreaObjectLength[i] = 0;
  }
  AreaStyle = 0;
  StaircaseControl = 0;
  for (int i = 0; i < 3; i++) {
    MushroomLedgeHalfLen[i] = 0;
  }
  EnemyDataOffset = 0;
  EnemyObjectPageLoc = 0;
  EnemyObjectPageSel = false;
  ScreenRoutineTask = SRT_UNK_0;
  ScrollThirtyTwo = 0;
  HorizontalScroll = 0;
  VerticalScroll = 0;
  ForegroundScenery = 0;
  BackgroundScenery = 0;
  CloudTypeOverride = false;
  BackgroundColorCtrl = 0;
  LoopCommand = 0;
  StarFlagTaskControl = 0;
  TimerControl = 0;
  CoinTallyFor1Ups = 0;
  JoypadBitMask1 = 0;
  JoypadBitMask2 = 0;

#ifdef SMB1_MODE
  Sprite0HitDetectFlag = false;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag = 0;
#endif
}

// Sets all variables that would be in $74c-$76f inclusive to 0.
static void clear_extra2(void) {
  AreaType = AREA_WATER;
  AreaAddrsLOffset = 0;
  AreaPointer = 0;
  EntrancePage = 0;
  AltEntranceControl = 0;
  CurrentPlayer = 0;
  PlayerSize = 0;
  Player_Pos_ForScroll = 0;
  PlayerStatus = PLAYERSTATUS_SMALL;
  FetchNewGameTimerFlag = false;
  JoypadOverride = 0;
  GameTimerExpiredFlag = false;
  NumberofLives = 0;
  HalfwayPage = 0;
  LevelNumber = 0;
  Hidden1UpFlag = false;
  CoinTally = 0;
  WorldNumber = 0;
  AreaNumber = 0;
  ScrollFractional = 0;
  DisableIntermediate = false;
  PrimaryHardMode = false;
  WorldSelectNumber = 0;

#ifdef SMB1_MODE
  OffScr_NumberofLives = 0;
  OffScr_HalfwayPage = 0;
  OffScr_LevelNumber = 0;
  OffScr_Hidden1UpFlag = false;
  OffScr_CoinTally = 0;
  OffScr_WorldNumber = 0;
  OffScr_AreaNumber = 0;
#endif
#ifdef SMB2J_MODE
  EndControlCntr = 0;
  BlueColorOfs = 0;
  BlueDelayFlag = 0;
  MushroomRetDelay = 0;
  NameTableSelect = 0;
  IRQAckFlag = 0;
#endif
}


static inline void initialize_sound_memory(void) {
  // Original is this, where SoundMemory = $07B0:
  // for (int i = 0; i < 0x20; i++) {
  //   SoundMemory[i] = 0;
  // }
  //
  // This doesn't assign zero to the gaps, but those gap addresses are unused anyway

  MusicOffset_Noise     = 0;
  EventMusicBuffer      = 0;
  PauseSoundBuffer      = 0;
  Squ2_NoteLenBuffer    = 0;
  Squ2_NoteLenCounter   = 0;
  Squ2_EnvelopeDataCtrl = 0;
  Squ1_NoteLenCounter   = 0;
  Squ1_EnvelopeDataCtrl = 0;
  Tri_NoteLenBuffer     = 0;
  Tri_NoteLenCounter    = 0;
  Noise_BeatLenCounter  = 0;
  Squ1_SfxLenCounter    = 0;
  Squ2_SfxLenCounter    = 0;
  Sfx_SecondaryCounter  = 0;
  Noise_SfxLenCounter   = 0;
  DAC_Counter           = 0;
  NoiseDataLoopbackOfs  = 0;
  NoteLengthTblAdder    = 0;
  AreaMusicBuffer_Alt   = 0;
  PauseModeFlag         = false;
  GroundMusicHeaderOfs  = 0;
  AltRegContentFlag     = false;
}


static inline void initialize_timers(void) {
  // Original is this, where Timers = $0780:
  // for (int i = 0; i < 34; i++) {
  //   Timers[i] = 0;
  // }
  //
  // This doesn't assign zero to the gaps, but those gap addresses are unused anyway

  SelectTimer                      = 0;
  PlayerAnimTimer                  = 0;
  JumpSwimTimer                    = 0;
  RunningTimer                     = 0;
  BlockBounceTimer                 = 0;
  SideCollisionTimer               = 0;
  JumpspringTimer                  = 0;
  GameTimerCtrlTimer               = 0;
  ClimbSideTimer                   = 0;
  for (int i = 0; i < 5; i++) {
    Actors[i].EnemyFrameTimer = 0;
  }
  FrenzyEnemyTimer                 = 0;
  BowserFireBreathTimer            = 0;
  StompTimer                       = 0;
  AirBubbleTimer                   = 0;
  UnusedTimer1                     = 0;
  UnusedTimer2                     = 0;
  ScrollIntervalTimer              = 0;
  for (int i = 0; i < 7; i++) {
    EnemyIntervalTimer[i] = 0;
  }
  BrickCoinTimer                   = 0;
  InjuryTimer                      = 0;
  StarInvincibleTimer              = 0;
  ScreenTimer                      = 0;
  WorldEndTimer                    = 0;
}


// Note: The original defined a single InitializeMemory subroutine.
// This has been split into multiple variants that clear the variables explicitly.
//
// SMB:90cc
// SM2MAIN:6f08
void InitializeMemory_boot(const bool warm) {
  clear_zero_one_pages();
  clear_spritedata();
  clear_vram_page();
  clear_objects_page();
  clear_blockbuffers();
  clear_extra1();
  clear_extra2();
  initialize_timers();
  initialize_sound_memory();

  OperMode = OM_UNK_0;
  OperMode_Task = OMT_0_UNK_0;
  VRAM_Buffer_AddrCtrl = ADDRCTRL_VRAM_BUFFER1;
  DisableScreenFlag = false;
  ScrollAmount = 0;
  GamePauseStatus = 0;
  GamePauseTimer = 0;
  IntervalTimerControl = 0;
  NameTableSelect = 0;

  if (!warm) {
    for (int i = 0; i < 6; i++) {
      ScoreDigits_Top[i] = 0;
      ScoreDigits_Player1[i] = 0;
    }
    for (int i = 0; i < 6; i++) {
      CoinDigits_Player1[i] = 0;
    }

#ifdef SMB1_MODE
    for (int i = 0; i < 6; i++) {
      ScoreDigits_Player2[i] = 0;
    }
    for (int i = 0; i < 6; i++) {
      CoinDigits_Player2[i] = 0;
    }
#endif

#ifdef SMB1_MODE
    WorldSelectEnableFlag = false;
    ContinueWorld = 0;
#endif
#ifdef SMB2J_MODE
    FantasyW9MsgFlag = 0;
    FlagpoleMusicFlag = 0;
    FileListNumber = 0;
    ContinueMenuSelect = 0;
    WindFlag = false;
    CompletedWorlds = 0;
    HardWorldFlag = false;
    DiskIOTask = 0;
    NotColdFlag = 0;
#endif
  }
}


void dectimers(void) {

#define DECTIMER(x) if ((x) != 0) { (x)--; }

  if (TimerControl >= 2) {
    TimerControl -= 1;
  } else {
    // If TimerControl is 0 or 1...
    // decrement the timers.

    TimerControl = 0;

    // We unrolled a loop on the timers here
    // The NES version decrements in reverse order as listed here, but the order doesn't really matter


    DECTIMER(SelectTimer);
    DECTIMER(PlayerAnimTimer);
    DECTIMER(JumpSwimTimer);
    DECTIMER(RunningTimer);
    DECTIMER(BlockBounceTimer);
    DECTIMER(SideCollisionTimer);
    DECTIMER(JumpspringTimer);
    DECTIMER(GameTimerCtrlTimer);
    DECTIMER(ClimbSideTimer);
    for (int i = 0; i < 5; i++) {
      DECTIMER(Actors[i].EnemyFrameTimer);
    }
    DECTIMER(FrenzyEnemyTimer);
    DECTIMER(BowserFireBreathTimer);
    DECTIMER(StompTimer);
    DECTIMER(AirBubbleTimer);
    DECTIMER(UnusedTimer1);
    DECTIMER(UnusedTimer2);
    // up to and including the timer at $0794

    IntervalTimerControl -= 1;
    if (IntervalTimerControl >= 0x80) {
      IntervalTimerControl = 20;
      DECTIMER(ScrollIntervalTimer);
      for (int i = 0; i < 7; i++) {
        DECTIMER(EnemyIntervalTimer[i]);
      }
      DECTIMER(BrickCoinTimer);
      DECTIMER(InjuryTimer);
      DECTIMER(StarInvincibleTimer);
      DECTIMER(ScreenTimer);
      DECTIMER(WorldEndTimer);
      DECTIMER(DemoTimer);
      DECTIMER(UnusedTimer3);
      // up to and including the timer at $07A3
    }
  }

#undef DECTIMER

}

// This is the only subroutine in all of SMB that writes to the PPU! (aside from InitializeNameTables, which blanks a nametable)
// Each draw buffer item has the format: <ppu_hi> <ppu_lo> <count> <data...>
//
// SMB:8edd
// SM2MAIN:6d56
void update_screen(const u8 *buf, const u16 buf_length) {
  // Original signature: [r00, r01] -> []
  // Added a maximum buffer length parameter, for memory safety

  u16 vram_idx = 0;

#define READ(var) { if (vram_idx >= buf_length) { break; } var = buf[vram_idx++]; }

  while (vram_idx < buf_length) {
    u8 ppuhi;
    u8 ppulo;
    u8 data_header;

    READ(ppuhi);
    READ(ppulo);
    READ(data_header);

    if (ppuhi == 0) {
      break;
    }

    u16 ppuaddr = (ppuhi << 8) | ppulo;

    const bool draw_vert = (data_header & DRAW_FLAG_VERTICAL) != 0;

    int count = data_header & 0x3F;
    if (count == 0) {
      // The original SMB does a do-while loop, and so a count of 0 is actually 256
      count = 256;
    }

    if (data_header & DRAW_FLAG_RLE) {
      // Run-length encoding

      u8 val;
      READ(val);
      for (int i = 0; i < count; i++) {
        PPURAM(ppuaddr) = val;
        ppuaddr += draw_vert ? 32 : 1;
        ppuaddr &= 0x3fff;
      }
    } else {
      // Variable-length
      for (int i = 0; i < count; i++) {
        u8 val;
        READ(val);
        PPURAM(ppuaddr) = val;
        ppuaddr += draw_vert ? 32 : 1;
        ppuaddr &= 0x3fff;
      }
    }
  }

#undef READ
}

// SMB:8e5c, SM2MAIN:6cd5
// Signature: [] -> []
void ReadJoypads(void) {
  // joystick_strobe(1);
  // joystick_strobe(0);
  ReadPortBits(0);
  ReadPortBits(1);
}

// SMB:8e6a, SM2MAIN:6ce3
// Signature: [X] -> []
void ReadPortBits(u8 joynum) {
  struct SMB_buttons buttons = {0};

  u8 *bits;
  u8 *bitmask;

  if (joynum == 0) {
    joy1(&buttons);
    bits    = &SavedJoypadBits1;
    bitmask = &JoypadBitMask1;
  } else {
    joy2(&buttons);
    bits    = &SavedJoypadBits2;
    bitmask = &JoypadBitMask2;
  }

  *bits = BUTTON_NONE;
  *bits |= buttons.a      ? BUTTON_A : 0;
  *bits |= buttons.b      ? BUTTON_B : 0;
  *bits |= buttons.select ? BUTTON_SELECT : 0;
  *bits |= buttons.start  ? BUTTON_START : 0;
  *bits |= buttons.u      ? BUTTON_U : 0;
  *bits |= buttons.d      ? BUTTON_D : 0;
  *bits |= buttons.l      ? BUTTON_L : 0;
  *bits |= buttons.r      ? BUTTON_R : 0;

  // If Select or Start were pressed last time this was called, then "unpress" them.
  if ((*bits & (BUTTON_SELECT | BUTTON_START) & *bitmask) != 0) {
    *bits &= INVBITS_u8(BUTTON_SELECT | BUTTON_START);
  } else {
    *bitmask = *bits;
  }
}

// SMB1 and SMB2J's Pseudo-Random Number Generator
//
// How it works, in plain language:
// The PRNG is a 56-bit string (7 * 8 bits) that's shifted to the right each iteration.
// A new bit is fed in from the left depending on the following:
//     If two specific bits in the string are equal, then the new bit is 0. Otherwise the new bit is 1.
//     (you can also interpret this as XORing the two bits to get the new bit).
//
// The seed value is A5 00 00 00 00 00 00.
//
// Example iterations:
//       >     a       b
// 61st: 00100010101101001111000110011000011110110100101110111101  (a=1, b=0. new bit for 62 is 1)
// 62nd: 10010001010110100111100011001100001111011010010111011110  (a=0, b=1. new bit for 63 is 1)
// 63rd: 11001000101011010011110001100110000111101101001011101111  (a=0, b=0. new bit for 64 is 0)
// 64th: 01100100010101101001111000110011000011110110100101110111  (a=0, b=1. new bit for 65 is 1)
//
// For iteration 61, a=1 and b=0, which are not equal, so the new bit to be used for iteration 62 is 1.
//
// Fun fact: This PRNG has a period of 32767 iterations. The cycle starts at the 40th iteration.
// That's about 546.1 seconds or 9.1 minutes at 60fps!
// After which, it'll generate the same values on loop.
// 1st iteration (seed):       A5 00 00 00 00 00 00 (10100101000000000000000000000000000000000000000000000000)
// 40th and 32807th iteration: 33 0F 69 77 A5 4A 00 (00110011000011110110100101110111101001010100101000000000)
void update_prng(u8 *prng) {
  u8 a = prng[0] & 2;
  u8 b = prng[1] & 2;
  bool newbit = a != b;

  for (int i = 0; i < 7; i++) {
    bool next = (prng[i] & 1) != 0;
    prng[i] = (newbit ? 0x80 : 0x00) | (prng[i] >> 1);
    newbit = next;
  }
}


// SMB:8325
// SM2MAIN:c51b
// Signature: [] -> []
void DrawMushroomIcon(void) {
  // This is called DrawMenuCursor in the SMB2J disassembly.

#ifdef SMB1_MODE
  // NES note: Inlined MushroomIconData table, and the effective writes to the VRAM buffer.

  VRAM_Buffer1_Offset = 0;

  if (NumberOfPlayers == 0) {
    VRAM1_DRAW_VERTICAL(PPU_ADDR_NT0_XY(9, 18),
                        BGTILE_MUSHROOM_ICON, BGTILE_BLANK_0, BGTILE_BLANK_0);
  } else {
    VRAM1_DRAW_VERTICAL(PPU_ADDR_NT0_XY(9, 18),
                        BGTILE_BLANK_0, BGTILE_BLANK_0, BGTILE_MUSHROOM_ICON);
  }

  VRAM_Buffer1[VRAM_Buffer1_Offset++] = 0;
#endif
#ifdef SMB2J_MODE
  VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_MENUCURSORTEMPLATE;
  // Inlined: SetupMenuCursor
  MenuCursorTemplate[3] = MenuCursorTiles[CurrentPlayer];
  MenuCursorTemplate[5] = MenuCursorTiles[CurrentPlayer + 1];
#endif
}


static inline void GameMenuRoutine_ResetTitle() {
  OperMode = OM_UNK_0;
  OperMode_Task = OMT_0_START;

#ifdef SMB1_MODE
  Sprite0HitDetectFlag = false;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag = 0;
#endif

  DisableScreenFlag = true;
}

#ifdef SMB1_MODE
// SMB:830e
// Signature: [A] -> [X]
static inline u8 GoContinue(const u8 param_1) {
  WorldNumber = param_1;
  OffScr_WorldNumber = param_1;
  AreaNumber = 0;
  OffScr_AreaNumber = 0;
  return 0;
}
#endif

// SMB:8245
// SM2MAIN:c46e
// Signature: [] -> []
void GameMenuRoutine(void) {
#ifdef SMB1_MODE
  const u8 buttons = SavedJoypadBits1 | SavedJoypadBits2;
#endif
#ifdef SMB2J_MODE
  const u8 buttons = SavedJoypadBits1;
#endif

  const bool button_a_pushed = (buttons & BUTTON_A) != 0;
  const bool button_select_pushed_only = buttons == BUTTON_SELECT;

#ifdef SMB1_MODE
  // Either just the Start button, or just the A + Start button.
  const bool button_activate = (buttons == BUTTON_START) || (buttons == (BUTTON_A | BUTTON_START));
#endif
#ifdef SMB2J_MODE
  // The Start button, with other buttons possibly pushed.
  const bool button_activate = (buttons & BUTTON_START) != 0;;
#endif

  // NES note: This port inverts the comparison order of DemoTimer and the button pushes.
  // (in the orignal NES versions, the button presses are checked first, then DemoTimer).
  // IMO this is easier to understand.

  // if the demo is running...
  if (DemoTimer == 0) {
    if (button_activate) {
      // then reset to the title
#ifdef SMB2J_MODE
      CompletedWorlds = 0;
      DiskIOTask = 0;
      HardWorldFlag = ((GamesBeatenCount >= 8) && button_a_pushed) ? 1 : 0;
#endif
      GameMenuRoutine_ResetTitle();
      return;
    }

    if (button_select_pushed_only) {
      // then reset to the title
      GameMenuRoutine_ResetTitle();
      return;
    }

#ifdef SMB1_MODE
    if ((buttons & BUTTON_U) && ((buttons & BUTTON_D) | (buttons & BUTTON_B))) {
      // A debug feature
      WorldSelectEnableFlag = true;
    }
#endif

    // not really sure why this is done. seems pointless
    SelectTimer = buttons;

    if (DemoEngine()) {
      // when the demo is finished, then reset to the title
      GameMenuRoutine_ResetTitle();
      return;
    }

    GameCoreRoutine();
    if (GameEngineSubroutine == GR_UNK_6) {
      GameMenuRoutine_ResetTitle();
    }
    return;
  }

  // demo is not running

  if (button_activate) {
    // Let'sa go!
    // (start the game)

#ifdef SMB1_MODE
    if (button_a_pushed) {
      GoContinue(ContinueWorld);
    }
    LoadAreaPointer();
    Hidden1UpFlag = true;
    OffScr_Hidden1UpFlag = true;
    FetchNewGameTimerFlag = true;

    expect(OperMode == OM_UNK_0);
    OperMode = OM_UNK_1;
    OperMode_Task = OMT_1_UNK_0;

    PrimaryHardMode = WorldSelectEnableFlag;
    DemoTimer = 0;
    for (int i = 0; i < 6; i++) {
      ScoreDigits_Player1[i] = 0;
      ScoreDigits_Player2[i] = 0;
    }
    for (int i = 0; i < 6; i++) {
      CoinDigits_Player1[i] = 0;
      CoinDigits_Player2[i] = 0;
    }
#endif
#ifdef SMB2J_MODE
    CompletedWorlds = 0;
    DiskIOTask = 0;
    HardWorldFlag = ((GamesBeatenCount >= 8) && button_a_pushed) ? 1 : 0;

    expect(OperMode == OM_UNK_0);
    expect(OperMode_Task == OMT_0_UNK_3);
    OperMode_Task = OMT_0_UNK_5;

    PatchPlayerNamePal();
    WorldNumber = 0;
    LevelNumber = 0;
    AreaNumber = 0;
    for (int i = 0; i < 6; i++) {
      ScoreDigits_Player1[i] = 0;
    }
    for (int i = 0; i < 6; i++) {
      CoinDigits_Player1[i] = 0;
    }
#endif
    return;
  }

  if (button_select_pushed_only) {
    DemoTimer = 0x18;
#ifdef SMB2J_MODE
    FrameCounter &= 0xfe;
#endif
    if (SelectTimer == 0) {
      SelectTimer = 0x10;
#ifdef SMB1_MODE
      NumberOfPlayers ^= 1;
#endif
#ifdef SMB2J_MODE
      CurrentPlayer ^= 1;
#endif
      DrawMushroomIcon();
    }
  }

#ifdef SMB1_MODE
  if (buttons == BUTTON_B && WorldSelectEnableFlag) {
    DemoTimer = 0x18;
    if (SelectTimer == 0) {
      SelectTimer = 0x10;
      WorldSelectNumber = (WorldSelectNumber + 1) & 7;
      GoContinue(WorldSelectNumber);

      VRAM_Buffer1_Offset = 0;

      // Draw digit for the world number
      VRAM1_DRAW(PPU_ADDR_NT0_XY(19, 3),
                 WorldNumber + 1);
    }
  }
#endif

  SavedJoypadBits1 = BUTTON_NONE;

  GameCoreRoutine();
  if (GameEngineSubroutine == GR_UNK_6) {
    GameMenuRoutine_ResetTitle();
  }
}


// SMB:8182
// SM2MAIN:61e9
// Signature: [] -> []
void PauseRoutine(void) {
  if ((OperMode == OM_UNK_2) || ((OperMode == OM_UNK_1 && (OperMode_Task == OMT_1_UNK_3)))) {
    if (GamePauseTimer != 0) {
      GamePauseTimer -= 1;
      return;
    }
    if ((SavedJoypadBits1 & BUTTON_START) == 0) {
      GamePauseStatus &= 0x7f;
    } else if ((GamePauseStatus & 0x80) == 0) {
      GamePauseTimer = 0x2b;
      PauseSoundQueue = GamePauseStatus + 1;
      GamePauseStatus = (GamePauseStatus ^ 1) | 0x80;
    }
  }
}

static inline void sprite_shuffler_helper(u8 *offset, u8 amount) {
  if (*offset >= 0x28) {
    int new_offset = (int)*offset + (int)amount;
    if (new_offset >= 256) {
      new_offset = (new_offset % 256) + 40;
    }
    *offset = (u8)new_offset;
  }
}

// SMB:81c6
// SM2MAIN:622d
// Signature: [] -> []
void SpriteShuffler(void) {
  const u8 amount = SprShuffleAmt[SprShuffleAmtOffset];
  sprite_shuffler_helper(&Player_SprDataOffset, amount);
  for (int i = 0; i < 7; i++) {
    sprite_shuffler_helper(&Enemy_SprDataOffset[i], amount);
  }
  for (int i = 0; i < 2; i++) {
    sprite_shuffler_helper(&Block_SprDataOffset[i], amount);
  }
  for (int i = 0; i < 3; i++) {
    sprite_shuffler_helper(&Bubbles[i].Bubble_SprDataOffset, amount);
  }
  for (int i = 0; i < 2; i++) {
    sprite_shuffler_helper(&Fireballs[i].FBall_SprDataOffset, amount);
  }
  for (int i = 0; i < 9; i++) {
    sprite_shuffler_helper(&Miscs[i].Misc_SprDataOffset, amount);
  }

  SprShuffleAmtOffset += 1;
  if (SprShuffleAmtOffset == 3) {
    SprShuffleAmtOffset = 0;
  }

  for (int i = 0; i < 3; i++) {
    Miscs[i * 3 + 0].Misc_SprDataOffset = Enemy_SprDataOffset[i + 4];
    Miscs[i * 3 + 1].Misc_SprDataOffset = Enemy_SprDataOffset[i + 4] + 8;
    Miscs[i * 3 + 2].Misc_SprDataOffset = Enemy_SprDataOffset[i + 4] + 16;
  }
}


// SMB:8212
// SM2MAIN:6279
// Signature: [] -> []
void OperModeExecutionTree(void) {
  const u8 param_1 = OperMode;

  if (param_1 == OM_UNK_0) {
    TitleScreenMode();
    return;
  }
  if (param_1 == OM_UNK_1) {
    GameMode();
    return;
  }
  if (param_1 == OM_UNK_2) {
    VictoryMode();
    return;
  }
  if (param_1 == OM_UNK_3) {
    GameOverMode();
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:8220
// SM2MAIN:6287
// Signature: [] -> []
void MoveAllSpritesOffscreen(void) {
  for (int i = 0; i < 64; i++) {
    SPRITE_Y(0, i) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:8223
// SM2MAIN:628a
// Signature: [] -> []
void MoveSpritesOffscreen(void) {
  for (int i = 1; i < 64; i++) {
    SPRITE_Y(0, i) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:8231
// SM2MAIN:bfb0
// Signature: [] -> []
void TitleScreenMode(void) {
  // Note: In the SMB2J disassembly, this is called "AttractModeSubs".
  // We consolidated it into SMB1's "TitleScreenMode" for clarity.

  const u8 param_1 = OperMode_Task;

  if (param_1 == OMT_0_UNK_0) {
    InitializeGame();
    expect(OperMode == OM_UNK_0);
    OperMode_Task = OMT_0_UNK_1;
    return;
  }
  if (param_1 == OMT_0_UNK_1) {
    ScreenRoutines();
    return;
  }
  if (param_1 == OMT_0_UNK_2) {
    PrimaryGameSetup();
    expect(OperMode == OM_UNK_0);
    OperMode_Task = OMT_0_UNK_3;
    return;
  }
  if (param_1 == OMT_0_UNK_3) {
    GameMenuRoutine();
    return;
  }
#ifdef SMB2J_MODE
  if (param_1 == OMT_0_UNK_4) {
    AttractModeDiskRoutines();
    return;
  }
  if (param_1 == OMT_0_UNK_5) {
    HardWorldsCheckpoint();
    return;
  }
#endif
  jmpengine_overflow(param_1);
}


// SMB:836b
// SM2MAIN:c553
// Signature: [] -> [C]
bool DemoEngine(void) {
  if (DemoActionTimer == 0) {
    DemoActionTimer = DemoTimingData[DemoAction];
    DemoAction += 1;
    if (DemoActionTimer == 0) {
      return true;
    }
  }
  DemoActionTimer -= 1;
  SavedJoypadBits1 = DemoActionData[DemoAction - 1];
  return false;
}

// SMB:838b
// SM2MAIN:6298
// Signature: [] -> []
void VictoryMode(void) {
  expect(OperMode == OM_UNK_2);
  VictoryModeSubroutines();
  if (OperMode_Task != OMT_2_UNK_0) {
#ifdef SMB2J_MODE
    if (WorldNumber == 7) {
      if (OperMode_Task == OMT_2_W8SMB2J_UNK_5) {
        return;
      }
      if (OperMode_Task == OMT_2_W8SMB2J_UNK_13) {
        return;
      }
    }
#endif
    EnemiesAndLoopsCore(0);
  }
  RelativePlayerPosition();
  PlayerGfxHandler();
}


// SMB:83a0
// SM2MAIN:62bc
// Signature: [] -> []
void VictoryModeSubroutines(void) {
#ifdef SMB2J_MODE
  if (WorldNumber == 7) {
    jumptable_VictoryModeSubroutines_forW8(OperMode_Task);
    return;
  }
#endif

  const u8 param_1 = OperMode_Task;

  if (param_1 == OMT_2_UNK_0) {
    BridgeCollapse();
    return;
  }
  if (param_1 == OMT_2_UNK_1) {
    SetupVictoryMode();
    return;
  }
  if (param_1 == OMT_2_UNK_2) {
    PlayerVictoryWalk();
    return;
  }
  if (param_1 == OMT_2_UNK_3) {
    PrintVictoryMessages();
    return;
  }
#ifdef SMB2J_MODE
  if (param_1 == OMT_2_UNK_5) {
    EndCastleAward();
    return;
  }
#endif
  if (param_1 == OMT_2_UNK_4) {
    PlayerEndWorld();
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:83b0
// SM2MAIN:62ff
// Signature: [] -> []
void SetupVictoryMode(void) {
  VictoryDestPageLoc = (ScreenRight >> 8) + 1;
  #ifdef SMB2J_MODE
    CompletedWorlds |= 1 << WorldNumber;
    if (HardWorldFlag && WorldNumber > 2) {
      WorldNumber = 7;
    }
  #endif
  EventMusicQueue = MUSIC_EVENT_BOWSERVICTORY;

  expect(OperMode_Task == OMT_2_UNK_1);
  OperMode_Task = OMT_2_UNK_2;
}


// SMB:83bd
// SM2MAIN:6334
// Signature: [] -> []
void PlayerVictoryWalk(void) {
  // TODO - simplify
  if (((Player_X >> 8) == VictoryDestPageLoc) && ((Player_X & 0xff) >= 0x60)) {
    // Stop walking
    VictoryWalkControl = 0;
    AutoControlPlayer(0);
  } else {
    // Keep going right
    VictoryWalkControl = 1;
    AutoControlPlayer(1);
  }

  if ((ScreenLeft >> 8) != VictoryDestPageLoc) {
    const bool bVar1 = (ScrollFractional & 0x80) != 0;
    ScrollFractional ^= 0x80;
    ScrollScreen(bVar1 ? 2 : 1);
    UpdScrollVar();
    VictoryWalkControl += 1;
  }
  if (VictoryWalkControl == 0) {
    expect(OperMode == OM_UNK_2);
    expect(OperMode_Task == OMT_2_UNK_2);
    OperMode_Task = OMT_2_UNK_3;
  }
}


// SMB:8461
// SM2MAIN:63d2
// Signature: [] -> []
void PlayerEndWorld(void) {
  // For SMB2J, only used for worlds 1 thru 7
  if (WorldEndTimer == 0) {
#ifdef SMB1_MODE
    if (WorldNumber >= 7) {
      if (((SavedJoypadBits1 | SavedJoypadBits2) & BUTTON_B) != 0) {
        WorldSelectEnableFlag = true;
        NumberofLives = 0xff;
        TerminateGame();
      }
      return;
    }
#endif
    AreaNumber = 0;
    LevelNumber = 0;
    WorldNumber += 1;

#ifdef SMB2J_MODE
    if (WorldNumber >= 8) {
      WorldNumber = 8;
    }
#endif

    LoadAreaPointer();
    FetchNewGameTimerFlag = true;
    OperMode = OM_UNK_1;
    OperMode_Task = OMT_1_START;
  }
}


// SMB:84c3
// SM2MAIN:6421
// Signature: [X] -> []
void FloateyNumbersRoutine(const u8 objoff) {
  if (Actors[objoff].FloateyNum_Control == 0) {
    return;
  }

  u8 bVar2 = Actors[objoff].FloateyNum_Control;
  if (bVar2 >= 0xb) {
    bVar2 = 0xb;
  }
  Actors[objoff].FloateyNum_Control = bVar2;

  const u8 timer = Actors[objoff].FloateyNum_Timer;
  if (timer == 0) {
    Actors[objoff].FloateyNum_Control = 0;
    return;
  }
  Actors[objoff].FloateyNum_Timer -= 1;

  if (timer == 0x2b) {
    if (bVar2 == 0xb) {
      NumberofLives += 1;
      Square2SoundQueue = SOUND_SQ2_1UP;
    }

    static const i32 amounts[12] = { 0, 10, 20, 40, 50, 80, 100, 200, 400, 500, 800, 0 };

    expect(bVar2 > 0);
    expect(bVar2 < 12);

    AddToScore(amounts[bVar2]);
  }

  const u8 actor_id = actor_get_id(objoff);

  bool cond = false;

  switch (actor_id) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_PIRANHA_PLANT_SMB2J:
  case A_GOOMBA:
  case A_BLOOBER:
  case A_BULLET_BILL:
  {
    // Note: this reads the actor state even if the slot is deactivated
    const u8 state = actor_state_get_raw_unchecked(objoff);
    cond |= state == ACTOR_STATE_NORMAL;
    cond |= state == ACTOR_STATE_FALLING;
  }
    break;

  case A_HAMMER_BRO:
    cond = true;
    break;

  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_PIRANHA_PLANT:
  case A_SPINY:
    cond = false;
    break;

  default:
    cond = true;
    break;
  }

  const u8 offset = cond ? Alt_SprDataOffset[BlockOffsetToggle] : Enemy_SprDataOffset[objoff];

  const u8 ypos = Actors[objoff].FloateyNum_Y_Pos;
  if (ypos >= 0x18) {
    Actors[objoff].FloateyNum_Y_Pos -= 1;
  }

  // Inlined: DumpTwoSpr
  SPRITE_Y(offset, 0) = ypos - 9;
  SPRITE_Y(offset, 1) = ypos - 9;

  const u8 xpos = Actors[objoff].FloateyNum_X_Pos;
  SPRITE_X(offset, 0) = xpos;
  SPRITE_X(offset, 1) = xpos + 8;
  SPRITE_ATTR(offset, 0) = 2;
  SPRITE_ATTR(offset, 1) = 2;

  static const u8 tiles[24] = {
    0xff, 0xff, // dummy
    STILE_SCORE_10,    STILE_SCORE_0,     //  "100"
    STILE_SCORE_20,    STILE_SCORE_0,     //  "200"
    STILE_SCORE_40,    STILE_SCORE_0,     //  "400"
    STILE_SCORE_50,    STILE_SCORE_0,     //  "500"
    STILE_SCORE_80,    STILE_SCORE_0,     //  "800"
    STILE_SCORE_10,    STILE_SCORE_00,    //  "1000"
    STILE_SCORE_20,    STILE_SCORE_00,    //  "2000"
    STILE_SCORE_40,    STILE_SCORE_00,    //  "4000"
    STILE_SCORE_50,    STILE_SCORE_00,    //  "5000"
    STILE_SCORE_80,    STILE_SCORE_00,    //  "8000"
    STILE_SCORE_1UP_0, STILE_SCORE_1UP_1, //  "1-UP"
  };

  const u8 ctrl = Actors[objoff].FloateyNum_Control;
  SPRITE_TILE(offset, 0) = tiles[ctrl*2];
  SPRITE_TILE(offset, 1) = tiles[ctrl*2 + 1];
}


// SMB:8567
// SM2MAIN:64c5
// Signature: [] -> []
void ScreenRoutines(void) {
  const u8 param_1 = ScreenRoutineTask;

  if (param_1 == SRT_UNK_0) {
    InitScreen();
    ScreenRoutineTask = SRT_UNK_1;
    return;
  }
  if (param_1 == SRT_UNK_1) {
    SetupIntermediate();
    ScreenRoutineTask = SRT_UNK_2;
    return;
  }
  if (param_1 == SRT_UNK_2) {
    WriteGameText(0);
    ScreenRoutineTask = SRT_UNK_3;
    return;
  }
  if (param_1 == SRT_UNK_3) {
    WriteBottomStatusLine();
    ScreenRoutineTask = SRT_UNK_4;
    return;
  }
  if (param_1 == SRT_UNK_4) {
    // Inlined: DisplayTimeUp
    if (GameTimerExpiredFlag) {
      GameTimerExpiredFlag = false;
      WriteGameText(2);
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      ScreenRoutineTask = SRT_UNK_5;
      DisableScreenFlag = false;
    } else {
      ScreenRoutineTask = SRT_UNK_6;
    }
    return;
  }
  if (param_1 == SRT_UNK_5) {
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      ScreenRoutineTask = SRT_UNK_6;
    }
    return;
  }
  if (param_1 == SRT_UNK_6) {
    DisplayIntermediate();
    return;
  }
  if (param_1 == SRT_UNK_7) {
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      ScreenRoutineTask = SRT_UNK_8;
    }
    return;
  }
  if (param_1 == SRT_UNK_8) {
    // Inlined: AreaParserTaskControl
    DisableScreenFlag = true;

    AreaParserTaskHandler_all();

    ColumnSets -= 1;
    if (ColumnSets < 0) {
      ScreenRoutineTask = SRT_UNK_9;
    }
    expect(VRAM_Buffer_AddrCtrl == ADDRCTRL_VRAM_BUFFER2);
    return;
  }
  if (param_1 == SRT_UNK_9) {
    GetAreaPalette();
    ScreenRoutineTask = SRT_UNK_10;
    return;
  }
  if (param_1 == SRT_UNK_10) {
    GetBackgroundColor();
    ScreenRoutineTask = SRT_UNK_11;
    return;
  }
  if (param_1 == SRT_UNK_11) {
    // Inlined: GetAlternatePalette1
    if (AreaStyle == 1) {
      VRAM_Buffer_AddrCtrl = ADDRCTRL_MUSHROOMPALETTEDATA;
    }
    ScreenRoutineTask = SRT_UNK_12;
    return;
  }
  if (param_1 == SRT_UNK_12) {
    // Inlined: DrawTitleScreen
    if (OperMode == OM_UNK_0) {
      // NES note: The original SMB1 copied data from CHRROM into $0300 - $0439.
      // This port avoids copying it to RAM entirely.
      // SMB2J keeps the data for the title screen graphics in PRGROM.
      VRAM_Buffer_AddrCtrl = ADDRCTRL_TITLESCREENGFXDATA;
      ScreenRoutineTask = SRT_UNK_13;
    } else {
      expect(OperMode == OM_UNK_1);
      expect(OperMode_Task == OMT_1_UNK_1);
      OperMode_Task = OMT_1_UNK_2;
    }
    return;
  }
  if (param_1 == SRT_UNK_13) {
    // Inlined: ClearBuffersDrawIcon
    if (OperMode != OM_UNK_0) {
      unreachable();

      // Note: The original game increments the opermode task on non-titlescreen opermodes.
      // However, it seems to never be encountered
      // OperMode_Task += 1;
    }

    clear_vram_page();
    clear_objects_page();

    DrawMushroomIcon();
    ScreenRoutineTask = SRT_UNK_14;
    return;
  }
  if (param_1 == SRT_UNK_14) {
    // Inlined: WriteTopScore
    expect(OperMode == OM_UNK_0);

    expect(OperMode_Task == OMT_0_UNK_1);
    // Inlined: WriteDigits
    draw_top_score_digits();

    OperMode_Task = OMT_0_UNK_2;
    return;
  }
#ifdef SMB2J_MODE
  if (param_1 == SRT_UNK_15) {
    // Inlined: DemoReset
    DemoTimer = 0x18;
    LoadAreaPointer();
    InitializeArea();

    // TODO: figure out for sure which opermode this is in
    switch (OperMode) {
    case OM_UNK_0: OperMode_Task = OMT_0_UNK_2; break;
    case OM_UNK_1: OperMode_Task = OMT_1_UNK_2; break;
    case OM_UNK_3: OperMode_Task = OMT_3_UNK_2; break;
    default: unreachable(); break;
    }
    return;
  }
#endif

  jmpengine_overflow(param_1);
}


// SMB:858b
// SM2MAIN:64eb
// Signature: [] -> []
void InitScreen(void) {
  MoveAllSpritesOffscreen();
  InitializeNameTables();
  if (OperMode != OM_UNK_0) {
    VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA;
  }
  // Note: Moved ScreenRoutineTask increment to caller
}


// SMB:859b
// SM2MAIN:64fb
// Signature: [] -> []
void SetupIntermediate(void) {
  const u8 bVar1 = PlayerStatus;
  const u8 bStack0000 = BackgroundColorCtrl;
  PlayerStatus = PLAYERSTATUS_SMALL;
  BackgroundColorCtrl = 2;
  GetPlayerColors();
  PlayerStatus = bVar1;
  BackgroundColorCtrl = bStack0000;
  // Note: Moved ScreenRoutineTask increment to caller
}


// SMB:85bf
// SM2MAIN:651f
// Signature: [] -> []
void GetAreaPalette(void) {
  switch (AreaType) {
  case AREA_WATER:       VRAM_Buffer_AddrCtrl = ADDRCTRL_WATERPALETTEDATA; break;
  case AREA_GROUND:      VRAM_Buffer_AddrCtrl = ADDRCTRL_GROUNDPALETTEDATA; break;
  case AREA_UNDERGROUND: VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA; break;
  case AREA_CASTLE:      VRAM_Buffer_AddrCtrl = ADDRCTRL_CASTLEPALETTEDATA; break;
  default: unreachable(); break;
  }

  // Note: Moved ScreenRoutineTask increment to caller
}


// SMB:85e3
// SM2MAIN:653f
// Signature: [] -> []
void GetBackgroundColor(void) {
  if (BackgroundColorCtrl != 0) {
    expect(BackgroundColorCtrl >= 4 && BackgroundColorCtrl < 8);

    u8 addrctrl;

    switch (BackgroundColorCtrl) {
    case 4: addrctrl = ADDRCTRL_VRAM_BUFFER1; break;
    case 5: addrctrl = ADDRCTRL_DAYSNOWPALETTEDATA; break;
    case 6: addrctrl = ADDRCTRL_NIGHTSNOWPALETTEDATA; break;
    case 7: addrctrl = ADDRCTRL_CASTLEPALETTEDATA; break;
    }

    VRAM_Buffer_AddrCtrl = addrctrl;
  }

  // Note: Moved ScreenRoutineTask increment to caller
  GetPlayerColors();
}


// SMB:85f1
// SM2MAIN:654d
// Signature: [] -> []
void GetPlayerColors(void) {
  static const u8 BackgroundColors[] = {
    0x22, 0x22, 0x0f, 0x0f, // used by area type if bg color ctrl not set,
    0x0f, 0x22, 0x0f, 0x0f, // used by background color control if set,
  };

  // Note: The original SMB2J has slightly different lookups here, because
  // the PlayerColors table would be overwritten depending on if Mario or Luigi was playing.
  // This has been unified to check the current player, which more closely resembles how SMB1 does it.

  // PatchCurrentPlayer captures what the value of CurrentPlayer was when PatchPlayerNamePal was called.
  // We currently have to do it this way in SMB2J, otherwise this may fail RAM tests.
  // This is demonstrated in SMB2J:
  // - Frame 0: first frame
  // - Frame 28: press SELECT to select Luigi
  //   - updates CurrentPlayer
  //   - DOESN'T call PatchPlayerNamePal
  //   - calls GetPlayerColors
  //
  // Frame 28 is the earliest frame the player can press SELECT.
  // This issue doesn't happen if SELECT is pressed on frame 29.
#ifdef SMB1_MODE
  const bool mario = CurrentPlayer == 0;
#endif
#ifdef SMB2J_MODE
  const bool mario = PatchCurrentPlayer == 0;
#endif

  const u8 idx = BackgroundColorCtrl != 0 ? BackgroundColorCtrl : AreaType;
  const u8 bgpal = BackgroundColors[idx];

  u8 pal1;
  u8 pal2;
  u8 pal3;

  if (mario) {
    // Mario
    pal1 = 0x16; pal2 = 0x27; pal3 = 0x18;
  } else {
    // Luigi
    pal1 = 0x30; pal2 = 0x27; pal3 = 0x19;
  }

  if (PlayerStatus == PLAYERSTATUS_FIREFLOWER) {
    // Fire flower (both Mario and Luigi)
    pal1 = 0x37; pal2 = 0x27; pal3 = 0x16;
  }

  VRAM1_DRAW(PPU_ADDR_PALETTE_SPR(0, 0),
             bgpal, pal1, pal2, pal3);
}


// SMB:865a
// SM2MAIN:65af
// Signature: [] -> []
void WriteBottomStatusLine(void) {
  WriteScoreAndCoinTally();

#ifdef SMB1_MODE
  const u8 world_number_display = WorldNumber + 1;
#endif
#ifdef SMB2J_MODE
  // Inlined: GetWorldNumForDisplay
  const u8 world_number_display = !HardWorldFlag ? WorldNumber + 1 : (WorldNumber & 3) + 10;
#endif

  const u8 level_number_display = LevelNumber + 1;

  VRAM1_DRAW(PPU_ADDR_NT0_XY(19, 3),
             world_number_display,
             BGTILE_DASH,
             level_number_display);

  // Note: Moved ScreenRoutineTask increment to caller
}


// SMB:86a8
// SM2MAIN:6617
// Signature: [] -> []
void DisplayIntermediate(void) {
  if (OperMode == OM_UNK_3) {

    expect(OperMode_Task == OMT_3_UNK_1);
#ifdef SMB1_MODE
    ScreenTimer = 0x12;
    WriteGameText(3);
    OperMode_Task = OMT_3_UNK_2;
#endif
#ifdef SMB2J_MODE
    WriteGameText(3);
    if (WorldNumber != 8) {
      OperMode_Task = OMT_3_UNK_2;
    } else {
      ScreenRoutineTask = SRT_UNK_15;
    }
#endif

  } else if (OperMode == OM_UNK_0) {

    expect(OperMode_Task == OMT_0_UNK_1);
    ScreenRoutineTask = SRT_UNK_8;

  } else if (OperMode == OM_UNK_1) {

    expect(OperMode_Task == OMT_1_UNK_1);

    if (AltEntranceControl != 0 || (AreaType != AREA_CASTLE && DisableIntermediate)) {
      ScreenRoutineTask = SRT_UNK_8;
      return;
    }

    DrawPlayer_Intermediate();
    WriteGameText(1);
    // Inlined: ResetScreenTimer
    ScreenTimer = 7;
    DisableScreenFlag = false;

    ScreenRoutineTask = SRT_UNK_7;

#ifdef SMB2J_MODE
    if (WorldNumber == 8) {
      ScreenRoutineTask = SRT_UNK_15;
      DisableScreenFlag = true;
    }

#endif
  } else {
    unreachable();
  }
}


// SMB:89e1
// SM2MAIN:68be
// Signature: [] -> []
void ColorRotation(void) {
  if ((FrameCounter & 7) != 0) {
    return;
  }

  if (VRAM_Buffer1_Offset > 0x30) {
    return;
  }

  static const u8 coin_palettes[6] = {
    0x27, 0x27, 0x27, 0x17, 0x07, 0x17
  };

  static const u8 palette_0[16] = { 0x0f, 0x0f, 0x0f, 0x0f, };
  static const u8 palette_2[16] = { 0x12, 0x17, 0x17, 0x17, };
  static const u8 palette_3[16] = { 0x0f, 0x0f, 0x1c, 0x00, };

  expect(ColorRotateOffset < 6);
  expect(is_areatype_valid(AreaType));

  // Rotate the second palette color in particular. This is the coin/block color.
  VRAM1_DRAW(PPU_ADDR_PALETTE_BG(3, 0),
             palette_0[AreaType],
             coin_palettes[ColorRotateOffset],
             palette_2[AreaType],
             palette_3[AreaType]);

  ColorRotateOffset += 1;

  if (ColorRotateOffset >= 6) {
    ColorRotateOffset = 0;
  }
}

static inline void draw_block_metatile(const u16 mt_x, const u16 mt_y, const enum block_gfx_idx idx) {
  const u8 x  = mt_x % 16;
  const u8 y  = mt_y + MT_Y_TOP_MARGIN;
  const u8 nt = (mt_x & 0x10) == 0 ? 0 : 1;

  const u16 nametable = nt == 0 ? 0x2000 : 0x2400;
  const u16 addr = nametable + (y*2*32) + x*2;

  // BlockGfxData
  static const u8 block_tiles[_BMT_NUM][4] = {
    { BGTILE_BRICK_T,        BGTILE_BRICK_T,        BGTILE_BRICK,          BGTILE_BRICK },
    { BGTILE_BRICK,          BGTILE_BRICK,          BGTILE_BRICK,          BGTILE_BRICK },
    { BGTILE_BLOCK_EMPTY_TL, BGTILE_BLOCK_EMPTY_TR, BGTILE_BLOCK_EMPTY_BL, BGTILE_BLOCK_EMPTY_BR },
    { BGTILE_BLANK_0,        BGTILE_BLANK_0,        BGTILE_BLANK_0,        BGTILE_BLANK_0 },
    { BGTILE_BLANK_2,        BGTILE_BLANK_2,        BGTILE_BLANK_2,        BGTILE_BLANK_2 }
  };

  expect((addr & 0xff) < 256-32);

  VRAM1_DRAW(addr,      block_tiles[idx][0], block_tiles[idx][1]);
  VRAM1_DRAW(addr + 32, block_tiles[idx][2], block_tiles[idx][3]);
}

// Very similar to draw_block_metatile(), but uses the second VRAM Buffer normally used for drawing the area.
static inline void draw_block_metatile_vram2(const u16 mt_x, const u16 mt_y, const enum block_gfx_idx idx) {
  const u8 x  = mt_x % 16;
  const u8 y  = mt_y + MT_Y_TOP_MARGIN;
  const u8 nt = (mt_x & 0x10) == 0 ? 0 : 1;

  const u16 nametable = nt == 0 ? 0x2000 : 0x2400;
  const u16 addr = nametable + (y*2*32) + x*2;

  // BlockGfxData
  static const u8 block_tiles[_BMT_NUM][4] = {
    { BGTILE_BRICK_T,        BGTILE_BRICK_T,        BGTILE_BRICK,          BGTILE_BRICK },
    { BGTILE_BRICK,          BGTILE_BRICK,          BGTILE_BRICK,          BGTILE_BRICK },
    { BGTILE_BLOCK_EMPTY_TL, BGTILE_BLOCK_EMPTY_TR, BGTILE_BLOCK_EMPTY_BL, BGTILE_BLOCK_EMPTY_BR },
    { BGTILE_BLANK_0,        BGTILE_BLANK_0,        BGTILE_BLANK_0,        BGTILE_BLANK_0 },
    { BGTILE_BLANK_2,        BGTILE_BLANK_2,        BGTILE_BLANK_2,        BGTILE_BLANK_2 }
  };

  VRAM_Buffer2[0] = addr >> 8;
  VRAM_Buffer2[1] = addr & 0xff;
  VRAM_Buffer2[2] = 2;
  VRAM_Buffer2[3] = block_tiles[idx][0];
  VRAM_Buffer2[4] = block_tiles[idx][1];

  VRAM_Buffer2[5] = addr >> 8;
  VRAM_Buffer2[6] = (addr & 0xff) + 32;
  VRAM_Buffer2[7] = 2;
  VRAM_Buffer2[8] = block_tiles[idx][2];
  VRAM_Buffer2[9] = block_tiles[idx][3];

  VRAM_Buffer2[10] = 0;
}


// SMB:8a4d
// SM2MAIN:692a
void RemoveCoin_Axe(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06] -> []
  // Reworked to use metatile coordinates instead of pointer

  // Inlined: PutBlockMetatile
  // Replaces the coin or axe metatile with a blank one
  // The blank one is different if underwater
  if (AreaType != AREA_WATER) {
    draw_block_metatile_vram2(mt_x, mt_y, BMT_VOID);
  } else {
    draw_block_metatile_vram2(mt_x, mt_y, BMT_VOID_UNDERWATER);
  }

  VRAM_Buffer_AddrCtrl = ADDRCTRL_VRAM_BUFFER2;
}


// SMB:8e19
// SM2MAIN:6c92
// Signature: [] -> []
void InitializeNameTables(void) {
#ifdef SMB1_MODE
  NameTableSelect = 0;
#endif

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

  VRAM_Buffer1_Offset = 0;
  VRAM_Buffer1[0] = 0;
  HorizontalScroll = 0;
  VerticalScroll = 0;
}


static void TopScoreCheck(const u8 score[6]) {
  // scan the digits from left to right
  for (int i = 0; i < 6; i++) {
      const u8 player_digit = score[i];
      const u8 top_digit = ScoreDigits_Top[i];
      if (player_digit < top_digit) {
          // definitely below than top score
          return;
      }
      if (player_digit > top_digit) {
          // definitely above top score
          break;
      }
  }

  // new (or equal) top score!
  for (int i = 0; i < 6; i++) {
    ScoreDigits_Top[i] = score[i];
  }
}


// SMB:8f97
// SM2MAIN:6e08
// Signature: [] -> []
void UpdateTopScore(void) {
  TopScoreCheck(&ScoreDigits_Player1[0]);
#ifdef SMB1_MODE
  TopScoreCheck(&ScoreDigits_Player2[0]);
#endif
}


// SMB:8fcf
// SM2MAIN:c592
// Signature: [] -> []
void InitializeGame(void) {
#ifdef SMB2J_MODE
  CompletedWorlds = 0;
  HardWorldFlag = false;
  CurrentPlayer = 0;
  PatchPlayerNamePal();

  // Inlined: SetupMenuCursor
  MenuCursorTemplate[3] = MenuCursorTiles[0];
  MenuCursorTemplate[5] = MenuCursorTiles[1];

  // Draw a star for each beaten game on the title screen

  for (int i = 0; i < 12; i++) {
    TitleScreenGfxData[0x33 + i] = i < GamesBeatenCount ? 0xf1 : 0x26;
  }
  for (int i = 12; i < 24; i++) {
    TitleScreenGfxData[0x4d + i-12] = i < GamesBeatenCount ? 0xf1 : 0x26;
  }
#endif

  // Inlined: InitializeMemory
  clear_zero_one_pages();
  clear_spritedata();
  clear_vram_page();
  clear_objects_page();
  clear_blockbuffers();
  clear_extra1();
  clear_extra2();
  initialize_sound_memory();

  DemoTimer = 0x18;
  LoadAreaPointer();
  InitializeArea();
}


// SMB:8fe4
// SM2MAIN:6e39
// Signature: [] -> []
void InitializeArea(void) {
  // Inlined: InitializeMemory
  clear_zero_one_pages();
  clear_spritedata();
  clear_vram_page();
  clear_objects_page();
  clear_blockbuffers();
  clear_extra1();
  initialize_timers();

  ScreenLeft = HalfwayPage << 8;
  if (AltEntranceControl != 0) {
    ScreenLeft = EntrancePage << 8;
  }

  // Note: clear_extra1() sets this to 0
  // Doing it here again to be explicit
  CurrentColumnPos = 0;

  CurrentPageLoc = ScreenLeft >> 8;

  // Note: BackloadingFlag behaves like a boolean when read. The original would set this to exactly ScreenLeft_PageLoc. Our port tests non-zero and assigns a boolean (0 or 1).
  BackloadingFlag = (ScreenLeft >> 8) != 0;

  GetScreenPosition();

  const bool screenright_is_even_page = (ScreenRight & 0x100) == 0;

  CurrentNTAddr = screenright_is_even_page ? 0x2080 : 0x2480;
  BlockBufferColumnPos = screenright_is_even_page ? 0 : 16;
  AreaObjectLength[0] -= 1;
  AreaObjectLength[1] -= 1;
  AreaObjectLength[2] -= 1;
  ColumnSets = 0xb;
#ifdef SMB1_MODE
  GetAreaDataAddrs();
  if (PrimaryHardMode || (WorldNumber >= 4 && (WorldNumber != 4 || LevelNumber >= 2))) {
    SecondaryHardMode = true;
  }
#endif
#ifdef SMB2J_MODE
  if (FileListNumber != 3) {
    GetAreaDataAddrs();
  } else {
    AltHard_GetAreaDataAddrs();
  }
  if (HardWorldFlag || (WorldNumber >= 3 && (WorldNumber != 3 || LevelNumber >= 3))) {
    SecondaryHardMode = true;
  }
#endif
  if (HalfwayPage != 0) {
    PlayerEntranceCtrl = 2;
  }
  AreaMusicQueue = MUSIC_AREA_SILENCE;
  DisableScreenFlag = true;
#ifdef SMB2J_MODE
  LoadPhysicsData();
#endif

  // Note: Moved OperMode_Task assignment to caller
}


// SMB:9061
// SM2MAIN:c5db
// Signature: [] -> []
void PrimaryGameSetup(void) {
  FetchNewGameTimerFlag = true;
  PlayerSize = 1;
  NumberofLives = 2;
#ifdef SMB1_MODE
  OffScr_NumberofLives = 2;
#endif
  SecondaryGameSetup();
}


// SMB:9071
// SM2MAIN:6eb9
// Signature: [] -> []
void SecondaryGameSetup(void) {
  DisableScreenFlag = false;
#ifdef SMB2J_MODE
  WindFlag = false;
  FlagpoleMusicFlag = 0;
#endif

  clear_vram_page();

  GameTimerExpiredFlag = false;
  DisableIntermediate = false;
  BackloadingFlag = false;
  BalPlatformAlignment = -1;
  NameTableSelect = (ScreenLeft & 0x100) ? 1 : 0;
  GetAreaMusic();
  SprShuffleAmt[2] = 0x38;
  SprShuffleAmt[1] = 0x48;
  SprShuffleAmt[0] = 0x58;

  Player_SprDataOffset = 1*4;
  for (int i = 0; i < 7; i++) {
    // 12 18 24 30 36 42 48
    Enemy_SprDataOffset[i] = (2*6 + i*6)*4;
  }
  for (int i = 0; i < 2; i++) {
    // 54 58
    Block_SprDataOffset[i] = (9*6 + i*4)*4;
  }
  Bubbles[0].Bubble_SprDataOffset = 9*4;
  Bubbles[1].Bubble_SprDataOffset = 62*4;
  Bubbles[2].Bubble_SprDataOffset = 63*4;
  Fireballs[0].FBall_SprDataOffset = 10*4;
  Fireballs[1].FBall_SprDataOffset = 11*4;

#ifdef SMB1_MODE
  SPRITE_Y(0, 0)    = 24;
  SPRITE_TILE(0, 0) = STILE_SPRITE0TEST;
  SPRITE_ATTR(0, 0) = SPRATTR_DRAWBEHIND | 3;
  SPRITE_X(0, 0)    = 88;

  // NES note: there was a call here to "DoNothing2", which, well, does nothing

  Sprite0HitDetectFlag = true;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag += 1;
#endif

  // NES note: there was a call here to "DoNothing1" ("DoNothing" in SMB2J), which appears to set an unused variable
  // The disassembly by doppelganger claims it's residual code
  // We'll inline it here
  // This could potentially be accessed by get_metatile(), so we're still setting it to avoid a regression
  Unused_0x6C7[2] = 0xff;

  // Note: Moved OperMode_Task assignment to caller
}

// SMB:90ed
// SM2MAIN:6f2d
// Signature: [] -> []
void GetAreaMusic(void) {
  if (OperMode == OM_UNK_0) {
    return;
  }

  if ((AltEntranceControl != 2) && ((PlayerEntranceCtrl == 6) || (PlayerEntranceCtrl == 7))) {
    AreaMusicQueue = MUSIC_AREA_PIPEINTRO;
    return;
  }

  if (CloudTypeOverride) {
    AreaMusicQueue = MUSIC_AREA_CLOUD;
    return;
  }

  switch (AreaType) {
  case 0: AreaMusicQueue = MUSIC_AREA_WATER; break;
  case 1: AreaMusicQueue = MUSIC_AREA_GROUND; break;
  case 2: AreaMusicQueue = MUSIC_AREA_UNDERGROUND; break;
  case 3: AreaMusicQueue = MUSIC_AREA_CASTLE; break;
  default: unreachable(); break;
  }
}


// SMB:9131
// SM2MAIN:6f71
// Signature: [] -> []
void Entrance_GameTimerSetup(void) {
  // NES Note: $07 is technically an input to this function. However, it's a bug.
  // This function is always called from a jumptable, which sets $07 to the high byte of the function (0x91 or 0x6f depending on SMB1 or SMB2J)
  // It's eventually passed to SetupBubble.

  VerticalForceDown = 0x28;
  PlayerFacingDir = DIR_RIGHT;
  Player_State = PLAYERSTATE_UNK_0;

  // the memory was cleared from earlier in the original
  expect(Player_CollisionBits == 0);
  Player_CollisionBits = PLAYER_COLLISIONBIT_ALL;

  HalfwayPage = 0;
  SwimmingFlag = AreaType == AREA_WATER;

  expect(PlayerEntranceCtrl < 8);
  expect(AltEntranceControl < 4);

  switch (AltEntranceControl) {
  case 0:
  case 1:
  {
    static const u8 starting_xpos[2] = {0x28,0x18};
    static const u16 starting_ypos[8] = {0x0100,0x0120,0x01b0,0x0150,0x0100,0x0100,0x01b0,0x01b0};
    static const bool bg_priority[8]   = {0,1,0,0,0,0,0,0};

    Player_X = ScreenLeft & 0xff00;
    Player_X += starting_xpos[AltEntranceControl];
    Player_Y = starting_ypos[PlayerEntranceCtrl];
    Player_SprAttrib = bg_priority[PlayerEntranceCtrl] ? 0x20 : 0;
    break;
  }

  case 2:
    Player_X = ScreenLeft & 0xff00;
    Player_X += 0x38;
    Player_Y = 0x01f0;
    Player_SprAttrib = 0x20;
    break;

  case 3:
    Player_X = ScreenLeft & 0xff00;
    Player_X += 0x28;
    Player_Y = 0x0100;
    Player_SprAttrib = 0;
    break;
  }

  // NES note: The GetPlayerColors subroutine sets the X register to the vram offset.
  // The eventual call to SetupBubble is the only place that indirectly uses it.
  // We've extracted it out to the caller because it's a bug.
  // This always seems to be 0 (TODO: verify this)
  u8 buggy_argument_1 = VRAM_Buffer1_Offset;

  GetPlayerColors();

  if (GameTimerSetting != 0 && FetchNewGameTimerFlag) {
    // Initialize the game timer

    // NES note: inlined from GameTimerData
    static const u16 times[] = {0, 401, 301, 201};

    expect(GameTimerSetting <= sizeof(times)/sizeof(times[0]));

    const u16 time = times[GameTimerSetting];

    GameTimerDisplay[0] = (time / 100) % 10;
    GameTimerDisplay[1] = (time / 10) % 10;
    GameTimerDisplay[2] = (time) % 10;

    FetchNewGameTimerFlag = false;
    StarInvincibleTimer = 0;
  }

  if (JoypadOverride != 0) {
    Player_State = PLAYERSTATE_UNK_3;

    // Inlined: InitBlock_XY_Pos
    Blocks[0].Block_X = Player_X + 8;
    Blocks[0].Block_X &= 0xfff0;
    Block_PageLoc2[0] = (Blocks[0].Block_X >> 8);
    Blocks[0].Block_Y = (Player_Y & 0xff00) + 0xf0;

    Setup_Vine(5, 0);

    // The X register was set to 5 as an argument to Setup_Vine. It becomes the new buggy argument.
    // I'm unsure if this could ever be used, unless a modded ROM has Mario climbing a vine underwater or something.
    buggy_argument_1 = 5;
  }

  if (AreaType == AREA_WATER) {
    // $07 is passed here.
    const u8 buggy_argument_2 = ssw(0x91, 0x6f);
    SetupBubble_buggy(buggy_argument_1, buggy_argument_2);
  }

  GameEngineSubroutine = GR_UNK_7;
}


// SMB:91cd
// SM2MAIN:700f
// Signature: [] -> []
void PlayerLoseLife(void) {
  DisableScreenFlag = true;
#ifdef SMB1_MODE
  Sprite0HitDetectFlag = false;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag = 0;
#endif
  EventMusicQueue = MUSIC_EVENT_STOP;
  NumberofLives -= 1;
  if (NumberofLives >= 0x80) {
    OperMode = OM_UNK_3;
    OperMode_Task = OMT_3_UNK_0;
    return;
  }
  u8 bVar1 = WorldNumber * 2;
  if ((LevelNumber & 2) != 0) {
    bVar1 += 1;
  }
  bVar1 = HalfwayPageNybbles[bVar1];
  if ((LevelNumber & 1) == 0) {
    bVar1 >>= 4;
  }

  const u16 halfway_x = (bVar1 & 0xf) * 0x100;

  HalfwayPage = 0;
  if (ScreenLeft >= halfway_x) {
    HalfwayPage = halfway_x >> 8;
  }

#ifdef SMB1_MODE
  TransposePlayers();
#endif
  ContinueGame();
}


// SMB:9218
// SM2MAIN:7057
// Signature: [] -> []
void GameOverMode(void) {
  const u8 param_1 = OperMode_Task;
  if (param_1 == OMT_3_UNK_0) {
    SetupGameOver();
    return;
  }
  if (param_1 == OMT_3_UNK_1) {
    ScreenRoutines();
    return;
  }
  if (param_1 == OMT_3_UNK_2) {
    RunGameOver();
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:9224
// SM2MAIN:7063
// Signature: [] -> []
void SetupGameOver(void) {
  ScreenRoutineTask = SRT_UNK_0;
#ifdef SMB1_MODE
  Sprite0HitDetectFlag = false;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag = 0;
  ContinueMenuSelect = 0;
#endif
  EventMusicQueue = MUSIC_EVENT_GAMEOVER;
  DisableScreenFlag = true;
  expect(OperMode_Task == OMT_3_UNK_0);
  OperMode_Task = OMT_3_UNK_1;
}


// SMB:9237
// SM2MAIN:7079
// Signature: [] -> []
void RunGameOver(void) {
  DisableScreenFlag = false;
#ifdef SMB1_MODE
  if ((SavedJoypadBits1 & BUTTON_START) != 0) {
    TerminateGame();
    return;
  }
#endif
#ifdef SMB2J_MODE
  if (WorldNumber != 8) {
    GameOverMenu();
    return;
  }
#endif
  if (ScreenTimer == 0) {
    TerminateGame();
  }
}


// SMB:9248
// SM2MAIN:708d
// Signature: [] -> []
void TerminateGame(void) {
  EventMusicQueue = MUSIC_EVENT_STOP;
#ifdef SMB1_MODE
  if (!TransposePlayers()) {
    ContinueGame();
    return;
  }
  ContinueWorld = WorldNumber;
#endif
  ScreenTimer = 0;
  OperMode = OM_UNK_0;
  OperMode_Task = OMT_0_START;
}


// SMB:9264
// SM2MAIN:709d
// Signature: [] -> []
void ContinueGame(void) {
  LoadAreaPointer();
  PlayerSize = 1;
  FetchNewGameTimerFlag = true;
  TimerControl = 0;
  PlayerStatus = PLAYERSTATUS_SMALL;
  GameEngineSubroutine = GR_UNK_0;
  OperMode = OM_UNK_1;
  OperMode_Task = OMT_1_START;
}


// SMB:9716
// SM2MAIN:756d
// Signature: [A] -> []
void KillEnemies(const u8 param_1) {
  for (int i = 0; i < 5; i++) {
    if (actor_is(i, param_1)) {
      actor_deactivate(i);
    }
  }
}


// SMB:aedc
// SM2MAIN:7a37
// Signature: [] -> []
void GameMode(void) {
  const u8 param_1 = OperMode_Task;

  if (param_1 == OMT_1_UNK_0) {
    InitializeArea();
    expect(OperMode == OM_UNK_1);
    OperMode_Task = OMT_1_UNK_1;
    return;
  }
  if (param_1 == OMT_1_UNK_1) {
    ScreenRoutines();
    return;
  }
  if (param_1 == OMT_1_UNK_2) {
    SecondaryGameSetup();
    expect(OperMode == OM_UNK_1);
    OperMode_Task = OMT_1_UNK_3;
    return;
  }
  if (param_1 == OMT_1_UNK_3) {
    GameCoreRoutine();
    return;
  }
#ifdef SMB2J_MODE
  if (param_1 == OMT_1_UNK_4) {
    GameModeDiskRoutines();
    return;
  }
#endif
  jmpengine_overflow(param_1);
}


// SMB:aeea
// SM2MAIN:7a47
// Signature: [] -> []
void GameCoreRoutine(void) {
#ifdef SMB1_MODE
  if (CurrentPlayer != 0) {
    // Assign joypad 2's inputs to joypad 1
    SavedJoypadBits1 = SavedJoypadBits2;
  }
#endif
  poison_u8(SavedJoypadBits2);

  GameRoutines();

  poison_u8(SavedJoypadBits1);

  expect(is_opermodetask_valid());

  // NES note: this would compare OperMode_Task < 3, or OperMode_Task < 4 for SMB2J.
  // This is changed to be more explicit.
  // TODO: trim this down to eliminate needless checks.

#define CONTINUE_ON(opermode, opermodetask) \
    if (OperMode == (opermode) && OperMode_Task == (opermodetask)) { doreturn = false; }

  bool doreturn = true;

  CONTINUE_ON(OM_UNK_0, OMT_0_UNK_3);
  CONTINUE_ON(OM_UNK_1, OMT_1_UNK_3);
  CONTINUE_ON(OM_UNK_2, OMT_2_UNK_3);
  CONTINUE_ON(OM_UNK_2, OMT_2_UNK_4);

#ifdef SMB2J_MODE
  CONTINUE_ON(OM_UNK_0, OMT_0_UNK_5);
  CONTINUE_ON(OM_UNK_2, OMT_2_UNK_5);
#endif

  if (doreturn) {
    return;
  }

#undef CONTINUE_ON

  ProcFireball_Bubble();

  for (int i = 0; i < 6; i++) {
    EnemiesAndLoopsCore(i);
    FloateyNumbersRoutine(i);
  }

  GetPlayerOffscreenBits();
  RelativePlayerPosition();
  PlayerGfxHandler();
  BlockObjMT_Updater();
  BlockObjectsCore(1);
  BlockObjectsCore(0);
  MiscObjectsCore();
  ProcessCannons();
  ProcessWhirlpools();
  FlagpoleRoutine();
  RunGameTimer();
  ColorRotation();
#ifdef SMB2J_MODE
  if (FileListNumber != 0) {
    SimulateWind();
  }
#endif

  bool do_cycle = true;

  // NES Note: The game intends to compare if the page is less than 2, with CMP #$02 and BPL.
  // The comparison to 0x8200 implements the likely unintended signed comparsion.

  if (Player_Y < 0x200 || Player_Y >= 0x8200) {
    if (StarInvincibleTimer == 0) {
      // Inlined: ResetPalStar
      Player_SprAttrib &= 0xfc;
      do_cycle = false;
    } else if ((StarInvincibleTimer == 4) && (IntervalTimerControl == 0)) {
      GetAreaMusic();
    }
  }

  if (do_cycle) {
    if (StarInvincibleTimer < 8) {
      CyclePlayerPalette(FrameCounter >> 3);
    } else {
      CyclePlayerPalette(FrameCounter >> 1);
    }
  }

  PreviousA_B_Buttons = A_B_Buttons;
  Left_Right_Buttons = BUTTON_NONE;
  UpdScrollVar();
}


// SMB:af6f
// SM2MAIN:7acb
// Signature: [] -> []
void UpdScrollVar(void) {
  if (VRAM_Buffer_AddrCtrl == ADDRCTRL_VRAM_BUFFER2) {
    return;
  }

  if (AreaParserTaskNum == 0) {
    // NES note: This function normally returns early if >= 128+32
    // This case isn't likely or intentional (it might not even be possible)
    expect_weak(ScrollThirtyTwo < 128+32);

    if (ScrollThirtyTwo >= 32) {
      ScrollThirtyTwo -= 32;
      VRAM_Buffer2_Offset = 0;
      AreaParserTaskHandler();
    }
  } else {
    AreaParserTaskHandler();
  }
}


// SMB:af93
// SM2MAIN:7aef
// Signature: [] -> []
void ScrollHandler(void) {
  // Standing on a platform scrolls the screen
  Player_X_Scroll += Platform_X_Scroll;

  if (ScrollLock == 0 && Player_Pos_ForScroll >= 0x50 && SideCollisionTimer == 0 && (Player_X_Scroll > 0 || Player_X_Scroll == -128)) {
    // Player_X_Scroll is 1..127, or -128

    i8 bVar1 = Player_X_Scroll;

    if (Player_Pos_ForScroll < 0x70) {
      if (bVar1 != 1) {
        bVar1 -= 1;
        // between 1 and 127 inclusive
      }
    }

    ScrollScreen((u8)bVar1);
  } else {
    ScrollAmount = 0;
    ChkPOffscr();
  }
}


// SMB:afc4
// SM2MAIN:7b20
// Signature: [Y] -> []
void ScrollScreen(const u8 amount) {
  ScrollAmount = amount;
  ScrollThirtyTwo += amount;

  ScreenLeft += amount;

  HorizontalScroll = ScreenLeft & 0xff;

  NameTableSelect = (ScreenLeft & 0x100) ? 1 : 0;

  GetScreenPosition();
  ScrollIntervalTimer = 8;
  ChkPOffscr();
}


// SMB:b000
// SM2MAIN:7b58
// Signature: [] -> []
void ChkPOffscr(void) {
  const u8 bits = GetXOffscreenBits(Player_X);

  const bool b1 = (bits & 0x80) != 0;
  const bool b2 = (bits & 0x20) != 0;

  if (b1) {
    Player_X = ScreenLeft;

    if (Left_Right_Buttons != BUTTON_R) {
      Player_X_Speed = 0;
    }
  } else if (b2) {
    Player_X = ScreenRight - 0x10;

    if (Left_Right_Buttons != BUTTON_L) {
      Player_X_Speed = 0;
    }
  }

  Platform_X_Scroll = 0;
}


// SMB:b038
// SM2MAIN:7b90
// Signature: [] -> []
void GetScreenPosition(void) {
  const u16 screen_width = 256;

  ScreenRight = ScreenLeft + screen_width - 1;

  // NES note: register A is set to ScreenRight_PageLoc. InitializeArea would use this.
}



// SMB:b04a
// SM2MAIN:7ba2
// Signature: [] -> []
void GameRoutines(void) {
  const u8 param_1 = GameEngineSubroutine;
  if (param_1 == GR_UNK_0) {
    Entrance_GameTimerSetup();
    return;
  }
  if (param_1 == GR_UNK_1) {
    Vine_AutoClimb();
    return;
  }
  if (param_1 == GR_UNK_2) {
    SideExitPipeEntry();
    return;
  }
  if (param_1 == GR_UNK_3) {
    VerticalPipeEntry();
    return;
  }
  if (param_1 == GR_UNK_4) {
    FlagpoleSlide();
    return;
  }
  if (param_1 == GR_UNK_5) {
    PlayerEndLevel();
    return;
  }
  if (param_1 == GR_UNK_6) {
    PlayerLoseLife();
    return;
  }
  if (param_1 == GR_UNK_7) {
    PlayerEntrance();
    return;
  }
  if (param_1 == GR_UNK_8) {
    PlayerCtrlRoutine();
    return;
  }
  if (param_1 == GR_UNK_9) {
    PlayerChangeSize();
    return;
  }
  if (param_1 == GR_UNK_10) {
    PlayerInjuryBlink();
    return;
  }
  if (param_1 == GR_UNK_11) {
    PlayerDeath();
    return;
  }
  if (param_1 == GR_UNK_12) {
    PlayerFireFlower();
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:b069
// SM2MAIN:7bc1
// Signature: [] -> []
void PlayerEntrance(void) {
  u8 bVar1;

  if (AltEntranceControl == 2) {
    if (JoypadOverride == 0) {
      // Inlined: MovePlayerYAxis
      add_low_wraparound(&Player_Y, 0xff);

      if ((Player_Y & 0xff) > 0x90) {
        return;
      }
    } else {
      if (VineHeight != 0x60) {
        return;
      }
      DisableCollisionDet = (Player_Y & 0xff) > 0x98;
      bVar1 = 1;
      if (DisableCollisionDet) {
        Player_State = PLAYERSTATE_UNK_3;
        bVar1 = 8;
        set_metatile(4, 11, MT_MOUNTAIN_R);
      }
      AutoControlPlayer(bVar1);
      if ((Player_X & 0xff) < 0x48) {
        return;
      }
    }
  } else {
    if ((Player_Y & 0xff) < 0x30) {
      AutoControlPlayer(0);
      return;
    }
    if ((PlayerEntranceCtrl == 6) || (PlayerEntranceCtrl == 7)) {
      if (Player_SprAttrib == 0) {
        AutoControlPlayer(1);
        return;
      }
      EnterSidePipe();
      ChangeAreaTimer -= 1;
      if (ChangeAreaTimer != 0) {
        return;
      }
      DisableIntermediate = true;
      NextArea();
      return;
    }
  }
  JoypadOverride = 0;
  AltEntranceControl = 0;
  DisableCollisionDet = false;
  PlayerFacingDir = DIR_RIGHT;
  GameEngineSubroutine = GR_UNK_8;
}


// SMB:b0e6
// SM2MAIN:7c3e
// Signature: [A] -> []
void AutoControlPlayer(const u8 param_1) {
  SavedJoypadBits1 = param_1;
  PlayerCtrlRoutine();
}


// SMB:b0e9
// SM2MAIN:7c41
// Signature: [] -> []
void PlayerCtrlRoutine(void) {
  if (GameEngineSubroutine != GR_UNK_11) {
    if ((AreaType == AREA_WATER) && ((Player_Y < 0x100 || Player_Y >= 0x1d0))) {
      SavedJoypadBits1 = BUTTON_NONE;
    }
    A_B_Buttons        = SavedJoypadBits1 & (BUTTON_A | BUTTON_B);
    Up_Down_Buttons    = SavedJoypadBits1 & (BUTTON_U | BUTTON_D);
    Left_Right_Buttons = SavedJoypadBits1 & (BUTTON_L | BUTTON_R);
    if ((((SavedJoypadBits1 & BUTTON_D) != 0) && (Player_State == PLAYERSTATE_UNK_0)) && (Left_Right_Buttons != 0)) {
      Left_Right_Buttons = BUTTON_NONE;
      Up_Down_Buttons = BUTTON_NONE;
    }
  }
  PlayerMovementSubs();
  Player_BoundBoxCtrl = 1;
  if (PlayerSize == 0) {
    Player_BoundBoxCtrl = 0;
    if (CrouchingFlag) {
      Player_BoundBoxCtrl = 2;
    }
  }

  if (Player_X_Speed != 0) {
    Player_MovingDir = (Player_X_Speed >= 0) ? DIR_RIGHT : DIR_LEFT;
  }

  // This shouldn't be used for the rest of the frame
  poison_u8(SavedJoypadBits1);

  ScrollHandler();
  GetPlayerOffscreenBits();
  RelativePlayerPosition();

  set_player_boundingbox();

  PlayerBGCollision();

  if ((Player_Y & 0xff) >= 0x40) {
    expect(is_gameroutine_valid(GameEngineSubroutine));

    switch (GameEngineSubroutine) {
    case GR_UNK_4:
    case GR_UNK_6:
    case GR_UNK_8:
    case GR_UNK_9:
    case GR_UNK_10:
    case GR_UNK_11:
    case GR_UNK_12:
      Player_SprAttrib &= INVBITS_u8(SPRATTR_DRAWBEHIND);
      break;
    }
  }

  if ((i16)(Player_Y - 0x200) >= 0) {
    ScrollLock = 1;
    u16 cVar1 = 0x400;
    const bool cVar2 = CloudTypeOverride && !GameTimerExpiredFlag;

    if (cVar2) {
      if ((i16)(Player_Y - cVar1) >= 0) {
        JoypadOverride = 0;

        // Inlined: SetEntr
        AltEntranceControl = 3;
        ChgAreaMode();
      }
    } else {
      if (GameEngineSubroutine != GR_UNK_11) {
        if (!DeathMusicLoaded) {
          EventMusicQueue = MUSIC_EVENT_DEATH;
          DeathMusicLoaded = true;
        }
        cVar1 = 0x600;
      }
      if ((i16)(Player_Y - cVar1) >= 0) {
        if (EventMusicBuffer == 0) {
          GameEngineSubroutine = GR_UNK_6;
        }
      }
    }
  }
}


// SMB:b1c7
// SM2MAIN:7d1f
// Signature: [] -> []
void Vine_AutoClimb(void) {
  if (Player_Y < 0xe4) {
    // Inlined: SetEntr
    AltEntranceControl = 2;
    ChgAreaMode();
  } else {
    JoypadOverride = 8;
    Player_State = PLAYERSTATE_UNK_3;
    AutoControlPlayer(8);
  }
}


// SMB:b1e5
// SM2MAIN:7d3d
// Signature: [] -> []
void VerticalPipeEntry(void) {
  // Inlined: MovePlayerYAxis
  add_low_wraparound(&Player_Y, 1);

  ScrollHandler();
  ChangeAreaTimer -= 1;
  if (ChangeAreaTimer == 0) {
    if (WarpZoneControl != 0) {
      AltEntranceControl = 0;
    } else if (AreaType != AREA_CASTLE) {
      AltEntranceControl = 1;
    } else {
      AltEntranceControl = 2;
    }
    ChgAreaMode();
  }
}


// SMB:b206
// SM2MAIN:7d5e
// Signature: [] -> []
void SideExitPipeEntry(void) {
  EnterSidePipe();
  ChangeAreaTimer -= 1;
  if (ChangeAreaTimer == 0) {
    AltEntranceControl = 2;
    ChgAreaMode();
  }
}


// SMB:b213
// SM2MAIN:7d6b
// Signature: [] -> [A]
u8 ChgAreaMode(void) {
  DisableScreenFlag = true;
  expect(OperMode == OM_UNK_1);
  OperMode_Task = OMT_1_START;
#ifdef SMB1_MODE
  Sprite0HitDetectFlag = false;
#endif
#ifdef SMB2J_MODE
  IRQUpdateFlag = 0;
#endif
  return 0;
}


// SMB:b21f
// SM2MAIN:7d77
// Signature: [] -> []
void EnterSidePipe(void) {
  Player_X_Speed = 8;
  const bool bVar1 = (Player_X & 0xf) == 0;
  if (bVar1) {
    Player_X_Speed = 0;
  }
  AutoControlPlayer(!bVar1);
}


// SMB:b233
// SM2MAIN:7d8b
// Signature: [] -> []
void PlayerChangeSize(void) {
  if (TimerControl == 0xf8) {
    InitChangeSize();
  } else if (TimerControl == 0xc4) {
    DonePlayerTask();
  }
}


// SMB:b245
// SM2MAIN:7d9d
// Signature: [] -> []
void PlayerInjuryBlink(void) {
  if (TimerControl >= 0xf0) {
    if (TimerControl == 0xf0) {
      InitChangeSize();
    }
  } else if (TimerControl == 200) {
    DonePlayerTask();
  } else {
    PlayerCtrlRoutine();
  }
}


// SMB:b255
// SM2MAIN:7dad
// Signature: [] -> []
void InitChangeSize(void) {
  if (!PlayerChangeSizeFlag) {
    PlayerAnimCtrl = PlayerChangeSizeFlag;
    PlayerChangeSizeFlag = true;
    PlayerSize ^= 1;
  }
}


// SMB:b269
// SM2MAIN:7dc1
// Signature: [] -> []
void PlayerDeath(void) {
  if (TimerControl < 0xf0) {
    PlayerCtrlRoutine();
  }
}


// SMB:b273
// SM2MAIN:7dcb
// Signature: [] -> []
void DonePlayerTask(void) {
  TimerControl = 0;
  GameEngineSubroutine = GR_UNK_8;
}


// SMB:b27d
// SM2MAIN:7dd5
// Signature: [] -> []
void PlayerFireFlower(void) {
  if (TimerControl != 0xc0) {
    CyclePlayerPalette(FrameCounter >> 2);
  } else {
    DonePlayerTask();
    // Inlined: ResetPalStar
    Player_SprAttrib &= 0xfc;
  }
}


// SMB:b288
// SM2MAIN:7de0
// Signature: [A] -> []
void CyclePlayerPalette(const u8 param_1) {
  Player_SprAttrib = (Player_SprAttrib & 0xfc) | (param_1 & 3);
}


// SMB:b2a4
// SM2MAIN:7dfb
// Signature: [] -> []
void FlagpoleSlide(void) {
  u8 bVar1;

  if (actor_is(5, A_FLAGPOLE)) {
    Square1SoundQueue = FlagpoleSoundQueue;
    bVar1 = 0;
    FlagpoleSoundQueue = SOUND_SQ1_NONE;
    if ((Player_Y & 0xff) < 0x9e) {
      bVar1 = 4;
    }
    AutoControlPlayer(bVar1);
  } else {
    expect(GameEngineSubroutine == GR_UNK_4);
    GameEngineSubroutine = GR_UNK_5;
  }
}


// SMB:b2ca
// SM2MAIN:7e19
// Signature: [] -> []
void PlayerEndLevel(void) {
  AutoControlPlayer(1);
#ifdef SMB1_MODE
  if (((Player_Y & 0xff) >= 0xae) && (ScrollLock != 0)) {
    EventMusicQueue = MUSIC_EVENT_LEVELEND;
    ScrollLock = 0;
  }
#endif
#ifdef SMB2J_MODE
  if (((Player_Y & 0xff) >= 0xae)) {
    ScrollLock = 0;
    if (FlagpoleMusicFlag == 0) {
      EventMusicQueue = MUSIC_EVENT_LEVELEND;
      FlagpoleMusicFlag = 1;
    }
  }
#endif
  if (!player_collides_dir(DIR_RIGHT)) {
    if (StarFlagTaskControl == STARFLAGTASK_UNK_0) {
      StarFlagTaskControl = STARFLAGTASK_UNK_1;
    }
    Player_SprAttrib = 0x20;
  }
  if (StarFlagTaskControl != STARFLAGTASK_UNK_5) {
    return;
  }
  LevelNumber += 1;
#ifdef SMB1_MODE
  if (LevelNumber == 3 && CoinTallyFor1Ups >= Hidden1UpCoinAmts[WorldNumber]) {
    Hidden1UpFlag = true;
  }
#endif
#ifdef SMB2J_MODE
  if (LevelNumber == 3 && CoinTallyFor1Ups >= 10) {
    Hidden1UpFlag = true;
  }
#endif
  NextArea();
}


// SMB:b315
// SM2MAIN:7e66
// Signature: [] -> []
void NextArea(void) {
  AreaNumber += 1;

#ifdef SMB2J_MODE
  if (WorldNumber == 8 && LevelNumber == 4) {
    LevelNumber = 0;
    AreaNumber = 0;
  }
#endif

  LoadAreaPointer();
  FetchNewGameTimerFlag = true;
  HalfwayPage = ChgAreaMode();
  EventMusicQueue = MUSIC_EVENT_STOP;
}


// SMB:b329
// SM2MAIN:7e90
// Signature: [] -> []
void PlayerMovementSubs(void) {
  if (PlayerSize == 0) {
    if (Player_State == PLAYERSTATE_UNK_0) {
      CrouchingFlag = (Up_Down_Buttons & BUTTON_D) != 0;
    }
  } else {
    CrouchingFlag = false;
  }
  PlayerPhysicsSub();
  if (PlayerChangeSizeFlag) {
    return;
  }
  if (Player_State != PLAYERSTATE_UNK_3) {
    ClimbSideTimer = 0x18;
  }

  const u8 param_1 = Player_State;

  if (param_1 == PLAYERSTATE_UNK_0) {
    OnGroundStateSub();
    return;
  }
  if (param_1 == PLAYERSTATE_UNK_1) {
    JumpSwimSub();
    return;
  }
  if (param_1 == PLAYERSTATE_UNK_2) {
    FallingSub();
    return;
  }
  if (param_1 == PLAYERSTATE_UNK_3) {
    ClimbingSub();
    return;
  }
  jmpengine_overflow(param_1);
  return;

}


// SMB:b35a
// SM2MAIN:7ec1
// Signature: [] -> []
void OnGroundStateSub(void) {
  GetPlayerAnimSpeed();
  if (Left_Right_Buttons != 0) {
    PlayerFacingDir = left_right_buttons_as_dir();
  }
  ImposeFriction(Left_Right_Buttons);
  Player_X_Scroll = MovePlayerHorizontally();

#ifdef SMB2J_MODE
  if (FileListNumber != 0) {
    BlowPlayerAround();
  }
#endif
}


// SMB:b36d
// SM2MAIN:7edc
// Signature: [] -> []
void FallingSub(void) {
  VerticalForce = VerticalForceDown;
  LRAir();
}


// SMB:b376
// SM2MAIN:7ee5
// Signature: [] -> []
void JumpSwimSub(void) {
  if ((Player_Y_Speed >= 0)
      || (((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0
           && (DiffToHaltJump <= (u8)(JumpOrigin_Y - Player_Y))))) {
    VerticalForce = VerticalForceDown;
  }
  if (SwimmingFlag) {
    GetPlayerAnimSpeed();
    if ((Player_Y & 0xff) < 0x14) {
      VerticalForce = 0x18;
    }
    if (Left_Right_Buttons != BUTTON_NONE) {
      PlayerFacingDir = left_right_buttons_as_dir();
    }
  }
  LRAir();
}


// SMB:b3ac
// SM2MAIN:7f1b
// Signature: [] -> []
void LRAir(void) {
  if (Left_Right_Buttons != 0) {
    ImposeFriction(Left_Right_Buttons);
  }
  Player_X_Scroll = MovePlayerHorizontally();

#ifdef SMB2J_MODE
  if (FileListNumber != 0) {
    BlowPlayerAround();
  }
#endif

  if (GameEngineSubroutine == GR_UNK_11) {
    VerticalForce = 0x28;
  }
  MovePlayerVertically();
}


// SMB:b3cf
// SM2MAIN:7f3b
// Signature: [] -> []
void ClimbingSub(void) {
  add_16_8_frac(&Player_Y, &Player_Y_frac,
                Player_Y_Speed, Player_Y_Speed_frac);

  const u8 moving_dir = left_right_buttons_as_dir();

  if (player_collides_dir(moving_dir)) {
    if (ClimbSideTimer == 0) {
      ClimbSideTimer = 0x18;

      i8 add_by;

      if (player_collides_dir(moving_dir & DIR_RIGHT)) {
        add_by = PlayerFacingDir == DIR_RIGHT ? 14 : 4;
      } else {
        add_by = PlayerFacingDir != DIR_RIGHT ? -14 : -4;
      }

      Player_X += add_by;

      const bool left  = moving_dir & DIR_LEFT;
      const bool right = moving_dir & DIR_RIGHT;

      if (left) {
        PlayerFacingDir = DIR_RIGHT;
      } else if (right) {
        PlayerFacingDir = DIR_LEFT;
      }

      // Both left and right are pressed (a bug)
      if (left && right) {
        PlayerFacingDir = DIR_INVALID;
      }
    }
  } else {
    ClimbSideTimer = 0;
  }
}


// SMB:b450
// SM2MAIN:7fbc
// Signature: [] -> []
void PlayerPhysicsSub(void) {
  if (Player_State == PLAYERSTATE_UNK_3) {
    const u8 vertdir = up_down_buttons_as_vertdir();

    if (player_collides_vertdir(vertdir)) {
      if (player_collides_vertdir(vertdir & VERTDIR_TOP)) {
        Player_Y_Speed_frac = 32;
        Player_Y_Speed = -1;
        PlayerAnimTimerSet = 8;
      } else {
        Player_Y_Speed_frac = -1;
        Player_Y_Speed = 1;
        PlayerAnimTimerSet = 4;
      }
    } else {
      Player_Y_Speed_frac = 0;
      Player_Y_Speed = 0;
      PlayerAnimTimerSet = 4;
    }

    return;
  }

  const bool button_a_newly_pressed = ((A_B_Buttons & BUTTON_A) != 0) && ((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0);
  if ((JumpspringAnimCtrl == 0) && button_a_newly_pressed) {
    if (Player_State == PLAYERSTATE_UNK_0 || (SwimmingFlag && (JumpSwimTimer != 0 || (Player_Y_Speed >= 0)))) {
      JumpSwimTimer = 0x20;
      Player_Y_frac = 0;
      JumpOrigin_Y = Player_Y;
      Player_State = PLAYERSTATE_UNK_1;

      u8 bVar1;
      if (!SwimmingFlag) {
        const u8 xs = Player_XSpeedAbsolute;
        if (xs <= 8) {
          bVar1 = 0;
        } else if (xs < 16) {
          bVar1 = 1;
        } else if (xs <= 24) {
          bVar1 = 2;
        } else if (xs < 28) {
          bVar1 = 3;
        } else {
          bVar1 = 4;
        }
      } else {
        bVar1 = (Whirlpool_Flag == 0) ? 5 : 6;
      }

      DiffToHaltJump = 1;

      static const i8 init_mforce_lookup[7] = { 0,0,0,0,0,-128,0 };
      static const i8 player_yspd_lookup[7] = { -4,-4,-4,-5,-5,-2,-1 };

      if (MarioPhysics) {
        // Mario

        static const u8 jump_mforce_lookup[7] = { 0x20, 0x20, 0x1e, 0x28, 0x28, 0x0d, 0x04 };
        static const u8 fall_mforce_lookup[7] = { 0x70, 0x70, 0x60, 0x90, 0x90, 0x0a, 0x09 };

        VerticalForce = jump_mforce_lookup[bVar1];
        VerticalForceDown = fall_mforce_lookup[bVar1];
      } else {
        // Luigi (SMB2J only)

        static const u8 jump_mforce_lookup[7] = { 0x18, 0x18, 0x18, 0x22, 0x22, 0x0d, 0x04 };
        static const u8 fall_mforce_lookup[7] = { 0x42, 0x42, 0x3e, 0x5d, 0x5d, 0x0a, 0x09 };

        VerticalForce = jump_mforce_lookup[bVar1];
        VerticalForceDown = fall_mforce_lookup[bVar1];
      }

      Player_Y_Speed_frac = init_mforce_lookup[bVar1];
      Player_Y_Speed = player_yspd_lookup[bVar1];

      if (!SwimmingFlag) {
        Square1SoundQueue = (PlayerSize != 0) ? SOUND_SQ1_JUMP_SMALL : SOUND_SQ1_JUMP_BIG;
      } else {
        Square1SoundQueue = SOUND_SQ1_SWIM_OR_SQUISH;
        if ((Player_Y & 0xff) < 0x14) {
          Player_Y_Speed = 0;
        }
      }
    }
  }

  u8 bVar2 = 0;
  u8 bVar1 = 1;

  const bool same_direction = Left_Right_Buttons == Player_MovingDir;
  const bool holding_b = (A_B_Buttons & BUTTON_B) != 0;
  const bool running = same_direction && holding_b;

  if (Player_State == PLAYERSTATE_UNK_0) {
    // ProcPRun
    if ((AreaType != AREA_WATER)) {
      if (running) {
        RunningTimer = 10;
      }
      if (same_direction) {
        if (RunningTimer != 0) {
          bVar1 = 0;
        }
      }
    }
  } else if (Player_XSpeedAbsolute > 0x18) {
    bVar1 = 0;
  }

  bVar2 = (Player_State == PLAYERSTATE_UNK_0 && AreaType == AREA_WATER) ? 1 : 0;

  if (bVar1) {
    bVar2 += 1;
    if ((RunningSpeed != 0) || (Player_XSpeedAbsolute > 0x20)) {
      bVar1 = 2;
    }
  }

  static const i8 max_left_xspd_lookup[3] = { -0x28, -0x18, -0x10 };
  static const i8 max_right_xspd_lookup[3] = { 0x28, 0x18, 0x10 };

  // getxphy
  MaximumLeftSpeed  = max_left_xspd_lookup[bVar2];
  MaximumRightSpeed = max_right_xspd_lookup[bVar2];
  if (GameEngineSubroutine == GR_UNK_7) {
    MaximumRightSpeed = 12;
  }

  // NES note: In SMB2J, the code here is modified by LoadMarioPhysics/LoadLuigiPhysics.
  // LoadMarioPhysics patches with the ASL (0x0e) instruction
  // LoadLuigiPhysics patches with the RTS (0x60) instruction
  //
  // This effectively makes Luigi's physics skip increasing the friction while turning

  if (MarioPhysics) {
    // Mario

    static const u16 friction_adder_lookup[3] = { 0xe4, 0x98, 0xd0 };

    if (PlayerFacingDir == Player_MovingDir) {
      STORE_16(FrictionAdderHigh, FrictionAdderLow, friction_adder_lookup[bVar1]);
    } else {
      STORE_16(FrictionAdderHigh, FrictionAdderLow, friction_adder_lookup[bVar1]*2);
    }
  } else {
    // Luigi (SMB2J only)

    static const u16 friction_adder_lookup[3] = { 0xb4, 0x68, 0xa0 };

    STORE_16(FrictionAdderHigh, FrictionAdderLow, friction_adder_lookup[bVar1]);
  }
}


// SMB:b58f
// SM2MAIN:80fb
// Signature: [] -> []
void GetPlayerAnimSpeed(void) {
  if (Player_XSpeedAbsolute < 28) {
    PlayerAnimTimerSet = Player_XSpeedAbsolute < 14 ? 7 : 4;

    if ((SavedJoypadBits1 & INVBITS_u8(BUTTON_A)) != 0) {
      if ((SavedJoypadBits1 & (BUTTON_L | BUTTON_R)) == Player_MovingDir) {
        RunningSpeed = 0;
      } else if (Player_XSpeedAbsolute < 0xb) {
        Player_MovingDir = PlayerFacingDir;
        Player_X_Speed = 0;
        Player_X_Speed_frac = 0;
      }
    }
  } else {
    PlayerAnimTimerSet = 2;
    RunningSpeed = (i8)Player_XSpeedAbsolute;
  }
}


// SMB:b5cc
// SM2MAIN:8138
// Signature: [A] -> []
void ImposeFriction(const u8 dir) {
  bool go_left = true;

  if (player_collides_dir(dir)) {
    go_left = player_collides_dir(dir & DIR_RIGHT);
  } else {
    if (Player_X_Speed == 0) {
      Player_XSpeedAbsolute = 0;
      return;
    }

    go_left = Player_X_Speed < 0;
  }

  if (go_left) {
    // LeftFrict
    ADD_16_16(Player_X_Speed, Player_X_Speed_frac,
              FrictionAdderHigh, FrictionAdderLow);

    if (Player_X_Speed - MaximumRightSpeed >= 0) {
      Player_X_Speed = MaximumRightSpeed;
      Player_XSpeedAbsolute = (u8)MaximumRightSpeed;
      return;
    }
  } else {
    // RghtFrict
    SUB_16_16(Player_X_Speed, Player_X_Speed_frac,
              FrictionAdderHigh, FrictionAdderLow);

    if ((i8)(Player_X_Speed - MaximumLeftSpeed) < 0) {
      Player_X_Speed = MaximumLeftSpeed;
    }
  }

  if (Player_X_Speed < 0) {
    Player_XSpeedAbsolute = (u8)-Player_X_Speed;
  } else {
    Player_XSpeedAbsolute = (u8)Player_X_Speed;
  }
}


// SMB:b624
// SM2MAIN:8190
// Signature: [] -> []
void ProcFireball_Bubble(void) {
  expect(is_playerstatus_valid(PlayerStatus));

  if (PlayerStatus == PLAYERSTATUS_FIREFLOWER) {
    bool cond = true;
    cond &= (A_B_Buttons & BUTTON_B) != 0;
    cond &= (A_B_Buttons & BUTTON_B & PreviousA_B_Buttons) == 0;
    cond &= Fireballs[FireballCounter & 1].Fireball_State == 0;
    cond &= Player_Y >= 0x100 && Player_Y < 0x200;
    cond &= !CrouchingFlag;
    cond &= Player_State != PLAYERSTATE_UNK_3;

    if (cond) {
      Square1SoundQueue = SOUND_SQ1_FIREBALL;
      Fireballs[FireballCounter & 1].Fireball_State = 2;
      FireballThrowingTimer = PlayerAnimTimerSet;
      PlayerAnimTimer = PlayerAnimTimerSet - 1;
      FireballCounter += 1;
    }

    FireballObjCore(0);
    FireballObjCore(1);
  }

  if (AreaType == AREA_WATER) {
    for (int i = 2; i >= 0; i--) {
      BubbleCheck(i);
      RelativeBubblePosition(i);
      GetBubbleOffscreenBits(i);
      DrawBubble(i);
    }
  }
}


// SMB:b689
// SM2MAIN:81f5
// Signature: [X] -> []
void FireballObjCore(const u8 objoff) {
  // objoff is always 0 or 1

  if ((Fireballs[objoff].Fireball_State & 0x80) != 0) {
    RelativeFireballPosition(objoff);
    DrawExplosion_Fireball(objoff);
    return;
  }

  if (Fireballs[objoff].Fireball_State == 0) {
    return;
  }

  if (Fireballs[objoff].Fireball_State != 1) {
    Fireballs[objoff].Fireball_X = Player_X + 4;

    Fireballs[objoff].Fireball_Y = 0x0100 + (Player_Y & 0xff);

    // NES note: xspd_lookup[0] and [3] are bugs.
    // PlayerFacingDir may = 0 or 3 sometimes, so this goes out of bounds in the original.
    // The original lookup is FireballXSpdData[(u8)(PlayerFacingDir - 1)].
    const i8 xspd_lookup[4] = { -87, 64, -64, -122 };
    expect(PlayerFacingDir < 4);

    Fireballs[objoff].Fireball_X_Speed = xspd_lookup[PlayerFacingDir];
    Fireballs[objoff].Fireball_Y_Speed = 4;

    Fireballs[objoff].Fireball_BoundBoxCtrl = 7;
    Fireballs[objoff].Fireball_State -= 1;
  }

  const u8 in_r01 = 0;
  imposegravity_fireball(objoff, 0, 0x50, in_r01, 3);

  // Inlined: MoveObjectHorizontally
  add_16_8_frac_2(&Fireballs[objoff].Fireball_X,
                  &Fireballs[objoff].Fireball_X_frac,
                  Fireballs[objoff].Fireball_X_Speed * 16);

  RelativeFireballPosition(objoff);
  GetFireballOffscreenBits(objoff);
  GetFireballBoundBox(objoff);
  FireballBGCollision(objoff);
  if ((FBall_OffscreenBits & 0xcc) == 0) {
    FireballEnemyCollision(objoff);
    DrawFireball(objoff);
    return;
  }
  Fireballs[objoff].Fireball_State = 0;
}

static inline void check_and_setup_bubble(const u8 param_1, const bool random, const bool docheck, const bool bug) {
  bool setup_bubble = true;

  if (docheck) {
    if ((Bubbles[param_1].Bubble_Y & 0xff) != SPRITE_Y_OFFSCREEN) {
      setup_bubble = false;
    } else if (AirBubbleTimer != 0) {
      return;
    }
  }

  const u8 air_bubble_timer_lookup[] = {0x40, 0x20};
  const u8 bubble_mforce_data_lookup[] = {0xff, 0x50};

  const int idx = random ? 1 : 0;

  const u8 air_bubble_timer   = !bug ? air_bubble_timer_lookup[idx] : 4;
  const u8 bubble_mforce_data = !bug ? bubble_mforce_data_lookup[idx] : ssw(0xf9, 0x8d);

  if (setup_bubble) {
    const bool c = (PlayerFacingDir & DIR_RIGHT) != 0;
    // NES note: The carry flag causes the constant to be incremented by 1
    const u8 a = c ? (8 + 1) : 0;

    Bubbles[param_1].Bubble_X = Player_X;

    Bubbles[param_1].Bubble_X += a;

    Bubbles[param_1].Bubble_Y = 0x0100 + ((Player_Y + 8) & 0xff);

    AirBubbleTimer = air_bubble_timer;
  }

  // MoveBubl

  const u16 old_y = Bubbles[param_1].Bubble_Y;

  sub_16_8_frac_2(&Bubbles[param_1].Bubble_Y, &Bubbles[param_1].Bubble_Y_frac,
                  bubble_mforce_data);

  // Quirk: keep high byte unmodified
  set_16_hi(&Bubbles[param_1].Bubble_Y, old_y >> 8);

  if ((Bubbles[param_1].Bubble_Y & 0xff) < 0x20) {
    set_16_lo(&Bubbles[param_1].Bubble_Y, SPRITE_Y_OFFSCREEN);
  }
}

// SMB:b6f9
// SM2MAIN:8265
// Signature: [X] -> []
void BubbleCheck(const u8 objoff) {
  const bool docheck = true;
  const bool bug = false;
  check_and_setup_bubble(objoff, PseudoRandomBitReg[objoff + 1] & 1, docheck, bug);
}


// SMB:b70b
// SM2MAIN:8277
// Signature: [X, r07] -> []
void SetupBubble_buggy(const u8 buggy_argument_1, const u8 buggy_argument_2) {
  // This procedure is only ever called from Entrance_GameTimerSetup.
  // BubbleCheck falls through to SetupBubble, but we take care of that case in check_and_setup_bubble.

  // unused
  (void)buggy_argument_2;

  const bool random_unused = false;
  const bool docheck = false;
  const bool bug = true;
  check_and_setup_bubble(buggy_argument_1, random_unused, docheck, bug);
}


// SMB:b74f
// SM2MAIN:82bb
// Signature: [] -> []
void RunGameTimer(void) {
  if (OperMode == OM_UNK_0) {
    return;
  }

  if (GameTimerCtrlTimer != 0) {
    return;
  }


#ifdef SMB1_MODE
  if (Player_Y >= 0x200) {
    return;
  }
#endif
#ifdef SMB2J_MODE
  // NES note: For whatever reason, SMB2J decides to use BPL instead of BCS to branch.
  if (Player_Y >= 0x200 && Player_Y < 0x8200) {
    return;
  }
#endif

  expect(is_gameroutine_valid(GameEngineSubroutine));

  // GameEngineSubroutine >= 8 and GameEngineSubroutine != 11
  switch (GameEngineSubroutine) {
  case GR_UNK_8:
  case GR_UNK_9:
  case GR_UNK_10:
  case GR_UNK_12:
  {
    const bool is_time_up = GameTimerDisplay[0] == 0 && GameTimerDisplay[1] == 0 && GameTimerDisplay[2] == 0;
    if (is_time_up) {
      PlayerStatus = PLAYERSTATUS_SMALL;
      ForceInjury();
      GameTimerExpiredFlag = true;
    } else {
      if (GameTimerDisplay[0] == 1 && GameTimerDisplay[1] == 0 && GameTimerDisplay[2] == 0) {
        EventMusicQueue = MUSIC_EVENT_TIMERUNNINGOUT;
      }
      GameTimerCtrlTimer = 0x18;

      // Inlined: DigitsMathRoutine
      add_to_digits_6(&TimerDigits[0], -1);

      // Inlined: PrintStatusBarNumbers
      draw_timer_digits();
    }
    break;
  }
  }
}


// SMB:b7a4
// SM2MAIN:8310
// Signature: [X] -> []
void WarpZoneObject(const u8 objoff) {
  if (ScrollLock == 0) {
    return;
  }

  // This is strange, but it's how the original game does it.

  const u8 lock = (Player_Y >> 8) & Player_Y & 0xff;

  if (lock != 0) {
    return;
  }

#ifdef SMB1_MODE
  WarpZoneControl += 1;
#endif

  ScrollLock = 0;
  EraseEnemyObject(objoff);
}


// SMB:b7b8
// SM2MAIN:8321
// Signature: [] -> []
void ProcessWhirlpools(void) {
  if (AreaType != AREA_WATER) {
    return;
  }

  Whirlpool_Flag = 0;

  if (TimerControl != 0) {
    return;
  }

  for (int i = 4; i >= 0; i--) {
    const u8 length = Whirlpool_Length(i);

    const u16 player_x    = Player_X;
    const u16 whirlpool_x = Whirlpool_X(i);

    if (whirlpool_x < 256) {
      continue;
    }

    if (player_x < whirlpool_x) {
      continue;
    }

    const i16 diff = player_x - whirlpool_x;

    if (diff <= length) {
      if ((FrameCounter & 1) != 0) {
        if (diff > (length / 2)) {
          // On the right side of the whirlpool
          // Pull the player to the left
          Player_X -= 1;
        } else if (player_collides_dir(DIR_RIGHT)) {
          // On the left side of the whirlpool, with collision bit
          // Pull the player to the right
          Player_X += 1;
        }
      }

      Whirlpool_Flag = 1;

      const u8 in_r01 = 0;
      imposegravity_player(0, 0x10, in_r01, 1);

      return;
    }
  }
}


// SMB:b855
// SM2MAIN:83be
// Signature: [] -> []
void FlagpoleRoutine(void) {
  if (!actor_is(5, A_FLAGPOLE)) {
    return;
  }

  static const i32 amounts[5] = { 500, 200, 80, 40, 10 };

  if ((GameEngineSubroutine == GR_UNK_4) && (Player_State == PLAYERSTATE_UNK_3)) {
    if (((Actors[5].Enemy_Y & 0xff) >= 0xaa) || ((Player_Y & 0xff) >= 0xa2)) {
      bool cond = false;

#ifdef SMB2J_MODE
      cond = FlagpoleScore == 5;
#endif

      if (cond) {
        NumberofLives += 1;
        Square2SoundQueue = SOUND_SQ2_1UP;
      } else {
        expect(FlagpoleScore < 5);

        AddToScore(amounts[FlagpoleScore]);
      }
      GameEngineSubroutine = GR_UNK_5;
    } else {
      const bool bVar3 = (Player_Y & 0xff) >= 0xa2;
      const u8 bVar1 = (Actors[5].Enemy_Y_frac - 1) + bVar3;
      add_low_wraparound(&Actors[5].Enemy_Y, 1);
      add_low_wraparound(&Actors[5].Enemy_Y,
                         (Actors[5].Enemy_Y_frac != 0) || (bVar3 && bVar1 == 0));

      FlagpoleFNum_Y_f -= 0x1ff;

      Actors[5].Enemy_Y_frac = bVar1;
    }
  }
  GetEnemyOffscreenBits(5);
  RelativeEnemyPosition(5);
  FlagpoleGfxHandler(5);
}


// SMB:b8ba
// SM2MAIN:8431
// Signature: [X] -> []
void JumpspringHandler(const u8 objoff) {
  GetEnemyOffscreenBits(objoff);

  const u8 animctrl = JumpspringAnimCtrl;

  if ((TimerControl == 0) && (animctrl != 0)) {
    expect(animctrl < 5);

    if (animctrl <= 2) {
      add_low_wraparound(&Player_Y, 2);
    } else {
      sub_low_wraparound(&Player_Y, 2);
    }

    static const u8 ypos_lookup[4] = { 8, 16, 8, 0 };

    set_16_lo(&Actors[objoff].Enemy_Y,
              Actors[objoff].Jumpspring_FixedYPos + ypos_lookup[animctrl - 1]);

    if ((((animctrl != 1) && ((A_B_Buttons & BUTTON_A) != 0)) && ((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0))) {
      JumpspringForce = -12;

#ifdef SMB2J_MODE
      if (WorldNumber == 1 || WorldNumber == 2 || WorldNumber == 6) {
        JumpspringForce = -32;
      }
#endif
    }

    if (animctrl == 4) {
      Player_Y_Speed = JumpspringForce;
      JumpspringAnimCtrl = 0;
    }
  }

  RelativeEnemyPosition(objoff);
  EnemyGfxHandler(objoff);
  OffscreenBoundsCheck(objoff);
  if ((JumpspringAnimCtrl != 0) && (JumpspringTimer == 0)) {
    JumpspringTimer = 4;
    JumpspringAnimCtrl += 1;
  }
}


// SMB:b91e
// SM2MAIN:84aa
// Signature: [X, Y] -> []
void Setup_Vine(const u8 param_1, const u8 param_2) {
  // NES note: Y=0x60 is passed by CheckpointEnemyID. This is a bug.
  const bool bug = param_2 == 0x60;

  // also does expect_is_blockoff
  expect(param_2 < 4 || param_2 == 0x60);

  expect_is_enemyoff(param_1);

  actor_activate(param_1, A_VINE);

  if (!bug) {
    // Normal behavaior
    expect_is_blockoff(param_2);
    Actors[param_1].Enemy_X = Blocks[param_2].Block_X;
    Actors[param_1].Enemy_Y &= 0xff00;
    Actors[param_1].Enemy_Y |= Blocks[param_2].Block_Y & 0xff;
  } else {
    // The workaround is to resolve as the variables that would be accessed in the original game.
    // If Y == 0x60, then Block_X_Position[param_2] accesses address $EF,
    // which we've designated as a temporary register used the Gfx subroutines.
    Actors[param_1].Enemy_X = ((Fireballs[1].Fireball_Y & 0xff) << 8) + rEF;
    Actors[param_1].Enemy_Y &= 0xff00;   // The low byte of Enemy_Y is set to DigitModifier[3] in the original, which is always 0 unless preparing it for DigitsMathRoutine
  }

  if (VineFlagOffset == 0) {
    VineStart_Y_Position = (Actors[param_1].Enemy_Y & 0xff);
  }

  VineObjOffset[VineFlagOffset] = param_1;
  VineFlagOffset += 1;
  Square2SoundQueue = SOUND_SQ2_VINE;
}


// SMB:b94b
// SM2MAIN:84d7
// Signature: [X] -> []
void VineObjectHandler(const u8 objoff) {
  if (objoff != 5) {
    return;
  }

  // It's easier to assume these are the only two values.
  // It simplifies loops and lookups.
  expect(VineFlagOffset == 1 || VineFlagOffset == 2);

  const u8 checkheight = VineFlagOffset == 1 ? 0x30 : 0x60;

  if (VineHeight != checkheight) {
    if ((FrameCounter & 2) != 0) {
      sub_low_wraparound(&Actors[5].Enemy_Y, 1);
      VineHeight += 1;
    }
  }

  if (VineHeight >= 8) {
    RelativeEnemyPosition(5);
    GetEnemyOffscreenBits(objoff);

    DrawVine(0);
    if (VineFlagOffset == 2) {
      DrawVine(1);
    }

    if ((Enemy_OffscreenBits & 0xc) != 0) {
      if (VineFlagOffset == 2) {
        EraseEnemyObject(VineObjOffset[1]);
      }
      EraseEnemyObject(VineObjOffset[0]);

      // NES note: these are set to 0 because EraseEnemyObject always set the A register to 0
      VineHeight = 0;
      VineFlagOffset = 0;
    }

    if (VineHeight >= 0x20) {
      const struct blockbuffer_colli_result sVar6 = BlockBufferCollision_coords(27,
                                                                                Actors[5].Enemy_X,
                                                                                Actors[5].Enemy_Y);
      const u16 mt_x = sVar6.mt_x;
      const u16 mt_y = sVar6.mt_y;

      if (mt_y < 13) {
        if (get_metatile(mt_x, mt_y) == MT_0) {
          set_metatile(mt_x, mt_y, MT_SPECIAL_VINE);
        }
      }
    }
  }

#ifdef SMB2J_MODE

  const u16 xpos = Actors[5].Enemy_X;

  const i16 diff = xpos - ScreenLeft;

  if (diff < 0 || (diff % 256) < 9) {
    actor_deactivate(5);

    const u16 mt_x = xpos >> 4;

    for (int i = 0; i < 13; i++) {
      if (get_metatile(mt_x, i) == MT_SPECIAL_VINE) {
        set_metatile(mt_x, i, MT_0);
      }
    }
  }
#endif
}


// SMB:b9bc
// SM2MAIN:8587
// Signature: [] -> []
void ProcessCannons(void) {
  if (AreaType == AREA_WATER) {
    return;
  }

  for (int i = 2; i >= 0; i--) {
    bool chk_bb = true;

    if (!actor_is_active(i)) {
      const u8 rng = PseudoRandomBitReg[i + 1] & (!SecondaryHardMode ? 15 : 7);

      if (rng < 6) {
        if (Cannons[rng].Cannon_X >= 0x100) {
          if (Cannons[rng].Cannon_Timer != 0) {
            Cannons[rng].Cannon_Timer -= 1;
          } else if (TimerControl == 0) {
            // Fire cannon

            // Note: cannon timer is decremented after this
            Cannons[rng].Cannon_Timer = 14;

            Actors[i].Enemy_X = Cannons[rng].Cannon_X;

            Actors[i].Enemy_Y = 0x0100 + ((Cannons[rng].Cannon_Y - 8) & 0xff);
            actor_activate(i, A_BULLET_BILL_CANNON);
            actor_state_set_raw(i, ACTOR_STATE_NORMAL);
            Actors[i].Enemy_BoundBoxCtrl = 9;

            chk_bb = false;
          }
        }
      }
    }

    if (chk_bb) {
      if (actor_is(i, A_BULLET_BILL_CANNON)) {
        OffscreenBoundsCheck(i);
        if (actor_is_active(i)) {
          GetEnemyOffscreenBits(i);

          BulletBillHandler(i);
        }
      }
    }
  }
}


// SMB:ba33
// SM2MAIN:85fe
// Signature: [X] -> []
void BulletBillHandler(const u8 objoff) {
  if (TimerControl == 0) {
    if (actor_state_get_raw(objoff) == ACTOR_STATE_NORMAL) {
      if ((Enemy_OffscreenBits & 0xc) == 0xc) {
        EraseEnemyObject(objoff);
        return;
      }

      const struct_ncr00 sVar2 = PlayerEnemyDiff(objoff);

      if (sVar2.n) {
        Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
        Actors[objoff].Enemy_X_Speed = 0x18;
      } else {
        Actors[objoff].Enemy_MovingDir = DIR_LEFT;
        Actors[objoff].Enemy_X_Speed = -0x18;
      }

      if ((u8)(sVar2.r00 + 0x28 + sVar2.c) < 0x50) {
        EraseEnemyObject(objoff);
        return;
      }
      actor_state_set_raw(objoff, ACTOR_STATE_BULLETBILL_FIRING);
      Actors[objoff].EnemyFrameTimer = 10;
      Square2SoundQueue = SOUND_SQ2_KABOOM;
    }
    if (actor_state_is_defeated(objoff)) {
      MoveD_EnemyVertically(objoff);
    }
    MoveEnemyHorizontally(objoff);
  }
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  GetEnemyBoundBox(objoff);
  PlayerEnemyCollision(objoff);
  EnemyGfxHandler(objoff);
}


// SMB:ba94
// SM2MAIN:865f
// Signature: [r08] -> [C]
bool SpawnHammerObj(const u8 objoff) {
  u8 bVar2 = PseudoRandomBitReg[1] & 7;
  if (bVar2 == 0) {
    bVar2 = PseudoRandomBitReg[1] & 8;
  }

  // ofs = 4, 5, 6
  const u8 ofs = 4 + bVar2 / 3;

  // NES Note: `ofs < 6`, because the original would access Enemy_Flag[6],
  // which is out of bounds, yet does not overlap with other memory. It's always set to 0.

  if (ofs < 6 && actor_is_active(ofs)) {
    return false;
  }

  if (Miscs[bVar2].Misc_State != 0) {
    return false;
  }

  Miscs[bVar2].HammerEnemyOffset = objoff;
  Miscs[bVar2].Misc_State = 0x90;
  Miscs[bVar2].Misc_BoundBoxCtrl = 7;
  return true;
}


// SMB:bb38
// SM2MAIN:8703
// Signature: [X] -> []
void CoinBlock(const u8 param_1) {
  // NES Note: The carry flag is technically an input to this function. However, it's a bug.
  // This function is always called from a jumptable, which sets the carry flag (C) to false for jumptable indices < 0x80 (which CoinBlock always is)

  // Inlines FindEmptyMiscSlot

  JumpCoinMiscOffset = 8;

  for (int i = 8; i >= 6; i--) {
    if (Miscs[i].Misc_State == 0) {
      JumpCoinMiscOffset = i;
      break;
    }
  }

  Miscs[JumpCoinMiscOffset].Misc_X = Blocks[param_1].Block_X | 5;
  Miscs[JumpCoinMiscOffset].Misc_Y = 0x0100 + ((Blocks[param_1].Block_Y - 0x10) & 0xff);

  // NES Note: There's a bug where the carry flag is unmodified by FindEmptyMiscSlot.
  // It's usually set by this point, but in the below case, it's not.
  if (Miscs[8].Misc_State == 0) {
    sub_low_wraparound(&Miscs[JumpCoinMiscOffset].Misc_Y, 1);
  }

  // Inlined: JCoinC
  Miscs[JumpCoinMiscOffset].Misc_Y_Speed = -5;
  Miscs[JumpCoinMiscOffset].Misc_State = 1;
  Square2SoundQueue = SOUND_SQ2_COIN;
  GiveOneCoin();
  CoinTallyFor1Ups += 1;
}


// SMB:bac3
// SM2MAIN:868e
// Signature: [X] -> []
static inline void ProcHammerObj(const u8 objoff) {
  if (TimerControl == 0) {
    if ((Miscs[objoff].Misc_State & 0x7f) < 2) {
      const u8 in_r01 = 0xf;
      imposegravity_misc(objoff, 0, 0x10, in_r01, 4);

      // Inlined: MoveObjectHorizontally
      add_16_8_frac_2(&Miscs[objoff].Misc_X, &Miscs[objoff].Misc_X_frac,
                      Miscs[objoff].Misc_X_Speed * 16);

      PlayerHammerCollision(objoff);
    } else {
      const u8 owner = Miscs[objoff].HammerEnemyOffset;
      // owner is the wielder of the hammer.
      // It could be a hammer bro, bowser, or even a bloober (e.g. if you kill Bowser with a fireball at the end of World 6-4)

      if ((Miscs[objoff].Misc_State & 0x7f) == 2) {
        // SetHSpd
        Miscs[objoff].Misc_Y_Speed = -2;

        // Intended for a hammer bro, but could be other actor ids (see above note)
        actor_state_clear_hammerbro_throw_unchecked(owner);

        expect(Actors[owner].Enemy_MovingDir == DIR_RIGHT || Actors[owner].Enemy_MovingDir == DIR_LEFT);

        Miscs[objoff].Misc_X_Speed = Actors[owner].Enemy_MovingDir == DIR_RIGHT ? 16 : -16;
      }

      // SetHPos
      Miscs[objoff].Misc_State -= 1;

      Miscs[objoff].Misc_X = Actors[owner].Enemy_X + 2;

      Miscs[objoff].Misc_Y = 0x0100 + ((Actors[owner].Enemy_Y - 10) & 0xff);
    }
  }

  GetMiscOffscreenBits(objoff);
  RelativeMiscPosition(objoff);
  GetMiscBoundBox(objoff);
  DrawHammer(objoff);
}

// SMB:bba7
// SM2MAIN:8772
// Signature: [X] -> []
static inline void ProcJumpCoin(const u8 objoff) {
  if (Miscs[objoff].Misc_State == 1) {
    // JCoinRun
    const u8 in_r01 = 3;
    imposegravity_misc(objoff, 0, 0x50, in_r01, 6);

    if (Miscs[objoff].Misc_Y_Speed == 5) {
      Miscs[objoff].Misc_State += 1;
    }
  } else {
    Miscs[objoff].Misc_State += 1;

    Miscs[objoff].Misc_X += ScrollAmount;

    if (Miscs[objoff].Misc_State == 0x30) {
      Miscs[objoff].Misc_State = 0;
      return;
    }
  }

  RelativeMiscPosition(objoff);
  GetMiscOffscreenBits(objoff);
  GetMiscBoundBox(objoff);
  JCoinGfxHandler(objoff);
}

// SMB:bb96
// SM2MAIN:8761
// Signature: [] -> []
void MiscObjectsCore(void) {
  for (int i = 8; i >= 0; i--) {
    if (Miscs[i].Misc_State == 0) {
      continue;
    }

    if ((i8) Miscs[i].Misc_State < 0) {
      ProcHammerObj(i);
    } else {
      ProcJumpCoin(i);
    }
  }
}


// SMB:bbfe
// SM2MAIN:87c3
// Signature: [] -> []
void GiveOneCoin(void) {
  // Inlined: DigitsMathRoutine
  if (OperMode != OM_UNK_0) {
#ifdef SMB1_MODE
    if (CurrentPlayer == 0) {
      add_to_digits_6(&CoinDigits_Player1[0], 1);
    } else {
      add_to_digits_6(&CoinDigits_Player2[0], 1);
    }
#endif
#ifdef SMB2J_MODE
    add_to_digits_6(&CoinDigits_Player1[0], 1);
#endif
  }

  CoinTally += 1;
  if (CoinTally == 100) {
    CoinTally = 0;
    NumberofLives += 1;
    Square2SoundQueue = SOUND_SQ2_1UP;
  }

  AddToScore(20);
}


// SMB:bc27
// SM2MAIN:87e8
void AddToScore(const i32 amount) {
  // Old signature: [] -> []
  // Modified to accept addend

  // Inlined: DigitsMathRoutine
  if (OperMode != OM_UNK_0) {
#ifdef SMB1_MODE
    if (CurrentPlayer == 0) {
      add_to_digits_6(&ScoreDigits_Player1[0], amount);
    } else {
      add_to_digits_6(&ScoreDigits_Player2[0], amount);
    }
#endif

#ifdef SMB2J_MODE
    add_to_digits_6(&ScoreDigits_Player1[0], amount);
#endif
  }

  WriteScoreAndCoinTally();
}


// SMB:bc30
// SM2MAIN:87ed
// Signature: [] -> []
void WriteScoreAndCoinTally(void) {
  // Also called "GetSBNybbles" in the SMB1 disassembly

#ifdef SMB1_MODE
  // Inlined: WriteDigits
  if (CurrentPlayer == 0) {
    draw_player1_coin_digits();
    draw_player1_score_digits();
  } else {
    draw_player2_coin_digits();
    draw_player2_score_digits();
  }
#endif

#ifdef SMB2J_MODE
  // Inlined: WriteDigits
  draw_player1_coin_digits();
  draw_player1_score_digits();
#endif
}


// SMB:bc49
// SM2MAIN:8802
// Signature: [X] -> []
void SetupPowerUp(const u8 param_1) {
  actor_set_id(5, A_POWERUP);
  Actors[5].Enemy_X = Blocks[param_1].Block_X;
  Actors[5].Enemy_Y = 0x0100 + ((Blocks[param_1].Block_Y - 8) & 0xff);
  PwrUpJmp();
}


// SMB:bc60
// SM2MAIN:8819
// Signature: [] -> []
void PwrUpJmp(void) {
  expect(actor_is(5, A_POWERUP));
  actor_activate(5, A_POWERUP);
  actor_state_set_raw(5, ACTOR_STATE_POWERUP_ACTIVE);
  Actors[5].Enemy_BoundBoxCtrl = 3;
  if (PowerUpType == POWERUP_MUSHROOM || PowerUpType == POWERUP_FIREFLOWER) {
    expect(is_playerstatus_valid(PlayerStatus));

    switch (PlayerStatus) {
    case PLAYERSTATUS_SMALL:      PowerUpType = POWERUP_MUSHROOM; break;
    case PLAYERSTATUS_BIG:        PowerUpType = POWERUP_FIREFLOWER; break;
    case PLAYERSTATUS_FIREFLOWER: PowerUpType = POWERUP_FIREFLOWER; break;
    }
  }
  Actors[5].Enemy_SprAttrib = 0x20;
  Square2SoundQueue = SOUND_SQ2_POWERUP_BLOCK;
}


// SMB:bc85
// SM2MAIN:883e
void PowerUpObjHandler(const u8 objoff) {
  // Original signature: [] -> []
  // Note: This port accepts an objoff argument. The original hard-coded "5".

  if (actor_state_get_raw(objoff) == 0) {
    return;
  }

  if (actor_state_powerup_is_emerged(objoff)) {
    if (TimerControl == 0) {

      // NES note: The original SMB2J checks for PowerUpType == 5,
      // but it doesn't exist.
      // This port ignores it.

      expect(is_powerup_valid(PowerUpType));

      switch (PowerUpType) {
        case POWERUP_MUSHROOM:
        case POWERUP_1UP:
#ifdef SMB2J_MODE
        case POWERUP_POISONSHROOM:
#endif
          // Sliding

          MoveNormalEnemy(objoff);
          EnemyToBGCollisionDet(objoff);
          break;

        case POWERUP_STAR:
          // Bouncing

          MoveJumpingEnemy(objoff);
          EnemyJump(objoff);
          break;
      }
    }
  } else {
    u8 counter = actor_state_get_raw(objoff);

    if ((FrameCounter & 3) == 0) {
      sub_low_wraparound(&Actors[objoff].Enemy_Y, 1);

      if (counter > 0x10) {
        counter = 0x80;
        Actors[objoff].Enemy_X_Speed = 0x10;
        actor_state_powerup_set_emerged(objoff);
        Actors[objoff].Enemy_SprAttrib = 0;
        Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
      } else {
        counter += 1;
        actor_state_set_raw(objoff, counter);
      }
    }

    if (counter < 6) {
      return;
    }
  }

  RelativeEnemyPosition(objoff);
  GetEnemyOffscreenBits(objoff);
  GetEnemyBoundBox(objoff);
  DrawPowerUp(objoff);
  PlayerEnemyCollision(objoff);
  OffscreenBoundsCheck(objoff);
}


// SMB:bced
// SM2MAIN:88ae
void PlayerHeadCollision(const u8 param_1, const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [A, r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  Blocks[BlockOffsetToggle].Block_State = (PlayerSize == 0) ? 0x12 : 0x11;
  // Inlined: DestroyBlockMetatile
  draw_block_metatile(mt_x, mt_y, BMT_VOID);

  const u8 sprdataoff = BlockOffsetToggle;

  // These are only read from BlockObjMT_Updater.
  Block_Orig_YPos[sprdataoff] = mt_y * 16;
  Block_BBuf_Low[sprdataoff] = MTX_TO_R06(mt_x);

  const u8 mt = get_metatile(mt_x, mt_y);

  // Inlined: BlockBumpedChk

  if (metatile_is_itemblock(mt)) {
    Blocks[sprdataoff].Block_State = 0x11;
    if ((mt == MT_BRICK_2_COINS) || (mt == MT_BRICK_COINS)) {
      if (!BrickCoinTimerFlag) {
        BrickCoinTimer = 0xb;
        BrickCoinTimerFlag = true;
      }
      Block_Metatile[sprdataoff] = (BrickCoinTimer == 0) ? MT_BLOCK_EMPTY : mt;
    } else {
      Block_Metatile[sprdataoff] = MT_BLOCK_EMPTY;
    }
  } else {
    Block_Metatile[sprdataoff] = (PlayerSize == 0) ? MT_0 : mt;
  }

  // Inlined: InitBlock_XY_Pos
  Blocks[sprdataoff].Block_X = Player_X + 8;
  Blocks[sprdataoff].Block_X &= 0xfff0;
  Block_PageLoc2[sprdataoff] = (Blocks[sprdataoff].Block_X >> 8);

  const i8 yadderdata = (!CrouchingFlag && PlayerSize == 0) ? 0x4 : 0x12;
  Blocks[sprdataoff].Block_Y = Player_Y;
  add_low_wraparound(&Blocks[sprdataoff].Block_Y, yadderdata);
  Blocks[sprdataoff].Block_Y &= 0xfff0;

  set_metatile(mt_x, mt_y, MT_SPECIAL_BLOCKHIT);

  BlockBounceTimer = 0x10;

  if (Blocks[sprdataoff].Block_State == 0x11) {
    BumpBlock(mt_x, mt_y, param_1);
  } else {
    BrickShatter(mt_x, mt_y);
  }
  BlockOffsetToggle ^= 1;
}


// SMB:bd9b
// SM2MAIN:895c
void BumpBlock(const u16 mt_x, const u16 mt_y, const u8 mt) {
  // Note: Old signature was [r02, r05, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  bool bug = false;

  // NES note: We're reimplementing a bug here.
  // The call to `CheckTopOfBlock` might set $05 to a value between 0x20 and 0x28 inclusive.
  // The value in $05 is later used as an argument to `BlockBumpedChk`:
  //   LDA $05
  //   JSR BlockBumpedChk
  //
  // Unmodded ROMs for SMB1 and SMB2J will never match anything in `BlockBumpedChk` in this case,
  // because all values in the table it uses are >= 0x52.
#if 1
  // Start bug reimplementation here

  // -> CheckTopOfBlock
  if (mt_y > 0) {
    const u16 mt_y_above = mt_y - 1;
    if (get_metatile(mt_x, mt_y_above) == MT_COIN) {
      // -> RemoveCoin_Axe
      //   -> PutBlockMetatile

      bug = true;
    }
  }

  // End bug reimplementation here
#endif

  const u8 bVar2 = CheckTopOfBlock(mt_x, mt_y);
  Square1SoundQueue = SOUND_SQ1_BUMP;
  Blocks[bVar2].Block_X_Speed = 0;
  Blocks[bVar2].Block_Y_Speed_frac = 0;
  Player_Y_Speed = 0;
  Blocks[bVar2].Block_Y_Speed = -2;

  if (bug) {
    return;
  }

  // NES note: the original remapped the metatiles to indices in the jumptable list.
  // Instead, we'll just switch on the metatile itself.
  // The original lookup comes from the index in BlockBumpedChk() -> BrickQBlockMetatiles, which is optimized away in this port.

  switch (mt) {
  case MT_QUESTIONBLOCK_POWERUP:
  case MT_BRICK_2_POWERUP:
  case MT_BRICK_POWERUP:
    MushFlowerBlock(bVar2);
    break;

  case MT_QUESTIONBLOCK_COIN:
  case MT_HIDDEN_1COIN:
  case MT_BRICK_2_COINS:
  case MT_BRICK_COINS:
    CoinBlock(bVar2);
    break;

  case MT_HIDDEN_1UP:
  case MT_BRICK_2_1UP:
  case MT_BRICK_1UP:
    ExtraLifeMushBlock(bVar2);
    break;

  case MT_BRICK_2_VINE:
  case MT_BRICK_VINE:
    VineBlock();
    break;

  case MT_BRICK_2_STAR:
  case MT_BRICK_STAR:
    StarBlock(bVar2);
    break;

#ifdef SMB2J_MODE
  case MT_HIDDEN_POWERUP:
    MushFlowerBlock(bVar2);
    break;

  case MT_QUESTIONBLOCK_POISONSHROOM:
  case MT_HIDDEN_POISONSHROOM:
  case MT_BRICK_2_POISONSHROOM:
  case MT_BRICK_POISONSHROOM:
    PoisonMushBlock(bVar2);
    break;
#endif
  }
}


// SMB:bdd2
// SM2MAIN:899b
// Signature: [X] -> []
void MushFlowerBlock(const u8 param_1) {
  PowerUpType = POWERUP_MUSHROOM;
  SetupPowerUp(param_1);
}


// SMB:bdd5
// SM2MAIN:899e
// Signature: [X] -> []
void StarBlock(const u8 param_1) {
  PowerUpType = POWERUP_STAR;
  SetupPowerUp(param_1);
}


// SMB:bdd8
// SM2MAIN:89a4
// Signature: [X] -> []
void ExtraLifeMushBlock(const u8 param_1) {
  PowerUpType = POWERUP_1UP;
  SetupPowerUp(param_1);
}


// SMB:bddf
// SM2MAIN:89ab
// Signature: [] -> []
void VineBlock(void) {
  Setup_Vine(5, BlockOffsetToggle);
}


// SMB:be02
// SM2MAIN:89d3
void BrickShatter(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  const u8 sVar1 = CheckTopOfBlock(mt_x, mt_y);
  Block_RepFlag[sVar1] = 1;
  NoiseSoundQueue = SOUND_NOISE_BRICKSHATTER;
  SpawnBrickChunks(sVar1);
  Player_Y_Speed = -2;

  AddToScore(5);
}


// SMB:be1f
// SM2MAIN:89f0
u8 CheckTopOfBlock(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06, r07] -> [X]
  // Reworked to use metatile coordinates instead of pointer

  if (mt_y == 0) {
    return BlockOffsetToggle;
  }

  const u16 mt_y_above = mt_y - 1;

  if (get_metatile(mt_x, mt_y_above) != MT_COIN) {
    return BlockOffsetToggle;
  }

  set_metatile(mt_x, mt_y_above, MT_0);

  RemoveCoin_Axe(mt_x, mt_y_above);

  const u8 sprdataoffset_ctrl = BlockOffsetToggle;

  // Inlines SetupJumpCoin
  // Inlines FindEmptyMiscSlot

  JumpCoinMiscOffset = 8;

  for (int i = 8; i >= 6; i--) {
    if (Miscs[i].Misc_State == 0) {
      JumpCoinMiscOffset = i;
      break;
    }
  }

  Miscs[JumpCoinMiscOffset].Misc_X = Block_PageLoc2[sprdataoffset_ctrl] << 8;
  Miscs[JumpCoinMiscOffset].Misc_X |= (mt_x * 16 + 5) & 0xff;

  Miscs[JumpCoinMiscOffset].Misc_Y = 0x0100 + ((mt_y_above * 16 + 32) & 0xff);

  // NES note: carry quirk
  if (mt_x & 0x10) {
    add_low_wraparound(&Miscs[JumpCoinMiscOffset].Misc_Y, 1);
  }

  // Inlined: JCoinC
  Miscs[JumpCoinMiscOffset].Misc_Y_Speed = -5;
  Miscs[JumpCoinMiscOffset].Misc_State = 1;
  Square2SoundQueue = SOUND_SQ2_COIN;
  GiveOneCoin();
  CoinTallyFor1Ups += 1;

  return sprdataoffset_ctrl;
}


// SMB:be41
// SM2MAIN:8a12
// Signature: [X] -> []
void SpawnBrickChunks(const u8 param_1) {
  Block_Orig_XPos[param_1] = Blocks[param_1].Block_X & 0xff;

  Blocks[param_1].Block_X_Speed = -16;

  Blocks[param_1].Block_Y_Speed = -6;
  Blocks[param_1].Block_Y_Speed_frac = 0;

  Blocks[param_1 + 2].Block_X_Speed = -16;

  Blocks[param_1 + 2].Block_Y_Speed = -4;
  Blocks[param_1 + 2].Block_Y_Speed_frac = 0;

  Blocks[param_1 + 2].Block_X = Blocks[param_1].Block_X;
  set_16_lo(&Blocks[param_1 + 2].Block_Y, Blocks[param_1].Block_Y + 8);
}


// SMB:be70
// SM2MAIN:8a41
// Signature: [X] -> []
void BlockObjectsCore(const u8 objoff) {
  if (Blocks[objoff].Block_State == 0) {
    return;
  }

  const u8 bStack0000 = Blocks[objoff].Block_State & 0xf;

  if (bStack0000 == 1) {
    // Inlined: ImposeGravityBlock
    imposegravity_block(objoff, 0, 0x50, 0, 8);

    RelativeBlockPosition(objoff);
    GetBlockOffscreenBits(objoff);
    DrawBlock(objoff);

    if (((Blocks[objoff].Block_Y & 0xff) & 0xf) > 4) {
      Blocks[objoff].Block_State = 1;
    } else {
      Block_RepFlag[objoff] = 1;
      Blocks[objoff].Block_State = 0;
    }
    return;
  } else {
    // Inlined: ImposeGravityBlock
    imposegravity_block(objoff, 0, 0x50, 0, 8);

    // Inlined: MoveObjectHorizontally
    add_16_8_frac_2(&Blocks[objoff].Block_X, &Blocks[objoff].Block_X_frac,
                    Blocks[objoff].Block_X_Speed * 16);

    // Inlined: ImposeGravityBlock
    imposegravity_block(objoff + 2, 0, 0x50, 0, 8);

    // Inlined: MoveObjectHorizontally
    add_16_8_frac_2(&Blocks[objoff + 2].Block_X,
                    &Blocks[objoff + 2].Block_X_frac,
                    Blocks[objoff + 2].Block_X_Speed * 16);

    RelativeBlockPosition(objoff);
    GetBlockOffscreenBits(objoff);
    DrawBrickChunks(objoff);

    if ((Blocks[objoff].Block_Y >> 8) == 0) {
      Blocks[objoff].Block_State = bStack0000;
      return;
    }
    if ((Blocks[objoff + 2].Block_Y & 0xff) > 0xf0) {
      set_16_lo(&Blocks[objoff + 2].Block_Y, 0xf0);
    }
    if ((Blocks[objoff].Block_Y & 0xff) < 0xf0) {
      Blocks[objoff].Block_State = bStack0000;
    } else {
      Blocks[objoff].Block_State = 0;
    }
  }
}


// SMB:bed4
// SM2MAIN:8aa5
// Signature: [] -> []
void BlockObjMT_Updater(void) {
  for (int i = 1; i >= 0; i--) {
    if (VRAM_Buffer1[0] != 0) {
      continue;
    }

    if (Block_RepFlag[i] == 0) {
      continue;
    }

    // These are only written from PlayerHeadCollision.
    const u8 bbuf_lo = Block_BBuf_Low[i];
    const u8 ypos = Block_Orig_YPos[i];
    const u8 mt = Block_Metatile[i];

    const u16 mt_x = R06_TO_MTX_lossy(bbuf_lo);
    const u16 mt_y = ypos / 16;

    set_metatile(mt_x, mt_y, mt);

    // Inlined: ReplaceBlockMetatile
    // Inlined: WriteBlockMetatile
    // Inlined: PutBlockMetatile
    switch (mt) {
    case MT_0:
      draw_block_metatile(mt_x, mt_y, BMT_VOID);
      break;
    case MT_BRICK_2:
      draw_block_metatile(mt_x, mt_y, BMT_BRICK_2);
      break;
    case MT_BRICK:
      draw_block_metatile(mt_x, mt_y, BMT_BRICK);
      break;
    case MT_BRICK_2_COINS:
      draw_block_metatile(mt_x, mt_y, BMT_BRICK_2);
      break;
    case MT_BRICK_COINS:
      draw_block_metatile(mt_x, mt_y, BMT_BRICK);
      break;
    default:
      draw_block_metatile(mt_x, mt_y, BMT_BLOCK_EMPTY);
      break;
    }

    Block_ResidualCounter += 1;

    Block_RepFlag[i] = 0;
  }
}


// SMB:bf02
// SM2MAIN:8ad3
// Signature: [X] -> [A]
i8 MoveEnemyHorizontally(const u8 param_1) {
  // Inlined: MoveObjectHorizontally

  const u8 old_x = Actors[param_1].Enemy_X & 0xff;

  const i32 speed_16 = Actors[param_1].Enemy_X_Speed * 16;

  add_16_8_frac_2(&Actors[param_1].Enemy_X, &Actors[param_1].Enemy_X_frac,
                  speed_16);

  return (Actors[param_1].Enemy_X & 0xff) - old_x;
}


// SMB:bf09
// SM2MAIN:8ada
// Signature: [] -> [A]
i8 MovePlayerHorizontally(void) {
  if (JumpspringAnimCtrl != 0) {
    return (i8)JumpspringAnimCtrl;
  }

  // Inlined: MoveObjectHorizontally

  const u8 old_x = (Player_X & 0xff);

  const i32 speed_16 = Player_X_Speed * 16;

  add_16_8_frac_2(&Player_X, &Player_X_frac,
                  speed_16);

  return (Player_X & 0xff) - old_x;
}


// SMB:bf4d
// SM2MAIN:8b1e
// Signature: [] -> []
void MovePlayerVertically(void) {
  if ((TimerControl != 0) || (JumpspringAnimCtrl == 0)) {
    // Inlined: ImposeGravitySprObj
    imposegravity_player(0, VerticalForce, 0, 4);
  }
}


// SMB:bf63
// SM2MAIN:8b34
// Signature: [X] -> []
void MoveD_EnemyVertically(const u8 objoff) {
  if (actor_state_get_raw(objoff) == ACTOR_STATE_SPINY_EGG) {
    expect_weak(actor_is(objoff, A_SPINY));

    // Inlined: SetXMoveAmt
    // Inlined: ImposeGravitySprObj
    imposegravity_enemy(objoff, 0, 0x20, 0, 3);
    return;
  }

  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0x3d, 0, 3);
}


// SMB:bf70
// SM2MAIN:8b41
// Signature: [X] -> []
void MoveRedPTroopaDown(const u8 objoff) {
  imposegravity_enemy(objoff, 0, 3, 6, 2);
}


// SMB:bf75
// SM2MAIN:8b46
// Signature: [X] -> []
void MoveRedPTroopaUp(const u8 objoff) {
  imposegravity_enemy(objoff, 1, 3, 6, 2);
}


// SMB:bf8c
// SM2MAIN:8b5d
// Signature: [X] -> []
void MoveEnemySlowVert(const u8 objoff) {
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0xf, 0, 2);
}


// SMB:bf92
// SM2MAIN:8b63
// Signature: [X] -> []
void MoveJ_EnemyVertically(const u8 objoff) {
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0x1c, 0, 3);
}


// SMB:bfb4
// SM2MAIN:8b85
// Signature: [X] -> []
void MovePlatformDown(const u8 objoff) {
  const u8 bVar1 = actor_is(objoff, A_LARGEPLATFORM_DROP) ? 9 : 5;
  imposegravity_enemy(objoff, 0, bVar1, 10, 3);
}


// SMB:bfb7
// SM2MAIN:8b88
// Signature: [X] -> []
void MovePlatformUp(const u8 objoff) {
  const u8 bVar1 = actor_is(objoff, A_LARGEPLATFORM_DROP) ? 9 : 5;
  imposegravity_enemy(objoff, 1, bVar1, 10, 3);
}


// SMB:c047
// SM2MAIN:8c23
// Signature: [X] -> []
void EnemiesAndLoopsCore(const u8 objoff) {
  u8 idx_original;
  if (actor_get_duplicate_backref(objoff, &idx_original)) {
    // Deactivate the duplicate actor if the original is deactivated
    if (!actor_is_active(idx_original)) {
      actor_deactivate(objoff);
    }
    return;
  } 

  if (actor_is_active(objoff)) {
    RunEnemyObjectsCore(objoff);
    return;
  }

  if ((AreaParserTaskNum & 7) != 7) {
    ProcLoopCommand(objoff);
  }
}


// SMB:c08c
// SM2MAIN:8c77
// Signature: [Y] -> []
void ExecGameLoopback(const u8 param_1) {
  Player_X -= 0x400;
  CurrentPageLoc -= 4;

  ScreenLeft -= 0x400;
  ScreenRight -= 0x400;

  AreaObjectPageLoc -= 4;
  EnemyObjectPageSel = false;
  AreaObjectPageSel = false;
  EnemyDataOffset = 0;
  EnemyObjectPageLoc = 0;
  AreaDataOffset = AreaDataOfsLoopback[param_1];
}


// SMB:c0cc
// SM2MAIN:8cb7
// Signature: [X] -> []
void ProcLoopCommand(const u8 objoff) {
  do {
    if (LoopCommand != 0 && CurrentColumnPos == 0) {
      for (int idx = ssw(0xb,0xc)-1; idx >= 0; idx--) {
        if (WorldNumber != LoopCmdWorldNumber[idx] || CurrentPageLoc != LoopCmdPageNumber[idx]) {
          continue;
        }

        if ((Player_Y & 0xff) == LoopCmdYPosition[idx] && Player_State == PLAYERSTATE_UNK_0) {
          MultiLoopCorrectCntr += 1;
        }

#ifdef SMB1_MODE
        if (WorldNumber != 6) {
          if ((Player_Y & 0xff) != LoopCmdYPosition[idx] || Player_State != PLAYERSTATE_UNK_0) {
            ExecGameLoopback(idx);
            KillAllEnemies();
          }
          MultiLoopPassCntr = 0;
          MultiLoopCorrectCntr = 0;
          LoopCommand = 0;
          break;
        }
#endif

        MultiLoopPassCntr += 1;
    #ifdef SMB1_MODE
        const u8 cmp_val = 3;
    #endif
    #ifdef SMB2J_MODE
        const u8 cmp_val = MultiLoopCount[idx];
    #endif
        if (MultiLoopPassCntr == cmp_val) {
          if (MultiLoopCorrectCntr != cmp_val) {
            ExecGameLoopback(idx);
            KillAllEnemies();
          }
          MultiLoopPassCntr = 0;
          MultiLoopCorrectCntr = 0;
        }
        LoopCommand = 0;
        break;
      }
    }

    u8 bVar4 = EnemyDataOffset;
    if (EnemyFrenzyQueue != 0) {
      actor_activate(objoff, EnemyFrenzyQueue);
      actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
      EnemyFrenzyQueue = 0;
      // Inlined: InitEnemyObject
      actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
      CheckpointEnemyID(objoff);
      return;
    }

    if (EnemyData[EnemyDataOffset] == 0xff) {
      // CheckFrenzyBuffer
      bVar4 = EnemyFrenzyBuffer;
      if (EnemyFrenzyBuffer == 0) {
        if (VineFlagOffset != 1) {
          return;
        }
        bVar4 = A_VINE;
      }
      actor_set_id(objoff, bVar4);
      // Inlined: InitEnemyObject
      actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
      CheckpointEnemyID(objoff);
      return;
    }

    if ((((EnemyData[EnemyDataOffset] & 0xf) != 0xe) && (objoff >= 5))
        && ((EnemyData[(u8)(EnemyDataOffset + 1)] & 0x3f) != 0x2e)) {
      return;
    }

    const u8 bVar5 = EnemyDataOffset + 1;
    if ((char)EnemyData[bVar5] < 0 && !EnemyObjectPageSel) {
      EnemyObjectPageSel = true;
      EnemyObjectPageLoc += 1;
    }

    if ((EnemyData[EnemyDataOffset] & 0xf) != 0xf || EnemyObjectPageSel) {
      Actors[objoff].Enemy_X = EnemyObjectPageLoc << 8;
      Actors[objoff].Enemy_X += EnemyData[bVar4] & 0xf0;

      const u16 sr = ScreenRight;
      const u16 ex = Actors[objoff].Enemy_X;

      if (sr <= ex) {
        const u16 sr_ahead = ((sr + 0x30) / 16) * 16;

        if (sr_ahead < ex) {
          // CheckFrenzyBuffer
          bVar4 = EnemyFrenzyBuffer;
          if (EnemyFrenzyBuffer == 0) {
            if (VineFlagOffset != 1) {
              return;
            }
            bVar4 = A_VINE;
          }
          actor_set_id(objoff, bVar4);
          // Inlined: InitEnemyObject
          actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
          CheckpointEnemyID(objoff);
          return;
        }

        const u8 bVar1 = EnemyData[bVar4];
        Actors[objoff].Enemy_Y = 0x0100 + ((bVar1 * 0x10) & 0xff);
        if ((u8)(bVar1 * 0x10) != 0xe0) {
          if ((EnemyData[bVar5] & 0x40) != 0 && !SecondaryHardMode) {
            EnemyDataOffset += 2;
            EnemyObjectPageSel = false;
            return;
          }
          bVar4 = EnemyData[bVar5] & 0x3f;
          if (is_actor_groupenemy(bVar4)) {
            HandleGroupEnemies(bVar4);
            return;
          }
          if (bVar4 == A_GOOMBA && PrimaryHardMode) {
            bVar4 = A_BUZZY_BEETLE;
          }
          actor_activate(objoff, bVar4);
          // Inlined: InitEnemyObject
          actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
          CheckpointEnemyID(objoff);
          if (!actor_is_active(objoff)) {
            return;
          }
          EnemyDataOffset += 2;
          EnemyObjectPageSel = false;
          return;
        }
      } else if ((EnemyData[bVar4] & 0xf) != 0xe) {
        CheckThreeBytes();
        return;
      }

      bool cond = WorldNumber == (EnemyData[(u8)(bVar4 + 2)] >> 5);

#ifdef SMB2J_MODE
      cond |= WorldNumber == 8;
#endif

      if (cond) {
        AreaPointer = EnemyData[(u8)(bVar4 + 1)];
        EntrancePage = EnemyData[(u8)(bVar4 + 2)] & 0x1f;
      }

      EnemyDataOffset += 1;
      EnemyDataOffset += 2;
      EnemyObjectPageSel = false;
      return;
    }

    EnemyObjectPageLoc = EnemyData[bVar5] & 0x3f;
    EnemyDataOffset += 2;
    EnemyObjectPageSel = true;
  } while (true);
}


// SMB:c250
// SM2MAIN:8e34
// Signature: [] -> []
void CheckThreeBytes(void) {
  if ((EnemyData[EnemyDataOffset] & 0xf) == 0xe) {
    EnemyDataOffset += 1;
  }
  EnemyDataOffset += 2;
  EnemyObjectPageSel = false;
}


// SMB:c26c
// SM2MAIN:8e50
// Signature: [X] -> []
void CheckpointEnemyID(const u8 param_1) {
  const u8 actor_id = actor_get_id(param_1);

  expect(is_actor_valid(actor_id));
  expect(!is_actor_groupenemy(actor_id));

  if (is_actor_enemy(actor_id)) {
    add_low_wraparound(&Actors[param_1].Enemy_Y, 8);
    Actors[param_1].EnemyOffscrBitsMasked = 1;
  }

  // For most of these, param_1 = objoff ($08)
  // exceptions may be:
  // Enemy_ID = 0,2,6 (HandleGroupEnemies)
  const u8 objoff = param_1;

  if (actor_id == 0) {
    InitNormalEnemy(objoff);
    return;
  }
  if (actor_id == 1) {
    InitNormalEnemy(objoff);
    return;
  }
  if (actor_id == 2) {
    InitNormalEnemy(objoff);
    return;
  }
  if (actor_id == 3) {
    InitRedKoopa(objoff);
    return;
  }
  if (actor_id == 4) {
#ifdef SMB2J_MODE
    InitPiranhaPlant(objoff);
#endif
    return;
  }
  if (actor_id == 5) {
    InitHammerBro(objoff);
    return;
  }
  if (actor_id == 6) {
    InitGoomba(objoff);
    return;
  }
  if (actor_id == 7) {
    InitBloober(objoff);
    return;
  }
  if (actor_id == 8) {
    InitBulletBill(objoff);
    return;
  }
  if (actor_id == 9) {
    return;
  }
  if (actor_id == 10) {
    InitCheepCheep(objoff);
    return;
  }
  if (actor_id == 0xb) {
    InitCheepCheep(objoff);
    return;
  }
  if (actor_id == 0xc) {
    InitPodoboo(objoff);
    return;
  }
  if (actor_id == 0xd) {
    InitPiranhaPlant(objoff);
    return;
  }
  if (actor_id == 0xe) {
    InitJumpGPTroopa(objoff);
    return;
  }
  if (actor_id == 0xf) {
    InitRedPTroopa(objoff);
    return;
  }
  if (actor_id == 0x10) {
    InitHorizFlySwimEnemy(objoff);
    return;
  }
  if (actor_id == 0x11) {
    InitLakitu(objoff);
    return;
  }
  if (actor_id == 0x12) {
    InitEnemyFrenzy(objoff);
    return;
  }
  if (actor_id == 0x13) {
    return;
  }
  if (actor_id == 0x14) {
    InitEnemyFrenzy(objoff);
    return;
  }
  if (actor_id == 0x15) {
    InitEnemyFrenzy(objoff);
    return;
  }
  if (actor_id == 0x16) {
    InitEnemyFrenzy(objoff);
    return;
  }
  if (actor_id == 0x17) {
    InitEnemyFrenzy(objoff);
    return;
  }
  if (actor_id == 0x18) {
    EndFrenzy(objoff);
    return;
  }
  if (actor_id == 0x19) {
    return;
  }
  if (actor_id == 0x1a) {
    return;
  }
  if (actor_id == 0x1b) {
    InitShortFirebar(objoff);
    return;
  }
  if (actor_id == 0x1c) {
    InitShortFirebar(objoff);
    return;
  }
  if (actor_id == 0x1d) {
    InitShortFirebar(objoff);
    return;
  }
  if (actor_id == 0x1e) {
    InitShortFirebar(objoff);
    return;
  }
  if (actor_id == 0x1f) {
    InitLongFirebar(objoff);
    return;
  }
  if (actor_id == 0x20) {
    return;
  }
  if (actor_id == 0x21) {
    return;
  }
  if (actor_id == 0x22) {
    return;
  }
  if (actor_id == 0x23) {
    return;
  }
  if (actor_id == 0x24) {
    InitBalPlatform(objoff);
    return;
  }
  if (actor_id == 0x25) {
    InitVertPlatform(objoff);
    return;
  }
  if (actor_id == 0x26) {
    LargeLiftUp(objoff);
    return;
  }
  if (actor_id == 0x27) {
    LargeLiftDown(objoff);
    return;
  }
  if (actor_id == 0x28) {
    InitHoriPlatform(objoff);
    return;
  }
  if (actor_id == 0x29) {
    InitDropPlatform(objoff);
    return;
  }
  if (actor_id == 0x2a) {
    InitHoriPlatform(objoff);
    return;
  }
  if (actor_id == 0x2b) {
    PlatLiftUp(objoff);
    return;
  }
  if (actor_id == 0x2c) {
    PlatLiftDown(objoff);
    return;
  }
  if (actor_id == 0x2d) {
    InitBowser(objoff);
    return;
  }
  if (actor_id == 0x2e) {
    PwrUpJmp();
    return;
  }
  if (actor_id == 0x2f) {
    // NES note: Y is set to 0x60 by the jump engine and used by Setup_Vine. This is a bug.
    // The bug is worked around in Setup_Vine.
    Setup_Vine(objoff, 0x60);
    return;
  }
  if (actor_id == 0x30) {
    return;
  }
  if (actor_id == 0x31) {
    return;
  }
  if (actor_id == 0x32) {
    return;
  }
  if (actor_id == 0x33) {
    return;
  }
  if (actor_id == 0x34) {
    return;
  }
  if (actor_id == 0x35) {
    InitRetainerObj(objoff);
    return;
  }
  if (actor_id == 0x36) {
    return;
  }
  jmpengine_overflow(actor_id);

}


// SMB:c2f1
// SM2MAIN:8ed5
// Signature: [X] -> []
void InitGoomba(const u8 param_1) {
  InitNormalEnemy(param_1);
  SmallBBox(param_1);
}


// SMB:c2f7
// SM2MAIN:8edb
// Signature: [X] -> []
void InitPodoboo(const u8 objoff) {
  Actors[objoff].Enemy_Y = 0x0202;
  EnemyIntervalTimer[objoff] = 1;
  actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
  SmallBBox(objoff);
}


// SMB:c307
// SM2MAIN:8eeb
// Signature: [X] -> []
void InitRetainerObj(const u8 param_1) {
  set_16_lo(&Actors[param_1].Enemy_Y, 0xb8);
}


// SMB:c30e
// SM2MAIN:8ef2
// Signature: [X] -> []
void InitNormalEnemy(const u8 param_1) {
  Actors[param_1].Enemy_X_Speed = PrimaryHardMode ? -12 : -8;
  Actors[param_1].Enemy_BoundBoxCtrl = 3;
  Actors[param_1].Enemy_MovingDir = DIR_LEFT;
  // Inlined: InitVStf
  Actors[param_1].Enemy_Y_Speed = 0;
  Actors[param_1].Enemy_Y_Speed_frac = 0;
}


// SMB:c31e
// SM2MAIN:8f02
// Signature: [X] -> []
void InitRedKoopa(const u8 objoff) {
  InitNormalEnemy(objoff);
  actor_state_set_raw(objoff, ACTOR_STATE_FALLING);
}


// SMB:c328
// SM2MAIN:8f0c
// Signature: [X] -> []
void InitHammerBro(const u8 objoff) {
  HammerThrowingTimer[objoff] = 0;
  Actors[objoff].Enemy_X_Speed = 0;

  bool set_timer = true;

#ifdef SMB2J_MODE
  if (WorldNumber >= 6) { set_timer = false; }
#endif

  if (set_timer) {
    EnemyIntervalTimer[objoff] = !SecondaryHardMode ? 0x80 : 0x50;
  }

  Actors[objoff].Enemy_BoundBoxCtrl = 0xb;
  Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
}


// SMB:c33d
// SM2MAIN:8f28
// Signature: [X] -> []
void InitHorizFlySwimEnemy(const u8 param_1) {
  Actors[param_1].Enemy_X_Speed = 0;
  Actors[param_1].Enemy_BoundBoxCtrl = 3;
  Actors[param_1].Enemy_MovingDir = DIR_LEFT;
  // Inlined: InitVStf
  Actors[param_1].Enemy_Y_Speed = 0;
  Actors[param_1].Enemy_Y_Speed_frac = 0;
}


// SMB:c342
// SM2MAIN:8f2d
// Signature: [X] -> []
void InitBloober(const u8 objoff) {
  Actors[objoff].BlooperMoveSpeed = 0;
  SmallBBox(objoff);
}


// SMB:c346
// SM2MAIN:8f31
// Signature: [X] -> []
void SmallBBox(const u8 param_1) {
  Actors[param_1].Enemy_BoundBoxCtrl = 9;
  Actors[param_1].Enemy_MovingDir = DIR_LEFT;
  // Inlined: InitVStf
  Actors[param_1].Enemy_Y_Speed = 0;
  Actors[param_1].Enemy_Y_Speed_frac = 0;

  // NES note: register A is set to 0. some callers use this.
}


// SMB:c34a
// SM2MAIN:8f35
// Signature: [X] -> []
void InitRedPTroopa(const u8 objoff) {
  char cVar1 = 0x30;
  Actors[objoff].RedPTroopaOrigXPos = (Actors[objoff].Enemy_Y & 0xff);
  if ((Actors[objoff].Enemy_Y & 0xff) >= 0x80) {
    cVar1 = -0x20;
  }

  // NES note: Carry flag is set to 0 by the caller. ADC without carry is here.
  Actors[objoff].RedPTroopaCenterYPos = cVar1 + (Actors[objoff].Enemy_Y & 0xff);

  Actors[objoff].Enemy_BoundBoxCtrl = 3;
  Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
}


// SMB:c36b
// SM2MAIN:8f56
// Signature: [X] -> []
void InitBulletBill(const u8 objoff) {
  Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  Actors[objoff].Enemy_BoundBoxCtrl = 9;
}


// SMB:c375
// SM2MAIN:8f60
// Signature: [X] -> []
void InitCheepCheep(const u8 objoff) {
  SmallBBox(objoff);
  Actors[objoff].CheepCheepMoveMFlag = PseudoRandomBitReg[objoff] & 0x10;
  Actors[objoff].CheepCheepOrigYPos = (Actors[objoff].Enemy_Y & 0xff);
}


// SMB:c385
// SM2MAIN:8f70
// Signature: [X] -> []
void InitLakitu(const u8 objoff) {
  if (EnemyFrenzyBuffer == 0) {
    SetupLakitu(objoff);
  } else {
    EraseEnemyObject(objoff);
  }
}


// SMB:c38a
// SM2MAIN:8f75
// Signature: [X] -> []
void SetupLakitu(const u8 param_1) {
  // param_1 is not necessarily objoff

  LakituReappearTimer = 0;
  InitHorizFlySwimEnemy(param_1);
  Actors[param_1].Enemy_BoundBoxCtrl = 3;
}


// SMB:c3a4
// SM2MAIN:8f8f
// Signature: [X] -> []
void LakituAndSpinyHandler(const u8 objoff) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  if (objoff >= 5) {
    return;
  }

  static const u8 diff_adjust[3][4] = {
    { 0x26, 0x2c, 0x32, 0x38 },
    { 0x20, 0x22, 0x24, 0x26 },
    { 0x13, 0x14, 0x15, 0x16 },
  };

  FrenzyEnemyTimer = 0x80;

  for (int i = 4; i >= 0; i--) {
    if (actor_is(i, A_LAKITU)) {
      if ((Player_Y & 0xff) < 0x2c) {
        return;
      }
      if (!actor_state_is_lakitu_normal(i)) {
        return;
      }

      Actors[objoff].Enemy_X = Actors[i].Enemy_X;
      Actors[objoff].Enemy_Y = 0x0100 + ((Actors[i].Enemy_Y - 8) & 0xff);

      const u8 rng = PseudoRandomBitReg[objoff] & 3;

      PlayerLakituDiff(objoff,
                       diff_adjust[0][rng],
                       diff_adjust[1][rng],
                       diff_adjust[2][rng]);

      SmallBBox(objoff);
      Actors[objoff].Enemy_X_Speed = 0;
      Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
      Actors[objoff].Enemy_Y_Speed = -3;
      expect(actor_is(objoff, A_SPINY));
      actor_activate(objoff, A_SPINY);
      actor_state_set_raw(objoff, ACTOR_STATE_SPINY_EGG);
      return;
    }
  }

  LakituReappearTimer += 1;
  if (LakituReappearTimer > ssw(6, 2)) {
    for (int i = 4; i >= 0; i--) {
      if (!actor_is_active(i)) {
        actor_state_set_raw(i, ACTOR_STATE_NORMAL);
        actor_set_id(i, A_LAKITU);
        SetupLakitu(i);
        u8 bVar1 = 0x20;

#ifdef SMB2J_MODE
        if (HardWorldFlag || WorldNumber >= 6) {
          bVar1 = 0x60;
        }
#endif

        PutAtRightExtent(bVar1, i);
        expect(actor_is(i, A_LAKITU));
        actor_activate(i, A_LAKITU);
        return;
      }
    }
  }
}


// SMB:c459
// SM2MAIN:9052
// Signature: [X] -> []
void InitLongFirebar(const u8 objoff) {
  // Inlined: DuplicateEnemyObj

  int i;
  for (i = 0; actor_is_active(i); i++) {
  }

  // i = first non-active actor index

  DuplicateObj_Offset = i;

  actor_set_duplicate_backref(i, objoff);

  Actors[i].Enemy_X = Actors[objoff].Enemy_X;
  Actors[i].Enemy_Y = 0x0100 + (Actors[objoff].Enemy_Y & 0xff);

  expect(actor_is(objoff, A_FIREBAR_5));
  actor_activate(objoff, A_FIREBAR_5);

  InitShortFirebar(objoff);
}


// SMB:c45c
// SM2MAIN:9055
// Signature: [X] -> []
void InitShortFirebar(const u8 objoff) {
  const u8 actor_id = actor_get_id(objoff);

  i8 speed;
  u8 dir;

  switch (actor_id) {
  case A_FIREBAR_1: speed = 0x28; dir = 0; break;
  case A_FIREBAR_2: speed = 0x38; dir = 0; break;
  case A_FIREBAR_3: speed = 0x28; dir = 16; break;
  case A_FIREBAR_4: speed = 0x38; dir = 16; break;
  case A_FIREBAR_5: speed = 0x28; dir = 0; break;
  default: unreachable(); break;
  }

  Actors[objoff].FirebarSpinState_Low = 0;
  FirebarSpinSpeed[objoff] = speed;
  FirebarSpinDirection[objoff] = dir;
  add_low_wraparound(&Actors[objoff].Enemy_Y, 4);

  Actors[objoff].Enemy_X += 4;

  Actors[objoff].Enemy_BoundBoxCtrl = 3;
}


// SMB:c4a8
// SM2MAIN:90a1
// Signature: [X] -> []
void InitFlyingCheepCheep(const u8 objoff) {
  static const u8 position_lookup[4][4] = {
    { 0x80, 0x30, 0x40, 0x80, },
    { 0x30, 0x50, 0x50, 0x70, },
    { 0x20, 0x40, 0x80, 0xa0, },
    { 0x70, 0x40, 0x90, 0x68, },
  };

  static const i8 speed_lookup[3][4] = {
    { 0x0e, 0x05, 0x06, 0x0e, },
    { 0x1c, 0x20, 0x10, 0x0c, },
    { 0x1e, 0x22, 0x18, 0x14, },
  };

  static const u8 timer_lookup[4] = {
    0x10, 0x60, 0x20, 0x48,
  };

  if (FrenzyEnemyTimer != 0) {
    return;
  }

  expect(objoff <= 5);

  const u8 rng0 = PseudoRandomBitReg[objoff];
  const u8 rng1 = PseudoRandomBitReg[objoff + 1];

  SmallBBox(objoff);

  FrenzyEnemyTimer = timer_lookup[rng1 & 3];

  if (objoff >= (SecondaryHardMode ? 4 : 3)) {
    return;
  }

  // This access would be out of bounds if defined earlier
  const u8 rng2 = PseudoRandomBitReg[objoff + 2];

  Actors[objoff].Enemy_Y_Speed = -5;

  u8 currng = rng0 & 3;
  u8 idx = 0;

  if (Player_X_Speed == 0) {
    idx = 0;
  } else if (Player_X_Speed > 0 && Player_X_Speed <= 0x18) {
    idx = 1;
  } else {
    idx = 2;
  }

  Actors[objoff].Enemy_X_Speed = speed_lookup[idx][currng];
  Actors[objoff].Enemy_MovingDir = DIR_RIGHT;

  if (Player_X_Speed == 0) {
    if ((rng1 & 3) != 0) {
      currng = rng2 & 3;
      idx = (rng2 >> 2) & 3;
    }

    if (currng >= 2) {
      Actors[objoff].Enemy_X_Speed *= -1;
      Actors[objoff].Enemy_MovingDir += 1;
    }
  }

  Actors[objoff].Enemy_X = Player_X;

  if (currng < 2) {
    Actors[objoff].Enemy_X -= position_lookup[idx][currng];
  } else {
    Actors[objoff].Enemy_X += position_lookup[idx][currng];
  }

  expect(actor_is(objoff, A_FLYING_CHEEPCHEEP));
  actor_activate(objoff, A_FLYING_CHEEPCHEEP);

  Actors[objoff].Enemy_Y = 0x0100 + SPRITE_Y_OFFSCREEN;
}


// SMB:c549
// SM2MAIN:9142
// Signature: [X] -> []
void InitBowser(const u8 objoff) {

#ifdef SMB2J_MODE
  for (int i = 0; i < 5; i++) {
    if (i == objoff) {
      continue;
    }
    if (actor_is(i, A_BOWSER)) {
      actor_set_id(i, A_GREEN_KOOPA);
      actor_deactivate(i);
    }
  }
#endif

  // Inlined: DuplicateEnemyObj

  int i;
  for (i = 0; actor_is_active(i); i++) {
  }

  // i = first non-active actor index

  DuplicateObj_Offset = i;

  actor_set_duplicate_backref(i, objoff);

  Actors[i].Enemy_X = Actors[objoff].Enemy_X;
  Actors[i].Enemy_Y = 0x0100 + (Actors[objoff].Enemy_Y & 0xff);

  expect(actor_is(objoff, A_BOWSER));
  actor_activate(objoff, A_BOWSER);

  BowserBodyControls = 0;
  BridgeCollapseOffset = 0;
  BowserOrigXPos = Actors[objoff].Enemy_X & 0xff;
  BowserFireBreathTimer = 0xdf;
  BowserFront_Offset = objoff;
  Actors[objoff].Enemy_MovingDir = 0xdf;
  BowserFeetCounter = 0x20;
  Actors[objoff].EnemyFrameTimer = 0x20;
  BowserHitPoints = 5;
  BowserMovementSpeed = 2;
}


// SMB:c5a3
// SM2MAIN:91b4
// Signature: [X] -> []
void InitBowserFlame(const u8 objoff) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }
  Actors[objoff].Enemy_Y_Speed_frac = 0;
  NoiseSoundQueue |= SOUND_NOISE_BOWSERFLAME;
  if (!actor_is(BowserFront_Offset, A_BOWSER)) {
    const u8 bVar1 = SetFlameTimer();
    FrenzyEnemyTimer = bVar1 + 0x20;
    if (SecondaryHardMode) {
      FrenzyEnemyTimer = bVar1 + 0x10;
    }

    const u8 rng = PseudoRandomBitReg[objoff] & 3;
    Actors[objoff].BowserFlamePRandomOfs = rng;
    PutAtRightExtent(FlameYPosData[rng], objoff);
    expect(actor_is(objoff, A_BOWSER_FLAME));
    actor_activate(objoff, A_BOWSER_FLAME);
    return;
  }
  const u8 rng = PseudoRandomBitReg[objoff] & 3;

  Actors[objoff].Enemy_X = Actors[BowserFront_Offset].Enemy_X;
  sub_low_wraparound(&Actors[objoff].Enemy_X, 0xe);

  Actors[objoff].Enemy_Y = 0x0100 + ((Actors[BowserFront_Offset].Enemy_Y + 8) & 0xff);
  Actors[objoff].BowserFlamePRandomOfs = rng;
  Actors[objoff].Enemy_Y_Speed_frac = (Actors[objoff].Enemy_Y & 0xff) <= FlameYPosData[rng] ? 1 : -1;
  EnemyFrenzyBuffer = 0;
  Actors[objoff].Enemy_BoundBoxCtrl = 8;
  actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
  expect(actor_is(objoff, A_BOWSER_FLAME));
  actor_activate(objoff, A_BOWSER_FLAME);
  Actors[objoff].Enemy_X_frac = 0;
}


// SMB:c5d8
// SM2MAIN:91e9
// Signature: [A, X] -> []
void PutAtRightExtent(const u8 param_1, const u8 param_2) {
  u16 xpos = ScreenRight;
  xpos += 0x20;

  Actors[param_2].Enemy_X = xpos;

  Actors[param_2].Enemy_Y = 0x0100 + param_1;

  Actors[param_2].Enemy_BoundBoxCtrl = 8;

  Actors[param_2].Enemy_X_frac = 0;
  actor_state_set_raw(param_2, ACTOR_STATE_NORMAL);

  // NES note: The "A" register is set to 0 here. Used by BulletBillCheepCheep

  // Note: This port sets Enemy_Flag outside of this call
}


// SMB:c63d
// SM2MAIN:924e
// Signature: [X] -> []
void InitFireworks(const u8 objoff) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  FrenzyEnemyTimer = 0x20;
  FireworksCounter -= 1;

  int i;

  // Find the star flag object
  for (i = 5; i >= 0; i--) {
    if (actor_is(i, A_STARFLAG)) {
      break;
    }
  }

  assert_smb_crashbug(i >= 0, "A star flag object should exist. If not, the original game would loop infinitely or do something weird here");

  // The starflag actor state is set such that the initial counter puts us
  // at the end of the lookup (the 6th item).
  // It goes backwards as the counter decrements.
  // The mod 6 is not in the original, but is there for safety.
  const u8 j = (FireworksCounter + actor_state_get_raw(i)) % 6;

  u16 x = Actors[i].Enemy_X;

  static const u8 xpos_lookup[6] = { 0x00, 0x30, 0x60, 0x60, 0x00, 0x20 };
  static const u16 ypos_lookup[6] = { 0x160, 0x140, 0x170, 0x140, 0x160, 0x130 };

  x -= 0x30;
  x += xpos_lookup[j];

  Actors[objoff].Enemy_X = x;
  Actors[objoff].Enemy_Y = ypos_lookup[j];

  expect(actor_is(objoff, A_FIREWORKS));
  actor_activate(objoff, A_FIREWORKS);

  Actors[objoff].ExplosionGfxCounter = 0;
  Actors[objoff].ExplosionTimerCounter = 8;
}


// Implements a bag of numbers between 0 and 7 inclusive.
static inline u8 random_from_bag(const u8 seed, u8 * const set) {
  // If all numbers are taken, refill the bag

  if (*set == 0xff) {
    *set = 0;
  }

  u8 i = seed;

  // Find the next available number in the bag
  while (true) {
    i &= 7;
    const u8 mask = 1 << i;
    if ((mask & *set) == 0) {
      // Set as taken
      *set |= mask;

      return i;
    }
    i += 1;
  }
}


// SMB:c69c
// SM2MAIN:92ad
// Signature: [X] -> []
void BulletBillCheepCheep(const u8 objoff) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  u8 actor_id;

  if (AreaType == AREA_WATER) {
    // Auto-appearing cheep cheeps (in SMB1 2-2 and 7-2)

    if (objoff >= 3) {
      return;
    }

    // Spawn a random cheep-cheep

    bool red_cheepcheep = PseudoRandomBitReg[objoff] >= 0xaa;

    if (WorldNumber != 1) {
      red_cheepcheep = !red_cheepcheep;
    }

    actor_id = red_cheepcheep ? A_CHEEPCHEEP_RED : A_CHEEPCHEEP_GRAY;
  } else {
    // Auto-appearing bullet bills (in SMB1 5-3 and 6-3)

    // Prevent too many bullet bills from being spawned
    for (int i = 0; i < 5; i++) {
      if (actor_is_active(i) && actor_is(i, A_BULLET_BILL)) {
        return;
      }
    }

    // Bullet sound
    Square2SoundQueue |= SOUND_SQ2_KABOOM;

    // Spawn a bullet bill
    actor_id = A_BULLET_BILL;
  }

  const u8 rng_bag = random_from_bag(PseudoRandomBitReg[objoff], &BitMFilter);

  // Inlining Enemy17YPosData, because it's only used in this subroutine
  static const u8 ypos_lookup[8] = {
    0x40, 0x30, 0x90, 0x50, 0x20, 0x60, 0xa0, 0x70
  };

  PutAtRightExtent(ypos_lookup[rng_bag], objoff);
  actor_activate(objoff, actor_id);
  Actors[objoff].Enemy_Y_frac = 0;

  FrenzyEnemyTimer = 0x20;
  CheckpointEnemyID(objoff);
}


// SMB:c71b
// SM2MAIN:932c
// Signature: [A] -> []
void HandleGroupEnemies(const u8 param_1) {
  const u8 groupenemy_data = actor_groupenemy(param_1);
  u8 id;

  if ((groupenemy_data & 4) != 0) {
    id = A_GREEN_KOOPA;
  } else {
    if (PrimaryHardMode) {
      id = A_BUZZY_BEETLE;
    } else {
      id = A_GOOMBA;
    }
  }

  const u16 ypos = (groupenemy_data & 2) ? 0x170 : 0x1b0;

  NumberofGroupEnemies = (groupenemy_data & 1) ? 3 : 2;

  u16 xpos = ScreenRight;

  do {
    int k;
    for (k = 0; ; k++) {
      if (k == 5) {
        // exit
        EnemyDataOffset += 2;
        EnemyObjectPageSel = false;
        return;
      }
      if (!actor_is_active(k)) {
        break;
      }
    }
    // k = 0..=4; object index with zero'd enemy flag

    Actors[k].Enemy_X = xpos;
    Actors[k].Enemy_Y = ypos;

    actor_activate(k, id);
    CheckpointEnemyID(k);

    xpos += 0x18;
  } while (NumberofGroupEnemies -= 1, NumberofGroupEnemies != 0);

  EnemyDataOffset += 2;
  EnemyObjectPageSel = false;
}


// SMB:c787
// SM2MAIN:9398
// Signature: [X] -> []
void InitPiranhaPlant(const u8 objoff) {
  // NES note: SMB2J sets EnemyAttributeData[13] to give the plants a different color on hard worlds,
  // but this port moves the logic into EnemyGfxHandler

  #ifdef SMB2J_MODE
    PiranhaPlantCompareOperand = 0x13;
    if (!HardWorldFlag && WorldNumber < 3) {
      PiranhaPlantCompareOperand = 0x21;
    }
  #endif
  Actors[objoff].Enemy_X_Speed = 1;
  actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
  Actors[objoff].PiranhaPlant_MoveFlag = 0;
  Actors[objoff].PiranhaPlantDownYPos = (Actors[objoff].Enemy_Y & 0xff);
  Actors[objoff].PiranhaPlantUpYPos = (Actors[objoff].Enemy_Y & 0xff) - 0x18;
  Actors[objoff].Enemy_BoundBoxCtrl = 9;
}


// SMB:c7a0
// SM2MAIN:93d5
// Signature: [X] -> []
void InitEnemyFrenzy(const u8 objoff) {
  const u8 actor_id = actor_get_id(objoff);
  EnemyFrenzyBuffer = actor_id;

  const u8 param_1 = actor_id - A_SPINY;

  if (actor_id == A_SPINY) {
    LakituAndSpinyHandler(objoff);
    return;
  }
  if (actor_id == A_UNK_0x13) {
    return;
  }
  if (actor_id == A_FLYING_CHEEPCHEEP) {
    InitFlyingCheepCheep(objoff);
    return;
  }
  if (actor_id == A_BOWSER_FLAME) {
    InitBowserFlame(objoff);
    return;
  }
  if (actor_id == A_FIREWORKS) {
    InitFireworks(objoff);
    return;
  }
  if (actor_id == A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY) {
    BulletBillCheepCheep(objoff);
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:c7b8
// SM2MAIN:93ed
// Signature: [X] -> []
void EndFrenzy(const u8 objoff) {
  for (int i = 0; i < 6; i++) {
    if (actor_is(i, A_LAKITU)) {
      actor_state_set_lakitu_leaving(i);
    }
  }

  EnemyFrenzyBuffer = 0;
  actor_deactivate(objoff);
}


// SMB:c7d1
// SM2MAIN:9406
// Signature: [X] -> []
void InitJumpGPTroopa(const u8 objoff) {
  Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  Actors[objoff].Enemy_X_Speed = ssw(-8, -12);
  Actors[objoff].Enemy_BoundBoxCtrl = 3;
}


// SMB:c7df
// SM2MAIN:9414
// Signature: [X] -> []
void InitBalPlatform(const u8 objoff) {
  sub_low_wraparound(&Actors[objoff].Enemy_Y, 2);
  if (!SecondaryHardMode) {
    PosPlatform(objoff, 2);
  }

  actor_state_set_raw(objoff, (u8)BalPlatformAlignment);

  if (BalPlatformAlignment < 0) {
    BalPlatformAlignment = (i8)objoff;
  } else {
    BalPlatformAlignment = -1;
  }

  Actors[objoff].Enemy_MovingDir = 0;
  PosPlatform(objoff, 0);
  InitDropPlatform(objoff);
}


// SMB:c803
// SM2MAIN:9438
// Signature: [X] -> []
void InitDropPlatform(const u8 objoff) {
  PlatformCollisionFlag[objoff] = 0xff;
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
  // Inlined: SPBBox
  Actors[objoff].Enemy_BoundBoxCtrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c80b
// SM2MAIN:9440
// Signature: [X] -> []
void InitHoriPlatform(const u8 objoff) {
  Actors[objoff].XMoveSecondaryCounter = 0;
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
  // Inlined: SPBBox
  Actors[objoff].Enemy_BoundBoxCtrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c812
// SM2MAIN:9447
// Signature: [X] -> []
void InitVertPlatform(const u8 objoff) {
  i8 bVar1 = (i8)(Actors[objoff].Enemy_Y & 0xff);
  if (bVar1 >= 0) {
    Actors[objoff].YPlatformTopYPos = (u8)bVar1;
    Actors[objoff].YPlatformCenterYPos = (Actors[objoff].Enemy_Y & 0xff) + 0x40;
  } else {
    Actors[objoff].YPlatformTopYPos = (u8)-bVar1;
    Actors[objoff].YPlatformCenterYPos = (Actors[objoff].Enemy_Y & 0xff) - 0x40;
  }
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
  // Inlined: SPBBox
  Actors[objoff].Enemy_BoundBoxCtrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c83f
// SM2MAIN:9474
// Signature: [X] -> []
void LargeLiftUp(const u8 objoff) {
  PlatLiftUp(objoff);
  // Inlined: SPBBox
  Actors[objoff].Enemy_BoundBoxCtrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c845
// SM2MAIN:947a
// Signature: [X] -> []
void LargeLiftDown(const u8 objoff) {
  PlatLiftDown(objoff);
  // Inlined: SPBBox
  Actors[objoff].Enemy_BoundBoxCtrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c84b
// SM2MAIN:9480
// Signature: [X] -> []
void PlatLiftUp(const u8 objoff) {
  Actors[objoff].Enemy_Y_Speed_frac = 0x10;
  Actors[objoff].Enemy_Y_Speed = -1;
  PosPlatform(objoff, 1);
  Actors[objoff].Enemy_BoundBoxCtrl = 4;
}


// SMB:c857
// SM2MAIN:948c
// Signature: [X] -> []
void PlatLiftDown(const u8 objoff) {
  Actors[objoff].Enemy_Y_Speed_frac = -0x10;
  Actors[objoff].Enemy_Y_Speed = 0;
  PosPlatform(objoff, 1);
  Actors[objoff].Enemy_BoundBoxCtrl = 4;
}


// SMB:c871
// SM2MAIN:94a6
// Signature: [X, Y] -> []
void PosPlatform(const u8 objoff, const u8 param_2) {
  static const i16 pos_lookup[3] = {8, 12, -8 };

  const i16 pos = pos_lookup[param_2];

  Actors[objoff].Enemy_X += pos;
}


// SMB:c882
// SM2MAIN:94b7
// Signature: [r08] -> []
void RunEnemyObjectsCore(const u8 objoff) {
  const u8 actor_id = actor_get_id(objoff);

  u8 bVar1;

  bVar1 = 0;
  if (actor_id >= 0x15) {
    bVar1 = (actor_id - 0x14) - (actor_id < 0x15);
  }

  const u8 param_1 = bVar1;

  if (param_1 == 0) {
    RunNormalEnemies(objoff);
    return;
  }
  if (param_1 == 1) {
    RunBowserFlame(objoff);
    return;
  }
  if (param_1 == 2) {
    RunFireworks(objoff);
    return;
  }
  if (param_1 == 3) {
    return;
  }
  if (param_1 == 4) {
    return;
  }
  if (param_1 == 5) {
    return;
  }
  if (param_1 == 6) {
    return;
  }
  if (param_1 == 7) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 8) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 9) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 10) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 0xb) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 0xc) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 0xd) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 0xe) {
    RunFirebarObj(objoff);
    return;
  }
  if (param_1 == 0xf) {
    return;
  }
  if (param_1 == 0x10) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x11) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x12) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x13) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x14) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x15) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x16) {
    RunLargePlatform(objoff);
    return;
  }
  if (param_1 == 0x17) {
    RunSmallPlatform(objoff);
    return;
  }
  if (param_1 == 0x18) {
    RunSmallPlatform(objoff);
    return;
  }
  if (param_1 == 0x19) {
    RunBowser(objoff);
    return;
  }
  if (param_1 == 0x1a) {
    // NES note: Power ups are always set to index 5.
    // The original makes this assumption in PowerUpObjHandler
    expect(objoff == 5);
    PowerUpObjHandler(objoff);
    return;
  }
  if (param_1 == 0x1b) {
    VineObjectHandler(objoff);
    return;
  }
  if (param_1 == 0x1c) {
    return;
  }
  if (param_1 == 0x1d) {
    RunStarFlagObj(objoff);
    return;
  }
  if (param_1 == 0x1e) {
    JumpspringHandler(objoff);
    return;
  }
  if (param_1 == 0x1f) {
    return;
  }
  if (param_1 == 0x20) {
    WarpZoneObject(objoff);
    return;
  }
  if (param_1 == 0x21) {
    RunRetainerObj(objoff);
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:c8d7
// SM2MAIN:950c
// Signature: [X] -> []
void RunRetainerObj(const u8 objoff) {
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  EnemyGfxHandler(objoff);
}


// SMB:c8e0
// SM2MAIN:9515
// Signature: [X] -> []
void RunNormalEnemies(const u8 objoff) {
  Actors[objoff].Enemy_SprAttrib = 0;
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  EnemyGfxHandler(objoff);
  GetEnemyBoundBox(objoff);

  EnemyToBGCollisionDet(objoff);
  EnemiesCollision(objoff);
  PlayerEnemyCollision(objoff);
  if (TimerControl == 0) {
    EnemyMovementSubs(objoff);
  }
  OffscreenBoundsCheck(objoff);
}


// SMB:c905
// SM2MAIN:953a
// Signature: [X] -> []
void EnemyMovementSubs(const u8 objoff) {
  const u8 actor_id = actor_get_id(objoff);

  if (!is_actor_enemy(actor_id)) {
    jmpengine_overflow(actor_id);
    return;
  }

  const u8 param_1 = actor_id;

  if (param_1 == 0) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 1) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 2) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 3) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 4) {
#ifdef SMB2J_MODE
    MoveUpsideDownPiranhaP(objoff);
#else
    MoveNormalEnemy(objoff);
#endif
    return;
  }
  if (param_1 == 5) {
    ProcHammerBro(objoff);
    return;
  }
  if (param_1 == 6) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 7) {
    MoveBloober(objoff, false);
    return;
  }
  if (param_1 == 8) {
    MoveBulletBill(objoff);
    return;
  }
  if (param_1 == 9) {
    return;
  }
  if (param_1 == 10) {
    MoveSwimmingCheepCheep(objoff);
    return;
  }
  if (param_1 == 0xb) {
    MoveSwimmingCheepCheep(objoff);
    return;
  }
  if (param_1 == 0xc) {
    MovePodoboo(objoff);
    return;
  }
  if (param_1 == 0xd) {
    MovePiranhaPlant(objoff);
    return;
  }
  if (param_1 == 0xe) {
    MoveJumpingEnemy(objoff);
    return;
  }
  if (param_1 == 0xf) {
    ProcMoveRedPTroopa(objoff);
    return;
  }
  if (param_1 == 0x10) {
    MoveFlyGreenPTroopa(objoff);
    return;
  }
  if (param_1 == 0x11) {
    MoveLakitu(objoff);
    return;
  }
  if (param_1 == 0x12) {
    MoveNormalEnemy(objoff);
    return;
  }
  if (param_1 == 0x13) {
    return;
  }
  if (param_1 == 0x14) {
    MoveFlyingCheepCheep(objoff);
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:c935
// SM2MAIN:956a
// Signature: [X] -> []
void RunBowserFlame(const u8 objoff) {
  ProcBowserFlame(objoff);
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  GetEnemyBoundBox(objoff);
  PlayerEnemyCollision(objoff);
  OffscreenBoundsCheck(objoff);
}


// SMB:c947
// SM2MAIN:957c
// Signature: [X] -> []
void RunFirebarObj(const u8 objoff) {
  ProcFirebar(objoff);
  OffscreenBoundsCheck(objoff);
}


// SMB:c94d
// SM2MAIN:9582
// Signature: [X] -> []
void RunSmallPlatform(const u8 objoff) {
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  SmallPlatformBoundBox(objoff);
  SmallPlatformCollision(objoff);
  RelativeEnemyPosition(objoff);
  DrawSmallPlatform(objoff);
  MoveSmallPlatform(objoff);
  OffscreenBoundsCheck(objoff);
}


// SMB:c965
// SM2MAIN:959a
// Signature: [X] -> []
void RunLargePlatform(const u8 objoff) {
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  LargePlatformBoundBox(objoff);
  LargePlatformCollision(objoff);
  if (TimerControl == 0) {
    LargePlatformSubroutines(objoff);
  }
  RelativeEnemyPosition(objoff);
  DrawLargePlatform(objoff);
  OffscreenBoundsCheck(objoff);
}


// SMB:c982
// SM2MAIN:95b7
// Signature: [X] -> []
void LargePlatformSubroutines(const u8 objoff) {
  const u8 actor_id = actor_get_id(objoff);
  const u8 param_1 = actor_id - 0x24;
  const u8 param_2 = objoff;

  if (param_1 == 0) {
    BalancePlatform(param_2);
    return;
  }
  if (param_1 == 1) {
    YMovingPlatform(param_2);
    return;
  }
  if (param_1 == 2) {
    MoveLargeLiftPlat(param_2);
    return;
  }
  if (param_1 == 3) {
    MoveLargeLiftPlat(param_2);
    return;
  }
  if (param_1 == 4) {
    XMovingPlatform(param_2);
    return;
  }
  if (param_1 == 5) {
    DropPlatform(param_2);
    return;
  }
  if (param_1 == 6) {
    RightPlatform(param_2);
    return;
  }
  jmpengine_overflow(param_1);
}


// SMB:c998
// SM2MAIN:95cd
// Signature: [X] -> []
void EraseEnemyObject(const u8 param_1) {
  actor_set_id(param_1, A_GREEN_KOOPA);
  actor_deactivate(param_1);
  actor_state_set_raw(param_1, 0);
  Actors[param_1].FloateyNum_Control = 0;
  EnemyIntervalTimer[param_1] = 0;
  Actors[param_1].ShellChainCounter = 0;
  Actors[param_1].Enemy_SprAttrib = 0;
  Actors[param_1].EnemyFrameTimer = 0;

  // NES note: the A register is set to 0 here.
  // VineObjectHandler uses it
}


// SMB:c9b0
// SM2MAIN:95e5
// Signature: [X] -> []
void MovePodoboo(const u8 objoff) {
  if (EnemyIntervalTimer[objoff] == 0) {
    InitPodoboo(objoff);

    const u8 rng = PseudoRandomBitReg[objoff + 1];

    // Always a negative value
    Actors[objoff].Enemy_Y_Speed_frac = (i8)(rng | 0x80);

    EnemyIntervalTimer[objoff] = (rng & 0xf) | 6;

    Actors[objoff].Enemy_Y_Speed = -7;
  }

  MoveJ_EnemyVertically(objoff);
}


// SMB:c9d8
// SM2MAIN:960d
// Signature: [X] -> []
void ProcHammerBro(const u8 objoff) {
  expect(actor_is(objoff, A_HAMMER_BRO));

  if (actor_state_is_defeated(objoff)) {
    MoveDefeatedEnemy(objoff);
    return;
  }
  if (Actors[objoff].HammerBroJumpTimer != 0) {
    Actors[objoff].HammerBroJumpTimer -= 1;
    if ((Enemy_OffscreenBits & 0xc) != 0) {
      MoveHammerBroXDir(objoff);
      return;
    }
    if (HammerThrowingTimer[objoff] == 0) {
      HammerThrowingTimer[objoff] = !SecondaryHardMode ? 0x30 : 0x1c;
      const bool sVar2 = SpawnHammerObj(objoff);
      if (sVar2) {
        actor_state_set_hammerbro_throw(objoff);
        MoveHammerBroXDir(objoff);
        return;
      }
      HammerThrowingTimer[objoff] -= 1;
      MoveHammerBroXDir(objoff);
      return;
    }
    HammerThrowingTimer[objoff] -= 1;
    MoveHammerBroXDir(objoff);
    return;
  }
  if (actor_state_is_hammerbro_jump(objoff)) {
    MoveHammerBroXDir(objoff);
    return;
  }
  if ((Actors[objoff].Enemy_Y & 0xff) >= 0x80) {
    SetHJ(objoff, -6, false);
    return;
  }
  if ((Actors[objoff].Enemy_Y & 0xff) < 0x70) {
    SetHJ(objoff, -3, true);
    return;
  }
  if ((PseudoRandomBitReg[objoff + 1] & 1) != 0) {
    SetHJ(objoff, -3, false);
    return;
  }
  SetHJ(objoff, -6, false);
}


// SMB:ca37
// SM2MAIN:966c
// Signature: [X, Y, r00] -> []
void SetHJ(const u8 objoff, const i8 param_2, const bool param_3) {
  // param_3 is always 0 or 1

  Actors[objoff].Enemy_Y_Speed = param_2;
  actor_state_set_hammerbro_jump(objoff);

  Actors[objoff].EnemyFrameTimer = 0x20;

  if (param_3 && SecondaryHardMode) {
    if (PseudoRandomBitReg[objoff + 2] & 1) {
      Actors[objoff].EnemyFrameTimer = 0x37;
    }
  }

  Actors[objoff].HammerBroJumpTimer = PseudoRandomBitReg[objoff + 1] | 0xc0;
  MoveHammerBroXDir(objoff);
}


// SMB:ca58
// SM2MAIN:968d
// Signature: [X] -> []
void MoveHammerBroXDir(const u8 objoff) {
  Actors[objoff].Enemy_X_Speed = ((FrameCounter & 0x40) == 0) ? 4 : -4;
  const struct_ncr00 sVar2 = PlayerEnemyDiff(objoff);
  if (!sVar2.n) {
    if (EnemyIntervalTimer[objoff] == 0) {
      Actors[objoff].Enemy_X_Speed = -8;
    }
  }
  Actors[objoff].Enemy_MovingDir = (sVar2.n) ? 1 : 2;
  MoveNormalEnemy(objoff);
}


// SMB:ca77
// SM2MAIN:96ac
// Signature: [X] -> []
void MoveNormalEnemy(const u8 objoff) {
  bool fall_e = true;

  // Note: this reads the actor state even if the slot is deactivated

  if (actor_state_is_falling_override_unchecked(objoff)) {
    fall_e = true;
  } else if (actor_state_is_kicked_unchecked(objoff)) {
    fall_e = false;
  } else if (actor_state_is_defeated_unchecked(objoff)) {
    MoveDefeatedEnemy(objoff);
    return;
  } else {
    // 000_ ____
    const u8 bVar1 = actor_state_get_raw_unchecked(objoff) & 7;

    if (bVar1 == ACTOR_STATE_NORMAL) {
      fall_e = false;
    } else if (bVar1 == ACTOR_STATE_FALLING || bVar1 == ACTOR_STATE_STUN || bVar1 == ACTOR_STATE_SPINY_EGG) {
      fall_e = true;
    } else {
      if (EnemyIntervalTimer[objoff] == 0) {
        // Koopa or buzzy beetle comes out of its shell
        // May also be spiny, but I'm unsure why. Possibly a glitch.

        actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);

        const i8 speed = !PrimaryHardMode ? 8 : 12;

        if ((FrameCounter & 1) == 0) {
          Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
          Actors[objoff].Enemy_X_Speed = speed;
        } else {
          Actors[objoff].Enemy_MovingDir = DIR_LEFT;
          Actors[objoff].Enemy_X_Speed = -speed;
        }

        return;
      }
      if ((EnemyIntervalTimer[objoff] == 0xe) && actor_is(objoff, A_GOOMBA)) {
        EraseEnemyObject(objoff);
      }
      return;
    }
  }

  u8 bVar2 = 0;

  // FallE
  if (fall_e) {
    MoveD_EnemyVertically(objoff);

    if (actor_state_get_raw_unchecked(objoff) == ACTOR_STATE_STUN) {
      // MEHor
      MoveEnemyHorizontally(objoff);
      return;
    }

    if (actor_state_is_falling_override_unchecked(objoff) && !actor_is(objoff, A_POWERUP)) {
      bVar2 = 1;
    }
  }

  const i8 old_enemy_speed = Actors[objoff].Enemy_X_Speed;

  if (old_enemy_speed >= 0) {
    Actors[objoff].Enemy_X_Speed -= bVar2 == 0 ? 0 : 24;
  } else {
    Actors[objoff].Enemy_X_Speed += bVar2 == 0 ? 0 : 24;
  }

  MoveEnemyHorizontally(objoff);

  Actors[objoff].Enemy_X_Speed = old_enemy_speed;
}


// SMB:cae5
// SM2MAIN:971a
// Signature: [X] -> []
void MoveDefeatedEnemy(const u8 objoff) {
  MoveD_EnemyVertically(objoff);
  MoveEnemyHorizontally(objoff);
}


// SMB:caf9
// SM2MAIN:972e
// Signature: [X] -> []
void MoveJumpingEnemy(const u8 objoff) {
  MoveJ_EnemyVertically(objoff);
  MoveEnemyHorizontally(objoff);
}


// SMB:caff
// SM2MAIN:9734
// Signature: [X] -> []
void ProcMoveRedPTroopa(const u8 objoff) {
  if (Actors[objoff].Enemy_Y_Speed == 0 && Actors[objoff].Enemy_Y_Speed_frac == 0) {
    Actors[objoff].Enemy_Y_frac = 0;
    if ((Actors[objoff].Enemy_Y & 0xff) < Actors[objoff].RedPTroopaOrigXPos) {
      if ((FrameCounter & 7) == 0) {
        add_low_wraparound(&Actors[objoff].Enemy_Y, 1);
      }
      return;
    }
  }

  if (Actors[objoff].RedPTroopaCenterYPos <= (Actors[objoff].Enemy_Y & 0xff)) {
    // Move up
    imposegravity_enemy(objoff, 1, 3, 6, 2);
  } else {
    // Move down
    imposegravity_enemy(objoff, 0, 3, 6, 2);
  }
}


// SMB:cb25
// SM2MAIN:975a
// Signature: [X] -> []
void MoveFlyGreenPTroopa(const u8 objoff) {
  // Inlined: XMoveCntr_GreenPTroopa
  XMoveCntr_Platform(0x13, objoff);
  MoveWithXMCntrs(objoff);
  char cVar2 = 1;
  if ((FrameCounter & 3) == 0) {
    if ((FrameCounter & 0x40) == 0) {
      cVar2 = -1;
    }
    add_low_wraparound(&Actors[objoff].Enemy_Y, cVar2);
  }
}


// SMB:cb47
// SM2MAIN:977c
// Signature: [A, X] -> []
void XMoveCntr_Platform(const u8 param_1, const u8 objoff) {
  if ((FrameCounter & 3) != 0) {
    return;
  }
  if ((Actors[objoff].XMovePrimaryCounter & 1) != 0) {
    if (Actors[objoff].XMoveSecondaryCounter != 0) {
      Actors[objoff].XMoveSecondaryCounter -= 1;
      return;
    }
  } else if (Actors[objoff].XMoveSecondaryCounter != param_1) {
    Actors[objoff].XMoveSecondaryCounter += 1;
    return;
  }
  Actors[objoff].XMovePrimaryCounter += 1;
}


// SMB:cb66
// SM2MAIN:979b
// Signature: [X] -> [r00]
i8 MoveWithXMCntrs(const u8 objoff) {
  const u8 bStack0000 = Actors[objoff].XMoveSecondaryCounter;

  if ((Actors[objoff].Enemy_Y_Speed & 2) != 0) {
    Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
  } else {
    Actors[objoff].XMoveSecondaryCounter *= -1;
    Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  }

  const i8 sVar2 = MoveEnemyHorizontally(objoff);
  Actors[objoff].XMoveSecondaryCounter = bStack0000;
  return sVar2;
}


// SMB:cb89
// SM2MAIN:97be
// Signature: [X, C] -> []
void MoveBloober(const u8 objoff, const bool param_2) {
  if (actor_state_is_defeated(objoff)) {
    MoveEnemySlowVert(objoff);
    return;
  }

  const u8 rng = PseudoRandomBitReg[objoff + 1] & (!SecondaryHardMode ? 63 : 3);

  if (rng == 0) {
    u8 dir;
    bool tmp2;

    if ((objoff & 1) != 0) {
      dir = Player_MovingDir;
      tmp2 = true;
    } else {
      const struct_ncr00 sVar3 = PlayerEnemyDiff(objoff);
      dir = sVar3.n ? DIR_RIGHT : DIR_LEFT;
      tmp2 = sVar3.c;
    }
    Actors[objoff].Enemy_MovingDir = dir;
    ProcSwimmingB(objoff, tmp2);
  } else {
    ProcSwimmingB(objoff, param_2);
  }

  const u8 ydiff = (Actors[objoff].Enemy_Y & 0xff) - Actors[objoff].Enemy_Y_Speed_frac;

  if (ydiff >= 0x20) {
    set_16_lo(&Actors[objoff].Enemy_Y, ydiff);
  }

  if (Actors[objoff].Enemy_MovingDir == DIR_RIGHT) {
    Actors[objoff].Enemy_X += (u8) Actors[objoff].BlooperMoveSpeed;
  } else {
    Actors[objoff].Enemy_X -= (u8) Actors[objoff].BlooperMoveSpeed;
  }
}


// SMB:cbdf
// SM2MAIN:9814
// Signature: [X, C] -> []
void ProcSwimmingB(const u8 param_1, const bool param_2) {
  if ((Actors[param_1].BlooperMoveCounter & 2) == 0) {
    if ((Actors[param_1].BlooperMoveCounter & 1) == 0) {
      if ((FrameCounter & 7) == 0) {
        const i8 bVar1 = Actors[param_1].Enemy_Y_Speed_frac + 1;
        Actors[param_1].Enemy_Y_Speed_frac = bVar1;
        Actors[param_1].BlooperMoveSpeed = bVar1;
        if (bVar1 == 2) {
          Actors[param_1].BlooperMoveCounter += 1;
        }
      }
    } else if ((FrameCounter & 7) == 0) {
      const i8 bVar1 = Actors[param_1].Enemy_Y_Speed_frac - 1;
      Actors[param_1].Enemy_Y_Speed_frac = bVar1;
      Actors[param_1].BlooperMoveSpeed = bVar1;
      if (bVar1 == 0) {
        Actors[param_1].BlooperMoveCounter += 1;
        EnemyIntervalTimer[param_1] = 2;
      }
    }
  } else if ((EnemyIntervalTimer[param_1] == 0)
      && ((Player_Y & 0xff) <= (u8)((Actors[param_1].Enemy_Y & 0xff) + 0x10 + param_2))) {
    Actors[param_1].BlooperMoveCounter = 0;
  } else if ((FrameCounter & 1) == 0) {
    add_low_wraparound(&Actors[param_1].Enemy_Y, 1);
  }
}


// SMB:cc36
// SM2MAIN:986b
// Signature: [X] -> []
void MoveBulletBill(const u8 objoff) {
  if (actor_state_is_defeated(objoff)) {
    MoveJ_EnemyVertically(objoff);
  } else {
    Actors[objoff].Enemy_X_Speed = -0x18;
    MoveEnemyHorizontally(objoff);
  }
}


// SMB:cc4a
// SM2MAIN:987f
// Signature: [X] -> []
void MoveSwimmingCheepCheep(const u8 objoff) {
  if (actor_state_is_defeated(objoff)) {
    MoveEnemySlowVert(objoff);
    return;
  }

  const u8 cheepcheep_speed = actor_is(objoff, A_CHEEPCHEEP_GRAY) ? 0x40 : 0x80;

  u32 x = ((u32) Actors[objoff].Enemy_X << 8) + Actors[objoff].Enemy_X_frac;
  x -= cheepcheep_speed;

  Actors[objoff].Enemy_X = x >> 8;
  Actors[objoff].Enemy_X_frac = x & 0xff;

  if (objoff > 1) {
    if (Actors[objoff].CheepCheepMoveMFlag < 0x10) {
      sub_16_8_frac_2(&Actors[objoff].Enemy_Y, &Actors[objoff].Enemy_Y_frac,
                      ssw(0x20, 0x40));
    } else {
      add_16_8_frac_2(&Actors[objoff].Enemy_Y, &Actors[objoff].Enemy_Y_frac,
                      ssw(0x20, 0x40));
    }

    const i8 bVar3 = (Actors[objoff].Enemy_Y & 0xff) - Actors[objoff].CheepCheepOrigYPos;

    if (bVar3 > 0xe) {
      Actors[objoff].CheepCheepMoveMFlag = 0;
    } else if (bVar3 < -0xe) {
      Actors[objoff].CheepCheepMoveMFlag = 0x10;
    }
  }
}


// SMB:cd3c
// SM2MAIN:9971
// Signature: [X] -> []
void ProcFirebar(const u8 objoff) {
  GetEnemyOffscreenBits(objoff);

  if ((Enemy_OffscreenBits & 8) != 0) {
    return;
  }

  if (TimerControl == 0) {
    // Inlined: FirebarSpin
    // NES note: it's only called once, and inlining reveals a full 16-bit addition and subtraction

    u16 val = LOAD_16(Actors[objoff].FirebarSpinState_High,
                      Actors[objoff].FirebarSpinState_Low);

    if (FirebarSpinDirection[objoff] == 0) {
      val += (u8)FirebarSpinSpeed[objoff];
    } else {
      val -= (u8)FirebarSpinSpeed[objoff];
    }

    val &= 0x1fff;

    STORE_16(Actors[objoff].FirebarSpinState_High,
             Actors[objoff].FirebarSpinState_Low,
             val);
  }


  u8 tmp1 = Actors[objoff].FirebarSpinState_High;

  expect(is_actor_firebar(Actors[objoff].Enemy_ID));

  if (is_actor_firebar_long(Actors[objoff].Enemy_ID)) {
    if (tmp1 == 8 || tmp1 == 0x18) {
      tmp1 += 1;
      Actors[objoff].FirebarSpinState_High = tmp1;
    }
  }

  RelativeEnemyPosition(objoff);
  // NES note: There's normally a call to GetFirebarPosition right after RelativeEnemyPosition,
  // but it does nothing. The results are unused.
  // This port omits it.

  const u8 sproff = Enemy_SprDataOffset[objoff];
  SPRITE_Y(sproff, 0) = Enemy_Rel_YPos;
  SPRITE_X(sproff, 0) = Enemy_Rel_XPos;

  u8 bVar2 = FirebarCollision(sproff, Enemy_Rel_XPos, Enemy_Rel_YPos);

  expect(is_actor_firebar(Actors[objoff].Enemy_ID));

  const u8 tmpred = is_actor_firebar_long(Actors[objoff].Enemy_ID) ? 11 : 5;

  for (int i = 0; i < tmpred; i++) {
    struct_r01r02r03 sVar6;
    sVar6 = GetFirebarPosition(tmp1, i);
    bVar2 = DrawFirebar_Collision(sVar6.r01, sVar6.r02, sVar6.r03, bVar2);

    if (i == 4) {
      bVar2 = Enemy_SprDataOffset[DuplicateObj_Offset];
    }
  }

  // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
  rEF = tmp1;
}


// SMB:cdbb
// SM2MAIN:99f0
// Signature: [r01, r02, r03, r06] -> [r06]
u8 DrawFirebar_Collision(const u8 param_2, const u8 param_3, const u8 param_4, const u8 param_5) {
  const u8 bVar1 = Enemy_Rel_XPos + ((param_4 & 1) != 0 ? param_2 : -param_2);

  SPRITE_X(param_5, 0) = bVar1;

  u8 bVar3;
  if (ABS_DIFF(bVar1, Enemy_Rel_XPos) <= 0x58) {
    bVar3 = Enemy_Rel_YPos;
    if (Enemy_Rel_YPos != SPRITE_Y_OFFSCREEN) {
      bVar3 = Enemy_Rel_YPos + ((param_4 & 2) != 0 ? param_3 : -param_3);
    }
  } else {
    bVar3 = SPRITE_Y_OFFSCREEN;
  }
  SPRITE_Y(param_5, 0) = bVar3;

  return FirebarCollision(param_5, bVar1, bVar3);
}


// SMB:ce08
// SM2MAIN:9a3d
// Signature: [Y, r06, r07] -> [r06]
u8 FirebarCollision(const u8 param_1, const u8 param_3, const u8 param_4) {
  DrawFirebar(param_1);

  if ((StarInvincibleTimer != 0 && TimerControl != 0) || (Player_Y < 0x100 || Player_Y >= 0x200)) {
    return param_1 + 4;
  }

  static const u8 firebar_y_pos[3] = {0, 12, 24};

  for (int i = 0; i < 3; i++) {
    if (i < 2) {
      if (PlayerSize != 0 || CrouchingFlag) {
        continue;
      }
    }

    if (param_3 >= 0xf0) {
      continue;
    }

    const u8 x = SPRITE_X(0, 1) + 4;
    const u8 y = (Player_Y & 0xff) + firebar_y_pos[i];

    const u8 diff_x = ABS_DIFF_SIGNED(x, param_3);
    const u8 diff_y = ABS_DIFF_SIGNED(y, param_4);

    if (diff_x < 8 && diff_y < 8) {
      Actors[0].Enemy_MovingDir = x >= param_3 ? 1 : 2;
      InjurePlayer();
      break;
    }
  }

  return param_1 + 4;
}


// SMB:ce8e
// SM2MAIN:9ac3
// Signature: [A, r00] -> [r01, r02, r03]
struct_r01r02r03 GetFirebarPosition(const u8 param_1, const u8 param_2) {
  struct_r01r02r03 sVar3;

  // bVar1 = 0123456787654321 ...
  // bVar2 = 8765432101234567 ...
  u8 bVar1 = param_1 % 16;
  if (bVar1 > 8) {
    bVar1 = 16 - bVar1;
  }
  u8 bVar2 = (param_1 + 8) % 16;
  if (bVar2 > 8) {
    bVar2 = 16 - bVar2;
  }

  expect(param_1 <= 0x1f);
  expect(param_2 < 11);

  static const u8 mirror_lookup[4] = { 1, 3, 2, 0 };

  static const u8 pos_lookup[11][9] = {
    { 0x00, 0x01, 0x03, 0x04, 0x05, 0x06, 0x07, 0x07, 0x08, },
    { 0x00, 0x03, 0x06, 0x09, 0x0b, 0x0d, 0x0e, 0x0f, 0x10, },
    { 0x00, 0x04, 0x09, 0x0d, 0x10, 0x13, 0x16, 0x17, 0x18, },
    { 0x00, 0x06, 0x0c, 0x12, 0x16, 0x1a, 0x1d, 0x1f, 0x20, },
    { 0x00, 0x07, 0x0f, 0x16, 0x1c, 0x21, 0x25, 0x27, 0x28, },
    { 0x00, 0x09, 0x12, 0x1b, 0x21, 0x27, 0x2c, 0x2f, 0x30, },
    { 0x00, 0x0b, 0x15, 0x1f, 0x27, 0x2e, 0x33, 0x37, 0x38, },
    { 0x00, 0x0c, 0x18, 0x24, 0x2d, 0x35, 0x3b, 0x3e, 0x40, },
    { 0x00, 0x0e, 0x1b, 0x28, 0x32, 0x3b, 0x42, 0x46, 0x48, },
    { 0x00, 0x0f, 0x1f, 0x2d, 0x38, 0x42, 0x4a, 0x4e, 0x50, },
    { 0x00, 0x11, 0x22, 0x31, 0x3e, 0x49, 0x51, 0x56, 0x58, },
  };

  // NES note: The FirebarTblOffsets table (optimized away)
  // is just the index multiplied by 9

  sVar3.r02 = pos_lookup[param_2][bVar2];
  sVar3.r01 = pos_lookup[param_2][bVar1];
  sVar3.r03 = mirror_lookup[param_1 >> 3];
  return sVar3;
}


// SMB:cedf
// SM2MAIN:9b14
// Signature: [X] -> []
void MoveFlyingCheepCheep(const u8 objoff) {
  if (actor_state_is_defeated(objoff)) {
    Actors[objoff].Enemy_SprAttrib = 0;
    MoveJ_EnemyVertically(objoff);
    return;
  }

  static const i8 ypos_sub_lookup[16] = {
    -8, -96, 112, -67, 0, 32, 32, 32, 0, 0, -75, 30, 41, 32, -16, 8
  };

  MoveEnemyHorizontally(objoff);
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0xd, 0, 5);
  u8 bVar3 = ((u8) Actors[objoff].Enemy_Y_Speed_frac >> 4) & 0xf;

  i8 bVar1 = (Actors[objoff].Enemy_Y & 0xff) - ypos_sub_lookup[bVar3];

  if (bVar1 < 0) {
    bVar1 *= -1;
  }
  if (bVar1 >= 0 && bVar1 < 8) {
    Actors[objoff].Enemy_Y_Speed_frac += 0x10;
  }

  // NES note: There's an assignment to Enemy_SprAttrib in the original here.
  // It looked up FlyCCBPriority.
  // It's ultimately unused by the time it reaches Enemy_SprAttrib, however.
  // The FlyCCBPriority lookup also accesses code.

  Actors[objoff].Enemy_SprAttrib = 0;
}


// SMB:cf28
// SM2MAIN:9b5d
// Signature: [X] -> []
void MoveLakitu(const u8 objoff) {
  if (actor_state_is_defeated(objoff)) {
    MoveD_EnemyVertically(objoff);
    return;
  }

  if (actor_state_is_lakitu_normal(objoff)) {
    EnemyFrenzyBuffer = A_SPINY;
    Actors[objoff].LakituMoveSpeed = PlayerLakituDiff(objoff, 21, 48, 64);
  } else {
    // The lakitu is leaving

    Actors[objoff].LakituMoveDirection = 0;
    EnemyFrenzyBuffer = 0;
    Actors[objoff].LakituMoveSpeed = 0x10;
  }

  if ((Actors[objoff].LakituMoveDirection & 1) != 0) {
    Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
  } else {
    Actors[objoff].LakituMoveSpeed *= -1;
    Actors[objoff].Enemy_MovingDir = DIR_LEFT;
  }

  MoveEnemyHorizontally(objoff);
}


// SMB:cf6c
// SM2MAIN:9ba1
// Signature: [X, r01, r02, r03] -> [A]
i8 PlayerLakituDiff(const u8 objoff, const u8 param_2, const u8 param_3, const u8 param_4) {
  u8 bVar2 = 0;
  const struct_ncr00 sVar4 = PlayerEnemyDiff(objoff);
  u8 bVar1 = sVar4.r00;
  if (sVar4.n) {
    bVar2 = 1;
    bVar1 *= -1;
  }

  if (bVar1 >= 0x3c) {
    bVar1 = 0x3c;
    if (actor_is(objoff, A_LAKITU)) {
      if (bVar2 != Actors[objoff].LakituMoveDirection) {
        if (Actors[objoff].LakituMoveDirection != 0) {
          Actors[objoff].LakituMoveSpeed -= 1;
          if (Actors[objoff].LakituMoveSpeed != 0) {
            return Actors[objoff].LakituMoveSpeed;
          }
        }
        Actors[objoff].LakituMoveDirection = bVar2;
      }
    }
  }

  // NES note: the bit math and subtraction is simplified here.
  // The original treated the temporary registers as an array, which has to be flattened.
  // The original also performed a do-while loop where each iteration decremented A by 1 (lmao):
  //
  //    ; y = 0, 1, 2
  //    LDA $0001, y
  //    LDY $00
  // -  SEC
  //    SBC #1
  //    DEY
  //    BPL -

  bVar1 >>= 2;
  bVar1 &= 0xf;
  bVar1 += 1;

  if ((Player_X_Speed == 0) || (ScrollAmount == 0)) {
    return param_2 - bVar1;
  } else if (!actor_is(objoff, A_SPINY) && (Actors[objoff].LakituMoveDirection == 0)) {
    return param_2 - bVar1;
  } else if ((Player_X_Speed > 0 && Player_X_Speed <= 0x18) || (ScrollAmount <= 1)) {
    return param_3 - bVar1;
  } else {
    return param_4 - bVar1;
  }
}


// SMB:cfec
// SM2MAIN:9c21
// Signature: [] -> []
void BridgeCollapse(void) {
  if (actor_is(BowserFront_Offset, A_BOWSER)) {
    const u8 objoff = BowserFront_Offset;

    if (actor_state_get_raw(objoff) == 0) {
      BowserFeetCounter -= 1;
      if (BowserFeetCounter == 0) {
        BowserFeetCounter = 4;
        BowserBodyControls ^= 1;

        // NES note: x_lookup and y_lookup are extracted from BridgeCollapseData

        //                                axe chain  [                      bridge                    ]
        static const u8 x_lookup[15] = { 26,   24, 24, 22, 20, 18, 16, 14, 12, 10,  8,  6,  4,  2,  0};
        static const u8 y_lookup[15] = {  0,    2,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4,  4};

        expect(BridgeCollapseOffset < 15);

        const u8 x = x_lookup[BridgeCollapseOffset];
        const u8 y = y_lookup[BridgeCollapseOffset];

        // x and y should be multiples of 2
        expect((x % 2) == 0);
        expect((y % 2) == 0);

        // TODO: add screen page to this
        const u16 mt_x = x / 2;
        const u16 mt_y = (y / 2) + 6;

        // Inlined: RemBridge
        draw_block_metatile(mt_x, mt_y, BMT_VOID);

        Square2SoundQueue = SOUND_SQ2_KABOOM;
        NoiseSoundQueue = SOUND_NOISE_BRICKSHATTER;
        BridgeCollapseOffset += 1;
        if (BridgeCollapseOffset == 0xf) {
          // Inlined: InitVStf
          Actors[objoff].Enemy_Y_Speed = 0;
          Actors[objoff].Enemy_Y_Speed_frac = 0;

          expect(actor_state_get_raw(objoff) == 0);
          actor_state_set_falling_override(objoff);

          Square2SoundQueue = SOUND_SQ2_BOWSERFALL;
        }
      }
      BowserGfxHandler(objoff);
      return;
    }
    if (actor_state_is_falling_override(objoff) && ((Actors[objoff].Enemy_Y & 0xff) < 0xe0)) {
      MoveD_Bowser(objoff);
      return;
    }
  }
  EventMusicQueue = MUSIC_EVENT_STOP;
  expect(OperMode == OM_UNK_2);
  expect(OperMode_Task == OMT_2_UNK_0);
  OperMode_Task = OMT_2_UNK_1;
  KillAllEnemies();
}


// SMB:d00f
// SM2MAIN:9c44
// Signature: [X] -> []
void MoveD_Bowser(const u8 objoff) {
  MoveEnemySlowVert(objoff);
  BowserGfxHandler(objoff);
}


// SMB:d065
// SM2MAIN:9c9a
// Signature: [X] -> []
void RunBowser(const u8 objoff) {
  u8 bVar1;
  struct_ncr00 sVar4;

  static const u8 random_lookup[4] = { 0x21, 0x41, 0x11, 0x31 };

  if (actor_state_is_defeated(objoff)) {
    if ((Actors[objoff].Enemy_Y & 0xff) >= 0xe0) {
      KillAllEnemies();
      return;
    }
    MoveD_Bowser(objoff);
    return;
  }
  EnemyFrenzyBuffer = 0;
  if (TimerControl != 0) {
    goto ChkFireB;
  }
  if ((BowserBodyControls & 0x80) == 0) {
    BowserFeetCounter -= 1;
    if (BowserFeetCounter == 0) {
      BowserFeetCounter = 0x20;
      BowserBodyControls ^= 1;
    }
    if ((FrameCounter & 0xf) == 0) {
      Actors[objoff].Enemy_MovingDir = DIR_LEFT;
    }
    if ((Actors[objoff].EnemyFrameTimer != 0)) {
      sVar4 = PlayerEnemyDiff(objoff);
      if (sVar4.n) {
        Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
        BowserMovementSpeed = 2;
        Actors[objoff].EnemyFrameTimer = 0x20;
        BowserFireBreathTimer = 0x20;
        if ((Actors[objoff].Enemy_X & 0xff) >= 0xc8) {
          goto HammerChk;
        }
      }
    }
    if ((FrameCounter & 3) == 0) {
      if ((Actors[objoff].Enemy_X & 0xff) == BowserOrigXPos) {
        MaxRangeFromOrigin = random_lookup[PseudoRandomBitReg[objoff] & 3];
      }
      bVar1 = (Actors[objoff].Enemy_X & 0xff) + BowserMovementSpeed;
      set_16_lo(&Actors[objoff].Enemy_X, bVar1);
      if (Actors[objoff].Enemy_MovingDir != 1) {
        i8 bVar2;
        bVar2 = -1;
        bVar1 -= BowserOrigXPos;
        if (bVar1 >= 0x80) {
          bVar1 *= -1;
          bVar2 = 1;
        }
        if (MaxRangeFromOrigin <= bVar1) {
          BowserMovementSpeed = bVar2;
        }
      }
    }
  }
HammerChk:
  if (Actors[objoff].EnemyFrameTimer == 0) {
    MoveEnemySlowVert(objoff);
    if ((WorldNumber >= 5) && ((FrameCounter & 3) == 0)) {
      SpawnHammerObj(objoff);
    }
    if ((Actors[objoff].Enemy_Y & 0xff) >= 0x80) {
      Actors[objoff].EnemyFrameTimer = random_lookup[PseudoRandomBitReg[objoff] & 3];
    }
  } else if (Actors[objoff].EnemyFrameTimer == 1) {
    sub_low_wraparound(&Actors[objoff].Enemy_Y, 1);
    // Inlined: InitVStf
    Actors[objoff].Enemy_Y_Speed_frac = 0;
    Actors[objoff].Enemy_Y_Speed = -2;
  }
ChkFireB:

  if ((WorldNumber != 7) && (WorldNumber >= 5)) {
    BowserGfxHandler(objoff);
    return;
  }
  if (BowserFireBreathTimer != 0) {
    BowserGfxHandler(objoff);
    return;
  }
  BowserFireBreathTimer = 0x20;
  BowserBodyControls ^= 0x80;

  if ((BowserBodyControls & 0x80) == 0) {
    BowserGfxHandler(objoff);
    return;
  }

  BowserFireBreathTimer = SetFlameTimer();

  if (SecondaryHardMode) {
    BowserFireBreathTimer -= 0x10;
  }
  EnemyFrenzyBuffer = A_BOWSER_FLAME;
  BowserGfxHandler(objoff);
}


// SMB:d071
// SM2MAIN:9ca6
// Signature: [] -> []
void KillAllEnemies(void) {
  for (int i = 0; i < 5; i++) {
    EraseEnemyObject(i);
  }

  EnemyFrenzyBuffer = 0;
}


static void EnemyGfxHandler_bowser(const u8 objoff, const u8 bowser_gfx_flag);


// SMB:d17b
// SM2MAIN:9db0
// Signature: [X] -> []
void BowserGfxHandler(const u8 objoff) {
  expect(actor_is(objoff, A_BOWSER));

  expect(BowserGfxFlag == 0);

  // NES note: BowserGfxFlag ($036a) is only used here and the EnemyGfxHandler tree.
  // It's been optimized away.
  // Between the increment and its uses, there are no accidental array reads/writes in the original that could access it.

  // Inlined: ProcessBowserHalf
  // Inlined: RunRetainerObj

  // Inlined: RunRetainerObj
  GetEnemyOffscreenBits(objoff);
  RelativeEnemyPosition(objoff);
  EnemyGfxHandler_bowser(objoff, 1);

  if (actor_state_is_bowser_normal(objoff)) {
    Actors[objoff].Enemy_BoundBoxCtrl = 10;
    GetEnemyBoundBox(objoff);
    PlayerEnemyCollision(objoff);
  }

  const u8 dup_objoff = DuplicateObj_Offset;

  const i8 cVar3 = ((Actors[objoff].Enemy_MovingDir & 1) != 0) ? -0x10 : 0x10;
  set_16_lo(&Actors[dup_objoff].Enemy_X, Actors[objoff].Enemy_X + cVar3);
  set_16_lo(&Actors[dup_objoff].Enemy_Y, Actors[objoff].Enemy_Y + 8);
  actor_state_set_raw(dup_objoff, actor_state_get_raw(objoff));
  Actors[dup_objoff].Enemy_MovingDir = Actors[objoff].Enemy_MovingDir;

  actor_set_id(dup_objoff, A_BOWSER);

  GetEnemyOffscreenBits(dup_objoff);
  RelativeEnemyPosition(dup_objoff);
  EnemyGfxHandler_bowser(dup_objoff, 2);

  if (actor_state_is_bowser_normal(dup_objoff)) {
    Actors[dup_objoff].Enemy_BoundBoxCtrl = 10;
    GetEnemyBoundBox(dup_objoff);
    PlayerEnemyCollision(dup_objoff);
  }
}


// SMB:d1d9
// SM2MAIN:9e0e
// Signature: [] -> [A]
u8 SetFlameTimer(void) {
  static const u8 timer_lookup[8] = { 0xbf, 0x40, 0xbf, 0xbf, 0xbf, 0x40, 0x40, 0xbf };

  expect(BowserFlameTimerCtrl < 8);

  const u8 bVar1 = BowserFlameTimerCtrl;
  BowserFlameTimerCtrl = (BowserFlameTimerCtrl + 1) & 7;

  return timer_lookup[bVar1];
}


// SMB:d1eb
// SM2MAIN:9e20
// Signature: [X] -> []
void ProcBowserFlame(const u8 objoff) {
  if (TimerControl == 0) {
    u32 x = ((u32) Actors[objoff].Enemy_X << 8) + Actors[objoff].Enemy_X_frac;

    x -= SecondaryHardMode ? 0x160 : 0x140;

    Actors[objoff].Enemy_X = x >> 8;
    Actors[objoff].Enemy_X_frac = x & 0xff;

    if ((Actors[objoff].Enemy_Y & 0xff) != FlameYPosData[Actors[objoff].BowserFlamePRandomOfs]) {
      add_low_wraparound(&Actors[objoff].Enemy_Y,
                         Actors[objoff].Enemy_Y_Speed_frac);
    }
  }

  RelativeEnemyPosition(objoff);

  if (actor_state_get_raw(objoff) != 0) {
    return;
  }

  const u8 bVar55 = ((FrameCounter & 2) != 0) ? 0x82 : 2;
  const u8 offset = Enemy_SprDataOffset[objoff];

  static const u8 tiles[3] = { STILE_BOWSER_FLAME_0, STILE_BOWSER_FLAME_1, STILE_BOWSER_FLAME_2 };

  for (int i = 0; i < 3; i++) {
    SPRITE_Y_strict(offset, i) = Enemy_Rel_YPos;
    SPRITE_TILE_semistrict(offset, i) = tiles[i];
    SPRITE_ATTR_semistrict(offset, i) = bVar55;
    SPRITE_X_semistrict(offset, i) = Enemy_Rel_XPos;
    Enemy_Rel_XPos += 8;
  }

  GetEnemyOffscreenBits(objoff);
  const u8 bVar3 = Enemy_SprDataOffset[objoff];

  const u8 bits = Enemy_OffscreenBits;

  if ((bits & 1) != 0) {
    SPRITE_Y(bVar3, 3) = SPRITE_Y_OFFSCREEN;
  }
  if ((bits & 2) != 0) {
    SPRITE_Y(bVar3, 2) = SPRITE_Y_OFFSCREEN;
  }
  if ((bits & 4) != 0) {
    SPRITE_Y(bVar3, 1) = SPRITE_Y_OFFSCREEN;
  }
  if ((bits & 8) != 0) {
    SPRITE_Y(bVar3, 0) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:d295
// SM2MAIN:9eca
// Signature: [X] -> []
void RunFireworks(const u8 objoff) {
  const u8 bVar1 = Actors[objoff].ExplosionTimerCounter - 1;
  Actors[objoff].ExplosionTimerCounter = bVar1;
  if (bVar1 == 0) {
    Actors[objoff].ExplosionTimerCounter = 8;
    Actors[objoff].ExplosionGfxCounter += 1;
    if (Actors[objoff].ExplosionGfxCounter > 2) {
      actor_deactivate(objoff);
      Square2SoundQueue = SOUND_SQ2_KABOOM;
      EndAreaPoints(50);
      return;
    }
  }
  RelativeEnemyPosition(objoff);
  Fireball_Rel_YPos = Enemy_Rel_YPos;
  Fireball_Rel_XPos = Enemy_Rel_XPos;
  DrawExplosion_Fireworks(Actors[objoff].ExplosionGfxCounter,
                          Enemy_SprDataOffset[objoff]);
}


// SMB:d2d9
// SM2MAIN:9f0e
// Signature: [X] -> []
void RunStarFlagObj(const u8 objoff) {
  EnemyFrenzyBuffer = 0;

  const u8 param_1 = StarFlagTaskControl;

  if (param_1 == STARFLAGTASK_UNK_0) {
    // StarFlagExit();
    return;
  }
  if (param_1 == STARFLAGTASK_UNK_1) {
    GameTimerFireworks(objoff);
    StarFlagTaskControl = STARFLAGTASK_UNK_2;
    return;
  }
  if (param_1 == STARFLAGTASK_UNK_2) {
    // AwardGameTimerPoints(objoff);
    if (GameTimerDisplay[0] == 0 && GameTimerDisplay[1] == 0 && GameTimerDisplay[2] == 0) {
      StarFlagTaskControl = STARFLAGTASK_UNK_3;
    } else {
      AwardTimerCastle();
    }
    return;
  }
  if (param_1 == STARFLAGTASK_UNK_3) {
    // RaiseFlagSetoffFWorks(objoff);
    if ((Actors[objoff].Enemy_Y & 0xff) >= 0x72) {
      sub_low_wraparound(&Actors[objoff].Enemy_Y, 1);
      DrawStarFlag(objoff);
    } else if ((FireworksCounter != 0) && (FireworksCounter < 0x80)) {
      EnemyFrenzyBuffer = A_FIREWORKS;
      DrawStarFlag(objoff);
    } else {
      DrawStarFlag(objoff);
      EnemyIntervalTimer[objoff] = 6;
      StarFlagTaskControl = STARFLAGTASK_UNK_4;
    }
    return;
  }
  if (param_1 == STARFLAGTASK_UNK_4) {
    // DelayToAreaEnd(objoff);

    DrawStarFlag(objoff);
    if ((EnemyIntervalTimer[objoff] == 0) && (EventMusicBuffer == 0)) {
      StarFlagTaskControl = STARFLAGTASK_UNK_5;
    }
    return;
  }
  if (param_1 >= STARFLAGTASK_UNK_5) {
    return;
  }
}


// SMB:d2f2
// SM2MAIN:9f27
// Signature: [X] -> []
void GameTimerFireworks(const u8 objoff) {
  expect(actor_is(objoff, A_STARFLAG));

  const u8 last_digit = GameTimerDisplay[2];

  // Between 0 and 127 inclusive
  u8 counter = 0;

#ifdef SMB1_MODE
  if (last_digit == 1) {
    counter = 1;
  } else if (last_digit == 3) {
    counter = 3;
  } else if (last_digit == 6) {
    counter = 6;
  }
#endif

#ifdef SMB2J_MODE
  if (last_digit == CoinDisplay[1]) {
    // only show fireworks if the last digit of the timer
    // is the last digit of the coins

    if ((last_digit & 1) == 0) {
      // timer is even
      counter = 6;
    } else {
      // timer is odd
      counter = 3;
    }
  }
#endif

  // Set the starflag actor state to a lookup offset:
  // initial fireworks counter + starflag state = 6
  if (counter > 0 && counter < 128) {
    FireworksCounter = counter;
    actor_state_set_raw(objoff, 6 - counter);
  } else {
    // No fireworks
    FireworksCounter = 0xff;
    actor_state_set_raw(objoff, 0);
  }

  // Note: StarFlagTaskControl increment moved to caller
}


// SMB:d31d
// SM2MAIN:9f57
// Signature: [] -> []
void AwardTimerCastle(void) {
  if ((FrameCounter & 4) != 0) {
    Square2SoundQueue = SOUND_SQ2_TIMER_TICK;
  }

  // Inlined: DigitsMathRoutine
  if (OperMode != OM_UNK_0) {
    add_to_digits_6(&TimerDigits[0], -1);
  }

  EndAreaPoints(5);
}


// SMB:d336
// SM2MAIN:9f70
void EndAreaPoints(i32 amount) {
  // Old signature: [] -> []
  // Modified to accept addend

#ifdef SMB1_MODE
  // Inlined: DigitsMathRoutine
  if (OperMode != OM_UNK_0) {
    if (CurrentPlayer == 0) {
      add_to_digits_6(&ScoreDigits_Player1[0], amount);
    } else {
      add_to_digits_6(&ScoreDigits_Player2[0], amount);
    }
  }

  expect(CurrentPlayer < 2);

  // Inlined: WriteDigits
  draw_timer_digits();
  if (CurrentPlayer == 0) {
    draw_player1_score_digits();
  } else {
    draw_player2_score_digits();
  }
#endif

#ifdef SMB2J_MODE
  // Inlined: DigitsMathRoutine
  if (OperMode != OM_UNK_0) {
    add_to_digits_6(&ScoreDigits_Player1[0], amount);
  }
  // Inlined: WriteDigits
  draw_timer_digits();
  draw_player1_score_digits();
#endif
}


// SMB:d365
// SM2MAIN:9f91
// Signature: [X] -> []
void DrawStarFlag(const u8 objoff) {
  static const u8 xpos_lookup[4] = { 0, 8, 0, 8 };
  static const u8 ypos_lookup[4] = { 0, 0, 8, 8 };
  static const u8 tile_lookup[4] = { STILE_FLAG_TL, STILE_FLAG_TR, STILE_FLAG_BL, STILE_FLAG_BR };

  RelativeEnemyPosition(objoff);
  const u8 bVar2 = Enemy_SprDataOffset[objoff];

  for (int i = 0; i < 4; i++) {
    SPRITE_X_semistrict(bVar2, 3-i)    = Enemy_Rel_XPos + xpos_lookup[i];
    SPRITE_Y_strict(bVar2, 3-i)        = Enemy_Rel_YPos + ypos_lookup[i];
    SPRITE_TILE_semistrict(bVar2, 3-i) = tile_lookup[i];
    SPRITE_ATTR_semistrict(bVar2, 3-i) = SPRATTR_DRAWBEHIND | 2;
  }
}


// SMB:d3b0
// SM2MAIN:9fdc
// Signature: [X] -> []
void MovePiranhaPlant(const u8 objoff) {
  if ((actor_state_get_raw(objoff) == 0) && (Actors[objoff].EnemyFrameTimer == 0)) {
    if (Actors[objoff].PiranhaPlant_MoveFlag == 0) {
      if (Actors[objoff].PiranhaPlant_Y_Speed >= 0) {
        const struct_ncr00 sVar4 = PlayerEnemyDiff(objoff);
        const u8 bVar3 = sVar4.n ? -sVar4.r00 : sVar4.r00;

        if (bVar3 < PiranhaPlantCompareOperand) {
          // PutinPipe
          Actors[objoff].Enemy_SprAttrib = 0x20;
          return;
        }
      }

      Actors[objoff].PiranhaPlant_Y_Speed *= -1;
      Actors[objoff].PiranhaPlant_MoveFlag += 1;
    }

    const u8 bVar3 = Actors[objoff].PiranhaPlant_Y_Speed < 0
      ? Actors[objoff].PiranhaPlantUpYPos
      : Actors[objoff].PiranhaPlantDownYPos;

    if (TimerControl == 0) {
      bool cond1 = (FrameCounter & 1) != 0;

      // NES note: The original SMB2J compared EnemyAttributeData[13],
      // but it's a value in code that's changed by InitPiranhaPlant.
      // It's indirectly checking for World 4 or hard worlds.
#ifdef SMB2J_MODE
      cond1 |= PiranhaPlantHardMode;
#endif

      if (cond1) {
        add_low_wraparound(&Actors[objoff].Enemy_Y,
                           Actors[objoff].PiranhaPlant_Y_Speed);

        if ((Actors[objoff].Enemy_Y & 0xff) == bVar3) {
          Actors[objoff].PiranhaPlant_MoveFlag = 0;
          Actors[objoff].EnemyFrameTimer = 0x40;
        }
      }
    }
  }

  // PutinPipe
  Actors[objoff].Enemy_SprAttrib = 0x20;
}


// SMB:d541
// SM2MAIN:a17b
static inline u16 SetupPlatformRope(const bool cond1, const u8 objoff) {
  // Note: Reworked just to return a PPU address
  // Original Signature: [A, Y] -> [X, r00, r01]

  const u8 ypos = (Actors[objoff].Enemy_Y & 0xff) + (cond1 ? 0 : 8);

  u16 xpos = Actors[objoff].Enemy_X;

  if (!SecondaryHardMode) {
    // NES note: There's a carry bug here.
    // The original game adds 8, then 16 if not in secondary hard mode.
    // The carry result from adding the 16 is used, instead of the total 24.

    if ((xpos & 0xff) >= 256-8) {
      xpos -= 256;
    }

    xpos += 24;
  } else {
    xpos += 8;
  }

  const u16 nametable = ((xpos & 0x100) == 0) ? 0x2000 : 0x2400;

  const u8 y_tile_pos = ypos >> 3;
  const u8 x_tile_pos = (xpos & 0xff) >> 3;

  u16 addr = nametable | (y_tile_pos << 5) | (x_tile_pos & 0xfe);

  //                             v bits 7-4 of x
  // PPU address: 0010 0Nyy yyyx xxx0
  //                     ^ bits 7-3 of y
  //                    ^ nametable if x is on odd page

  if ((Actors[objoff].Enemy_Y & 0xff) >= 0xe8) {
    // Turn off bit 6
    // Probably to prevent the address from going into the attribute table
    addr &= (u16)(~0x0040);
  }

  return addr;
}


// SMB:d432
// SM2MAIN:a065
// Signature: [X] -> []
void BalancePlatform(const u8 objoff) {
  if ((Actors[objoff].Enemy_Y >> 8) == 3) {
    EraseEnemyObject(objoff);
    return;
  }

  // The actor state is the index of the other platform
  const u8 idx = actor_state_get_raw(objoff);

  if ((i8)idx < 0) {
    // No other platform is defined
    return;
  }

#ifdef SMB2J_MODE
  if (!actor_is(idx, A_LARGEPLATFORM_BALANCE)) {
    return;
  }
#endif

  if (Actors[objoff].Enemy_MovingDir != 0) {
    PlatformFall(objoff, idx);
    return;
  }

  if ((Actors[objoff].Enemy_Y & 0xff) < 0x2e) {
    if (idx != PlatformCollisionFlag[objoff]) {
      set_16_lo(&Actors[objoff].Enemy_Y, 0x2f);
      StopPlatforms(objoff, idx);
      return;
    }
    InitPlatformFall(idx, objoff);
    return;
  }

  if ((Actors[idx].Enemy_Y & 0xff) < 0x2e) {
    if (objoff != PlatformCollisionFlag[objoff]) {
      set_16_lo(&Actors[idx].Enemy_Y, 0x2f);
      StopPlatforms(objoff, idx);
      return;
    }
    InitPlatformFall(idx, objoff);
    return;
  }

  // 0 = stop
  // 1 = up
  // 2 = down
  int platform_mode = 1;

  const u8 bVar2 = PlatformCollisionFlag[objoff];

  if ((bVar2 & 0x80) == 0) {
    if (bVar2 == objoff) {
      platform_mode = 2;
    }
  } else {
    i16 yvel = LOAD_i16(Actors[objoff].Enemy_Y_Speed,
                        Actors[objoff].Enemy_Y_Speed_frac);
    yvel += 5;

    if (yvel < 0) {
      platform_mode = 2;
    }
    if (yvel >= 0 && yvel <= 10) {
      platform_mode = 0;
    }
  }

  const u8 bStack0000 = (Actors[objoff].Enemy_Y & 0xff);

  switch (platform_mode) {
  case 0:
    StopPlatforms(objoff, idx);
    break;

  case 1:
    MovePlatformUp(objoff);
    break;

  case 2:
    MovePlatformDown(objoff);
    break;
  }

  expect(actor_state_get_raw(objoff) == idx);

  add_low_wraparound(&Actors[idx].Enemy_Y,
                     (bStack0000 - (Actors[objoff].Enemy_Y & 0xff)));

  if ((PlatformCollisionFlag[objoff] & 0x80) == 0) {
    PositionPlayerOnVPlat(PlatformCollisionFlag[objoff]);
  }

  const i16 yvel = LOAD_i16(Actors[objoff].Enemy_Y_Speed,
                            Actors[objoff].Enemy_Y_Speed_frac);
  const i8 yspd = Actors[objoff].Enemy_Y_Speed;

  if ((yvel != 0) && (VRAM_Buffer1_Offset < 32)) {
    // Draw or erase both ends of the platform ropes

    // Note: This whole block is reworked to be easier to understand.
    // The logic for writing to the vram is different, but the output is exactly the same.

    const bool cond = yspd >= 0;


    // Right hand side

    const u16 ppuaddr_1 = SetupPlatformRope(cond, objoff);

    VRAM1_DRAW(ppuaddr_1,
               cond ? BGTILE_FLAGPOLE_ROPE_L : BGTILE_BLANK_0,
               cond ? BGTILE_FLAGPOLE_ROPE_R : BGTILE_BLANK_0);

    // Left hand side

    const u16 ppuaddr_2 = SetupPlatformRope(!cond, idx);

    VRAM1_DRAW(ppuaddr_2,
               !cond ? BGTILE_FLAGPOLE_ROPE_L : BGTILE_BLANK_0,
               !cond ? BGTILE_FLAGPOLE_ROPE_R : BGTILE_BLANK_0);
  }
}


// SMB:d598
// SM2MAIN:a1d2
// Signature: [Y, r08] -> []
void InitPlatformFall(const u8 param_1, const u8 objoff) {
  GetEnemyOffscreenBits(param_1);

  SetupFloateyNumber(6, objoff);
  Actors[objoff].FloateyNum_X_Pos = Player_Rel_XPos;
  Actors[objoff].FloateyNum_Y_Pos = (Player_Y & 0xff);
  Actors[objoff].Enemy_MovingDir = DIR_RIGHT;

  // NES note: GetEnemyOffscreenBits sets Y=1. This is later used by StopPlatforms.
  // This is either a bug, or just a way to reuse the value. Either way, it's best extracted out to the caller (here).
  StopPlatforms(objoff, 1);
}


// SMB:d5b1
// SM2MAIN:a1eb
// Signature: [X, Y] -> []
void StopPlatforms(const u8 param_1, const u8 param_2) {
  // Inlined: InitVStf
  Actors[param_1].Enemy_Y_Speed = 0;
  Actors[param_1].Enemy_Y_Speed_frac = 0;
  Actors[param_2].Enemy_Y_Speed = 0;
  Actors[param_2].Enemy_Y_Speed_frac = 0;
}


// SMB:d5bb
// SM2MAIN:a1f5
// Signature: [X, Y] -> []
void PlatformFall(const u8 objoff, const u8 param_2) {
  // Inlined: MoveFallingPlatform
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0x20, 0, 3);
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(param_2, 0, 0x20, 0, 3);

  if (PlatformCollisionFlag[objoff] < 0x80) {
    PositionPlayerOnVPlat(PlatformCollisionFlag[objoff]);
  }
}


// SMB:d5d3
// SM2MAIN:a20d
// Signature: [X] -> []
void YMovingPlatform(const u8 objoff) {
  if (Actors[objoff].Enemy_Y_Speed == 0 && Actors[objoff].Enemy_Y_Speed_frac == 0) {
    Actors[objoff].Enemy_Y_frac = 0;
    if ((Actors[objoff].Enemy_Y & 0xff) < Actors[objoff].YPlatformTopYPos) {
      if ((FrameCounter & 7) == 0) {
        add_low_wraparound(&Actors[objoff].Enemy_Y, 1);
      }
      ChkYPCollision(objoff);
      return;
    }
  }
  if (Actors[objoff].YPlatformCenterYPos <= (Actors[objoff].Enemy_Y & 0xff)) {
    MovePlatformUp(objoff);
    ChkYPCollision(objoff);
    return;
  }
  MovePlatformDown(objoff);
  ChkYPCollision(objoff);
}


// SMB:d5fe
// SM2MAIN:a238
// Signature: [X] -> []
void ChkYPCollision(const u8 param_1) {
  if (PlatformCollisionFlag[param_1] < 0x80) {
    PositionPlayerOnVPlat(param_1);
  }
}


// SMB:d607
// SM2MAIN:a241
// Signature: [X] -> []
void XMovingPlatform(const u8 objoff) {
  XMoveCntr_Platform(0xe, objoff);
  const i8 sVar2 = MoveWithXMCntrs(objoff);
  if (PlatformCollisionFlag[objoff] < 0x80) {
    PositionPlayerOnHPlat(objoff, sVar2);
  }
}


// SMB:d614
// SM2MAIN:a24e
// Signature: [X, r00] -> []
void PositionPlayerOnHPlat(const u8 param_1, const i8 param_2) {
  Player_X += param_2;

  Platform_X_Scroll = param_2;
  PositionPlayerOnVPlat(param_1);
}


// SMB:d631
// SM2MAIN:a26b
// Signature: [X] -> []
void DropPlatform(const u8 objoff) {
  if (PlatformCollisionFlag[objoff] >= 0x80) {
    return;
  }

  // Inlined: MoveDropPlatform
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(objoff, 0, 0x7f, 0, 2);
  PositionPlayerOnVPlat(objoff);
}


// SMB:d63d
// SM2MAIN:a277
// Signature: [X] -> []
void RightPlatform(const u8 objoff) {
  const i8 sVar2 = MoveEnemyHorizontally(objoff);
  if (PlatformCollisionFlag[objoff] < 0x80) {
    Actors[objoff].Enemy_X_Speed = 0x10;
    PositionPlayerOnHPlat(objoff, sVar2);
  }
}


// SMB:d64f
// SM2MAIN:a289
// Signature: [X] -> []
void MoveLargeLiftPlat(const u8 param_1) {
  MoveLiftPlatforms(param_1);
  ChkYPCollision(param_1);
}


// SMB:d655
// SM2MAIN:a28f
// Signature: [X] -> []
void MoveSmallPlatform(const u8 param_1) {
  MoveLiftPlatforms(param_1);
  ChkSmallPlatCollision(param_1);
}


// SMB:d65b
// SM2MAIN:a295
// Signature: [X] -> []
void MoveLiftPlatforms(const u8 param_1) {
  if (TimerControl != 0) {
    return;
  }

  const u16 old_y = Actors[param_1].Enemy_Y;

  add_16_8_frac(&Actors[param_1].Enemy_Y, &Actors[param_1].Enemy_Y_frac,
                Actors[param_1].Enemy_Y_Speed,
                Actors[param_1].Enemy_Y_Speed_frac);

  // Quirk: keep high byte unmodified
  set_16_hi(&Actors[param_1].Enemy_Y, old_y >> 8);
}


// SMB:d671
// SM2MAIN:a2ab
// Signature: [X] -> []
void ChkSmallPlatCollision(const u8 param_1) {
  if (PlatformCollisionFlag[param_1] != 0) {
    PositionPlayerOnS_Plat(PlatformCollisionFlag[param_1], param_1);
  }
}

// Return true if the actor at the given index should be erased.
static inline bool offscreenboundscheck_condition(const u8 idx) {
  // NES note: the original had _tons_ of quirks with the carry flag,
  // because ADC and SBC were not accompanied with a CLC or SEC.
  // These quirks are separated in case a feature-enhancing port wants to remove them.

  const u8 actor_id = actor_get_id(idx);

  if (actor_id == A_FLYING_CHEEPCHEEP) {
    return false;
  }

  const i16 sl = (i16)ScreenLeft;
  const i16 sr = (i16)ScreenRight;
  const i16 e  = (i16) Actors[idx].Enemy_X;

  i16 left_bound  = sl - 0x48;
  i16 right_bound = sr + 0x48;

  switch (actor_id) {
  case A_HAMMER_BRO:
  case A_PIRANHA_PLANT:
#ifdef SMB2J_MODE
  case A_PIRANHA_PLANT_SMB2J:
#endif

    left_bound = sl - 0x10;

    // carry quirk
    if ((sl & 0xff) >= 0x100 - (0x48 - 0x10) - 1) {
      left_bound -= 0xff;
    }

    break;
  }

  // carry quirk, only for these enemies
  // NES note: These are all less than A_PIRANHA_PLANT.
  // CPY #13 clears the carry bit because actor_id < 13.
  // SBC #$48 then subtracts 0x48+1 because carry = 0.
  switch (actor_id) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GOOMBA:
  case A_BLOOBER:
  case A_BULLET_BILL:
  case A_GREEN_PARATROOPA_INPLACE:
  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_PODOBOO:
#ifdef SMB1_MODE
  // Note: This matches the behavior of SMB1, even though this id isn't supposed to be used.
  case A_PIRANHA_PLANT_SMB2J:
#endif

    left_bound -= 1;

    break;
  }

  // carry quirk: SBC #$00
  right_bound += sl < 0 || left_bound >= 0;

  if (e - left_bound < 0) {
    // Object is left of the left bound. Erase.
    return true;
  }

  if (e - right_bound >= 0) {
    // Object is right of the right bound. Erase, with some exceptions.

    // Note: this reads the actor state even if the slot is deactivated

    if (actor_state_get_raw_unchecked(idx) == ACTOR_STATE_SPINY_EGG) { return false; }
    if (actor_id == A_PIRANHA_PLANT) { return false; }
    if (actor_id == A_FLAGPOLE) { return false; }
    if (actor_id == A_STARFLAG) { return false; }
    if (actor_id == A_JUMPSPRING) { return false; }
#ifdef SMB2J_MODE
    if (actor_id == A_PIRANHA_PLANT_SMB2J) { return false; }
#endif

    return true;
  }

  // Object is between the bounds. Don't erase.
  return false;
}

// SMB:d67a
// SM2MAIN:a2b4
// Signature: [X] -> []
void OffscreenBoundsCheck(const u8 param_1) {
  if (offscreenboundscheck_condition(param_1)) {
    EraseEnemyObject(param_1);
  }
}


// SMB:d6d9
// SM2MAIN:a319
// Signature: [X] -> []
void FireballEnemyCollision(const u8 objoff) {
  if (Fireballs[objoff].Fireball_State == 0) { return; }
  if ((Fireballs[objoff].Fireball_State & 0x80) != 0) { return; }
  if ((FrameCounter & 1) != 0) { return; }

  for (int i = 4; i >= 0; i--) {
    const u8 actor_id = actor_get_id(i);

    if (!actor_is_active(i)) { continue; }
    if (actor_state_is_defeated(i)) { continue; }
    if (is_actor_platform_large(actor_id)) { continue; }
    if (actor_id == A_GOOMBA && actor_state_get_raw(i) >= 2) { continue; }
    if (Actors[i].EnemyOffscrBitsMasked != 0) { continue; }

    const bool bVar3 = boundingbox_overlaps(&Actors[i].Enemy_BoundingBox,
                                            &Fireballs[objoff].Fireball_BoundingBox);

    if (bVar3) {
      Fireballs[objoff].Fireball_State = 0x80;
      HandleEnemyFBallCol(i);
    }
  }
}

static void bowser_hit_fireball(const u8 idx, const u8 floatey_idx) {
  expect(actor_is(idx, A_BOWSER));

  BowserHitPoints -= 1;
  if (BowserHitPoints > 0) {
    return;
  }

  // Inlined: InitVStf
  Actors[idx].Enemy_Y_Speed_frac = 0;
  EnemyFrenzyBuffer = 0;
  Actors[idx].Enemy_X_Speed = 0;
  Actors[idx].Enemy_Y_Speed = -2;
  actor_set_id(idx, BowserIdentities[WorldNumber]);

  actor_state_set_raw(idx, (WorldNumber < 3) ? 3 : 0);
  actor_state_set_defeated(idx);

  Square2SoundQueue = SOUND_SQ2_BOWSERFALL;
  EnemySmackScore(9, floatey_idx);
}

// SMB:d73e
// SM2MAIN:a37f
// Signature: [X+r01] -> []
void HandleEnemyFBallCol(const u8 idx) {
  RelativeEnemyPosition(idx);

  u8 idx_original;

  if (actor_get_duplicate_backref(idx, &idx_original) && actor_is(idx_original, A_BOWSER)) {
    bowser_hit_fireball(idx_original, idx);
    return;
  }

  if (actor_is(idx, A_BOWSER)) {
    bowser_hit_fireball(idx, idx);
    return;
  }

  if (actor_is(idx, A_BUZZY_BEETLE)) {
    return;
  }
  if (actor_is(idx, A_BULLET_BILL)) {
    return;
  }
  if (actor_is(idx, A_PODOBOO)) {
    return;
  }

  if (is_actor_enemy(actor_get_id(idx))) {
    ShellOrBlockDefeat(idx);
  }
}


// SMB:d795
// SM2MAIN:a3d6
// Signature: [X] -> []
void ShellOrBlockDefeat(const u8 param_1) {
  u8 actor_id = actor_get_id(param_1);

#ifdef SMB2J_MODE
  if (actor_id == A_PIRANHA_PLANT_SMB2J) {
    // +1 is possible oversight in original game, didn't clc before adc
    add_low_wraparound(&Actors[param_1].Enemy_Y, 0x18 + 1 - 0x31);
  }
#endif

  if (actor_id == A_PIRANHA_PLANT) {
    // +1 is possible oversight in original game, didn't clc before adc
    add_low_wraparound(&Actors[param_1].Enemy_Y, 0x18 + 1);
  }

#ifdef SMB1_MODE
  if (actor_id == A_PIRANHA_PLANT) {
    // this reimplements a bug in SMB1
    // NES note: The "A" register is overwritten by the Piranha plant case
    actor_id = (Actors[param_1].Enemy_Y & 0xff);
  }

  ChkToStunEnemies(actor_id, param_1);
#endif

#ifdef SMB2J_MODE
  ChkToStunEnemies(param_1);
#endif

  actor_state_clear_kicked(param_1);
  actor_state_clear_falling_override(param_1);
  actor_state_set_defeated(param_1);

  if (actor_is(param_1, A_GOOMBA)) {
    EnemySmackScore(1, param_1);
  } else if (actor_is(param_1, A_HAMMER_BRO)) {
    EnemySmackScore(6, param_1);
  } else {
    EnemySmackScore(2, param_1);
  }
}


// SMB:d7bc
// SM2MAIN:a408
// Signature: [A, X] -> []
void EnemySmackScore(const u8 param_1, const u8 param_2) {
  SetupFloateyNumber(param_1, param_2);
  Square1SoundQueue = SOUND_SQ1_KICK;
}


// SMB:d7c4
// SM2MAIN:a410
// Signature: [X] -> []
void PlayerHammerCollision(const u8 objoff) {
  if ((FrameCounter & 1) == 0) {
    return;
  }

#ifdef SMB2J_MODE
  if (Player_OffscreenBits != 0) {
    // If any part of the player is clipping the top/bottom or left/right edges of the screen
    return;
  }
#endif

  if (TimerControl != 0) {
    return;
  }

  if (Misc_OffscreenBits != 0) {
    return;
  }

  // Inlined: PlayerCollisionCore
  const bool bVar2 = boundingbox_overlaps(&Player_BoundingBox,
                                          &Miscs[objoff].Misc_BoundingBox);

  if (bVar2) {
    if (!Miscs[objoff].Misc_Collision_Flag) {
      Miscs[objoff].Misc_Collision_Flag = true;
      Miscs[objoff].Misc_X_Speed *= -1;
      if (StarInvincibleTimer == 0) {
        InjurePlayer();
      }
    }
  } else {
    Miscs[objoff].Misc_Collision_Flag = false;
  }
}


// SMB:d800
// SM2MAIN:a44f
// Signature: [X] -> []
void HandlePowerUpCollision(const u8 objoff) {
  // note: the caller always set X to r08

  EraseEnemyObject(objoff);

  expect(is_powerup_valid(PowerUpType));

#ifdef SMB2J_MODE
  if (PowerUpType == POWERUP_POISONSHROOM) {
    InjurePlayer();
    return;
  }
#endif

  SetupFloateyNumber(6, objoff);

  Square2SoundQueue = SOUND_SQ2_POWERUP_GRAB;

  if (PowerUpType == POWERUP_1UP) {
    Actors[objoff].FloateyNum_Control = 0xb;
  } else if (PowerUpType == POWERUP_STAR) {
    StarInvincibleTimer = 0x23;
    AreaMusicQueue = MUSIC_AREA_STAR;
  } else if (PlayerStatus == PLAYERSTATUS_SMALL) {
    PlayerStatus = PLAYERSTATUS_BIG;
    GameEngineSubroutine = GR_UNK_9;
    Player_State = PLAYERSTATE_UNK_0;
    TimerControl = 0xff;
    ScrollAmount = 0;
  } else if (PlayerStatus == PLAYERSTATUS_BIG) {
    PlayerStatus = PLAYERSTATUS_FIREFLOWER;
    GetPlayerColors();
    GameEngineSubroutine = GR_UNK_12;
    Player_State = PLAYERSTATE_UNK_0;
    TimerControl = 0xff;
    ScrollAmount = 0;
  }
}


// SMB:d853
// SM2MAIN:a4ab
// Signature: [X] -> []
void PlayerEnemyCollision(const u8 objoff) {
  // Note: X is always equal to r08 at the caller

  if (FrameCounter & 1) {
    return;
  }
  if (CheckPlayerVertical()) {
    return;
  }
  if (Actors[objoff].EnemyOffscrBitsMasked != 0) {
    return;
  }
  if (GameEngineSubroutine != GR_UNK_8) {
    return;
  }
  if (actor_state_is_defeated(objoff)) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs
  // Inlined: PlayerCollisionCore
  const bool bVar3 = boundingbox_overlaps(&Player_BoundingBox,
                                          &Actors[objoff].Enemy_BoundingBox);
  if (!bVar3) {
    actor_collideswith_player_clear(objoff);
    return;
  }

  const u8 actor_id = actor_get_id(objoff);

  if (actor_id == A_POWERUP) {
    HandlePowerUpCollision(objoff);
    return;
  }

  if (StarInvincibleTimer != 0) {
    ShellOrBlockDefeat(objoff);
    return;
  }

  if (actor_collideswith_player(objoff)) {
    return;
  }

  if (Actors[objoff].EnemyOffscrBitsMasked != 0) {
    return;
  }

  actor_collideswith_player_set(objoff);

  if (actor_id == A_PODOBOO || actor_id == A_PIRANHA_PLANT) {
    InjurePlayer();
    return;
  }

#ifdef SMB2J_MODE
  if (actor_id == A_PIRANHA_PLANT_SMB2J) {
    InjurePlayer();
    return;
  }
#endif

  if ((actor_id != A_SPINY) && (actor_id != A_BULLET_BILL_CANNON)) {
    if (!is_actor_enemy(actor_id)) {
      InjurePlayer();
      return;
    }

    if (AreaType == AREA_WATER) {
      InjurePlayer();
      return;
    }

    if (!actor_state_is_kicked(objoff) && (actor_state_get_raw(objoff) & 6) != 0) {
      if (actor_id == A_GOOMBA) {
        return;
      }
      Square1SoundQueue = SOUND_SQ1_KICK;
      actor_state_set_kicked(objoff);
      Actors[objoff].Enemy_X_Speed = EnemyFacePlayer(objoff) ? -0x30 : 0x30;

      const u8 interval_timer = EnemyIntervalTimer[objoff];

      u8 points;

      switch (interval_timer) {
      case 0:  points = 10; break;
      case 1:  points = 6; break;
      case 2:  points = 4; break;
      default: points = StompChainCounter + 3; break;
      }

      SetupFloateyNumber(points, objoff);
      return;
    }
  }

  expect(is_actor_enemy(actor_id) || actor_id == A_BULLET_BILL_CANNON);

  if (StompTimer == 0) {
    bool cond1 = false;

    switch (actor_id) {
    case A_GREEN_KOOPA:
    case A_RED_KOOPA_GREENLIKE:
    case A_BUZZY_BEETLE:
    case A_RED_KOOPA:
    case A_PIRANHA_PLANT_SMB2J:
    case A_HAMMER_BRO:
    case A_GOOMBA:
      cond1 = true;
      break;

    default:
      cond1 = (Actors[objoff].Enemy_Y & 0xff) <= (u8)((Player_Y & 0xff) + 0xC);
      break;
    }

#ifdef SMB1_MODE
      const bool cond2 = Player_Y_Speed <= 0;
#endif
#ifdef SMB2J_MODE
      const bool cond2 = Player_Y_Speed <= 0 && Player_Y_Speed != -128;
#endif

    if (cond1 && cond2) {
      if (InjuryTimer != 0) {
        return;
      }

      // Inlined: ChkEnemyFaceRight
      // Inlined: LInj

      const bool right_of_enemy = Player_Rel_XPos >= Enemy_Rel_XPos;
      const bool enemy_facing_left = Actors[objoff].Enemy_MovingDir != DIR_RIGHT;

      if (right_of_enemy && enemy_facing_left) {
        EnemyTurnAround(objoff);
      }
      if (!right_of_enemy && !enemy_facing_left) {
        EnemyTurnAround(objoff);
      }

      InjurePlayer();

      return;
    }
  }

  if (actor_id == A_SPINY) {
    InjurePlayer();
    return;
  }
  Square1SoundQueue = SOUND_SQ1_SWIM_OR_SQUISH;

  bool cond3 = true;

  u8 points;

  switch (actor_id) {
    case A_HAMMER_BRO:
      points = 6;
      cond3 = false;
      break;

    case A_BLOOBER:
      points = 6;
      cond3 = false;
      break;

    case A_BULLET_BILL:
    case A_FLYING_CHEEPCHEEP:
    case A_BULLET_BILL_CANNON:
      points = 2;
      cond3 = false;
      break;

    case A_LAKITU:
      points = 5;
      cond3 = false;
      break;
  }

  if (cond3) {
    bool cond4 = false;

    switch (actor_id) {
    case A_GREEN_KOOPA:
    case A_RED_KOOPA_GREENLIKE:
    case A_BUZZY_BEETLE:
    case A_RED_KOOPA:
    case A_PIRANHA_PLANT_SMB2J:
    case A_GOOMBA:
      cond4 = true;
      break;

    default:
      cond4 = false;
      break;
    }

    if (cond4) {
      actor_state_set_raw(objoff, ACTOR_STATE_STOMPED);
      StompChainCounter += 1;
      SetupFloateyNumber(StompChainCounter + StompTimer, objoff);
      StompTimer += 1;

      EnemyIntervalTimer[objoff] = !PrimaryHardMode ? 16 : 11;

#ifdef SMB1_MODE
      Player_Y_Speed = -4;
#endif
#ifdef SMB2J_MODE
      SetBounce(objoff);
#endif
    } else {
#ifdef SMB2J_MODE
      // NES note: SetBounce could overwrite the enemy id if it misbehaves
      // I'm not sure if this is achievable
      expect(objoff != 0x9f - 0x16);

      SetBounce(objoff);
#endif

      actor_set_id(objoff,
                   is_actor_even(Actors[objoff].Enemy_ID) ? A_GREEN_KOOPA : A_RED_KOOPA_GREENLIKE);
      actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
      SetupFloateyNumber(3, objoff);
      // Inlined: InitVStf
      Actors[objoff].Enemy_Y_Speed = 0;
      Actors[objoff].Enemy_Y_Speed_frac = 0;
      Actors[objoff].Enemy_X_Speed = EnemyFacePlayer(objoff) ? -8 : 8;
#ifdef SMB1_MODE
      Player_Y_Speed = -4;
#endif
    }
  } else {
    SetupFloateyNumber(points, objoff);
    const u8 old_movingdir = Actors[objoff].Enemy_MovingDir;

    // Inlined: SetStun (SMB1), NoDemote (SMB2J)
    // Note: removing an Enemy_State assignment here because it's not read until it's written to again

    SetStun2(objoff);
    Actors[objoff].Enemy_MovingDir = old_movingdir;
    actor_state_set_raw(objoff, 0);
    actor_state_set_defeated(objoff);
    // Inlined: InitVStf
    Actors[objoff].Enemy_Y_Speed = 0;
    Actors[objoff].Enemy_Y_Speed_frac = 0;
    Actors[objoff].Enemy_X_Speed = 0;

#ifdef SMB1_MODE
    Player_Y_Speed = -3;
#endif
#ifdef SMB2J_MODE
    SetBounce(objoff);
#endif
  }
  return;
}


// SMB:d92c
// SM2MAIN:a587
// Signature: [] -> []
void InjurePlayer(void) {
  if (InjuryTimer != 0) {
    return;
  }

#ifdef SMB2J_MODE
  if (StarInvincibleTimer != 0) {
    return;
  }
#endif

  ForceInjury();
}


// SMB:d931
// SM2MAIN:a58f
// Signature: [] -> []
void ForceInjury(void) {
  // NES note: The caller always sets register "A" to 0, so we're omitting a parameter.

  if (PlayerStatus == PLAYERSTATUS_SMALL) {
    EventMusicQueue = MUSIC_EVENT_DEATH;
    Player_Y_Speed = -4;
    Player_X_Speed = 0;
    GameEngineSubroutine = GR_UNK_11;
  } else {
    InjuryTimer = 8;
    Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;
    PlayerStatus = PLAYERSTATUS_SMALL;
    GetPlayerColors();
    GameEngineSubroutine = GR_UNK_10;
  }
  Player_State = PLAYERSTATE_UNK_1;
  TimerControl = 0xff;
  ScrollAmount = 0;
}


// SMB:da05
// SM2MAIN:a66e
// Signature: [X] -> [Y]
bool EnemyFacePlayer(const u8 objoff) {
  const struct_ncr00 sVar2 = PlayerEnemyDiff(objoff);
  Actors[objoff].Enemy_MovingDir = sVar2.n ? 2 : 1;
  return sVar2.n;
}


// SMB:da11
// SM2MAIN:a67a
// Signature: [A, X] -> []
void SetupFloateyNumber(const u8 param_1, const u8 param_2) {
  Actors[param_2].FloateyNum_Control = param_1;
  Actors[param_2].FloateyNum_Timer = 0x30;
  Actors[param_2].FloateyNum_Y_Pos = (Actors[param_2].Enemy_Y & 0xff);
  Actors[param_2].FloateyNum_X_Pos = Enemy_Rel_XPos;
}


static inline bool EnemiesCollision_condition(const u8 enemyoff) {
  const u8 actor_id = actor_get_id(enemyoff);

  if (!is_actor_enemy(actor_id)) { return true; }
  if (actor_id == A_LAKITU) { return true; }
  if (actor_id == A_PIRANHA_PLANT) { return true; }

#ifdef SMB2J_MODE
  if (actor_id == A_PIRANHA_PLANT_SMB2J) { return true; }
#endif

  if (Actors[enemyoff].EnemyOffscrBitsMasked != 0) { return true; }

  return false;
}

// SMB:da33
// SM2MAIN:a69c
// Signature: [X] -> []
void EnemiesCollision(const u8 objoff) {
  expect_is_enemyoff(objoff);

  if ((FrameCounter & 1) == 0) {
    return;
  }

  if (AreaType == AREA_WATER) {
    return;
  }

  if (EnemiesCollision_condition(objoff)) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs

  for (int i = objoff - 1; i >= 0; i--) {
    if (!actor_is_active(i)) {
      continue;
    }

    if (EnemiesCollision_condition(i)) {
      continue;
    }

    const bool bVar2 = boundingbox_overlaps(&Actors[i].Enemy_BoundingBox,
                                            &Actors[objoff].Enemy_BoundingBox);

    if (!bVar2) {
      actor_collideswith_actor_clear(i, objoff);
    } else if (actor_state_is_kicked(objoff) || actor_state_is_kicked(i)) {
      ProcEnemyCollisions(objoff, i);
    } else if (!actor_collideswith_actor(i, objoff)) {
      actor_collideswith_actor_set(i, objoff);
      ProcEnemyCollisions(objoff, i);
    }
  }
}


// SMB:dab4
// SM2MAIN:a725
// Signature: [X, Y+r01] -> []
void ProcEnemyCollisions(const u8 objoff, const u8 param_2) {
  if (actor_state_is_defeated(objoff) || actor_state_is_defeated(param_2)) {
    return;
  }

  if (actor_state_get_raw(objoff) < 6) {
    if (actor_state_get_raw(param_2) < 6) {
      EnemyTurnAround(param_2);
      EnemyTurnAround(objoff);
      return;
    }

    if (actor_is(param_2, A_HAMMER_BRO)) {
      return;
    }

    ShellOrBlockDefeat(objoff);
    SetupFloateyNumber(Actors[param_2].ShellChainCounter + 4, objoff);
    Actors[param_2].ShellChainCounter += 1;
    return;
  }

  if (actor_is(objoff, A_HAMMER_BRO)) {
    return;
  }

  if (actor_state_is_kicked(param_2)) {
    SetupFloateyNumber(6, objoff);
    ShellOrBlockDefeat(objoff);
  }

  ShellOrBlockDefeat(param_2);
  SetupFloateyNumber(Actors[objoff].ShellChainCounter + 4, param_2);
  Actors[objoff].ShellChainCounter += 1;
}


// SMB:db1c
// SM2MAIN:a78d
// Signature: [X] -> []
void EnemyTurnAround(const u8 param_1) {
  const u8 actor_id = actor_get_id(param_1);

  switch (actor_id) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GOOMBA:
  case A_GREEN_PARATROOPA:
  case A_SPINY:
#ifdef SMB1_MODE
  // Note: This matches the behavior of SMB1, even though this id isn't supposed to be used.
  case A_PIRANHA_PLANT_SMB2J:
#endif
    // Inlined: RXSpd
    Actors[param_1].Enemy_X_Speed *= -1;
    Actors[param_1].Enemy_MovingDir ^= 3;
    break;
  }
}


static inline void ChkForPlayerC_LargeP(const u8 param_1, const u8 objoff);

// SMB:db45
// SM2MAIN:a7ba
// Signature: [X] -> []
void LargePlatformCollision(const u8 objoff) {
  PlatformCollisionFlag[objoff] = 0xff;
  if ((TimerControl == 0) && (actor_state_get_raw(objoff) < 0x80)) {
    if (actor_is(objoff, A_LARGEPLATFORM_BALANCE)) {
      ChkForPlayerC_LargeP(actor_state_get_raw(objoff), objoff);
    }
    ChkForPlayerC_LargeP(objoff, objoff);
  }
}


// SMB:db5f
// SM2MAIN:a7d4
// Signature: [X, r08] -> []
static inline void ChkForPlayerC_LargeP(const u8 param_1, const u8 objoff) {
  if (CheckPlayerVertical()) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs

  const u8 bVar1 = (Actors[param_1].Enemy_Y & 0xff);
  // Inlined: PlayerCollisionCore
  const bool bVar3 = boundingbox_overlaps(&Player_BoundingBox,
                                          &Actors[param_1].Enemy_BoundingBox);
  if (bVar3) {
    ProcLPlatCollisions(param_1, bVar1, objoff);
  }
}


// SMB:db7b
// SM2MAIN:a7f0
// Signature: [X] -> []
void SmallPlatformCollision(const u8 objoff) {
  expect_is_enemyoff(objoff);

  if (TimerControl != 0) {
    return;
  }

  PlatformCollisionFlag[objoff] = 0;

  if (CheckPlayerVertical()) {
    return;
  }

  for (int i = 2; i > 0; i--) {
    // Inlined: GetEnemyBoundBoxOfs
    // NES note: (Enemy_OffscreenBits & 0x2) came from GetEnemyBoundBoxOfs. We're inlining it here.
    if ((Enemy_OffscreenBits & 0x2) != 0) {
      return;
    }

    if ((Actors[objoff].Enemy_BoundingBox.tl_y >= 0x20)) {
      // Inlined: PlayerCollisionCore
      const bool bVar3 = boundingbox_overlaps(&Player_BoundingBox,
                                              &Actors[objoff].Enemy_BoundingBox);
      if (bVar3) {
        ProcLPlatCollisions(objoff, i, objoff);
        return;
      }
    }

    Actors[objoff].Enemy_BoundingBox.tl_y += 0x80;
    Actors[objoff].Enemy_BoundingBox.br_y += 0x80;
  }
}


// SMB:dbbc
// SM2MAIN:a831
// Signature: [X, r00, r08] -> []
void ProcLPlatCollisions(const u8 i, const u8 param_3, const u8 objoff) {
  expect_is_enemyoff(i);

  if (((u8)(Actors[i].Enemy_BoundingBox.br_y - Player_BoundingBox.tl_y) < 4) && (Player_Y_Speed < 0)) {
    Player_Y_Speed = 1;
  }

  if (((u8)(Player_BoundingBox.br_y - Actors[i].Enemy_BoundingBox.tl_y) < 6) && (Player_Y_Speed >= 0)) {
    u8 tmp3 = param_3;
    if (!actor_is(i, A_SMALLPLATFORM_1) && (!actor_is(i, A_SMALLPLATFORM_2))) {
      tmp3 = i;
    }
    PlatformCollisionFlag[objoff] = tmp3;
    Player_State = PLAYERSTATE_UNK_0;
  } else if ((u8)(Player_BoundingBox.br_x - Actors[i].Enemy_BoundingBox.tl_x) <= 7) {
    ImpedePlayerMove(DIR_RIGHT);
  } else if ((u8)(Actors[i].Enemy_BoundingBox.br_x - Player_BoundingBox.tl_x - 1) <= 8) {
    ImpedePlayerMove(DIR_LEFT);
  }
}


// SMB:dc19
// SM2MAIN:a88e
// Signature: [A, X] -> []
void PositionPlayerOnS_Plat(const u8 param_1, const u8 param_2) {
  expect(param_1 == 1 || param_1 == 2);

  if ((GameEngineSubroutine != GR_UNK_11) && ((Actors[param_2].Enemy_Y >> 8) == 1)) {
    u16 ypos = Actors[param_2].Enemy_Y;
    if (param_1 == 1) {
      add_low_wraparound(&ypos, 0x80);
    }
    ypos -= 32;

    Player_Y = ypos;

    Player_Y_Speed = 0;
    Player_Y_Speed_frac = 0;
  }
}


// SMB:dc21
// SM2MAIN:a896
// Signature: [X] -> []
void PositionPlayerOnVPlat(const u8 param_1) {
  if (GameEngineSubroutine == GR_UNK_11) {
    return;
  }

  const i16 e = (i16) Actors[param_1].Enemy_Y;

  if (e >= 0x100 && e < 0x200) {
    Player_Y = e - 0x20;

    Player_Y_Speed = 0;
    Player_Y_Speed_frac = 0;
  }
}


// Return true if the player is vertically off the screen.
//
// SMB:dc41
// SM2MAIN:a8b6
// Signature: [] -> [C]
bool CheckPlayerVertical(void) {
#ifdef SMB1_MODE
  if ((Player_OffscreenBits & 0xf0) == 0xf0) {
    // Player is completely above or below the screen
    return true;
  }
  if (Player_Y >= 0x1d0 && Player_Y < 0x200) {
    return true;
  }
#endif

#ifdef SMB2J_MODE
  if ((Player_OffscreenBits & 0xf0) != 0) {
    // Player is partially above or below the screen
    return true;
  }
#endif

  return false;
}


// SMB:de05
// SM2MAIN:aa73
static void HandleCoinMetatile(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  set_metatile(mt_x, mt_y, MT_0);

  RemoveCoin_Axe(mt_x, mt_y);

  CoinTallyFor1Ups += 1;
  GiveOneCoin();
}


// SMB:de0e
// SM2MAIN:aa7c
static void HandleAxeMetatile(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  OperMode = OM_UNK_2;
  OperMode_Task = OMT_2_UNK_0;
#ifdef SMB2J_MODE
  LoadMarioPhysics();
#endif
  Player_X_Speed = 0x18;

  set_metatile(mt_x, mt_y, MT_0);

  RemoveCoin_Axe(mt_x, mt_y);
}

static void CheckSideMTiles(const u8 i, const u8 bVar5, const u8 bVar2, const u16 mt_x, const u16 mt_y);

// SMB:dc64
// SM2MAIN:a8d2
// Signature: [] -> []
void PlayerBGCollision(void) {
  bool bVar8;
  struct blockbuffer_colli_result sVar11;

  if (DisableCollisionDet) {
    return;
  }

  // GameEngineSubroutine < 4 or GameEngineSubroutine == 11
  switch (GameEngineSubroutine) {
  case GR_UNK_0:
  case GR_UNK_1:
  case GR_UNK_2:
  case GR_UNK_3:
  case GR_UNK_11:
    return;
  }

  if (!SwimmingFlag) {
    if ((Player_State == PLAYERSTATE_UNK_0) || (Player_State == PLAYERSTATE_UNK_3)) {
      Player_State = PLAYERSTATE_UNK_2;
    }
  } else {
    Player_State = PLAYERSTATE_UNK_1;
  }

  if (Player_Y < 0x100 || Player_Y >= 0x200) {
    return;
  }

  Player_CollisionBits = PLAYER_COLLISIONBIT_ALL;

  if ((Player_Y & 0xff) > 0xce) {
    return;
  }

  u8 tmp1;

  if (!CrouchingFlag && PlayerSize == 0) {
    if (!SwimmingFlag) {
      tmp1 = 0;
    } else {
      tmp1 = 7;
    }
  } else {
    tmp1 = 14;
  }

  // Note: assuming these both cannot be non-zero. it simplifies a lookup.
  expect(PlayerSize == 0 || !CrouchingFlag);
  expect(PlayerSize <= 1);

  const u8 upperextent = (PlayerSize != 0 || CrouchingFlag) ? 0x10 : 0x20;

  if (upperextent <= (Player_Y & 0xff)) {
    // Inlined: BlockBufferColli_Head
    // head collision
    const struct blockbuffer_colli_result sVar9 = BlockBufferCollision_coords(tmp1, Player_X, Player_Y);
    const u8 sVar9_a = get_metatile(sVar9.mt_x, sVar9.mt_y);
    const u8 bVar1 = (Player_Y & 0xff) & 0xf;

    if (sVar9_a != 0) {
      if (CheckForCoinMTiles(sVar9_a)) {
        HandleCoinMetatile(sVar9.mt_x, sVar9.mt_y);
        return;
      }
      if ((Player_Y_Speed < 0) && (bVar1 >= 4)) {
        bVar8 = CheckForSolidMTiles(sVar9_a);

        bool myspd = true;

        if (bVar8) {
          if (sVar9_a != MT_SPECIAL_VINE) {
            Square1SoundQueue = SOUND_SQ1_BUMP;
          }
        } else if ((AreaType != AREA_WATER) && (BlockBounceTimer == 0)) {
          const u16 mt_x = sVar9.mt_x;
          const u16 mt_y = sVar9.mt_y;
          PlayerHeadCollision(sVar9_a, mt_x, mt_y);
          myspd = false;
        }

        if (myspd) {
          // MYSpd
          Player_Y_Speed = 1;
        }
      }
    }
  }

  // DoFootCheck

  if ((Player_Y & 0xff) < 0xcf) {
    // Inlined: BlockBufferColli_Feet
    // foot check 1
    sVar11 = BlockBufferCollision_coords(tmp1 + 1, Player_X, Player_Y);

    const u8 bVar1 = get_metatile(sVar11.mt_x, sVar11.mt_y);

    if (CheckForCoinMTiles(bVar1)) {
      HandleCoinMetatile(sVar11.mt_x, sVar11.mt_y);
      return;
    }
    // Inlined: BlockBufferColli_Feet
    // foot check 2
    sVar11 = BlockBufferCollision_coords(tmp1 + 2, Player_X, Player_Y);
    const u8 bVar2 = get_metatile(sVar11.mt_x, sVar11.mt_y);
    const u8 bVar5 = (Player_Y & 0xff) & 0xf;

    u8 bVar7 = bVar1;
    if ((bVar1 != MT_0) || (bVar2 != MT_0)) {
      if (bVar1 == MT_0) {
        if (CheckForCoinMTiles(bVar2)) {
          HandleCoinMetatile(sVar11.mt_x, sVar11.mt_y);
          return;
        }
        bVar7 = bVar2;
      }
      bVar8 = CheckForClimbMTiles(bVar7);
      if ((!bVar8) && (Player_Y_Speed >= 0)) {
        if (bVar7 == MT_AXE) {
          HandleAxeMetatile(sVar11.mt_x, sVar11.mt_y);
          return;
        }
        bVar8 = ChkInvisibleMTiles(bVar7);
        if (!bVar8) {
          if (JumpspringAnimCtrl == 0) {
            if (bVar5 >= 5) {
              ImpedePlayerMove(Player_MovingDir);
              return;
            }
            ChkForLandJumpSpring(bVar7);
            Player_Y &= 0xfff0;
            HandlePipeEntry(bVar2, bVar1);
            Player_Y_Speed = 0;
            Player_Y_Speed_frac = 0;
            StompChainCounter = 0;
          }
          Player_State = PLAYERSTATE_UNK_0;
        }
      }
    }
  }

  // DoPlayerSideCheck

  if ((Player_Y & 0xff) >= 8 && (Player_Y & 0xff) < 0xe4) {
    if ((Player_Y & 0xff) >= 0x20) {
      // Inlined: BlockBufferColli_Side
      // side check 1
      const struct blockbuffer_colli_result sVar9 = BlockBufferCollision_coords(tmp1 + 3, Player_X, Player_Y);
      const u8 sVar9_a = get_metatile(sVar9.mt_x, sVar9.mt_y);
      const u8 player_x_lower = Player_X & 0xf;

      const bool cond = (sVar9_a == MT_0) || (sVar9_a == MT_PIPE_SIDEWAYS_TL) || (sVar9_a == MT_WATERPIPE_T) || CheckForClimbMTiles(sVar9_a);
      if (!cond) {
        CheckSideMTiles(DIR_LEFT, sVar9_a, player_x_lower, sVar9.mt_x, sVar9.mt_y);
        return;
      }
    }

    if ((Player_Y & 0xff) < 0xd0) {
      // Inlined: BlockBufferColli_Side
      // side check 2
      const struct blockbuffer_colli_result sVar9 = BlockBufferCollision_coords(tmp1 + 4, Player_X, Player_Y);
      const u8 sVar9_a = get_metatile(sVar9.mt_x, sVar9.mt_y);
      const u8 player_x_lower = Player_X & 0xf;

      const bool cond = sVar9_a == MT_0;
      if (!cond) {
        CheckSideMTiles(DIR_LEFT, sVar9_a, player_x_lower, sVar9.mt_x, sVar9.mt_y);
        return;
      }
    }

    if ((Player_Y & 0xff) >= 0x20 && (Player_Y & 0xff) < 0xd0) {
      // Inlined: BlockBufferColli_Side
      // side check 1
      const struct blockbuffer_colli_result sVar9 = BlockBufferCollision_coords(tmp1 + 5, Player_X, Player_Y);
      const u8 sVar9_a = get_metatile(sVar9.mt_x, sVar9.mt_y);
      const u8 player_x_lower = Player_X & 0xf;

      const bool cond = (sVar9_a == MT_0) || (sVar9_a == MT_PIPE_SIDEWAYS_TL) || (sVar9_a == MT_WATERPIPE_T) || CheckForClimbMTiles(sVar9_a);
      if (!cond) {
        CheckSideMTiles(DIR_RIGHT, sVar9_a, player_x_lower, sVar9.mt_x, sVar9.mt_y);
        return;
      }
    }

    if ((Player_Y & 0xff) < 0xd0) {
      // Inlined: BlockBufferColli_Side
      // side check 2
      const struct blockbuffer_colli_result sVar9 = BlockBufferCollision_coords(tmp1 + 6, Player_X, Player_Y);
      const u8 sVar9_a = get_metatile(sVar9.mt_x, sVar9.mt_y);
      const u8 player_x_lower = Player_X & 0xf;

      const bool cond = sVar9_a == MT_0;
      if (!cond) {
        CheckSideMTiles(DIR_RIGHT, sVar9_a, player_x_lower, sVar9.mt_x, sVar9.mt_y);
        return;
      }
    }
  }
}


// SMB:dd9c
// SM2MAIN:aa0a
static void CheckSideMTiles(const u8 dir, const u8 bVar5, const u8 bVar2, const u16 mt_x, const u16 mt_y) {
  if (ChkInvisibleMTiles(bVar5)) {
    return;
  }

  if (CheckForClimbMTiles(bVar5)) {
    HandleClimbing(bVar5, bVar2, mt_x);
    return;
  }

  if (CheckForCoinMTiles(bVar5)) {
    HandleCoinMetatile(mt_x, mt_y);
    return;
  }

  if (ChkJumpspringMetatiles(bVar5)) {
    if (JumpspringAnimCtrl != 0) {
      return;
    }
  } else if ((Player_State == PLAYERSTATE_UNK_0) && (PlayerFacingDir == DIR_RIGHT) && (bVar5 == MT_WATERPIPE_B || bVar5 == MT_PIPE_SIDEWAYS_BL)) {
    if (Player_SprAttrib == 0) {
      Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;
    }
    Player_SprAttrib |= 0x20;
    if ((Player_X & 0xf) != 0) {
      const bool first_page = (ScreenLeft >= 0 && ScreenLeft < 256);
      ChangeAreaTimer = !first_page ? 0x34 : 0xa0;
    }

    // 7 != 8, so this seems redundant. But it's in the assembly.
    // We'll keep it in in case it's semantically meaningful in later refactor efforts.
    if (GameEngineSubroutine == GR_UNK_7) {
      return;
    }
    if (GameEngineSubroutine != GR_UNK_8) {
      return;
    }
    GameEngineSubroutine = GR_UNK_2;
    return;
  }

  ImpedePlayerMove(dir);
}

// SMB:de2e
// SM2MAIN:aa9f
void HandleClimbing(const u8 param_1, const u8 param_2, const u16 mt_x) {
  // Note: Old signature was [A, r04, r06] -> []
  // Reworked to use metatile coordinates instead of pointer

  if ((param_2 < 6) || (param_2 >= 10)) {
    return;
  }

  if ((param_1 == MT_FLAGPOLE_T) || (param_1 == MT_FLAGPOLE_M)) {
    if (GameEngineSubroutine != GR_UNK_5) {
      PlayerFacingDir = DIR_RIGHT;
      ScrollLock += 1;
      if (GameEngineSubroutine != GR_UNK_4) {
        KillEnemies(0x33);
        EventMusicQueue = MUSIC_EVENT_STOP;
        FlagpoleSoundQueue = SOUND_SQ1_FLAGPOLE;
        FlagpoleCollisionYPos = (Player_Y & 0xff);

        FlagpoleScore = 0;

        static const u8 flagpole_score_y_pos[] = {24, 34, 80, 104, 144};

        // Award the player points depending on how far up the flag pole they are
        for (int i = 4; i > 0; i--) {
          if (flagpole_score_y_pos[i] <= (Player_Y & 0xff)) {
            FlagpoleScore = i;
            break;
          }
        }

        // In SMB2J, if the coins are a multiple of 11 and have the same digit as the last digit of the timer,
        // then award a 1-up.

#ifdef SMB2J_MODE
        if (CoinDisplay[0] == CoinDisplay[1] && CoinDisplay[0] == GameTimerDisplay[2]) {
          FlagpoleScore = 5;
        }
#endif
      }
      GameEngineSubroutine = GR_UNK_4;
    }
  } else if ((param_1 == MT_SPECIAL_VINE) && ((Player_Y & 0xff) < 0x20)) {
    GameEngineSubroutine = GR_UNK_1;
  }
  Player_State = PLAYERSTATE_UNK_3;
  Player_X_Speed = 0;
  Player_X_Speed_frac = 0;
  if ((u8)((Player_X & 0xff) - (ScreenLeft & 0xff)) < 0x10) {
    PlayerFacingDir = DIR_LEFT;
  }

  // NES note: The game assumes PlayerFacingDir is >= 1, but that's not always the case.
  // It can = 0, and when it is, it references a 6502 instruction operand ($8A in SMB1, $69 in SMB2J).
  // It occurs in level 2-1 in this SMB1 TAS: https://tasvideos.org/6913S
  //
  // It sometimes = 3 as well.
  // It occurs in level 8-2 in this SMB2J TAS: https://tasvideos.org/5394S

#ifdef SMB1_MODE
  static const i8 xpos_adder_lookup[4] = { (i8)0x8a, -7, 7, -1 };
  static const i8 ploc_adder_lookup[4] = { 7, -1, 0, 24 };
#endif
#ifdef SMB2J_MODE
  static const i8 xpos_adder_lookup[4] = { (i8)0x69, -7, 7, -1 };
  static const i8 ploc_adder_lookup[4] = { 7, -1, 0, 24 };
#endif

  Player_X &= 0xff00;
  Player_X += ((u8)(mt_x * 16) + xpos_adder_lookup[PlayerFacingDir]) & 0xff;

  if ((mt_x % 32) == 0) {
    // mt_x is the first column of an even page

    Player_X &= 0x00ff;
    Player_X += ScreenRight & 0xff00;
    Player_X += (ploc_adder_lookup[PlayerFacingDir]) << 8;
  }
}


// SMB:debd
// SM2MAIN:ab40
// Signature: [A] -> [Z]
bool ChkInvisibleMTiles(const u8 mtile) {
#ifdef SMB1_MODE
  return mtile == 0x5f || mtile == 0x60;
#endif
#ifdef SMB2J_MODE
  return mtile == 0x5e || mtile == 0x5f || mtile == 0x60 || mtile == 0x61;
#endif
}


// SMB:dec4
// SM2MAIN:ab4f
// Signature: [A] -> []
void ChkForLandJumpSpring(const u8 param_1) {
  const bool bVar1 = ChkJumpspringMetatiles(param_1);
  if (bVar1) {
    VerticalForce = 0x70;

#ifdef SMB2J_MODE
    VerticalForceDown = 0x70;
#endif

    JumpspringForce = -7;
    JumpspringTimer = 3;
    JumpspringAnimCtrl = 1;
  }
}


// SMB:dedd
// SM2MAIN:ab6b
// Signature: [A] -> [C]
bool ChkJumpspringMetatiles(const u8 param_1) {
  if (param_1 == MT_JUMPSPRING_T) {
    return true;
  }

  if (param_1 == MT_JUMPSPRING_B) {
    return true;
  }

  return false;
}


// SMB:dee8
// SM2MAIN:ab76
// Signature: [r00, r01] -> []
void HandlePipeEntry(const u8 param_1, const u8 param_2) {
  u8 bVar1;

  if ((((Up_Down_Buttons & BUTTON_D) != 0) && (param_1 == 0x11)) && (param_2 == 0x10)) {
    ChangeAreaTimer = 0x30;
    GameEngineSubroutine = GR_UNK_3;
    Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;
    Player_SprAttrib = 0x20;
    if (WarpZoneControl != 0) {
#ifdef SMB1_MODE
      if ((Player_X & 0xff) < 0x60) {
        bVar1 = WarpZoneNumbers[(WarpZoneControl & 3) * 4];
      } else if ((Player_X & 0xff) < 0xa0) {
        bVar1 = WarpZoneNumbers[(WarpZoneControl & 3) * 4 + 1];
      } else {
        bVar1 = WarpZoneNumbers[(WarpZoneControl & 3) * 4 + 2];
      }
      WorldNumber = bVar1 - 1;
#endif

#ifdef SMB2J_MODE
      if (HardWorldFlag) {
        bVar1 = WarpZoneNumbers[WarpZoneControl & 0xf] - 9;
      } else {
        bVar1 = WarpZoneNumbers[WarpZoneControl & 0xf];
      }
      WorldNumber = bVar1 - 1;
#endif

      AreaPointer = AreaAddrOffsets[WorldAddrOffsets[WorldNumber]];
      EventMusicQueue = MUSIC_EVENT_STOP;
      EntrancePage = 0;
      AreaNumber = 0;
      LevelNumber = 0;
      AltEntranceControl = 0;
      Hidden1UpFlag = true;
      FetchNewGameTimerFlag = true;
    }
  }
}


// SMB:df4b
// SM2MAIN:abd4
// Signature: [r00] -> []
void ImpedePlayerMove(const u8 dir) {
  bool nxspd;

  if (dir == DIR_RIGHT) {
    nxspd = Player_X_Speed >= 0;
  } else {
    nxspd = (i8)(Player_X_Speed - 1) < 0;
  }

  if (nxspd) {
    // NXSpd

    SideCollisionTimer = 0x10;
    Player_X_Speed = 0;

    Player_X += dir == DIR_RIGHT ? -1 : 1;
  }

  if (dir == DIR_RIGHT) {
    player_collides_right_clear();
  } else {
    player_collides_left_clear();
  }
}


// SMB:df8f
// SM2MAIN:ac18
// Signature: [A] -> [C]
bool CheckForSolidMTiles(const u8 mt) {
  // Note: expanded to explicit comparisons.
  // TODO: identify the classses of metatiles below

  if (mt >= MT_PIPE_VERT_WARP_TL && mt < 0x40) { return true; }

  if (mt >= MT_STAIR_BLOCK && mt < 0x80) { return true; }

  if (mt >= MT_CLOUD_BLOCK && mt < 0xc0) { return true; }

  if (mt >= MT_BLOCK_EMPTY) { return true; }

  return false;
}


// SMB:df9a
// SM2MAIN:ac23
// Signature: [A] -> [C]
bool CheckForClimbMTiles(const u8 mt) {
  // Note: expanded to explicit comparisons.
  // TODO: identify the classses of metatiles below

  if (mt >= MT_FLAGPOLE_T && mt < 0x40) { return true; }

  if (mt >= MT_FLAGBALL && mt < 0x80) { return true; }

  if (mt >= MT_unk21 && mt < 0xc0) { return true; }

  if (mt >= MT_unk20) { return true; }

  return false;
}


// SMB:dfa1
// SM2MAIN:ac2a
// Signature: [A] -> [C]
bool CheckForCoinMTiles(const u8 param_1) {
  if (param_1 == MT_COIN || param_1 == MT_COIN_UNDERWATER) {
    Square2SoundQueue = SOUND_SQ2_COIN;
    return true;
  }

  return false;
}


// SMB:dfc1
// SM2MAIN:ac4a
// Signature: [X] -> []
void EnemyToBGCollisionDet(const u8 objoff) {
  // Note: this reads the actor state even if the slot is deactivated

  if (actor_state_is_defeated_unchecked(objoff)) {
    return;
  }

  // Inlined: SubtEnemyYPos
  const bool bVarDD = (u8)((Actors[objoff].Enemy_Y & 0xff) + 0x3e) > 0x43;
  if (!bVarDD) {
    return;
  }

  const u8 actor_id = actor_get_id(objoff);

  switch (actor_id) {
  case A_GREEN_PARATROOPA:
    EnemyJump(objoff);
    return;

  case A_HAMMER_BRO:
    HammerBroBGColl(objoff);
    return;

  case A_SPINY:
    if ((Actors[objoff].Enemy_Y & 0xff) < 0x25) {
      return;
    }
    break;

  case A_POWERUP:
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GOOMBA:
#ifdef SMB1_MODE
  // Note: This matches the behavior of SMB1, even though this id isn't supposed to be used.
  case A_PIRANHA_PLANT_SMB2J:
#endif
    break;

  default:
    return;
  }

  // Inlined: ChkUnderEnemy
  const struct blockbuffer_colli_result sVar6 = BlockBufferCollision_coords(21,
                                                                            Actors[objoff].Enemy_X,
                                                                            Actors[objoff].Enemy_Y);
  const u8 sVar6_a = get_metatile(sVar6.mt_x, sVar6.mt_y);
  const u8 y_lower = (Actors[objoff].Enemy_Y & 0xff) & 0xf;

  if (sVar6_a == MT_0 || ChkForNonSolids(sVar6_a)) {
    ChkForRedKoopa(objoff);
    return;
  }

  if (sVar6_a == MT_SPECIAL_BLOCKHIT) {
#ifdef SMB1_MODE
    set_metatile(sVar6.mt_x, sVar6.mt_y, MT_0);
#endif

    if (is_actor_enemy(actor_id)) {
      if (actor_id == A_GOOMBA) {
        // Inlined: KillEnemyAboveBlock
        ShellOrBlockDefeat(objoff);
        Actors[objoff].Enemy_Y_Speed = -4;
      }
      SetupFloateyNumber(1, objoff);
    }

#ifdef SMB1_MODE
    if (is_actor_enemy(actor_id)) {
      // this reimplements a bug in SMB1
      // NES note: The "A" register is overwritten by the call to SetupFloateyNumber.
      // The value happens to be Enemy_Rel_XPos
      ChkToStunEnemies(Enemy_Rel_XPos, objoff);
    } else {
      ChkToStunEnemies(actor_id, objoff);
    }
#endif

#ifdef SMB2J_MODE
    ChkToStunEnemies(objoff);
#endif

    return;
  }

  if ((u8)(y_lower - 8) > 4) {
    ChkForRedKoopa(objoff);
    return;
  }
  if (!actor_state_is_falling_override(objoff)) {
    const u8 tmp1 = actor_state_get_raw(objoff);
    if (actor_state_is_kicked(objoff)) {
      DoEnemySideCheck(objoff);
      return;
    }
    if (tmp1 == ACTOR_STATE_NORMAL) {
      DoEnemySideCheck(objoff);
      return;
    }
    if (tmp1 == ACTOR_STATE_STUN) {
      EnemyIntervalTimer[objoff] = actor_is(objoff, A_SPINY) ? 0 : 0x10;
      actor_state_set_raw(objoff, ACTOR_STATE_UPSIDEDOWN);
      EnemyLanding(objoff);
      return;
    }
    if (tmp1 != ACTOR_STATE_SPINY_EGG) {
      if (tmp1 != ACTOR_STATE_NORMAL && tmp1 != ACTOR_STATE_FALLING) {
        return;
      }
    }

    bool cond = true;

    if (actor_id == A_SPINY) {
      Actors[objoff].Enemy_MovingDir = DIR_RIGHT;
      Actors[objoff].Enemy_X_Speed = 8;
      cond = (FrameCounter & 7) != 0;
    }

    if (actor_id == A_GOOMBA) {
      cond = false;
    }

    if (cond) {
      const struct_ncr00 sVar5 = PlayerEnemyDiff(objoff);

      const u8 tmp2 = sVar5.n ? DIR_LEFT : DIR_RIGHT;

      if (Actors[objoff].Enemy_MovingDir == tmp2) {
        ChkForBump_HammerBroJ(objoff);
      }
    }
  }

  EnemyLanding(objoff);
  if (actor_state_is_kicked(objoff)) {
    actor_state_clear_falling_override(objoff);
    return;
  }
  actor_state_set_raw(objoff, ACTOR_STATE_NORMAL);
}


// SMB:e037
// SM2MAIN:accd
// Signature: [X] -> []
void SetStun2(const u8 param_1) {
  sub_low_wraparound(&Actors[param_1].Enemy_Y, 2);

  if (actor_is(param_1, A_BLOOBER) || (AreaType == AREA_WATER)) {
    Actors[param_1].Enemy_Y_Speed = -1;
  } else {
    Actors[param_1].Enemy_Y_Speed = -3;
  }

  const struct_ncr00 sVar2 = PlayerEnemyDiff(param_1);

  if (!actor_is(param_1, A_BULLET_BILL_CANNON) && !actor_is(param_1, A_BULLET_BILL)) {
    Actors[param_1].Enemy_MovingDir = sVar2.n ? 2 : 1;
  }
  Actors[param_1].Enemy_X_Speed = sVar2.n ? -16 : 16;
}


// SMB:e0e2
// SM2MAIN:ad78
// Signature: [X] -> []
void ChkForRedKoopa(const u8 objoff) {
  if (actor_is(objoff, A_RED_KOOPA) && (actor_state_get_raw(objoff) == 0)) {
    // Inlined: ChkForBump_HammerBroJ

    // Turn the enemy around
    Actors[objoff].Enemy_X_Speed *= -1;
    Actors[objoff].Enemy_MovingDir ^= 3;
    return;
  }

  if (actor_state_is_kicked(objoff)) {
    actor_state_set_falling_override(objoff);
  } else {
    expect(actor_state_get_raw(objoff) < 6);

    if (actor_state_get_raw(objoff) == ACTOR_STATE_NORMAL) {
      actor_state_set_raw(objoff, ACTOR_STATE_FALLING);
    }
    if (actor_state_get_raw(objoff) == ACTOR_STATE_UPSIDEDOWN) {
      actor_state_set_raw(objoff, ACTOR_STATE_STUN);
    }
    if (actor_state_get_raw(objoff) == ACTOR_STATE_STOMPED) {
      actor_state_set_raw(objoff, ACTOR_STATE_STUN);
    }
  }

  DoEnemySideCheck(objoff);
}


// SMB:e0fe
// SM2MAIN:ad94
// Signature: [X] -> []
void DoEnemySideCheck(const u8 objoff) {
  if ((Actors[objoff].Enemy_Y & 0xff) < 0x20) {
    return;
  }

  const u8 dir = Actors[objoff].Enemy_MovingDir;

  if (dir != 1 && dir != 2) {
    return;
  }

  // Inlined: BlockBufferChk_Enemy
  const struct blockbuffer_colli_result sVar2 = BlockBufferCollision_coords(dir == 1 ? 23 : 22,
                                                                            Actors[objoff].Enemy_X,
                                                                            Actors[objoff].Enemy_Y);
  const u8 sVar2_a = get_metatile(sVar2.mt_x, sVar2.mt_y);

  if (sVar2_a != MT_0) {
    if (!ChkForNonSolids(sVar2_a)) {
      ChkForBump_HammerBroJ(objoff);
      return;
    }
  }
}


// SMB:e124
// SM2MAIN:adba
// Signature: [X] -> []
void ChkForBump_HammerBroJ(const u8 objoff) {
  if (objoff != 5 && actor_state_is_kicked(objoff)) {
    Square1SoundQueue = SOUND_SQ1_BUMP;
  }

  if (actor_is(objoff, A_HAMMER_BRO)) {
    SetHJ(objoff, -6, false);
  } else {
    // Turn the enemy around

    // Inlined: RXSpd
    Actors[objoff].Enemy_X_Speed *= -1;
    Actors[objoff].Enemy_MovingDir ^= 3;
  }
}


// SMB:e143
// SM2MAIN:add9
// Signature: [X] -> [N, C, r00]
struct_ncr00 PlayerEnemyDiff(const u8 param_1) {
  const u16 player_pos = Player_X;
  const u16 enemy_pos  = Actors[param_1].Enemy_X;

  const i16 diff = enemy_pos - player_pos;

  struct_ncr00 sVar3;
  sVar3.n = diff < 0;
  sVar3.c = player_pos <= enemy_pos;
  sVar3.r00 = diff & 0xff;
  return sVar3;
}


// SMB:e14f
// SM2MAIN:ade5
// Signature: [X] -> []
void EnemyLanding(const u8 objoff) {
  // Inlined: InitVStf
  Actors[objoff].Enemy_Y_Speed = 0;
  Actors[objoff].Enemy_Y_Speed_frac = 0;
  Actors[objoff].Enemy_Y &= 0xfff0;
  Actors[objoff].Enemy_Y |= 8;
}


// SMB:e163
// SM2MAIN:adf9
// Signature: [X] -> []
void EnemyJump(const u8 objoff) {
  // Inlined: SubtEnemyYPos
  const bool bVar2 = (u8)((Actors[objoff].Enemy_Y & 0xff) + 0x3e) > 0x43;

  if ((bVar2) && ((u8)(Actors[objoff].Enemy_Y_Speed + 2) > 2)) {
    // Inlined: ChkUnderEnemy
    const struct blockbuffer_colli_result sVar3 = BlockBufferCollision_coords(21,
                                                                              Actors[objoff].Enemy_X,
                                                                              Actors[objoff].Enemy_Y);
    const u8 sVar3_a = get_metatile(sVar3.mt_x, sVar3.mt_y);

    if (sVar3_a != MT_0) {
      const bool bVar2 = ChkForNonSolids(sVar3_a);
      if (!bVar2) {
        EnemyLanding(objoff);
        Actors[objoff].Enemy_Y_Speed = -3;
      }
    }
  }
  DoEnemySideCheck(objoff);
}


// SMB:e185
// SM2MAIN:ae1b
// Signature: [X] -> []
void HammerBroBGColl(const u8 objoff) {
  expect(actor_is(objoff, A_HAMMER_BRO));

  // Inlined: ChkUnderEnemy
  const struct blockbuffer_colli_result sVar2 = BlockBufferCollision_coords(21,
                                                                            Actors[objoff].Enemy_X,
                                                                            Actors[objoff].Enemy_Y);
  const u8 sVar2_a = get_metatile(sVar2.mt_x, sVar2.mt_y);

  if (sVar2_a == MT_SPECIAL_BLOCKHIT) {
    // Inlined: KillEnemyAboveBlock
    ShellOrBlockDefeat(objoff);
    Actors[objoff].Enemy_Y_Speed = -4;
    return;
  }

  if (sVar2_a == MT_0 || Actors[objoff].EnemyFrameTimer != 0) {
    actor_state_set_hammerbro_jump(objoff);
  } else {
    actor_state_clear_hammerbro_jump(objoff);
    EnemyLanding(objoff);
    DoEnemySideCheck(objoff);
  }
}


// SMB:e1b5
// SM2MAIN:ae4b
// Signature: [A] -> [Z]
bool ChkForNonSolids(const u8 v) {
#ifdef SMB1_MODE
  return v == 0x26 || v == 0x5f || v == 0x60 || v == 0xc2 || v == 0xc3;
#endif

#ifdef SMB2J_MODE
  return v == 0x23 || v == 0x5e || v == 0x5f || v == 0x60 || v == 0x61 || v == 0xc3 || v == 0xc4;
#endif
}


// SMB:e1c8
// SM2MAIN:ae66
// Signature: [X] -> []
void FireballBGCollision(const u8 objoff) {
  // objoff is always 0 or 1

  if ((Fireballs[objoff].Fireball_Y & 0xff) >= 24) {
    // Inlined: BlockBufferChk_FBall
    const struct blockbuffer_colli_result sVar2 = BlockBufferCollision_coords(26,
                                                                              Fireballs[objoff].Fireball_X,
                                                                              Fireballs[objoff].Fireball_Y);
    const u8 sVar2_a = get_metatile(sVar2.mt_x, sVar2.mt_y);

    // If the fireball's Y position is 232 or greater, it overflows the Block_Buffers array.

    if (sVar2_a != MT_0) {
      const bool bVar1 = ChkForNonSolids(sVar2_a);
      if (!bVar1) {
        if (Fireballs[objoff].Fireball_Y_Speed >= 0 && !Fireballs[objoff].FireballBouncingFlag) {
          Fireballs[objoff].Fireball_Y_Speed = -3;
          Fireballs[objoff].FireballBouncingFlag = true;
          Fireballs[objoff].Fireball_Y &= 0xfff8;
          return;
        }
        Fireballs[objoff].Fireball_State = 0x80;
        Square1SoundQueue = SOUND_SQ1_BUMP;
        return;
      }
    }
    Fireballs[objoff].FireballBouncingFlag = false;
  } else {
    Fireballs[objoff].FireballBouncingFlag = false;
  }
}


// SMB:e22d
// SM2MAIN:aecb
// Signature: [X] -> []
void GetFireballBoundBox(const u8 objoff) {
  expect_is_fireballoff(objoff);

  // Inlined: BoundingBoxCore
  const u8 ctrl = Fireballs[objoff].Fireball_BoundBoxCtrl;
  struct SMB_boundingbox *bbox = &Fireballs[objoff].Fireball_BoundingBox;
  const u16 x = Fireballs[objoff].Fireball_X;
  const u16 y = Fireballs[objoff].Fireball_Y;

  // Every caller sets these values
  expect(Fireball_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Fireball_Rel_YPos == (y & 0xff));

  set_entity_boundingbox_helper(bbox, x, y, &BBOX_LOOKUP[ctrl], x);
}


// SMB:e236
// SM2MAIN:aed4
// Signature: [X] -> []
void GetMiscBoundBox(const u8 objoff) {
  expect_is_miscoff(objoff);

  // Inlined: BoundingBoxCore
  const u8 ctrl = Miscs[objoff].Misc_BoundBoxCtrl;
  struct SMB_boundingbox *bbox = &Miscs[objoff].Misc_BoundingBox;
  const u16 x = Miscs[objoff].Misc_X;
  const u16 y = Miscs[objoff].Misc_Y;

  // Every caller sets these values
  expect(Misc_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Misc_Rel_YPos == (y & 0xff));

  u16 x_quirk;

  // NES note: This is a likely oversight in the original
  if (objoff < 4) {
    x_quirk = Blocks[objoff].Block_X;
  } else {
    x_quirk = Miscs[objoff - 4].Misc_X;
  }

  set_entity_boundingbox_helper(bbox, x, y, &BBOX_LOOKUP[ctrl], x_quirk);
}


// SMB:e243
// SM2MAIN:aee1
// Signature: [X] -> []
void GetEnemyBoundBox(const u8 objoff) {
  GetMaskedOffScrBits(objoff, 0x44, 0x48);
}


// SMB:e24c
// SM2MAIN:aeea
// Signature: [X] -> []
void SmallPlatformBoundBox(const u8 objoff) {
  GetMaskedOffScrBits(objoff, 4, 8);
}


// SMB:e252
// SM2MAIN:aef0
// Signature: [X, Y, r00] -> []
void GetMaskedOffScrBits(const u8 objoff, const u8 param_2, const u8 param_3) {
  const i16 e = (i16) Actors[objoff].Enemy_X;
  const i16 sl = (i16)ScreenLeft;

  u8 bits = Enemy_OffscreenBits;

  if (e - sl > 0) {
    bits &= param_3;
  } else {
    bits &= param_2;
  }

  Actors[objoff].EnemyOffscrBitsMasked = bits;

  if (bits != 0) {
    MoveBoundBoxOffscreen(objoff);
  } else {
    SetupEOffsetFBBox(objoff);
  }
}


// SMB:e273
// SM2MAIN:af11
// Signature: [X] -> []
void LargePlatformBoundBox(const u8 objoff) {
  const u8 bVar1 = GetXOffscreenBits(Actors[objoff].Enemy_X);
  if (bVar1 >= 0xfe) {
    MoveBoundBoxOffscreen(objoff);
  } else {
    SetupEOffsetFBBox(objoff);
  }
}


// SMB:e27c
// SM2MAIN:af1a
// Signature: [X] -> []
void SetupEOffsetFBBox(const u8 objoff) {
  expect_is_enemyoff(objoff);

  // Inlined: BoundingBoxCore
  const u8 ctrl = Actors[objoff].Enemy_BoundBoxCtrl;
  struct SMB_boundingbox *bbox = &Actors[objoff].Enemy_BoundingBox;
  const u16 x = Actors[objoff].Enemy_X;
  const u16 y = Actors[objoff].Enemy_Y;

  // Every caller sets these values
  expect(Enemy_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Enemy_Rel_YPos == (y & 0xff));

  set_entity_boundingbox_helper(bbox, x, y, &BBOX_LOOKUP[ctrl], x);
}


// SMB:e289
// SM2MAIN:af27
// Signature: [X] -> []
void MoveBoundBoxOffscreen(const u8 objoff) {
  expect_is_enemyoff(objoff);

  Actors[objoff].Enemy_BoundingBox.tl_x = 0xff;
  Actors[objoff].Enemy_BoundingBox.tl_y = 0xff;
  Actors[objoff].Enemy_BoundingBox.br_x = 0xff;
  Actors[objoff].Enemy_BoundingBox.br_y = 0xff;
}


struct blockbuffer_colli_result BlockBufferCollision_coords(const u8 param_3, const u16 xpos, const u16 ypos) {
  // Adapted from BlockBufferCollision:
  // SMB:e3f0
  // SM2MAIN:b08e

  // head feet1 feet2 side
  static const u8 xadder_lookup[28] = {
    0x08, 0x03, 0x0c, 0x02, 0x02, 0x0d, 0x0d,
    0x08, 0x03, 0x0c, 0x02, 0x02, 0x0d, 0x0d,
    0x08, 0x03, 0x0c, 0x02, 0x02, 0x0d, 0x0d,
    0x08, 0x00, 0x10, 0x04, 0x14, 0x04, 0x04,
  };

  static const u8 yadder_lookup[28] = {
    0x04, 0x20, 0x20, 0x08, 0x18, 0x08, 0x18,
    0x02, 0x20, 0x20, 0x08, 0x18, 0x08, 0x18,
    0x12, 0x20, 0x20, 0x18, 0x18, 0x18, 0x18,
    0x18, 0x14, 0x14, 0x06, 0x06, 0x08, 0x10,
  };

  const u8 xadder = xadder_lookup[param_3];
  const u8 yadder = yadder_lookup[param_3];

  const u16 mt_x = (xpos + xadder) / 16;
  const u16 mt_y = ((ypos & 0xff) + yadder) / 16 - MT_Y_TOP_MARGIN;

  struct blockbuffer_colli_result res;

  res.mt_x = mt_x;
  res.mt_y = mt_y;

  return res;
}

// Draws a row of two sprites. Implements what happens in DrawSpriteObject.
//
// The original games would call DrawSpriteObject/DrawOneSpriteRow/DrawEnemyObjRow,
// which also took the responsibility of controlling the caller's loops by feeding incremented
// paramers to the caller.
// This port eliminates the feeback in favor of providing a `row` argument, because it's easier to understand at a glance.
static void draw_sprite_row(const u8 row,
                            const u8 sproff,
                            const u8 left_tileidx,
                            const u8 right_tileidx,
                            const u8 xpos,
                            const u8 ypos,
                            const u8 attrs,
                            const bool flip_horz)
{
  const u8 effective_attrs = attrs | (flip_horz ? 0x40 : 0);

  const u8 off = SPRITE_calculate_wrap(sproff, 2*row);

  if (flip_horz) {
    SPRITE_TILE(off, 0) = right_tileidx;
    SPRITE_TILE(off, 1) = left_tileidx;
  } else {
    SPRITE_TILE(off, 0) = left_tileidx;
    SPRITE_TILE(off, 1) = right_tileidx;
  }

  SPRITE_ATTR(off, 0) = effective_attrs;
  SPRITE_ATTR(off, 1) = effective_attrs;

  SPRITE_Y(off, 0) = ypos + row*8;
  SPRITE_Y(off, 1) = ypos + row*8;

  SPRITE_X(off, 0) = xpos;
  SPRITE_X(off, 1) = xpos + 8;
}


// SMB:e435
// SM2MAIN:b0d9
// Signature: [Y] -> []
void DrawVine(const u8 vineoff) {
  // vineoff is either 0 or 1

  const u8 sproff = Enemy_SprDataOffset[VineObjOffset[vineoff]];

  const u8 xpos = Enemy_Rel_XPos;
  const u8 ypos = Enemy_Rel_YPos + (vineoff == 0 ? 0 : 0x30);

  for (int i = 0; i < 6; i++) {
    const bool even = i % 2 == 0;

    // Inlined: SixSpriteStacker (for the sprite's Y component)
    SPRITE_Y_strict(sproff, i)        = ypos + i*8;
    SPRITE_X(sproff, i)               = xpos + (even ? 0 : 6);
    SPRITE_ATTR(sproff, i)            = 0x21 | (even ? 0 : 0x40);
    SPRITE_TILE_semistrict(sproff, i) = STILE_VINE;
  }

  if (vineoff == 0) {
    SPRITE_TILE(sproff, 0) = STILE_VINE_T;
  }

  for (int i = 0; i < 6; i++) {
    const u8 diff = VineStart_Y_Position - SPRITE_Y(sproff, i);
    if (diff >= 100) {
      SPRITE_Y_strict(sproff, i) = SPRITE_Y_OFFSCREEN;
    }
  }
}


// SMB:e4dc
// SM2MAIN:b180
// Signature: [X] -> []
void DrawHammer(const u8 objoff) {
  static const u8 xpos1_lookup[4] = { 4, 0, 4, 0 };
  static const u8 ypos1_lookup[4] = { 0, 4, 0, 4 };
  static const u8 tilenum1_lookup[4] = { STILE_HAMMER_HEAD, STILE_HAMMER_HEAD_ROTATED, STILE_HAMMER_HANDLE, STILE_HAMMER_HANDLE_ROTATED };

  static const u8 xpos2_lookup[4] = { 0, 8, 0, 8 };
  static const u8 ypos2_lookup[4] = { 8, 0, 8, 0 };
  static const u8 tilenum2_lookup[4] = { STILE_HAMMER_HANDLE, STILE_HAMMER_HANDLE_ROTATED, STILE_HAMMER_HEAD, STILE_HAMMER_HEAD_ROTATED };

  static const u8 attr_lookup[4] = {
    3,
    3,
    SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ | 3,
    SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ | 3,
  };

  const u8 sproff = Miscs[objoff].Misc_SprDataOffset;

  u8 i;
  if ((TimerControl == 0) && ((Miscs[objoff].Misc_State & 0x7f) == 1)) {
    i = (FrameCounter >> 2) & 3;
  } else {
    i = 0;
  }

  SPRITE_Y(sproff, 0) = Misc_Rel_YPos + ypos1_lookup[i];
  SPRITE_Y(sproff, 1) = Misc_Rel_YPos + ypos1_lookup[i] + ypos2_lookup[i];

  SPRITE_X(sproff, 0) = Misc_Rel_XPos + xpos1_lookup[i];
  SPRITE_X(sproff, 1) = Misc_Rel_XPos + xpos1_lookup[i] + xpos2_lookup[i];

  SPRITE_TILE(sproff, 0) = tilenum1_lookup[i];
  SPRITE_TILE(sproff, 1) = tilenum2_lookup[i];

  SPRITE_ATTR(sproff, 0) = attr_lookup[i];
  SPRITE_ATTR(sproff, 1) = attr_lookup[i];

  if ((Misc_OffscreenBits & 0xfc) != 0) {
    Miscs[objoff].Misc_State = 0;

    // Inlined: DumpTwoSpr
    SPRITE_Y(sproff, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(sproff, 1) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:e54b
// SM2MAIN:b1f1
// Signature: [X] -> []
void FlagpoleGfxHandler(const u8 objoff) {
  const u8 off = Enemy_SprDataOffset[objoff];

  const u8 xpos = Enemy_Rel_XPos;
  const u8 ypos = (Actors[objoff].Enemy_Y & 0xff);
  // NES note: There's a carry bug after adding 8 and 12 to Enemy_Rel_XPos
  const bool carry_bug = xpos >= 236 && xpos < 248;

  SPRITE_X(off, 0) = xpos;
  SPRITE_X(off, 1) = xpos + 8;
  SPRITE_X(off, 2) = xpos + 8;

  // Inlined: DumpTwoSpr
  SPRITE_Y(off, 0) = ypos;
  SPRITE_Y(off, 1) = ypos;
  SPRITE_Y(off, 2) = ypos + 8 + carry_bug;

  SPRITE_ATTR(off, 0) = 1;
  SPRITE_ATTR(off, 1) = 1;
  SPRITE_ATTR(off, 2) = 1;

  SPRITE_TILE(off, 0) = STILE_FLAGPOLE_FLAG_TRIANGLE;
  SPRITE_TILE(off, 1) = STILE_FLAGPOLE_FLAG_SKULL;
  SPRITE_TILE(off, 2) = STILE_FLAGPOLE_FLAG_TRIANGLE;

  static const u8 score_tiles[][2] = {
    { STILE_SCORE_50,    STILE_SCORE_00 },        // 5000
    { STILE_SCORE_20,    STILE_SCORE_00 },        // 2000
    { STILE_SCORE_80,    STILE_SCORE_0 },         // 800
    { STILE_SCORE_40,    STILE_SCORE_0 },         // 400
    { STILE_SCORE_10,    STILE_SCORE_0 },         // 100
    { STILE_SCORE_1UP_0, STILE_SCORE_1UP_1 },     // 1-UP (SMB2J only)
  };

  if (FlagpoleCollisionYPos != 0) {
    // Inlined: DrawOneSpriteRow

#ifdef SMB1_MODE
    expect(FlagpoleScore < 5);
#endif
#ifdef SMB2J_MODE
    expect(FlagpoleScore < 6);
#endif

    const u8 left_tileidx  = score_tiles[FlagpoleScore][0];
    const u8 right_tileidx = score_tiles[FlagpoleScore][1];
    const u8 xposN = xpos + 20;
    const u8 yposN = FlagpoleFNum_Y_f >> 8;
    const u8 attrs = 1;
    const bool flip_horz = false;
    draw_sprite_row(0, off + 3*4, left_tileidx, right_tileidx, xposN, yposN, attrs, flip_horz);
  }

  if ((Enemy_OffscreenBits & 0xe) != 0) {
    // Inlined: MoveSixSpritesOffscreen
    const u8 sprite_offset = Enemy_SprDataOffset[objoff];
    for (int i = 0; i < 6; i++) {
      SPRITE_Y(sprite_offset, i) = SPRITE_Y_OFFSCREEN;
    }
  }
}


// SMB:e5c8
// SM2MAIN:b26e
// Signature: [X] -> []
void DrawLargePlatform(const u8 objoff) {
  const u8 sproff1 = Enemy_SprDataOffset[objoff];

  // Inlined: SixSpriteStacker
  for (int i = 0; i < 6; i++) {
    SPRITE_X_strict(sproff1, i) = Enemy_Rel_XPos + i*8;
  }

  const u8 ypos = (Actors[objoff].Enemy_Y & 0xff);

  // Inlined: DumpFourSpr
  SPRITE_Y(sproff1, 0) = ypos;
  SPRITE_Y(sproff1, 1) = ypos;
  SPRITE_Y(sproff1, 2) = ypos;
  SPRITE_Y(sproff1, 3) = ypos;

  u8 bVar11 = ypos;
  if (AreaType == AREA_CASTLE || SecondaryHardMode) {
    bVar11 = SPRITE_Y_OFFSCREEN;
  }

  const u8 bVar3 = Enemy_SprDataOffset[objoff];

  // NES note: If the offset is 254 or 255, this wraparounds the sprite page
  // because it's incremented before passing to DumpSixSpr.
  // This port assumes it can't happen.
  expect(bVar3 <= 253);

  SPRITE_Y(bVar3, 4) = bVar11;
  SPRITE_Y(bVar3, 5) = bVar11;

  const u8 tile = CloudTypeOverride ? 0x75 : 0x5b;

  // Inlined: DumpSixSpr
  for (int i = 0; i < 6; i++) {
    SPRITE_TILE(bVar3, i) = tile;
    SPRITE_ATTR(bVar3, i) = 2;
  }

  const u8 xoffscrbits = GetXOffscreenBits(Actors[objoff].Enemy_X);
  const u8 bVar1 = Enemy_SprDataOffset[objoff];

  // NES version is unrolled. We rolled up the loop in this port
  for (int i = 0; i < 6; i++) {
    // 0x80, 0x40, 0x20, 0x10, 0x08, 0x04
    const u8 mask = 1 << (7-i);
    if (xoffscrbits & mask) {
      SPRITE_Y(bVar1, i) = SPRITE_Y_OFFSCREEN;
    }
  }

  if (Enemy_OffscreenBits & 0x80) {
    // Inlined: MoveSixSpritesOffscreen
    for (int i = 0; i < 6; i++) {
      SPRITE_Y(bVar1, i) = SPRITE_Y_OFFSCREEN;
    }
  }
}


// SMB:e686
// SM2MAIN:b32c
// Signature: [X] -> []
void JCoinGfxHandler(const u8 objoff) {
  static const u8 jumping_coin_tiles[4] = { STILE_JUMPING_COIN_0, STILE_JUMPING_COIN_1, STILE_JUMPING_COIN_2, STILE_JUMPING_COIN_3 };

  u8 bVar2 = Miscs[objoff].Misc_SprDataOffset;
  if (Miscs[objoff].Misc_State < 2) {
    u8 bVar1 = (Miscs[objoff].Misc_Y & 0xff);
    SPRITE_Y(bVar2, 0) = bVar1;
    SPRITE_Y(bVar2, 1) = bVar1 + 8;
    bVar1 = Misc_Rel_XPos;
    SPRITE_X(bVar2, 0) = Misc_Rel_XPos;
    SPRITE_X(bVar2, 1) = bVar1;

    // Inlined: DumpTwoSpr
    // NES note: If the offset is 255, this wraparounds the sprite page
    // because it's incremented before passing to DumpTwoSpr.
    // This port assumes it can't happen.
    expect(bVar2 != 255);
    const u8 tile = jumping_coin_tiles[(FrameCounter >> 1) & 3];
    SPRITE_TILE(bVar2, 0) = tile;
    SPRITE_TILE(bVar2, 1) = tile;

    SPRITE_ATTR(bVar2, 0) = 2;
    SPRITE_ATTR(bVar2, 1) = 0x82;
  } else {
    if ((FrameCounter & 1) == 0) {
      sub_low_wraparound(&Miscs[objoff].Misc_Y, 1);
    }

    // Inlined: DumpTwoSpr
    SPRITE_Y(bVar2, 0) = (Miscs[objoff].Misc_Y & 0xff);
    SPRITE_Y(bVar2, 1) = (Miscs[objoff].Misc_Y & 0xff);

    const u8 bVar1 = Misc_Rel_XPos;
    SPRITE_X(bVar2, 0) = Misc_Rel_XPos;
    SPRITE_X(bVar2, 1) = bVar1 + 8;
    SPRITE_ATTR(bVar2, 0) = 2;
    SPRITE_ATTR(bVar2, 1) = 2;
    SPRITE_TILE(bVar2, 0) = STILE_SCORE_20;
    SPRITE_TILE(bVar2, 1) = STILE_SCORE_0;
  }
}


// SMB:e6d2
// SM2MAIN:b37d
void DrawPowerUp(const u8 objoff) {
  // Original signature: [] -> []
  // Note: This port accepts an objoff argument. The original hard-coded "5".

  static const u8 tiles[_POWERUP_NUM][4] = {
    { STILE_MUSHROOM_TL,  STILE_MUSHROOM_TR,  STILE_MUSHROOM_BL,  STILE_MUSHROOM_BR },  // regular mushroom
    { STILE_FIREFLOWER_T, STILE_FIREFLOWER_T, STILE_FIREFLOWER_B, STILE_FIREFLOWER_B }, // fire flower
    { STILE_STAR_T,       STILE_STAR_T,       STILE_STAR_B,       STILE_STAR_B },       // star
    { STILE_MUSHROOM_TL,  STILE_MUSHROOM_TR,  STILE_MUSHROOM_BL,  STILE_MUSHROOM_BR },  // 1-up mushroom

#ifdef SMB2J_MODE
    { STILE_MUSHROOM_TL,  STILE_MUSHROOM_TR,  STILE_MUSHROOM_BL,  STILE_MUSHROOM_BR },  // poison mushroom
#endif
  };

  static const u8 palettes[] = { 2, 1, 2, 1, 3 };

  const u8 sproff = Enemy_SprDataOffset[objoff];

  {
    // Inlined: DrawOneSpriteRow

    const u8 left_tileidx_1  = tiles[PowerUpType][0];
    const u8 right_tileidx_1 = tiles[PowerUpType][1];
    const u8 left_tileidx_2  = tiles[PowerUpType][2];
    const u8 right_tileidx_2 = tiles[PowerUpType][3];

    const u8 xpos = Enemy_Rel_XPos;
    const u8 ypos = Enemy_Rel_YPos + 8;
    const u8 attrs = palettes[PowerUpType] | Actors[objoff].Enemy_SprAttrib;

    const bool flip_horz = false;

    draw_sprite_row(0, sproff, left_tileidx_1, right_tileidx_1, xpos, ypos, attrs, flip_horz);
    draw_sprite_row(1, sproff, left_tileidx_2, right_tileidx_2, xpos, ypos, attrs, flip_horz);
  }

  expect(is_powerup_valid(PowerUpType));

  if (PowerUpType == POWERUP_FIREFLOWER) {
    // Flicker the powerup by cycling its palette

    const u8 attrs = ((FrameCounter >> 1) & 3) | Actors[objoff].Enemy_SprAttrib;

    // Only flicker the top half of the fire flower
    SPRITE_ATTR(sproff, 0) = attrs;
    SPRITE_ATTR(sproff, 1) = attrs;

    // Flip the right half horizontally
    SPRITE_ATTR(sproff, 1) |= SPRATTR_FLIPHORZ;
    SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPHORZ;
  }

  if (PowerUpType == POWERUP_STAR) {
    // Flicker the powerup by cycling its palette

    const u8 attrs = ((FrameCounter >> 1) & 3) | Actors[objoff].Enemy_SprAttrib;

    SPRITE_ATTR(sproff, 0) = attrs;
    SPRITE_ATTR(sproff, 1) = attrs;
    SPRITE_ATTR(sproff, 2) = attrs;
    SPRITE_ATTR(sproff, 3) = attrs;

    // Flip the right half horizontally
    SPRITE_ATTR(sproff, 1) |= SPRATTR_FLIPHORZ;
    SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPHORZ;
  }

  SprObjectOffscrChk(objoff);
}


static inline void draw_enemy_object_2x3(const u8 tableoff, const u8 sproff,
                                         const u8 xpos, const u8 ypos,
                                         const u8 palette,
                                         const bool draw_behind,
                                         bool flip_horz,
                                         const bool flip_vert,
                                         const bool tall,
                                         const bool mirror_horz)
{
  // Inlined: DrawEnemyObjRow

  const u8 attrs = (draw_behind ? SPRATTR_DRAWBEHIND : 0) | palette;

  u8 tableoff_tmp = tableoff;

  const u8 left_tileidx_1  = EnemyGraphicsTable[tableoff_tmp];
  const u8 right_tileidx_1 = EnemyGraphicsTable[tableoff_tmp + 1];
  tableoff_tmp += 2;
  const u8 left_tileidx_2  = EnemyGraphicsTable[tableoff_tmp];
  const u8 right_tileidx_2 = EnemyGraphicsTable[tableoff_tmp + 1];
  tableoff_tmp += 2;
  const u8 left_tileidx_3  = EnemyGraphicsTable[tableoff_tmp];
  const u8 right_tileidx_3 = EnemyGraphicsTable[tableoff_tmp + 1];

  draw_sprite_row(0, sproff, left_tileidx_1, right_tileidx_1, xpos, ypos, attrs, flip_horz);
  draw_sprite_row(1, sproff, left_tileidx_2, right_tileidx_2, xpos, ypos, attrs, flip_horz);
  draw_sprite_row(2, sproff, left_tileidx_3, right_tileidx_3, xpos, ypos, attrs, flip_horz);

  if (flip_vert) {
    // NES note: If the offset is 254 or 255, this wraparounds the sprite page
    // because it's incremented before passing to DumpSixSpr.
    // This port assumes it can't happen.
    expect(sproff <= 253);

    // Flip all tiles vertically
    // Inlined: DumpSixSpr
    const u8 tmpattr = SPRITE_ATTR(sproff, 0) | SPRATTR_FLIPVERT;
    for (int i =  0; i < 6; i++) {
      SPRITE_ATTR(sproff, i) = tmpattr;
    }

    if (tall) {
      SWAP(SPRITE_TILE(sproff, 0), SPRITE_TILE(sproff, 4));
      SWAP(SPRITE_TILE(sproff, 1), SPRITE_TILE(sproff, 5));
    } else {
      const u8 bVar2 = SPRITE_calculate_wrap(sproff, 2);
      SWAP(SPRITE_TILE(bVar2, 0), SPRITE_TILE(sproff, 4));
      SWAP(SPRITE_TILE(bVar2, 1), SPRITE_TILE(sproff, 5));
    }
  }

  if (mirror_horz) {
    // Do not flip the left column tiles horizontally
    const u8 attr = SPRITE_ATTR(sproff, 0) & INVBITS_u8(SPRATTR_FLIPHORZ);

    SPRITE_ATTR(sproff, 0) = attr;
    SPRITE_ATTR(sproff, 2) = attr;
    SPRITE_ATTR(sproff, 4) = attr;

    SPRITE_ATTR(sproff, 1) = attr | SPRATTR_FLIPHORZ;
    SPRITE_ATTR(sproff, 3) = attr | SPRATTR_FLIPHORZ;
    SPRITE_ATTR(sproff, 5) = attr | SPRATTR_FLIPHORZ;
  }
}


// SMB:e87d
// SM2MAIN:b52c
// Signature: [X] -> []
void EnemyGfxHandler(const u8 objoff) {
  // Renders the actor to tiles.
  // This is heavily refactored and doesn't closely resemble the original machine code.
  //
  // We compare Enemy_ID instead of the intermediate table index that the original used.
  // This should make the code more approachable to modification!
  //
  // Note that all Bowser paths have been extracted out to EnemyGfxHandler_bowser.

  expect(BowserGfxFlag == 0);

  // right before any array reads could access writes we optimized away
  expect(objoff < 0xeb - 0xcf);

  const u8 actor_id = actor_get_id(objoff);

  expect(is_actor_enemy(actor_id) || actor_id == A_JUMPSPRING || actor_id == A_BULLET_BILL_CANNON || actor_id == A_RETAINER);

  // Note: Enemy_SprAttrib[objoff] is always 0 for EnemyGfxHandler.
  // RunNormalEnemies sets this to 0 right before calling EnemyGfxHandler. The other non-enemy actor types never assign it to non-zero.
  // The intent of this variable is to draw sprites behind nametable tiles (with an attribute value of 0x20).
  // The use of this array is mostly residual, and is only meaningfully used in DrawPowerUp.
  expect_weak(Actors[objoff].Enemy_SprAttrib == 0);

  if (actor_id == A_PIRANHA_PLANT) {
    if ((Actors[objoff].PiranhaPlant_Y_Speed >= 0) && (Actors[objoff].EnemyFrameTimer != 0)) {
      return;
    }
  }

  // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
  rEF = actor_id;

  const u8 xpos = Enemy_Rel_XPos;
  u8 ypos = (Actors[objoff].Enemy_Y & 0xff);

  const u8 sproff = Enemy_SprDataOffset[objoff];
  const u8 interval_timer = EnemyIntervalTimer[objoff];
  const u8 enemy_state = actor_state_get_raw(objoff);
  const u8 st = enemy_state & 0x1f;

  const bool st_normallike = st == ACTOR_STATE_NORMAL || st == ACTOR_STATE_FALLING;

  const bool is_defeated = actor_state_is_defeated(objoff);
  const bool is_kicked = actor_state_is_kicked(objoff);

  bool flip_horz = (Actors[objoff].Enemy_MovingDir & 2) != 0;

  bool draw_behind = false;

  bool flip_vert = is_defeated;

  u8 tableoff;
  u8 next_tableoff;

  bool mirror_horz = false;
  u8 palette = 1;
  bool tall = false;

  const bool cond1 = TimerControl == 0 && !is_kicked && !is_defeated;

  switch (actor_id) {
  case A_LAKITU:
    palette = 1;
    tall = true;

    if (flip_vert || FrenzyEnemyTimer >= 16) {
      tableoff = TOFF_LAKITU_1;
    } else {
      tableoff = TOFF_LAKITU_2;
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (!flip_vert) {
      SPRITE_ATTR(sproff, 4) &= INVBITS_u8(SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPHORZ;
      if (FrenzyEnemyTimer < 16) {
        SPRITE_ATTR(sproff, 2) = SPRITE_ATTR(sproff, 5);
        SPRITE_ATTR(sproff, 3) = SPRITE_ATTR(sproff, 5);
        SPRITE_ATTR(sproff, 2) &= INVBITS_u8(SPRATTR_FLIPHORZ);
      }
    } else {
      SPRITE_ATTR(sproff, 0) &= INVBITS_u8(SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 1) |= SPRATTR_FLIPHORZ;
    }
    break;

  case A_SPINY:
    palette = 2;

    tableoff = TOFF_SPINY_1;
    next_tableoff = TOFF_SPINY_2;

    if (st == ACTOR_STATE_SPINY_EGG) {
      tableoff = TOFF_SPINY_EGG_1;
      next_tableoff = TOFF_SPINY_EGG_2;
      flip_horz = true;
      mirror_horz = true;
    }

    expect_weak(interval_timer == 0);

    if (cond1) {
      if ((FrameCounter & 0x8) == 0) {
        tableoff = next_tableoff;
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (st == ACTOR_STATE_SPINY_EGG) {
      // Flip right column vertically (effectively rotated 180 degrees)
      SPRITE_ATTR(sproff, 1) |= 0x80;
      SPRITE_ATTR(sproff, 3) |= 0x80;
      SPRITE_ATTR(sproff, 5) |= 0x80;
    }
    break;

  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_RED_KOOPA:
    palette = 1;

    if (actor_id == A_RED_KOOPA || actor_id == A_RED_KOOPA_GREENLIKE) {
      palette = 2;
    }

    tableoff = TOFF_KOOPA_1;
    next_tableoff = TOFF_KOOPA_2;

    if (!st_normallike) {
      tableoff = TOFF_KOOPA_SHELL_UPSIDEDOWN_1;
      next_tableoff = TOFF_KOOPA_SHELL_UPSIDEDOWN_2;
    }

    if (st == ACTOR_STATE_STOMPED) {
      tableoff = TOFF_KOOPA_SHELL_1;
      next_tableoff = TOFF_KOOPA_SHELL_2;
      ypos += 2;
    }

    flip_vert = false;

    if (!st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (st == ACTOR_STATE_STOMPED) {
      // Flip bottom two rows vertically
      SPRITE_ATTR(sproff, 2) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 4) |= SPRATTR_FLIPVERT;

      SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPVERT;
    }

    break;

#ifdef SMB1_MODE
  case A_PIRANHA_PLANT_SMB2J:
    // A glitched version of a koopa

    tableoff = TOFF_KOOPA_1;
    next_tableoff = TOFF_KOOPA_2;
    palette = 1;

    if (st == ACTOR_STATE_STOMPED) {
      tableoff = TOFF_KOOPA_SHELL_1;
      next_tableoff = TOFF_KOOPA_SHELL_2;
      ypos += 2;
    }

    if (!flip_vert && !st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (!flip_vert && st == ACTOR_STATE_STOMPED) {
      // Flip bottom two rows vertically
      SPRITE_ATTR(sproff, 2) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 4) |= SPRATTR_FLIPVERT;

      SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPVERT;
    }

    break;
#endif

  case A_BUZZY_BEETLE:
    palette = 3;

    tableoff = TOFF_BUZZY_BEETLE_1;
    next_tableoff = TOFF_BUZZY_BEETLE_2;

    if (!st_normallike) {
      tableoff = TOFF_BUZZY_BEETLE_SHELL_1;
      next_tableoff = TOFF_BUZZY_BEETLE_SHELL_2;
      ypos += 1;
    }

    if (st == ACTOR_STATE_STOMPED) {
      tableoff = TOFF_BUZZY_BEETLE_SHELL_UPSIDEDOWN_1;
      next_tableoff = TOFF_BUZZY_BEETLE_SHELL_UPSIDEDOWN_2;
      ypos += 1;
    }

    flip_vert = false;

    if (!st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (st == ACTOR_STATE_STOMPED) {
      // Flip bottom two rows vertically
      SPRITE_ATTR(sproff, 2) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 4) |= SPRATTR_FLIPVERT;

      SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPVERT;
    }
    break;

  case A_GOOMBA:
    palette = 3;

    tableoff = TOFF_GOOMBA;

    if (flip_vert) {
      ypos += 2;
    } else {
      if (TimerControl == 0 && (FrameCounter & 8) == 0) {
        // Make the goomba waddle around
        flip_horz = !flip_horz;
      }

      if (enemy_state != ACTOR_STATE_NORMAL && enemy_state != ACTOR_STATE_FALLING) {
        tableoff = TOFF_STOMPED_GOOMBA;
        ypos += 1;
        mirror_horz = true;
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    if (enemy_state != ACTOR_STATE_NORMAL && enemy_state != ACTOR_STATE_FALLING) {
      // Ensure bottom two rows are flipped vertically
      SPRITE_ATTR(sproff, 2) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 4) |= SPRATTR_FLIPVERT;

      SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPVERT;
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPVERT;
    }
    break;

  case A_HAMMER_BRO:
    palette = 1;
    tall = true;

    tableoff = TOFF_HAMMER_BRO_1;
    next_tableoff = TOFF_HAMMER_BRO_2;

    expect_weak(st != ACTOR_STATE_STOMPED);

    if (actor_state_is_hammerbro_throw(objoff)) {
        tableoff = TOFF_HAMMER_BRO_3;
        next_tableoff = TOFF_HAMMER_BRO_4;
    }

    if (enemy_state == 0 || actor_state_is_hammerbro_throw(objoff)) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }


    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_FLYING_CHEEPCHEEP:
    palette = 2;

    if (actor_id == A_CHEEPCHEEP_GRAY) {
      palette = 1;
    }

    tableoff = TOFF_CHEEPCHEEP_1;
    next_tableoff = TOFF_CHEEPCHEEP_2;

    expect_weak(st == ACTOR_STATE_NORMAL || st == ACTOR_STATE_FALLING || st == ACTOR_STATE_STUN);
    expect_weak(st != ACTOR_STATE_STUN || flip_vert);  // if st == 2 then flip_vert

    if (cond1) {
      if ((FrameCounter & 0x8) == 0) {
        tableoff = next_tableoff;
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_BLOOBER:
    palette = 3;

    tableoff = TOFF_BLOOBER_1;
    next_tableoff = TOFF_BLOOBER_2;

    expect_weak(st == ACTOR_STATE_NORMAL || st == ACTOR_STATE_FALLING || st == ACTOR_STATE_STUN);

    if (interval_timer != 1 && interval_timer < 5) {
      ypos += 3;
      if (cond1) {
        tableoff = next_tableoff;
      }
    }

    mirror_horz = true;


    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_BULLET_BILL_CANNON:
    // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
    rEF = 0x8;

    palette = 3;

    tableoff = TOFF_BULLET_BILL;

    ypos -= 1;
    draw_behind = Actors[objoff].EnemyFrameTimer != 0;

    flip_vert = false;

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_BULLET_BILL:
    palette = 3;

    tableoff = TOFF_BULLET_BILL;

    draw_behind = false;
    expect_weak(st != ACTOR_STATE_STOMPED);

    flip_vert = false;

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_PODOBOO:
    palette = 2;

    tableoff = TOFF_PODOBOO;

    expect_weak(st != ACTOR_STATE_STOMPED);

    mirror_horz = true;

    if (Actors[objoff].Enemy_Y_Speed >= 0) {
      flip_vert = true;
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_JUMPSPRING:
  {
    static const u8 jumpspring_offsets[5] = {
      TOFF_JUMPSPRING_1,
      TOFF_JUMPSPRING_2,
      TOFF_JUMPSPRING_3,
      TOFF_JUMPSPRING_2,
      TOFF_JUMPSPRING_1,
    };
    static const u8 jumpspring_indices[5] = {
      0x18, 0x19, 0x1a, 0x19, 0x18
    };

    expect(JumpspringAnimCtrl < 5);
    tableoff = jumpspring_offsets[JumpspringAnimCtrl];

    palette = 2;
    tall = true;

#ifdef SMB2J_MODE
    if (((WorldNumber == 1) || (WorldNumber == 2)) || (WorldNumber == 6)) {
      palette = 1;
    }
#endif

    // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
    rEF = jumpspring_indices[JumpspringAnimCtrl];

    mirror_horz = true;

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

    SPRITE_ATTR(sproff, 2) |= SPRATTR_FLIPVERT;
    SPRITE_ATTR(sproff, 4) |= SPRATTR_FLIPVERT;
    SPRITE_ATTR(sproff, 3) |= SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ;
    SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ;
    break;
  }

  case A_RETAINER:
    // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
    rEF = 0x15;

    flip_horz = false;

    palette = 2;
    tall = true;

    expect_weak(interval_timer == 0);
    expect_weak(!flip_vert);

    if (WorldNumber < 7) {
      tableoff = TOFF_MUSHROOM_RETAINER;
      mirror_horz = true;
    } else {
      tableoff = TOFF_PRINCESS_OR_DOOR;

      // In SMB2J, it's a door, which has mirrored tiles
#ifdef SMB2J_MODE
      mirror_horz = true;
#endif
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

#ifdef SMB1_MODE
  if (WorldNumber == 7) {
    // Bottom right: flip horizontally
    SPRITE_ATTR(sproff, 5) ^= 0x40;
  }
#endif
    break;

#ifdef SMB2J_MODE
  case A_PIRANHA_PLANT_SMB2J:

    flip_vert = true;
    tall = true;
#endif
  case A_PIRANHA_PLANT:
    tableoff = TOFF_PIRANHA_PLANT_1;
    next_tableoff = TOFF_PIRANHA_PLANT_2;
    palette = 1;
    draw_behind = true;

#ifdef SMB2J_MODE
    if (PiranhaPlantHardMode) {
      palette = 2;
    }
#endif

    expect_weak(st != ACTOR_STATE_STOMPED);

    mirror_horz = true;

    expect_weak(interval_timer == 0);

    if (cond1) {
      if ((FrameCounter & 0x8) == 0) {
        tableoff = next_tableoff;
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_GREEN_PARATROOPA:
  case A_RED_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
  case A_GREEN_PARATROOPA_INPLACE:
    tableoff = TOFF_PARATROOPA_1;
    next_tableoff = TOFF_PARATROOPA_2;
    palette = 1;

    if (actor_id == A_RED_PARATROOPA) {
      palette = 2;
    }

    expect_weak(st != ACTOR_STATE_STOMPED);

    if (!st_normallike) { mirror_horz = true; }

    expect_weak(!flip_vert);
    expect_weak(interval_timer == 0);

    if (cond1) {
      if ((FrameCounter & 0x8) == 0) {
        tableoff = next_tableoff;
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  case A_UNK_0x13:
    // This is a glitch. table offset and attributes are literally 0xff.

    tableoff = 0xff;
    next_tableoff = 0x05;

    draw_behind = true;
    palette = 0xff;

    if (st == ACTOR_STATE_STOMPED) {
      tableoff = TOFF_KOOPA_SHELL_1;
      next_tableoff = TOFF_KOOPA_SHELL_2;
      ypos += 2;
    }

    if (!flip_vert && !st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);
    break;

  default:
    // Any remaining actors should be unreachable
    expect(false);

    break;
  }

  SprObjectOffscrChk(objoff);
}

static void EnemyGfxHandler_bowser(const u8 objoff, const u8 bowser_gfx_flag) {
  // right before any array reads could access writes we optimized away
  expect(objoff < 0xeb - 0xcf);

  expect(actor_is(objoff, A_BOWSER));

  expect_weak(Actors[objoff].Enemy_SprAttrib == 0);

  const u8 xpos = Enemy_Rel_XPos;
  const bool tall = true;
  const bool mirror_horz = false;
  const u8 palette = 1;
  const bool draw_behind = false;

  u8 ypos = (Actors[objoff].Enemy_Y & 0xff);

  // sproff @ $eb
  const u8 sproff = Enemy_SprDataOffset[objoff];

  const bool is_defeated = actor_state_is_defeated(objoff);

  // Bowser can turn upside down in World 8-4
  const bool flip_vert = is_defeated;

  const bool flip_horz = (Actors[objoff].Enemy_MovingDir & DIR_LEFT) != 0;

  u8 tableoff;

  // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
  rEF = (bowser_gfx_flag == 1) ? 0x16 : 0x17;

  if (bowser_gfx_flag == 1) {
    tableoff = TOFF_BOWSER_FRONT_1;
    if ((BowserBodyControls & 0x80) != 0) {
      // Close Bowser's mouth
      tableoff = TOFF_BOWSER_FRONT_2;
    }
  } else {
    tableoff = TOFF_BOWSER_REAR_1;
    if ((BowserBodyControls & 1) != 0) {
      // Make Bowser's feet stomp
      tableoff = TOFF_BOWSER_REAR_2;
    }

    if (flip_vert) {
      ypos -= 0x10;
    }
  }

  draw_enemy_object_2x3(tableoff, sproff, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz);

  SprObjectOffscrChk(objoff);
}


// SMB:eb64
// SM2MAIN:b83f
// Signature: [r08] -> []
void SprObjectOffscrChk(const u8 objoff) {
  const u8 original_bits = Enemy_OffscreenBits;

  if ((original_bits & 4) != 0) {
    // Inlined: MoveESprColOffscreen
    const u8 offset = SPRITE_calculate_wrap(Enemy_SprDataOffset[objoff], 1);
    SPRITE_Y(offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 2) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 4) = SPRITE_Y_OFFSCREEN;
  }

  if ((original_bits & 8) != 0) {
    // Inlined: MoveESprColOffscreen
    const u8 offset = Enemy_SprDataOffset[objoff];
    SPRITE_Y(offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 2) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 4) = SPRITE_Y_OFFSCREEN;
  }

  if ((original_bits & 0x20) != 0) {
    // Inlined: MoveESprRowOffscreen
    const u8 offset = SPRITE_calculate_wrap(Enemy_SprDataOffset[objoff], 4);
    SPRITE_Y(offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 1) = SPRITE_Y_OFFSCREEN;
  }

  if ((original_bits & 0x40) != 0) {
    // Inlined: MoveESprRowOffscreen
    const u8 offset = SPRITE_calculate_wrap(Enemy_SprDataOffset[objoff], 2);
    SPRITE_Y(offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 1) = SPRITE_Y_OFFSCREEN;
  }

  if ((original_bits & 0x80) != 0) {
    // Inlined: MoveESprRowOffscreen
    const u8 offset = Enemy_SprDataOffset[objoff];
    SPRITE_Y(offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(offset, 1) = SPRITE_Y_OFFSCREEN;

    if (!actor_is(objoff, A_PODOBOO) && ((Actors[objoff].Enemy_Y >> 8) == 2)) {
      EraseEnemyObject(objoff);
    }
  }
}


// SMB:ebd1
// SM2MAIN:b8ac
// Signature: [X] -> []
void DrawBlock(const u8 objoff) {
  const u8 sproff = Block_SprDataOffset[objoff];

  {
    // Inlined: DrawOneSpriteRow

    const u8 left_tileidx_1  = STILE_BRICK_T;
    const u8 right_tileidx_1 = STILE_BRICK_T;
    const u8 left_tileidx_2  = STILE_BRICK;
    const u8 right_tileidx_2 = STILE_BRICK;

    const u8 xpos = Block_Rel_XPos;
    const u8 ypos = Block_Rel_YPos;
    const u8 attrs = 3;
    const bool flip_horz = false;

    draw_sprite_row(0, sproff, left_tileidx_1, right_tileidx_1, xpos, ypos, attrs, flip_horz);
    draw_sprite_row(1, sproff, left_tileidx_2, right_tileidx_2, xpos, ypos, attrs, flip_horz);
  }

  if (AreaType != AREA_GROUND) {
    SPRITE_TILE(sproff, 0) = STILE_BRICK;
    SPRITE_TILE(sproff, 1) = STILE_BRICK;
  }
  if (Block_Metatile[objoff] == MT_BLOCK_EMPTY) {
    // Inlined: DumpFourSpr
    // NES note: If the offset is 255, this wraparounds the sprite page
    // because it's incremented before passing to DumpFourSpr.
    // This port assumes it can't happen.
    expect(sproff != 255);
    SPRITE_TILE(sproff, 0) = STILE_BLOCK_EMPTY;
    SPRITE_TILE(sproff, 1) = STILE_BLOCK_EMPTY;
    SPRITE_TILE(sproff, 2) = STILE_BLOCK_EMPTY;
    SPRITE_TILE(sproff, 3) = STILE_BLOCK_EMPTY;


    const u8 bVar4 = (AreaType != AREA_GROUND) ? 1 : 3;
    SPRITE_ATTR(sproff, 0) = bVar4;
    SPRITE_ATTR(sproff, 1) = bVar4 | 0x40;
    SPRITE_ATTR(sproff, 2) = bVar4 | 0x80;
    SPRITE_ATTR(sproff, 3) = bVar4 | 0xc0;
  }

  if ((Block_OffscreenBits & 4) != 0) {
    SPRITE_Y(sproff, 1) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(sproff, 3) = SPRITE_Y_OFFSCREEN;
  }

  // Inlined: ChkLeftCo
  if ((Block_OffscreenBits & 8) != 0) {
    SPRITE_Y(sproff, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(sproff, 2) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:ec53
// SM2MAIN:b92e
// Signature: [X] -> []
void DrawBrickChunks(const u8 objoff) {
  // NES note: There's leftover code to draw a ball instead of a brick chunk.
  // This doesn't seem to get used in practice.

  const bool draw_brick_chunk = GameEngineSubroutine != GR_UNK_5;

  const u8 tilepalette = draw_brick_chunk ? 3 : 2;
  const u8 tileidx     = draw_brick_chunk ? STILE_BRICK_CHUNK : STILE_BALL;

  const u8 off = Block_SprDataOffset[objoff];

  // NES note: If the sprite offset is 254 or 255, this wraparounds the sprite page
  // because it's incremented before passing to DumpFourSpr.
  // This port assumes it can't happen.
  expect(off <= 253);

  // Set tile indices for all 4 sprites
  // Inlined: DumpFourSpr
  SPRITE_TILE(off, 0) = tileidx;
  SPRITE_TILE(off, 1) = tileidx;
  SPRITE_TILE(off, 2) = tileidx;
  SPRITE_TILE(off, 3) = tileidx;

  // Set attributes for all 4 sprites
  // Cycle through flipping them vertically and horizontally based on the frame counter
  // None -> Horz -> Vert -> Vert+Horz -> None -> ...
  const u8 tileflipattr = (FrameCounter & 0xc) << 4;
  const u8 attr = tileflipattr | tilepalette;
  // Inlined: DumpFourSpr
  SPRITE_ATTR(off, 0) = attr;
  SPRITE_ATTR(off, 1) = attr;
  SPRITE_ATTR(off, 2) = attr;
  SPRITE_ATTR(off, 3) = attr;

  // Set Y for sprites +0, +1

  // Inlined: DumpTwoSpr
  SPRITE_Y(off, 0) = Block_Rel_YPos;
  SPRITE_Y(off, 1) = Block_Rel_YPos;

  const u8 x1 = Block_Rel_XPos;
  const u8 x2 = Block_Rel_XPos_2;

  const u8 b = Block_Orig_XPos[objoff] - (ScreenLeft & 0xff);

  // Set X for all 4 sprites
  SPRITE_X(off, 0) = x1;
  SPRITE_X(off, 1) = 6 + 2*b - x1;
  SPRITE_X(off, 2) = x2;
  SPRITE_X(off, 3) = 6 + 2*b - x2;

  // NES note: The carry additions here are probably an oversight in the original
  // It's separated out here in case a feature-enhacing port wants to remove it
  SPRITE_X(off, 1) += (b >= x1) + (2*b - x1 + (b >= x1) >= 0x100);
  SPRITE_X(off, 3) += (b >= x2) + (2*b - x2 + (b >= x2) >= 0x100);

  // Set Y for sprites +2, +3
  SPRITE_Y(off, 2) = Block_Rel_YPos_2;
  SPRITE_Y(off, 3) = Block_Rel_YPos_2;

  // Inlined: ChkLeftCo
  if ((Block_OffscreenBits & 8) != 0) {
    SPRITE_Y(off, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 2) = SPRITE_Y_OFFSCREEN;
  }

  if ((Block_OffscreenBits & 0x80) != 0) {
    // Inlined: DumpTwoSpr
    SPRITE_Y(off, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 1) = SPRITE_Y_OFFSCREEN;
  }

  if (((i8)b < 0) && (SPRITE_X(off, 1) <= SPRITE_X(off, 0))) {
    // Sprites +1 and +3 are offscreen
    SPRITE_Y(off, 1) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 3) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:ecde
// SM2MAIN:b9b9
// Signature: [X] -> []
void DrawFireball(const u8 objoff) {
  const u8 bVar1 = Fireballs[objoff].FBall_SprDataOffset;
  SPRITE_Y(bVar1, 0) = Fireball_Rel_YPos;
  SPRITE_X(bVar1, 0) = Fireball_Rel_XPos;
  DrawFirebar(bVar1);
}


// SMB:eced
// SM2MAIN:b9c8
// Signature: [Y] -> []
void DrawFirebar(const u8 param_1) {
  static const u8 tiles[2] = { STILE_FIREBALL_0, STILE_FIREBALL_1 };

  const u8 idx = (FrameCounter >> 2) & 1;

  SPRITE_TILE(param_1, 0) = tiles[idx];
  SPRITE_ATTR(param_1, 0) = (((FrameCounter >> 3) & 1) != 0) ? 0xc2 : 2;
}


// SMB:ed09
// SM2MAIN:b9e4
// Signature: [X] -> []
void DrawExplosion_Fireball(const u8 objoff) {
  u8 bVar1 = Fireballs[objoff].Fireball_State;
  Fireballs[objoff].Fireball_State += 1;
  bVar1 = (bVar1 >> 1) & 7;
  if (bVar1 < 3) {
    DrawExplosion_Fireworks(bVar1, Alt_SprDataOffset[objoff]);
  } else {
    Fireballs[objoff].Fireball_State = 0;
  }
}


// SMB:ed17
// SM2MAIN:b9f2
// Signature: [A, Y] -> []
void DrawExplosion_Fireworks(const u8 param_1, const u8 param_2) {
  // NES note: If the offset is 255, this wraparounds the sprite page
  // because it's incremented before passing to DumpFourSpr.
  // This port assumes it can't happen.
  expect(param_2 != 255);

  expect(param_1 < 3);

  static const u8 tiles[3] = { STILE_EXPLOSION_0, STILE_EXPLOSION_1, STILE_EXPLOSION_2 };

  // Inlined: DumpFourSpr
  SPRITE_TILE(param_2, 0) = tiles[param_1];
  SPRITE_TILE(param_2, 1) = tiles[param_1];
  SPRITE_TILE(param_2, 2) = tiles[param_1];
  SPRITE_TILE(param_2, 3) = tiles[param_1];

  SPRITE_Y(param_2, 0) = Fireball_Rel_YPos - 4;
  SPRITE_Y(param_2, 2) = Fireball_Rel_YPos - 4;
  SPRITE_Y(param_2, 1) = Fireball_Rel_YPos + 4;
  SPRITE_Y(param_2, 3) = Fireball_Rel_YPos + 4;

  SPRITE_X(param_2, 0) = Fireball_Rel_XPos - 4;
  SPRITE_X(param_2, 1) = Fireball_Rel_XPos - 4;
  SPRITE_X(param_2, 2) = Fireball_Rel_XPos + 4;
  SPRITE_X(param_2, 3) = Fireball_Rel_XPos + 4;

  SPRITE_ATTR(param_2, 0) = 2;
  SPRITE_ATTR(param_2, 1) = 0x82;
  SPRITE_ATTR(param_2, 2) = 0x42;
  SPRITE_ATTR(param_2, 3) = 0xc2;
}


// SMB:ed66
// SM2MAIN:ba41
// Signature: [X] -> []
void DrawSmallPlatform(const u8 objoff) {
  const u8 bVar2 = Enemy_SprDataOffset[objoff];

  // NES note: If the offset is 254 or 255, this wraparounds the sprite page
  // because it's incremented before passing to DumpSixSpr.
  // This port assumes it can't happen.
  expect(bVar2 <= 253);

  // Inlined: DumpSixSpr
  for (int i = 0; i < 6; i++) {
    SPRITE_TILE(bVar2, i) = STILE_PLATFORM;
    SPRITE_ATTR(bVar2, i) = 2;
  }

  u8 bVar1 = Enemy_Rel_XPos;
  SPRITE_X(bVar2, 0) = Enemy_Rel_XPos;
  SPRITE_X(bVar2, 3) = bVar1;
  SPRITE_X(bVar2, 1) = bVar1 + 8;
  SPRITE_X(bVar2, 4) = bVar1 + 8;
  SPRITE_X(bVar2, 2) = bVar1 + 0x10;
  SPRITE_X(bVar2, 5) = bVar1 + 0x10;
  u8 bStack0000 = (Actors[objoff].Enemy_Y & 0xff);
  bVar1 = bStack0000;
  if (bStack0000 < 0x20) {
    bVar1 = SPRITE_Y_OFFSCREEN;
  }

  // Inlined: DumpThreeSpr
  SPRITE_Y(bVar2, 0) = bVar1;
  SPRITE_Y(bVar2, 1) = bVar1;
  SPRITE_Y(bVar2, 2) = bVar1;

  bStack0000 += 0x80;
  if (bStack0000 < 0x20) {
    bStack0000 = SPRITE_Y_OFFSCREEN;
  }
  SPRITE_Y(bVar2, 3) = bStack0000;
  SPRITE_Y(bVar2, 4) = bStack0000;
  SPRITE_Y(bVar2, 5) = bStack0000;
  bVar1 = Enemy_OffscreenBits;
  if ((Enemy_OffscreenBits & 8) != 0) {
    SPRITE_Y(bVar2, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(bVar2, 3) = SPRITE_Y_OFFSCREEN;
  }
  if ((bVar1 & 4) != 0) {
    SPRITE_Y(bVar2, 1) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(bVar2, 4) = SPRITE_Y_OFFSCREEN;
  }
  if ((bVar1 & 2) != 0) {
    SPRITE_Y(bVar2, 2) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(bVar2, 5) = SPRITE_Y_OFFSCREEN;
  }
}


// SMB:ede1
// SM2MAIN:babc
// Signature: [X] -> []
void DrawBubble(const u8 objoff) {
  u8 bVar1;

  if ((Player_Y >= 0x100 && Player_Y < 0x200) && ((Bubble_OffscreenBits & 8) == 0)) {
    bVar1 = Bubbles[objoff].Bubble_SprDataOffset;
    SPRITE_X(bVar1, 0) = Bubble_Rel_XPos;
    SPRITE_Y(bVar1, 0) = Bubble_Rel_YPos;
    SPRITE_TILE(bVar1, 0) = STILE_BUBBLE;
    SPRITE_ATTR(bVar1, 0) = 2;
  }
}


static inline void draw_player(const u8 frame, const u8 sproff, const u8 xpos, const u8 ypos, const u8 dir, const u8 attrs, const u8 num_rows) {
  // Inlined: DrawPlayerLoop

  // From PlayerGraphicsTable
  static const u8 tiles[_PLAYERFRAME_NUM][8] = {
    { STILE_PLAYER__0x00, STILE_PLAYER__0x01, STILE_PLAYER__0x02, STILE_PLAYER__0x03, STILE_PLAYER__0x04, STILE_PLAYER__0x05, STILE_PLAYER__0x06, STILE_PLAYER__0x07 },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x0a, STILE_PLAYER__0x0b, STILE_PLAYER__0x0c, STILE_PLAYER__0x0d, STILE_PLAYER__0x0e, STILE_PLAYER__0x0f },
    { STILE_PLAYER__0x10, STILE_PLAYER__0x11, STILE_PLAYER__0x12, STILE_PLAYER__0x13, STILE_PLAYER__0x14, STILE_PLAYER__0x15, STILE_PLAYER__0x16, STILE_PLAYER__0x17 },
    { STILE_PLAYER__0x18, STILE_PLAYER__0x19, STILE_PLAYER__0x1a, STILE_PLAYER__0x1b, STILE_PLAYER__0x1c, STILE_PLAYER__0x1d, STILE_PLAYER__0x1e, STILE_PLAYER__0x1f },
    { STILE_PLAYER__0x20, STILE_PLAYER__0x21, STILE_PLAYER__0x22, STILE_PLAYER__0x23, STILE_PLAYER__0x24, STILE_PLAYER__0x25, STILE_PLAYER__0x26, STILE_PLAYER__0x27 },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x28, STILE_PLAYER__0x29, STILE_PLAYER__0x2a, STILE_PLAYER__0x2b, STILE_PLAYER__0x2c, STILE_PLAYER__0x2d },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x0a, STILE_PLAYER__0x0b, STILE_PLAYER__0x0c, STILE_PLAYER__0x30, STILE_PLAYER__0x2c, STILE_PLAYER__0x2d },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x0a, STILE_PLAYER__0x0b, STILE_PLAYER__0x2e, STILE_PLAYER__0x2f, STILE_PLAYER__0x2c, STILE_PLAYER__0x2d },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x28, STILE_PLAYER__0x29, STILE_PLAYER__0x2a, STILE_PLAYER__0x2b, STILE_PLAYER__0x5c, STILE_PLAYER__0x5d },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x0a, STILE_PLAYER__0x0b, STILE_PLAYER__0x0c, STILE_PLAYER__0x0d, STILE_PLAYER__0x5e, STILE_PLAYER__0x5f },
    { STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x58, STILE_PLAYER__0x59, STILE_PLAYER__0x5a, STILE_PLAYER__0x5a },
    { STILE_PLAYER__0x08, STILE_PLAYER__0x09, STILE_PLAYER__0x28, STILE_PLAYER__0x29, STILE_PLAYER__0x2a, STILE_PLAYER__0x2b, STILE_PLAYER__0x0e, STILE_PLAYER__0x0f },

    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x33, STILE_PLAYER__0x34, STILE_PLAYER__0x35 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x36, STILE_PLAYER__0x37, STILE_PLAYER__0x38, STILE_PLAYER__0x39 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x3a, STILE_PLAYER__0x37, STILE_PLAYER__0x3b, STILE_PLAYER__0x3c },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x3d, STILE_PLAYER__0x3e, STILE_PLAYER__0x3f, STILE_PLAYER__0x40 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x41, STILE_PLAYER__0x42, STILE_PLAYER__0x43 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x33, STILE_PLAYER__0x44, STILE_PLAYER__0x45 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x33, STILE_PLAYER__0x44, STILE_PLAYER__0x47 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x33, STILE_PLAYER__0x48, STILE_PLAYER__0x49 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x32, STILE_PLAYER__0x33, STILE_PLAYER__0x90, STILE_PLAYER__0x91 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x3a, STILE_PLAYER__0x37, STILE_PLAYER__0x92, STILE_PLAYER__0x93 },
    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x9e, STILE_PLAYER__0x9e, STILE_PLAYER__0x9f, STILE_PLAYER__0x9f },

    { STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x3a, STILE_PLAYER__0x37, STILE_PLAYER__0x4f, STILE_PLAYER__0x4f },
    { STILE_BLANK,        STILE_BLANK,        STILE_PLAYER__0x00, STILE_PLAYER__0x01, STILE_PLAYER__0x4c, STILE_PLAYER__0x4d, STILE_PLAYER__0x4e, STILE_PLAYER__0x4e },
    { STILE_PLAYER__0x00, STILE_PLAYER__0x01, STILE_PLAYER__0x4c, STILE_PLAYER__0x4d, STILE_PLAYER__0x4a, STILE_PLAYER__0x4a, STILE_PLAYER__0x4b, STILE_PLAYER__0x4b },
  };

  const bool flip_horz = (dir & DIR_LEFT) != 0;

  for (int i = 0; i < num_rows; i++) {
    const u8 left_tileidx  = tiles[frame][i*2 + 0];
    const u8 right_tileidx = tiles[frame][i*2 + 1];

    draw_sprite_row(i, sproff, left_tileidx, right_tileidx, xpos, ypos, attrs, flip_horz);
  }
}


static inline void player_gfx_processing(const u8 frame) {
  const u8 sproff = Player_SprDataOffset;
  const u8 xpos = Player_Rel_XPos;
  const u8 ypos = Player_Rel_YPos;
  const u8 dir = PlayerFacingDir;
  const u8 attrs = Player_SprAttrib;
  const u8 num_rows = 4;

  Player_Pos_ForScroll = xpos;

  draw_player(frame, sproff, xpos, ypos, dir, attrs, num_rows);

  // Inlined: ChkForPlayerAttrib
  {
    bool row2_symmetric = false;
    bool row3_symmetric = false;

    if (GameEngineSubroutine == GR_UNK_11) {
      row2_symmetric = true;
      row3_symmetric = true;
    } else if (frame == PLAYERFRAME_BIG_CROUCH || frame == PLAYERFRAME_SMALL_STAND || frame == PLAYERFRAME_GROW) {
      row2_symmetric = false;
      row3_symmetric = true;
    } else if (frame == PLAYERFRAME_BIG_STAND) {
      row2_symmetric = true;
      row3_symmetric = true;
    } else {
      row2_symmetric = false;
      row3_symmetric = false;
    }

    if (row2_symmetric) {
      SPRITE_ATTR(sproff, 4) &= INVBITS_u8(SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 5) &= INVBITS_u8(SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 5) |= SPRATTR_FLIPHORZ;
    }

    if (row3_symmetric) {
      SPRITE_ATTR(sproff, 6) &= INVBITS_u8(SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 7) &= INVBITS_u8(SPRATTR_FLIPVERT | SPRATTR_FLIPHORZ);
      SPRITE_ATTR(sproff, 7) |= SPRATTR_FLIPHORZ;
    }
  }

  if (FireballThrowingTimer > PlayerAnimTimer) {
    FireballThrowingTimer = PlayerAnimTimer;

    const u8 frame = PLAYERFRAME_BIG_FIREBALL_THROW;
    const u8 num_rows = (Player_X_Speed == 0 && Left_Right_Buttons == 0) ? 4 : 3;

    draw_player(frame, sproff, xpos, ypos, dir, attrs, num_rows);
  } else {
    FireballThrowingTimer = 0;
  }

  const u8 sprite_offset = Player_SprDataOffset;

  if (Player_OffscreenBits & 0x80) {
    // First row is off the screen
    // Inlined: DumpTwoSpr
    SPRITE_Y(sprite_offset, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(sprite_offset, 1) = SPRITE_Y_OFFSCREEN;
  }

  if (Player_OffscreenBits & 0x40) {
    // Second row is off the screen
    // Inlined: DumpTwoSpr
    const u8 off = SPRITE_calculate_wrap(sprite_offset, 2);
    SPRITE_Y(off, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 1) = SPRITE_Y_OFFSCREEN;
  }

  if (Player_OffscreenBits & 0x20) {
    // Third row is off the screen
    // Inlined: DumpTwoSpr
    const u8 off = SPRITE_calculate_wrap(sprite_offset, 4);
    SPRITE_Y(off, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 1) = SPRITE_Y_OFFSCREEN;
  }

  if (Player_OffscreenBits & 0x10) {
    // Fourth row is off the screen
    // Inlined: DumpTwoSpr
    const u8 off = SPRITE_calculate_wrap(sprite_offset, 6);
    SPRITE_Y(off, 0) = SPRITE_Y_OFFSCREEN;
    SPRITE_Y(off, 1) = SPRITE_Y_OFFSCREEN;
  }
}


static inline u8 handle_change_size(void) {
  if ((FrameCounter & 3) == 0) {
    PlayerAnimCtrl += 1;
    if (PlayerAnimCtrl >= 10) {
      PlayerAnimCtrl = 0;
      PlayerChangeSizeFlag = false;
    }
  }

  // Growing animation
  static const u8 frames_up[10] = {
    PLAYERFRAME_SMALL_STAND,
    PLAYERFRAME_GROW,
    PLAYERFRAME_SMALL_STAND,
    PLAYERFRAME_GROW,
    PLAYERFRAME_SMALL_STAND,
    PLAYERFRAME_GROW,
    PLAYERFRAME_BIG_STAND,
    PLAYERFRAME_SMALL_STAND,
    PLAYERFRAME_GROW,
    PLAYERFRAME_BIG_STAND,
  };

  // Shrinking animation
  static const u8 frames_down[10] = {
    PLAYERFRAME_SMALL_SWIM_0,
    PLAYERFRAME_BIG_SWIM_0,
    PLAYERFRAME_SMALL_SWIM_0,
    PLAYERFRAME_BIG_SWIM_0,
    PLAYERFRAME_SMALL_SWIM_0,
    PLAYERFRAME_BIG_SWIM_0,
    PLAYERFRAME_SMALL_SWIM_0,
    PLAYERFRAME_BIG_SWIM_0,
    PLAYERFRAME_SMALL_SWIM_0,
    PLAYERFRAME_BIG_SWIM_0
  };

  expect(PlayerAnimCtrl < 10);

  if (PlayerSize != 0) {
    return frames_down[PlayerAnimCtrl];
  } else {
    return frames_up[PlayerAnimCtrl];
  }
}


static inline u8 process_player_action(void) {
  u8 play_frames = 0;
  u8 idx = 0;

  const bool big = PlayerSize == 0;

  expect(Player_State <= PLAYERSTATE_UNK_3);

  if (Player_State == PLAYERSTATE_UNK_3) {
    if (Player_Y_Speed != 0) {
      play_frames = 2;
    } else {
      PlayerAnimCtrl = 0;
    }
    idx = big ? PLAYERFRAME_BIG_CLIMB_0
              : PLAYERFRAME_SMALL_CLIMB_0;
  } else if (Player_State == PLAYERSTATE_UNK_2) {
    idx = big ? PLAYERFRAME_BIG_WALK_0
              : PLAYERFRAME_SMALL_WALK_0;
  } else if (Player_State == PLAYERSTATE_UNK_1) {
    if (SwimmingFlag) {
      if (JumpSwimTimer != 0 || PlayerAnimCtrl != 0 || (A_B_Buttons & BUTTON_A)) {
        play_frames = 3;
      }
      idx = big ? PLAYERFRAME_BIG_SWIM_0
                : PLAYERFRAME_SMALL_SWIM_0;
    } else if (CrouchingFlag) {
      PlayerAnimCtrl = 0;
      // NES note: The small "dead" variant shouldn't happen normally
      idx = big ? PLAYERFRAME_BIG_CROUCH
                : PLAYERFRAME_DEAD;
    } else {
      PlayerAnimCtrl = 0;
      idx = big ? PLAYERFRAME_BIG_JUMP
                : PLAYERFRAME_SMALL_JUMP;
    }
  } else {
    if (!CrouchingFlag) {
      if (Player_X_Speed != 0 || Left_Right_Buttons != 0) {
        if (Player_XSpeedAbsolute < 9 || (Player_MovingDir & PlayerFacingDir) != 0) {
          play_frames = 3;
          idx = big ? PLAYERFRAME_BIG_WALK_0
                    : PLAYERFRAME_SMALL_WALK_0;
        } else {
#ifdef SMB2J_MODE
          expect(is_gameroutine_valid(GameEngineSubroutine));
          // GameEngineSubroutine < 9
          // TODO: is this the right way to express "< 9"?
          switch (GameEngineSubroutine) {
            case GR_UNK_9:
            case GR_UNK_10:
            case GR_UNK_11:
            case GR_UNK_12:
              break;

            default:
              NoiseSoundQueue = SOUND_NOISE_SKID;
              break;
          }
#endif
          PlayerAnimCtrl = 0;
          idx = big ? PLAYERFRAME_BIG_SKID
                    : PLAYERFRAME_SMALL_SKID;
        }
      } else {
        PlayerAnimCtrl = 0;
        idx = big ? PLAYERFRAME_BIG_STAND
                  : PLAYERFRAME_SMALL_STAND;
      }
    } else {
      PlayerAnimCtrl = 0;
      // NES note: The small "dead" variant shouldn't happen normally
      idx = big ? PLAYERFRAME_BIG_CROUCH
                : PLAYERFRAME_DEAD;
    }
  }

  u8 res = PlayerAnimCtrl + idx;

  // NES note: the < 0x20 check is here because the original (from GetOffsetFromAnimCtrl) has a likely unencounterable carry bug where it adds 1 if bit 0x20 (bit 5) is set.
  expect(PlayerAnimCtrl < 0x20);
  expect(res < _PLAYERFRAME_NUM);

  if (play_frames != 0) {
    if (PlayerAnimTimer == 0) {
      PlayerAnimTimer = PlayerAnimTimerSet;
      PlayerAnimCtrl += 1;
      if (PlayerAnimCtrl >= play_frames) {
        PlayerAnimCtrl = 0;
      }
    }
  }

  return res;
}


// SMB:eee9
// SM2MAIN:bbc4
// Signature: [] -> []
void PlayerGfxHandler(void) {
  if (InjuryTimer != 0 && (FrameCounter & 1) != 0) {
    return;
  }

  if (GameEngineSubroutine == GR_UNK_11) {
    player_gfx_processing(PLAYERFRAME_DEAD);
    return;
  }

  if (PlayerChangeSizeFlag) {
    player_gfx_processing(handle_change_size());
    return;
  }

  player_gfx_processing(process_player_action());

  if (!SwimmingFlag) {
    return;
  }

  if (Player_State == PLAYERSTATE_UNK_0) {
    return;
  }

  if ((FrameCounter & 4) == 0) {
    u8 abVar2 = Player_SprDataOffset;
    if ((PlayerFacingDir & DIR_RIGHT) == 0) {
      abVar2 += 4;
    }

    if (PlayerSize != 0) {
      if (SPRITE_TILE(abVar2, 6) != STILE_PLAYER__0x48) {
        SPRITE_TILE(abVar2, 6) = STILE_PLAYER__0x46;
      }
    } else {
      SPRITE_TILE(abVar2, 6) = STILE_PLAYER__0x31;
    }
  }
}


// SMB:efa4
// SM2MAIN:bc7f
// Signature: [] -> []
void DrawPlayer_Intermediate(void) {
  // Draw the player on the intermediate screen

  const u8 ypos = 0x58;
  const u8 dir = DIR_RIGHT;
  const u8 attrs = 0;
  const u8 xpos = 0x60;
  const u8 num_rows = 4;

  draw_player(PLAYERFRAME_SMALL_STAND, 4, xpos, ypos, dir, attrs, num_rows);

  SPRITE_ATTR(0, 8) = SPRITE_ATTR(0, 9) | SPRATTR_FLIPHORZ;
}


// SMB:f12a
// SM2MAIN:be0f
// Signature: [] -> []
void RelativePlayerPosition(void) {
  // Inlined: GetObjRelativePosition
  Player_Rel_YPos = (Player_Y & 0xff);
  Player_Rel_XPos = (Player_X & 0xff) - (ScreenLeft & 0xff);

  // Note: Register Y is set to 0. Some callers assume this.
}


// SMB:f131
// SM2MAIN:be16
// Signature: [X] -> []
void RelativeBubblePosition(const u8 objoff) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Bubble_Rel_YPos = (Bubbles[objoff].Bubble_Y & 0xff);
  Bubble_Rel_XPos = (Bubbles[objoff].Bubble_X & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f13b
// SM2MAIN:be20
// Signature: [X] -> []
void RelativeFireballPosition(const u8 objoff) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Fireball_Rel_YPos = (Fireballs[objoff].Fireball_Y & 0xff);
  Fireball_Rel_XPos = (Fireballs[objoff].Fireball_X & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f148
// SM2MAIN:be2d
// Signature: [X] -> []
void RelativeMiscPosition(const u8 objoff) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Misc_Rel_YPos = (Miscs[objoff].Misc_Y & 0xff);
  Misc_Rel_XPos = (Miscs[objoff].Misc_X & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f152
// SM2MAIN:be37
// Signature: [X] -> []
void RelativeEnemyPosition(const u8 param_1) {
  // Inlined: GetObjRelativePosition
  Enemy_Rel_YPos = (Actors[param_1].Enemy_Y & 0xff);
  Enemy_Rel_XPos = (Actors[param_1].Enemy_X & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f159
// SM2MAIN:be3e
// Signature: [X] -> []
void RelativeBlockPosition(const u8 objoff) {
  // Inlined: GetObjRelativePosition
  Block_Rel_YPos   = (Blocks[objoff].Block_Y & 0xff);
  Block_Rel_XPos   = (Blocks[objoff].Block_X & 0xff) - (ScreenLeft & 0xff);
  Block_Rel_YPos_2 = (Blocks[objoff + 2].Block_Y & 0xff);
  Block_Rel_XPos_2 = (Blocks[objoff + 2].Block_X & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f180
// SM2MAIN:be65
// Signature: [] -> []
void GetPlayerOffscreenBits(void) {
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Player_X);
  const u8 ybits = GetYOffscreenBits(Player_Y);
  Player_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f187
// SM2MAIN:be6c
// Signature: [X] -> []
void GetFireballOffscreenBits(const u8 param_1) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Fireballs[param_1].Fireball_X);
  const u8 ybits = GetYOffscreenBits(Fireballs[param_1].Fireball_Y);
  FBall_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f191
// SM2MAIN:be76
// Signature: [X] -> []
void GetBubbleOffscreenBits(const u8 objoff) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Bubbles[objoff].Bubble_X);
  const u8 ybits = GetYOffscreenBits(Bubbles[objoff].Bubble_Y);
  Bubble_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f19b
// SM2MAIN:be80
// Signature: [X] -> []
void GetMiscOffscreenBits(const u8 param_1) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Miscs[param_1].Misc_X);
  const u8 ybits = GetYOffscreenBits(Miscs[param_1].Misc_Y);
  Misc_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f1af
// SM2MAIN:be94
// Signature: [X] -> []
void GetEnemyOffscreenBits(const u8 param_1) {
  // NES note: GetEnemyOffscreenBits sets Y=1. Used by InitPlatformFall.
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Actors[param_1].Enemy_X);
  const u8 ybits = GetYOffscreenBits(Actors[param_1].Enemy_Y);
  Enemy_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f1b6
// SM2MAIN:be9b
// Signature: [X] -> []
void GetBlockOffscreenBits(const u8 param_1) {
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Blocks[param_1].Block_X);
  const u8 ybits = GetYOffscreenBits(Blocks[param_1].Block_Y);
  Block_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f1f6
// SM2MAIN:bedb
u8 GetXOffscreenBits(const u16 xpos) {
  // Original signature: [X] -> [A]
  // This is very very simplified!

  const i16 sl = (i16)ScreenLeft;
  const i16 sr = (i16)ScreenRight;
  const i16 x = (i16)xpos;

  const i16 diff_r = sr - x;
  const i16 diff_l = sl - x;

  // i is a relative shift
  i8 i;
  i = 0;

  if (diff_r < 0) {
    i = 8;
  } else if (diff_r < 64) {
    i = (64-1 - diff_r) / 8;
  } else if (diff_l >= 64) {
    i = -8;
  } else if (diff_l >= 0) {
    i = -diff_l/8 - 1;
  }


  // i = 0:
  // 11111111 00000000 11111111
  //          --------
  // Completely in screen

  // i = 1:
  // 11111111 00000000 11111111
  //           ------- -
  // In the right margin of the screen

  // i = 8:
  // 11111111 00000000 11111111
  //                   --------
  // Completely to the right of the screen

  // i = -1:
  // 11111111 00000000 11111111
  //        - -------
  // In the left margin of the screen

  // i = -8:
  // 11111111 00000000 11111111
  // --------
  // Completely to the left of the screen

  const u32 bits = 0xff00ff;

  return (bits >> (-i + 8)) & 0xff;
}


// SMB:f239
// SM2MAIN:bf1e
u8 GetYOffscreenBits(const u16 ypos) {
  // Original signature: [X] -> [A]
  // This is very very simplified!

  const i16 y = (i16)ypos;

  // Note: The original SMB2J would check the top of the screen first, then the bottom.
  // The outcome is exactly the same.

  const i16 diff_b = 256 + 255 - y;
  const i16 diff_t = 256 - y;

  i8 i = 0;

  if (diff_b < 0) {
    i = 32/8;
  } else if (diff_b < 32) {
    i = 1 + (32-1 - diff_b)/8;
  } else if (diff_t >= 32) {
    i = -32/8;
  } else if (diff_t >= 0) {
    i = -diff_t/8;
  }


  // i = 0:
  // 1111 0000 1111
  //      ----
  // Completely in screen

  // i = 1:
  // 1111 0000 1111
  //       --- -
  // In the bottom margin of the screen

  // i = 4:
  // 1111 0000 1111
  //           ----
  // Completely below the screen

  // i = -1:
  // 1111 0000 1111
  //    - ---
  // In the top margin of the screen

  // i = -4:
  // 1111 0000 1111
  // ----
  // Completely above the screen

  const u16 bits = 0xf0f;

  return (bits >> (-i + 4)) & 0x0f;
}
