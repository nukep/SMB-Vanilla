#include "common.h"
#include "base.h"
#include "consts.h"
#include "ctx.h"
#include "tiles.h"
#include "types.h"
#include "vars.h"
#include "util.h"
#include "vars_redefs.h"


// SMB:8000
// SM2MAIN:6000
// Signature: [] -> []
void Reset(void) {
  bool warmboot = WarmBootValidation == 0xa5;

  for (int i = 0; i < 6; i++) {
    if (ScoreDigits_Top[i] > 9) {
      warmboot = false;
      break;
    }
  }

  InitializeMemory_boot(warmboot);
  apu_dmc_raw(0);

  if (SMB2J_ONLY) {
    // On a hard reset, the World number is a value such as 0xFF
    // assuming a hard reset:
    u8 const last_worldnumber = 0xFF;

    WorldNumber = last_worldnumber;
    DiskIOTask = 0;

    FDSBIOS_IRQFlag = 0xc0;
  }

  WarmBootValidation = 0xa5;
  PseudoRandomBitReg[0] = 0xa5;

  apu_snd_chn(0xf);
  ppu_screen_off();

  MoveAllSpritesOffscreen();
  InitializeNameTables();
  DisableScreenFlag = true;

  // There was an infinite do-nothing loop here for the FDS.
  // At this point, the NMI would interrupt the loop each frame.
  // But as for the port, we just call the NMI ourselves.
}

static const u8 * vram_buffer(u8 addr_ctrl, u16 *length) {
  // The VRAM buffers are tightly coupled with the code, so those are hard-coded in here.

  // Unlike SMB1, SMB2J's address table is 16-bit words, not segmented in hi and lo portions
  // Also unlike SMB1, index 5 (the title screen) is from the ROM.

  if (SMB1_ONLY) {
    switch (addr_ctrl) {
    case ADDRCTRL_VRAM_BUFFER1:
      *length = 0x10000 - 0x301;
      return &VRAM_Buffer1[0];

    case ADDRCTRL_TITLESCREENGFXDATA:
      *length = SMB_STATE->opts.consts->Smb1TitleScreenGfxData.size;
      return SMB_STATE->opts.consts->Smb1TitleScreenGfxData.data;

    case ADDRCTRL_VRAM_BUFFER2:
    case ADDRCTRL_VRAM_BUFFER2_unused:
      *length = 0x10000 - 0x341;
      return &VRAM_Buffer2[0];

    default:
      {
        // Get the other ones from ROM

        const u8 hi = get_VRAM_AddrTable_High(addr_ctrl);
        const u8 lo = get_VRAM_AddrTable_Low(addr_ctrl);
        const u16 addr = (hi << 8) | lo;

        // TODO - get actual length of the arrays
        *length = 0x10000 - addr;

        return rom_ptr(addr, 0);
      }
    }
  } else {
    switch (addr_ctrl) {
    case ADDRCTRL_VRAM_BUFFER1:
      *length = 0x10000 - 0x301;
      return &VRAM_Buffer1[0];

    case ADDRCTRL_VRAM_BUFFER2:
    case ADDRCTRL_VRAM_BUFFER2_unused:
      *length = 0x10000 - 0x341;
      return &VRAM_Buffer2[0];

    default:
      {
        // Get the other ones from ROM
        const u8 hi = get_VRAM_AddrTable(addr_ctrl * 2 + 1);
        const u8 lo = get_VRAM_AddrTable(addr_ctrl * 2);
        const u16 addr = (hi << 8) | lo;

        // TODO - get actual length of the arrays
        *length = 0x10000 - addr;

        return rom_ptr(addr, FileListNumber);
      }
    }
  }
}

// SMB:8082
// SM2MAIN:60a0
// Signature: [] -> []
void NMI(void) {
  const bool turn_screen_on = !DisableScreenFlag;

  ppu_screen_off();

  u16 vram_length = 0;
  const u8 *buf = vram_buffer(VRAM_Buffer_AddrCtrl, &vram_length);
  update_screen(buf, vram_length);

  if (VRAM_Buffer_AddrCtrl != ADDRCTRL_VRAM_BUFFER2) {
    reset_and_init_vram1();
  } else {
    reset_and_init_vram2();
  }

  use_vram1();

  if (turn_screen_on) {
    ppu_screen_on();
  } else {
    ppu_screen_off();
  }

  // NES note: SMB2J patches the JSR instruction here when saving the princess
  if (AltSoundEngineLoaded) {
    AlternateSoundEngine();
  } else {
    SoundEngine();
  }

  apu_end_frame();
  ReadJoypads();
  PauseRoutine();
  UpdateTopScore();
  if ((GamePauseStatus & 1) == 0) {
    dectimers();
    FrameCounter += 1;
  }

  // Update PRNG (pseudo-random number generator)
  update_prng(&PseudoRandomBitReg[0]);

  if (SMB1_ONLY) {
    if (Sprite0HitDetectFlag) {
      // In the NES version, the game waits here until a Sprite 0 hit (the bottom of the status bar).
      if ((GamePauseStatus & 1) == 0) {
        MoveSpritesOffscreen();
        SpriteShuffler();
      }
      // In the NES version, the game waits here until Sprite 0 is no longer being hit.
      // In the NES version, the game wastes 101 CPU cycles here to get the PPU off the bottom of the status bar.
    }

    ppuscroll_xy(NameTableSelect * 256 + HorizontalScroll, VerticalScroll);
    // NES note: PPUCTRL was set here, so the increment mode would also normally be assigned.
    // But we can ignore it because no writes to PPUDATA occur for the rest of the NMI.
  } else {
    // NES note: This doesn't exist here in SMB2J.
    // This replaces the much more involved and complicated IRQ handler.
    if (IRQUpdateFlag != 0) {
      ppuscroll_xy(NameTableSelect * 256 + HorizontalScroll, VerticalScroll);
    } else {
      ppuscroll_xy(0, 0);
    }
  }

  if ((GamePauseStatus & 1) == 0) {
    if (SMB2J_ONLY) {
      if (IRQUpdateFlag != 0) {
        MoveSpritesOffscreen();
        SpriteShuffler();
      }
      if (WorldNumber > 8) {
        TerminateGame();
      }
    }
    OperModeExecutionTree();
  }

  // NES note: the original would enable NMI again (our port ignores this)
}



// From BoundingBoxCore
static const struct SMB_boundingbox BBOX_LOOKUP[] = {
  { 2, 8, 14, 32 },
  { 3, 20, 13, 32 },
  { 2, 20, 14, 32 },
  { 2, 9, 14, 21 },
  { 0, 0, 24, 6 },
  { 0, 0, 32, 13 },
  { 0, 0, 48, 13 },
  { 0, 0, 8, 8 },
  { 6, 4, 10, 8 },
  { 3, 14, 13, 20 },
  { 0, 2, 16, 21 },
  { 4, 4, 12, 28 },

  { 3, 14, 13, 22 },  // SMB2J only - modification of BBOX_LOOKUP[9]
};

static inline const struct SMB_boundingbox *bbox_lookup(u8 ctrl) {
  expect(ctrl < 12);
  if (ctrl == 9) {
    if (SMB2J_ONLY) {
      ctrl = 12;
    }
  }

  return &BBOX_LOOKUP[ctrl];
}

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
  const u16 x = Player.x;
  const u16 y = Player.y;

  expect(Player_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Player_Rel_YPos == (y & 0xff));

  // Inlined: BoundingBoxCore
  const u8 ctrl = Player.bbox_ctrl;

  const struct SMB_boundingbox *bbox_offset = bbox_lookup(ctrl);
  struct SMB_boundingbox *bbox = &Player.bbox;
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
    &Player.y, &Player.y_frac,
    &Player.y_speed, &Player.y_speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_enemy(struct SMB_actor *actor, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &actor->y, &actor->y_frac,
    &actor->y_speed, &actor->y_speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

static void imposegravity_misc(struct SMB_misc *misc, const bool do_subtract, const u8 add_by, const u8 sub_by, const i8 q) {
  add_gravity_helper(
    &misc->y, &misc->y_frac,
    &misc->y_speed, &misc->y_speed_frac,
    do_subtract, add_by, sub_by, q
  );
}

// Custom feature for this port :)
void set_world_and_level(u16 world, u8 level) {
  // This is a hack!
  struct SMB_area area;

  if (SMB2J_ONLY) {
    // TODO. More work is needed to make this work for SMB2J.
    return;
  }

  WorldNumber = world;
  LevelNumber = level;

  u8 off = 0;
  for (int i = 0; i < level; i++) {
    // skip "intermission" areas

    expect(load_area(&area, world, off));

    if (area.intermission) {
      off += 1;
    }

    off += 1;
  }
  AreaNumber = off;
}

// Sets all variables that would be in page $0000 and $0100 to 0.
static void clear_zero_one_pages(void) {
  FrameCounter = 0;
  A_B_Buttons = BUTTON_NONE;
  Up_Down_Buttons = BUTTON_NONE;
  Left_Right_Buttons = BUTTON_NONE;
  PreviousA_B_Buttons = BUTTON_NONE;
  GameEngineSubroutine = GR_INIT;

  Player.moving_dir = 0;
  Player.x_speed = 0;

  Player.x = 0;
  Player.y = 0;

  Player.state = PLAYERSTATE_ONGROUND;

  Player.y_speed = 0;

  Player.facing_dir = 0;

  for (int i = 0; i < 6; i++) {
    struct SMB_actor *actor = &Actors[i];

    actor->flag = 0;
    actor->kind = A_GREEN_KOOPA;
    actor->state = 0;
    actor->moving_dir = 0;

    // Note: reuses same memory as bloober_move_speed, cheepcheep_move_mflag, explosion_gfx_counter, firebar_spin_state_low, jumpspring_fixed_y, lakitu_move_speed, piranha_plant_y_speed, redptroopa_center_y, xmove_secondary_counter, yplatform_center_y
    actor->x_speed = 0;

    // Note: reuses same memory as bloober_move_counter, explosion_timer_counter, firebar_spin_state_high, lakitu_move_direction, piranha_plant_move_flag, xmove_primary_counter
    actor->y_speed = 0;

    actor->x = 0;
    actor->y = 0;

    actor->floateynum_control = 0;
    actor->floateynum_x = 0;
    actor->floateynum_y = 0;
    actor->shell_chain_counter = 0;
    actor->floateynum_timer = 0;

    actor->hammerbro_jump_timer = 0;
  }

  for (int i = 0; i < 2; i++) {
    Fireballs[i].state = 0;
    Fireballs[i].is_bounced = false;
    Fireballs[i].x_speed = 0;
    Fireballs[i].y_speed = 0;
    Fireballs[i].x = 0;
    Fireballs[i].y = 0;
  }

  for (int i = 0; i < 2; i++) {
    Blocks[i].state = BLOCK_STATE_NONE;
    Blocks[i].x_speed = 0;
    Blocks[i].y_speed = 0;
    Blocks[i].x = 0;
    Blocks[i].y = 0;

    Blocks[i].x_speed_2 = 0;
    Blocks[i].y_speed_2 = 0;
    Blocks[i].x_2 = 0;
    Blocks[i].y_2 = 0;
  }

  for (int i = 0; i < 9; i++) {
    Miscs[i].state = 0;
    Miscs[i].x_speed = 0;
    Miscs[i].y_speed = 0;
    Miscs[i].x = 0;
    Miscs[i].y = 0;
  }

  for (int i = 0; i < 3; i++) {
    Bubbles[i].x = 0;
    Bubbles[i].y = 0;
  }

  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as VictoryDestPageLoc, VictoryWalkControl
    Actors[i].firebar_spin_direction = 0;
    Actors[i].powerup_type = POWERUP_MUSHROOM;
  }

  MusicData = 0;

  ActiveArea = (struct SMB_area){0};

  rEF = 0;

  NoteLenLookupTblOfs = 0;
  Square1SoundBuffer = SOUND_SQ1_NONE;
  Square2SoundBuffer = SOUND_SQ2_NONE;
  NoiseSoundBuffer = SOUND_NOISE_NONE;
  AreaMusicBuffer = MUSIC_AREA_NONE;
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
  reset_and_init_vram1();
  reset_and_init_vram2();

  BowserBodyControls = 0;
  BowserFeetCounter = 0;
  BowserMovementSpeed = 0;
  BowserOrigXPos = 0;
  BowserFlameTimerCtrl = 0;
  BowserFront_Offset = 0;
  BridgeCollapseOffset = 0;
  BowserGfxFlag = 0;
  for (int i = 0; i < 6; i++) {
    Actors[i].firebar_spin_speed = 0;
  }
  VineFlagOffset = 0;
  VineHeight = 0;
  for (int i = 0; i < 2; i++) {
    VineObjOffset[i] = 0;
  }
  VineStart_Y_Position = 0;
  BalPlatformAlignment = 0;
  Platform_X_Scroll = 0;
  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as hammer_throwing_timer
    Actors[i].platform_collision_flag = 0;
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

  Player.sprite_draw_behind = false;
  Player.sprite_palette = 0;
  for (int i = 0; i < 6; i++) {
    Actors[i].sprite_powerup_draw_behind = false;
  }

  Player_OffscreenBits = 0;
  Enemy_OffscreenBits = 0;
  FBall_OffscreenBits = 0;
  Bubble_OffscreenBits = 0;
  Block_OffscreenBits = 0;
  Misc_OffscreenBits = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].offscr_bits_masked = 0;
  }
  for (int i = 0; i < 2; i++) {
    Blocks[i].is_metatile_replacement_queued = false;
    Blocks[i].mt_x = 0;
    Blocks[i].mt_y = 0;
    Blocks[i].metatile = MT_0;
  }
  BlockOffsetToggle = false;
  Block_ResidualCounter = 0;
  for (int i = 0; i < 7; i++) {
    AttributeBuffer[i] = 0;
  }
}

// Sets all variables that would be in page $0400 to 0.
static void clear_objects_page(void) {
  Player.x_frac = 0;
  Player.y_frac = 0;
  Player.y_speed_frac = 0;

  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as redptroopa_orig_x, yplatform_top_y
    Actors[i].x_frac = 0;

    // Note: reuses same memory as bowser_flame_rng, piranha_plant_up_y
    Actors[i].y_frac = 0;

    // Note: reuses same memory as cheepcheep_orig_y, piranha_plant_down_y
    Actors[i].y_speed_frac = 0;
  }

  for (int i = 0; i < 2; i++) {
    Fireballs[i].x_frac = 0;
    Fireballs[i].y_frac = 0;
    Fireballs[i].y_speed_frac = 0;
  }

  for (int i = 0; i < 2; i++) {
    Blocks[i].x_frac = 0;
    Blocks[i].y_frac = 0;
    Blocks[i].y_speed_frac = 0;

    Blocks[i].x_frac_2 = 0;
    Blocks[i].y_frac_2 = 0;
    Blocks[i].y_speed_frac_2 = 0;
  }

  for (int i = 0; i < 9; i++) {
    Miscs[i].x_frac = 0;
    Miscs[i].y_frac = 0;
    Miscs[i].y_speed_frac = 0;
  }

  for (int i = 0; i < 3; i++) {
    Bubbles[i].y_frac = 0;
  }

  MaximumLeftSpeed = 0;
  MaximumRightSpeed = 0;

  Cannon_Or_Whirlpool_Offset = 0;
  for (int i = 0; i < 6; i++) {
    // Note: reuses same memory as Whirlpool_X, Whirlpool_Length, Whirlpool_Flag
    Cannons[i].x = 0;
    Cannons[i].y = 0;
    Cannons[i].timer = 0;
  }

  BowserHitPoints = 0;
  StompChainCounter = 0;
  Player.collision_bits = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].collision_bits = 0;
  }

  Player.bbox_ctrl = 0;
  Player.bbox.tl_x = 0;
  Player.bbox.tl_y = 0;
  Player.bbox.br_x = 0;
  Player.bbox.br_y = 0;

  for (int i = 0; i < 6; i++) {
    Actors[i].bbox_ctrl = 0;
    Actors[i].bbox.tl_x = 0;
    Actors[i].bbox.tl_y = 0;
    Actors[i].bbox.br_x = 0;
    Actors[i].bbox.br_y = 0;
  }
  for (int i = 0; i < 2; i++) {
    Fireballs[i].bbox_ctrl = 0;
    Fireballs[i].bbox.tl_x = 0;
    Fireballs[i].bbox.tl_y = 0;
    Fireballs[i].bbox.br_x = 0;
    Fireballs[i].bbox.br_y = 0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].bbox_ctrl = 0;
    Miscs[i].bbox.tl_x = 0;
    Miscs[i].bbox.tl_y = 0;
    Miscs[i].bbox.br_x = 0;
    Miscs[i].bbox.br_y = 0;
  }
}

static void clear_spritedata(void) {
  for (int i = 0; i < 64; i++) {
    draw_sprite(i, 0, 0, STILE_PLAYER__0x00, 0, SPRITE_FLAGS_NONE);
  }
}

static void clear_blockbuffers(void) {
  for (int i = 0; i < 0x1a0; i++) {
    Block_Buffers[i] = MT_0;
  }

  if (SMB2J_ONLY) {
    // These overlap with the Block_Buffers array in the original
    MusicOffset_Noise_smb2jalt = 0;
    MusicOffset_Square1_smb2jalt = 0;
    MusicOffset_Square2_smb2jalt = 0;
    MusicOffset_Triangle_smb2jalt = 0;
    NoiseDataLoopbackOfs_smb2jalt = 0;
    Noise_BeatLenCounter_smb2jalt = 0;
    NoteLengthTblAdder_smb2jalt = 0;
    Squ1_EnvelopeDataCtrl_smb2jalt = 0;
    Squ1_NoteLenCounter_smb2jalt = 0;
    Squ2_EnvelopeDataCtrl_smb2jalt = 0;
    Squ2_NoteLenBuffer_smb2jalt = 0;
    Squ2_NoteLenCounter_smb2jalt = 0;
    Tri_NoteLenBuffer_smb2jalt = 0;
    Tri_NoteLenCounter_smb2jalt = 0;

    FDSSND_LenCounter = 0;
    FDSSND_LenBuffer = 0;
    FDSSND_MasterEnvTimer = 0;
    FDSSND_ModTableNumber = 0;
    FDSSND_MasterEnvSet = 0;
    FDSSND_VolumeEnvTimer = 0;
    FDSSND_VolumeEnvOffset = 0;
    FDSSND_SweepModTimer = 0;
    FDSSND_SweepModOffset = 0;
    AltMusicBuffer = MUSIC_AREA_NONE;
    PatternNumber = 0;
    MusicOffset_FDSSND = 0;
  }
}

// Sets all variables that would be in $6a0-$74b inclusive to 0.
static void clear_extra1(void) {
  for (int i = 0; i < 13; i++) {
    MetatileBuffer[i] = MT_0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].hammerenemy_offset = 0;
  }
  JumpCoinMiscOffset = 0;
  BrickCoinTimerFlag = false;
  for (int i = 0; i < 9; i++) {
    Miscs[i].collision_flag = false;
  }
  for (int i = 0; i < 4; i++) {
    Unused_0x6C7[i] = 0;
  }
  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
  SecondaryHardMode = false;
  EnemyFrenzyQueue = FRENZYQUEUE_EMPTY;
  FireballCounter = 0;
  DuplicateObj_Offset = 0;
  LakituReappearTimer = 0;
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

  Player.sprite_index = 0;
  for (int i = 0; i < 6; i++) {
    Actors[i].sprite_index = 0;
  }
  Actor_sprite_index_extra = 0;
  for (int i = 0; i < 2; i++) {
    Blocks[i].sprite_index = 0;
  }
  for (int i = 0; i < 3; i++) {
    Bubbles[i].sprite_index = 0;
  }
  for (int i = 0; i < 2; i++) {
    Fireballs[i].sprite_index = 0;
    Fireballs[i].sprite_explosion_index = 0;
  }
  for (int i = 0; i < 9; i++) {
    Miscs[i].sprite_index = 0;
  }

  SavedJoypadBits1 = 0;
  SavedJoypadBits2 = 0;
  Player_X_Scroll = 0;
  Player.x_speed_absolute = 0;
  FrictionAdderHigh = 0;
  FrictionAdderLow = 0;
  RunningSpeed = 0;
  SwimmingFlag = false;
  Player.x_speed_frac = 0;
  DiffToHaltJump = 0;
  JumpOrigin_Y = 0;
  VerticalForce = 0;
  VerticalForceDown = 0;
  Player.is_changing_size = false;
  Player.anim_timer_set = 0;
  Player.anim_ctrl = 0;
  JumpspringAnimCtrl = 0;
  FlagpoleCollisionYPos = 0;
  PlayerEntranceCtrl = 0;
  FireballThrowingTimer = 0;
  DeathMusicLoaded = false;
  FlagpoleSoundQueue = SOUND_SQ1_NONE;
  Player.is_crouching = false;
  GameTimerSetting = 0;
  DisableCollisionDet = false;
  DemoAction = 0;
  DemoActionTimer = 0;
  MsgCounter = 0;

  ScreenLeft = 0;
  ScreenRight = 0;

  poison_i8(ColumnSets);
  AreaParserTaskNum = 0;
  ScrollLock = 0;
  poison_u8(AreaDrawCursorRight_X);
  TerrainControl = 0;
  BackloadingFlag = false;

  AreaDataIndex = 0;

  for (int i = 0; i < 3; i++) {
    AreaObjectRenderState[i].remaining_length = 0;
    AreaObjectRenderState[i].obj = nullptr;
  }

  AreaStyle = 0;
  StaircaseControl = 0;
  ActorDataIndex = 0;
  ScrollMod32 = 0;
  HorizontalScroll = 0;
  VerticalScroll = 0;
  ForegroundScenery = 0;
  BackgroundScenery = 0;
  CloudTypeOverride = false;
  BackgroundColorCtrl = 0;
  LoopCommand = 0;
  StarFlagTaskControl = STARFLAGTASK_INIT;
  TimerControl = 0;
  CoinTallyFor1Ups = 0;
  JoypadBitMask1 = 0;
  JoypadBitMask2 = 0;

  if (SMB1_ONLY) {
    Sprite0HitDetectFlag = false;
  } else {
    IRQUpdateFlag = 0;
  }
}

// Sets all variables that would be in $74c-$76f inclusive to 0.
static void clear_extra2(void) {
  AreaType = AREA_WATER;
  AreaAddrsLOffset = 0;
  LoadedArea = (struct SMB_area){0};
  EntrancePage = 0;
  AltEntranceControl = 0;
  CurrentPlayer = 0;
  Player.is_small = false;
  Player_Pos_ForScroll = 0;
  Player.status = PLAYERSTATUS_SMALL;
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

  if (SMB1_ONLY) {
    OffScr_NumberofLives = 0;
    OffScr_HalfwayPage = 0;
    OffScr_LevelNumber = 0;
    OffScr_Hidden1UpFlag = false;
    OffScr_CoinTally = 0;
    OffScr_WorldNumber = 0;
    OffScr_AreaNumber = 0;
  }
  if (SMB2J_ONLY) {
    EndControlCntr = 0;
    BlueColorOfs = 0;
    BlueDelayFlag = 0;
    MushroomRetDelay = 0;
    NameTableSelect = 0;
    IRQAckFlag = 0;
  }
}


static inline void initialize_sound_memory(void) {
  // Original is this, where SoundMemory = $07B0:
  // for (int i = 0; i < 0x20; i++) {
  //   SoundMemory[i] = 0;
  // }
  //
  // This doesn't assign zero to the gaps, but those gap addresses are unused anyway

  MusicOffset_Noise     = 0;
  EventMusicBuffer      = MUSIC_EVENT_NONE;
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
  AreaMusicBuffer_Alt   = MUSIC_AREA_NONE;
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
  Player.anim_timer                  = 0;
  JumpSwimTimer                    = 0;
  RunningTimer                     = 0;
  BlockBounceTimer                 = 0;
  SideCollisionTimer               = 0;
  JumpspringTimer                  = 0;
  GameTimerCtrlTimer               = 0;
  ClimbSideTimer                   = 0;
  for (int i = 0; i < 5; i++) {
    Actors[i].frame_timer = 0;
  }
  FrenzyEnemyTimer                 = 0;
  BowserFireBreathTimer            = 0;
  StompTimer                       = 0;
  AirBubbleTimer                   = 0;
  UnusedTimer1                     = 0;
  UnusedTimer2                     = 0;
  ScrollIntervalTimer              = 0;
  for (int i = 0; i < 6; i++) {
    Actors[i].interval_timer = 0;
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

  TESTRUNNER_UNTAINTSMB2JMEMORY();

  set_opermodetask(SMB1_2J_SWITCH(OMT_TITLESCREEN_INIT, OMT_TITLESCREEN_DISKINIT));
  use_vram1();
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

    if (SMB1_ONLY) {
      for (int i = 0; i < 6; i++) {
        ScoreDigits_Player2[i] = 0;
      }
      for (int i = 0; i < 6; i++) {
        CoinDigits_Player2[i] = 0;
      }
    }

    if (SMB1_ONLY) {
      WorldSelectEnableFlag = false;
      ContinueWorld = 0;
    }
    if (SMB2J_ONLY) {
      FantasyW9MsgFlag = 0;
      FlagpoleMusicFlag = 0;
      FileListNumber = 0;
      ContinueMenuSelect = 0;
      WindFlag = false;
      CompletedWorlds = 0;
      HardWorldFlag = false;
      DiskIOTask = 0;
      NotColdFlag = 0;
    }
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
    DECTIMER(Player.anim_timer);
    DECTIMER(JumpSwimTimer);
    DECTIMER(RunningTimer);
    DECTIMER(BlockBounceTimer);
    DECTIMER(SideCollisionTimer);
    DECTIMER(JumpspringTimer);
    DECTIMER(GameTimerCtrlTimer);
    DECTIMER(ClimbSideTimer);
    for (int i = 0; i < 5; i++) {
      DECTIMER(Actors[i].frame_timer);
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
      for (int i = 0; i < 6; i++) {
        DECTIMER(Actors[i].interval_timer);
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

        if (likely(ppuaddr != 0x3f00)) {
          PPURAM(ppuaddr) = val;
        } else {
          // Workaround for SMB2J ending
          // The ending fades the BG to blue using PPU address $3F00,
          // despite the rest of the using $3F10 to set the BG color.
          PPURAM(0x3f10) = val;
        }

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
  // Inlined: ReadPortBits

  // This port uses the same joypad inputs for both player 1 and player 2,
  // as opposed to the original SMB1 that used different joypads.

  struct SMB_buttons buttons = {0};

  joy1or2(&buttons);

  u8 bits = BUTTON_NONE;

  if (buttons.a)      { bits |= BUTTON_A; }
  if (buttons.b)      { bits |= BUTTON_B; }
  if (buttons.select) { bits |= BUTTON_SELECT; }
  if (buttons.start)  { bits |= BUTTON_START; }
  if (buttons.u)      { bits |= BUTTON_U; }
  if (buttons.d)      { bits |= BUTTON_D; }
  if (buttons.l)      { bits |= BUTTON_L; }
  if (buttons.r)      { bits |= BUTTON_R; }


  SavedJoypadBits1 = bits;
  SavedJoypadBits2 = bits;

  // If Select or Start were pressed last time this was called, then "unpress" them.

  // Player 1
  if ((SavedJoypadBits1 & (BUTTON_SELECT | BUTTON_START) & JoypadBitMask1) != 0) {
    SavedJoypadBits1 &= INVBITS_u8(BUTTON_SELECT | BUTTON_START);
  } else {
    JoypadBitMask1 = bits;
  }

  // Player 2
  if ((SavedJoypadBits2 & (BUTTON_SELECT | BUTTON_START) & JoypadBitMask2) != 0) {
    SavedJoypadBits2 &= INVBITS_u8(BUTTON_SELECT | BUTTON_START);
  } else {
    JoypadBitMask2 = bits;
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

  if (SMB1_ONLY) {
    // NES note: Inlined MushroomIconData table, and the effective writes to the VRAM buffer.

    reset_and_init_vram1();

    u8 *buf = drawlist_bgtiles_alloc_vertical(9, 18, 3);

    if (NumberOfPlayers == 0) {
      buf[0] = BGTILE_MUSHROOM_ICON;
      buf[1] = BGTILE_BLANK_0;
      buf[2] = BGTILE_BLANK_0;
    } else {
      buf[0] = BGTILE_BLANK_0;
      buf[1] = BGTILE_BLANK_0;
      buf[2] = BGTILE_MUSHROOM_ICON;
    }
  }

  if (SMB2J_ONLY) {
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_MENUCURSORTEMPLATE;
    // Inlined: SetupMenuCursor
    set_MenuCursorTemplate(3, get_MenuCursorTiles(CurrentPlayer));
    set_MenuCursorTemplate(5, get_MenuCursorTiles(CurrentPlayer + 1));
  }
}


// SMB:830e
// Signature: [A] -> [X]
static inline u8 GoContinue(const u8 param_1) {
  WorldNumber = param_1;
  OffScr_WorldNumber = param_1;
  AreaNumber = 0;
  OffScr_AreaNumber = 0;
  return 0;
}

// SMB:8245
// SM2MAIN:c46e
// Signature: [] -> []
void GameMenuRoutine(void) {
  u8 buttons = SavedJoypadBits1;
  if (SMB1_ONLY) {
    buttons |= SavedJoypadBits2;
  }

  const bool button_a_pushed = (buttons & BUTTON_A) != 0;
  const bool button_select_pushed_only = buttons == BUTTON_SELECT;

  bool button_activate = false;

  if (SMB1_ONLY) {
    // Either just the Start button, or just the A + Start button.
    button_activate = (buttons == BUTTON_START) || (buttons == (BUTTON_A | BUTTON_START));
  }
  if (SMB2J_ONLY) {
    // The Start button, with other buttons possibly pushed.
    button_activate = (buttons & BUTTON_START) != 0;
  }

  // NES note: This port inverts the comparison order of DemoTimer and the button pushes.
  // (in the orignal NES versions, the button presses are checked first, then DemoTimer).
  // IMO this is easier to understand.

  // if the demo is running...
  if (DemoTimer == 0) {
    if (button_activate) {
      // then reset to the title
      if (SMB2J_ONLY) {
        CompletedWorlds = 0;
        DiskIOTask = 0;
        HardWorldFlag = ((GamesBeatenCount >= 8) && button_a_pushed) ? 1 : 0;
      }
      goto reset_title;
    }

    if (button_select_pushed_only) {
      // then reset to the title
      goto reset_title;
    }

    if (SMB1_ONLY) {
      if ((buttons & BUTTON_U) && ((buttons & BUTTON_D) | (buttons & BUTTON_B))) {
        // A debug feature
        WorldSelectEnableFlag = true;
      }
    }

    // not really sure why this is done. seems pointless
    SelectTimer = buttons;

    if (DemoEngine()) {
      // when the demo is finished, then reset to the title
      goto reset_title;
    }

    GameCoreRoutine();
    if (GameEngineSubroutine == GR_LOSELIFE) {
      goto reset_title;
    }
    return;
  }

  // demo is not running

  if (button_activate) {
    // Let'sa go!
    // (start the game)

    if (SMB1_ONLY) {
      if (button_a_pushed) {
        GoContinue(ContinueWorld);
      }
      LoadAreaPointer();
      Hidden1UpFlag = true;
      OffScr_Hidden1UpFlag = true;
      FetchNewGameTimerFlag = true;

      expect(opermodetask_is_titlescreen());
      set_opermodetask(OMT_GAME_INIT);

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
    }

    if (SMB2J_ONLY) {
      CompletedWorlds = 0;
      DiskIOTask = 0;
      HardWorldFlag = ((GamesBeatenCount >= 8) && button_a_pushed) ? 1 : 0;

      expect(OperMode_Task == OMT_TITLESCREEN_MENU);
      set_opermodetask(OMT_TITLESCREEN_LOADAREAS);

      if (SMB2J_ONLY) {
        PatchPlayerNamePal();
      }

      WorldNumber = 0;
      LevelNumber = 0;
      AreaNumber = 0;
      for (int i = 0; i < 6; i++) {
        ScoreDigits_Player1[i] = 0;
      }
      for (int i = 0; i < 6; i++) {
        CoinDigits_Player1[i] = 0;
      }
    }

    return;
  }

  if (button_select_pushed_only) {
    DemoTimer = 0x18;
    if (SMB2J_ONLY) {
      FrameCounter &= 0xfe;
    }
    if (SelectTimer == 0) {
      SelectTimer = 0x10;
      if (SMB1_ONLY) {
        NumberOfPlayers ^= 1;
      }
      if (SMB2J_ONLY) {
        CurrentPlayer ^= 1;
      }
      DrawMushroomIcon();
    }
  }

  if (SMB1_ONLY) {
    if (buttons == BUTTON_B && WorldSelectEnableFlag) {
      DemoTimer = 0x18;
      if (SelectTimer == 0) {
        SelectTimer = 0x10;
        WorldSelectNumber = (WorldSelectNumber + 1) & 7;
        GoContinue(WorldSelectNumber);

        // Draw digit for the world number
        reset_and_init_vram1();
        drawlist_set_bgtile(19, 3, number_to_tile(WorldNumber + 1));
      }
    }
  }

  SavedJoypadBits1 = BUTTON_NONE;

  GameCoreRoutine();
  if (GameEngineSubroutine == GR_LOSELIFE) {
    goto reset_title;
  }

  return;


reset_title:
  set_opermodetask(SMB1_2J_SWITCH(OMT_TITLESCREEN_INIT, OMT_TITLESCREEN_DISKINIT));

  if (SMB1_ONLY) {
    Sprite0HitDetectFlag = false;
  }
  if (SMB2J_ONLY) {
    IRQUpdateFlag = 0;
  }

  DisableScreenFlag = true;
}


// SMB:8182
// SM2MAIN:61e9
// Signature: [] -> []
void PauseRoutine(void) {
  if (opermodetask_is_victory() || OperMode_Task == OMT_GAME_CORE) {
    if (GamePauseTimer != 0) {
      GamePauseTimer -= 1;
      return;
    }
    if ((SavedJoypadBits1 & BUTTON_START) == 0) {
      GamePauseStatus &= 0x7f;
    } else if ((GamePauseStatus & 0x80) == 0) {
      GamePauseTimer = 0x2b;
      PauseSoundQueue = GamePauseStatus + 1;

      GamePauseStatus ^= 1;
      GamePauseStatus |= 0x80;
    }
  }
}

static inline void sprite_shuffler_helper(u8 *offset, u8 amount) {
  if (*offset >= 10) {
    int new_offset = (int)*offset + (int)amount;
    if (new_offset >= 64) {
      new_offset = (new_offset % 64) + 10;
    }
    *offset = (u8)new_offset;
  }
}

// SMB:81c6
// SM2MAIN:622d
// Signature: [] -> []
void SpriteShuffler(void) {
  const u8 amount = SprShuffleAmt[SprShuffleAmtOffset];
  sprite_shuffler_helper(&Player.sprite_index, amount);
  for (int i = 0; i < 6; i++) {
    sprite_shuffler_helper(&Actors[i].sprite_index, amount);
  }

  sprite_shuffler_helper(&Actor_sprite_index_extra, amount);

  for (int i = 0; i < 2; i++) {
    sprite_shuffler_helper(&Blocks[i].sprite_index, amount);
  }
  for (int i = 0; i < 3; i++) {
    sprite_shuffler_helper(&Bubbles[i].sprite_index, amount);
  }
  for (int i = 0; i < 2; i++) {
    sprite_shuffler_helper(&Fireballs[i].sprite_index, amount);
    sprite_shuffler_helper(&Fireballs[i].sprite_explosion_index, amount);
  }
  for (int i = 0; i < 9; i++) {
    sprite_shuffler_helper(&Miscs[i].sprite_index, amount);
  }

  SprShuffleAmtOffset += 1;
  if (SprShuffleAmtOffset == 3) {
    SprShuffleAmtOffset = 0;
  }

  Miscs[0].sprite_index = Actors[4].sprite_index + 0;
  Miscs[1].sprite_index = Actors[4].sprite_index + 2;
  Miscs[2].sprite_index = Actors[4].sprite_index + 4;

  Miscs[3].sprite_index = Actors[5].sprite_index;
  Miscs[4].sprite_index = Actors[5].sprite_index + 2;
  Miscs[5].sprite_index = Actors[5].sprite_index + 4;

  Miscs[6].sprite_index = Actor_sprite_index_extra;
  Miscs[7].sprite_index = Actor_sprite_index_extra + 2;
  Miscs[8].sprite_index = Actor_sprite_index_extra + 4;
}


// SMB:8212
// SM2MAIN:6279
// Signature: [] -> []
void OperModeExecutionTree(void) {
  if (opermodetask_is_titlescreen()) {
    TitleScreenMode();
    return;
  }

  if (opermodetask_is_game()) {
    GameMode();
    return;
  }

  if (opermodetask_is_victory()) {
    VictoryMode();
    return;
  }

  if (opermodetask_is_gameover()) {
    GameOverMode();
    return;
  }
}


// SMB:8220
// SM2MAIN:6287
// Signature: [] -> []
void MoveAllSpritesOffscreen(void) {
  for (int i = 0; i < 64; i++) {
    hide_sprite(i);
  }
}


// SMB:8223
// SM2MAIN:628a
// Signature: [] -> []
void MoveSpritesOffscreen(void) {
  for (int i = 1; i < 64; i++) {
    hide_sprite(i);
  }
}


// SMB:8231
// SM2MAIN:bfb0
// Signature: [] -> []
void TitleScreenMode(void) {
  // Note: In the SMB2J disassembly, this is called "AttractModeSubs".
  // We consolidated it into SMB1's "TitleScreenMode" for clarity.

  switch (OperMode_Task) {
  case OMT_TITLESCREEN_INIT:
    InitializeGame();
    expect(opermodetask_is_titlescreen());
    set_opermodetask(OMT_TITLESCREEN_SR);
    set_screenroutinetask(SRT_TITLESCREEN_INIT);
    break;

  case OMT_TITLESCREEN_SR:
    ScreenRoutines();
    break;

  case OMT_TITLESCREEN_GAMESETUP:
    PrimaryGameSetup();
    expect(opermodetask_is_titlescreen());
    set_opermodetask(OMT_TITLESCREEN_MENU);
    break;

  case OMT_TITLESCREEN_MENU:
    GameMenuRoutine();
    break;

  case OMT_TITLESCREEN_DISKINIT:
    AttractModeDiskRoutines();
    break;

  case OMT_TITLESCREEN_LOADAREAS:
    HardWorldsCheckpoint();
    break;

  default:
    unreachable();
  }
}


// SMB:836b
// SM2MAIN:c553
// Signature: [] -> [C]
bool DemoEngine(void) {
  if (DemoActionTimer == 0) {
    DemoActionTimer = get_DemoTimingData(DemoAction);
    DemoAction += 1;
    if (DemoActionTimer == 0) {
      return true;
    }
  }
  DemoActionTimer -= 1;
  SavedJoypadBits1 = get_DemoActionData(DemoAction - 1);
  return false;
}

// SMB:838b
// SM2MAIN:6298
// Signature: [] -> []
void VictoryMode(void) {
  bool advance_actors = true;
  bool advance_player = true;

  switch (OperMode_Task) {
  case OMT_VICTORY_BRIDGECOLLAPSE:
    BridgeCollapse();
    expect_omt_transition_opt(OMT_VICTORY_BRIDGECOLLAPSE, OMT_VICTORY_SETUP);
    if (OperMode_Task == OMT_VICTORY_BRIDGECOLLAPSE) {
      // Freeze Bowser
      advance_actors = false;
    }
    break;

  case OMT_VICTORY_SETUP:
    SetupVictoryMode();
    expect_omt_transition(OMT_VICTORY_SETUP, OMT_VICTORY_PLAYERWALK);
    break;

  case OMT_VICTORY_PLAYERWALK:
    PlayerVictoryWalk();

    // Note: It's possible for the state to go back to OMT_VICTORY_BRIDGECOLLAPSE if the autoplayer touches a non-removed axe metatile
    //
    // I checked, and PlayerCtrlRoutine can only ever transition to:
    // - OMT_VICTORY_BRIDGECOLLAPSE, as mentioned earlier
    // - OMT_GAME_INIT or OMT_GAME_LOADEDAREAS, if we somehow touch an axe in the coin cloud bonus area (CloudTypeOverride = true). This is only possible in glitched levels.
    // We'll treat the second case as an error for now.

    expect_omt_transition_opt2(OMT_VICTORY_PLAYERWALK, OMT_VICTORY_MESSAGES, OMT_VICTORY_BRIDGECOLLAPSE);

    if (OperMode_Task == OMT_VICTORY_BRIDGECOLLAPSE) {
      advance_actors = false;
    }

    // If playing SMB2J and the player beats World 8-4 or World D-4, go to the SMB2J ending
    // Note: WorldNumber is set to this value when in World D
    if (SMB2J_ONLY && WorldNumber == 7) {
      if (OperMode_Task == OMT_VICTORY_MESSAGES) {
        OperMode_Task = OMT_VICTORY_SMB2J_INIT;
      }
    }

    break;

  case OMT_VICTORY_MESSAGES:
    PrintVictoryMessages();

    expect_omt_transition_opt2(OMT_VICTORY_MESSAGES, OMT_VICTORY_POINTS, OMT_VICTORY_END);
    break;

  case OMT_VICTORY_POINTS:
    EndCastleAward();
    expect_omt_transition_opt(OMT_VICTORY_POINTS, OMT_VICTORY_END);
    break;

  case OMT_VICTORY_END:
    PlayerEndWorld();

    if (OperMode_Task != OMT_VICTORY_END) {
      advance_actors = false;
    }

    if (SMB1_ONLY) {
      expect_omt_transition_opt2(OMT_VICTORY_END,
                                 OMT_GAME_INIT, OMT_TITLESCREEN_INIT);
    } else {
      expect_omt_transition_opt2(OMT_VICTORY_END,
                                 OMT_GAME_LOADAREAS, OMT_TITLESCREEN_DISKINIT);
    }
    break;


  // SMB2J W8 ending only

  case OMT_VICTORY_SMB2J_INIT:
    // Inlined: StartVMDelay
    WorldEndTimer = 0x10;
    set_opermodetask(OMT_VICTORY_SMB2J_ATDOOR);
    break;

  case OMT_VICTORY_SMB2J_ATDOOR:
    // Inlined: ContinueVMDelay
    if (WorldEndTimer == 0) {
      set_opermodetask(OMT_VICTORY_SMB2J_LOAD);

      expect(WorldNumber == 7);
      advance_actors = false;
      advance_player = false;
    }
    break;

  case OMT_VICTORY_SMB2J_LOAD:
    VictoryModeDiskRoutines();

    expect_omt_transition_opt(OMT_VICTORY_SMB2J_LOAD, SRT_SMB2J_SCREENPALETTE);

    if (OperMode_Task == OMT_VICTORY_SMB2J_LOAD) {
      expect(WorldNumber == 7);
      advance_actors = false;
      advance_player = false;
    }
    break;

  case SRT_SMB2J_SCREENPALETTE: 
    // Inlined: InitScreenPalette
    VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA;
    set_opermodetask(SRT_SMB2J_STATUSBARTOP);
    break;

  case SRT_SMB2J_STATUSBARTOP: 
    // Inlined: WriteTopStatusLine
    draw_top_statusbar();
    set_opermodetask(SRT_SMB2J_STATUSBARBOTTOM);
    break;

  case SRT_SMB2J_STATUSBARBOTTOM: 
    // Inlined: WriteBottomStatusLine
    WriteBottomStatusLine();
    set_opermodetask(SRT_SMB2J_FINALROOM);
    break;

  case SRT_SMB2J_FINALROOM: 
    // Inlined: DrawFinalRoom
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_PRINCESSPEACHSROOM;
    IRQUpdateFlag = 0x1b;
    set_opermodetask(SRT_SMB2J_AREAPALETTE);
    break;

  case SRT_SMB2J_AREAPALETTE: 
    // Inlined: GetAreaPalette
    GetAreaPalette();
    set_opermodetask(SRT_SMB2J_BGPALETTE);
    break;

  case SRT_SMB2J_BGPALETTE: 
    // Inlined: GetBackgroundColor
    GetBackgroundColor();
    set_opermodetask(SRT_SMB2J_PRINCESS);
    break;

  case SRT_SMB2J_PRINCESS: 
    // Inlined: RevealPrincess

    // Inlined: PrintStatusBarNumbers
    draw_timer_digits();

    // NES note: This would patch the JSR SoundEngine instruction
    // This port replaces it with a boolean check
    expect(Sm2Data3Loaded);
    AltSoundEngineLoaded = true;

    TESTRUNNER_TAINTSMB2JMEMORY();

    AreaMusicQueue = MUSIC_AREA_SMB2JENDING;

    Left_Right_Buttons = BUTTON_NONE;
    NameTableSelect = 0;
    IRQUpdateFlag = 0;
    DisableScreenFlag = false;
    set_opermodetask(OMT_VICTORY_SMB2J_MESSAGES);
    break;

  case OMT_VICTORY_SMB2J_MESSAGES:
    PrintVictoryMsgsForWorld8();
    expect_omt_transition_opt(OMT_VICTORY_SMB2J_MESSAGES, OMT_VICTORY_SMB2J_POINTS);
    break;

  case OMT_VICTORY_SMB2J_POINTS:
    EndCastleAward();
    expect_omt_transition_opt(OMT_VICTORY_SMB2J_POINTS, OMT_VICTORY_SMB2J_1UPS);
    break;

  case OMT_VICTORY_SMB2J_1UPS:
    AwardExtraLives();
    expect_omt_transition_opt(OMT_VICTORY_SMB2J_1UPS, OMT_VICTORY_SMB2J_FADETOBLUE);
    break;

  case OMT_VICTORY_SMB2J_FADETOBLUE:
    FadeToBlue();
    expect_omt_transition_opt(OMT_VICTORY_SMB2J_FADETOBLUE, OMT_VICTORY_SMB2J_ERASELIVES);
    break;

  case OMT_VICTORY_SMB2J_ERASELIVES:
    EraseLivesLines();
    expect_omt_transition(OMT_VICTORY_SMB2J_ERASELIVES, OMT_VICTORY_SMB2J_TOADS);
    break;

  case OMT_VICTORY_SMB2J_TOADS:
    RunMushroomRetainers();

    expect_omt_transition_opt3(OMT_VICTORY_SMB2J_TOADS,
                               OMT_VICTORY_SMB2J_END,
                               OMT_GAME_LOADAREAS, OMT_TITLESCREEN_DISKINIT);

    if (OperMode_Task != OMT_VICTORY_SMB2J_TOADS) {
      advance_actors = false;
    }

    if (OperMode_Task == OMT_VICTORY_SMB2J_END) {
      expect(WorldNumber == 7);
      advance_player = false;
    }
    break;

  case OMT_VICTORY_SMB2J_END:
    EndingDiskRoutines();

    expect_omt_transition_opt2(OMT_VICTORY_SMB2J_END,
                               OMT_GAME_LOADAREAS, OMT_TITLESCREEN_DISKINIT);

    advance_actors = false;

    if (OperMode_Task == OMT_VICTORY_SMB2J_END) {
      expect(WorldNumber == 7);
      advance_player = false;
    }
    break;

  default:
    unreachable();
  }

  if (advance_actors) {
    EnemiesAndLoopsCore(&Actors[0]);
  }

  if (advance_player) {
    RelativePlayerPosition();
    PlayerGfxHandler();
  }
}


// SMB:83b0
// SM2MAIN:62ff
// Signature: [] -> []
void SetupVictoryMode(void) {
  VictoryDestPageLoc = (ScreenRight >> 8) + 1;
  if (SMB2J_ONLY) {
    CompletedWorlds |= 1 << WorldNumber;
    if (HardWorldFlag && WorldNumber > 2) {
      WorldNumber = 7;
    }
  }
  EventMusicQueue = MUSIC_EVENT_BOWSERVICTORY;

  expect(OperMode_Task == OMT_VICTORY_SETUP);
  set_opermodetask(OMT_VICTORY_PLAYERWALK);
}


// SMB:83bd
// SM2MAIN:6334
// Signature: [] -> []
void PlayerVictoryWalk(void) {
  if (Player.x >= (VictoryDestPageLoc * 0x100) + 0x60 && Player.x < (VictoryDestPageLoc * 0x100) + 0x100) {
    // Stop walking
    VictoryWalkControl = 0;
    AutoControlPlayer(BUTTON_NONE);
  } else {
    // Keep going right
    VictoryWalkControl = 1;
    AutoControlPlayer(BUTTON_R);
  }

  if ((ScreenLeft >> 8) != VictoryDestPageLoc) {
    const bool bVar1 = (ScrollFractional & 0x80) != 0;
    ScrollFractional ^= 0x80;
    ScrollScreen(bVar1 ? 2 : 1);
    DrawAreaOnSufficientScroll();
    VictoryWalkControl += 1;
  } else if (VictoryWalkControl == 0) {
    expect(OperMode_Task == OMT_VICTORY_PLAYERWALK);
    set_opermodetask(OMT_VICTORY_MESSAGES);
  }
}

static void PrintVictoryMessages_smb1(void) {
  // Note: The logic is effectively the same as the original, but is simplified with an assumption that this is the only function updating MsgCounter

  bool inc_msg_counter = true;
  bool finish = false;

  if (WorldNumber != 7) {

    // Got Toad

    switch (MsgCounter) {
    case 0x000:
      VRAM_Buffer_AddrCtrl = (CurrentPlayer == 0) ? ADDRCTRL_SMB1_THANKYOUMARIO : ADDRCTRL_SMB1_THANKYOULUIGI;
      break;

    case 0x200:
      VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB1_BUTOURPRINCESSISINANOTHERCASTLE;
      break;

    case 0x400:
      inc_msg_counter = false;
      finish = true;
      break;
    }

  } else {

    // Rescued the princess

    switch (MsgCounter) {
    case 0x000:
      VRAM_Buffer_AddrCtrl = (CurrentPlayer == 0) ? ADDRCTRL_SMB1_THANKYOUMARIO : ADDRCTRL_SMB1_THANKYOULUIGI;
      break;

    case 0x300:
      VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB1_YOURQUESTISOVER;
      EventMusicQueue = MUSIC_EVENT_PRINCESS;
      break;

    case 0x400: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB1_WEPRESENTYOUANEWQUEST; break;

    case 0x500: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB1_PUSHBUTTONB; break;

    case 0x600: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB1_TOSELECTAWORLD; break;

    case 0x700 - 4:
      MsgCounter = 0x700;
      inc_msg_counter = false;
      finish = true;
      break;
    }

  }

  if (inc_msg_counter) {
    MsgCounter += 4;
  }

  if (finish) {
    WorldEndTimer = 6;

    expect(OperMode_Task == OMT_VICTORY_MESSAGES);
    set_opermodetask(OMT_VICTORY_END);
  }
}

static void PrintVictoryMessages_smb2j(void) {
  // Note: The logic is effectively the same as the original, but is simplified with an assumption that this is the only function updating MsgCounter

  bool inc_msg_counter = true;
  bool finish = false;

  switch (MsgCounter) {
  case 0x000:
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_THANKYOUMESSAGE;
    break;

  case 0x100:
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_BUTOURPRINCESSISINANOTHERCASTLE;
    break;

  case 0x300:
    inc_msg_counter = false;
    finish = true;
    break;
  }

  if (inc_msg_counter) {
    MsgCounter += 4;
  }

  if (finish) {
    WorldEndTimer = 8;
    expect(OperMode_Task == OMT_VICTORY_MESSAGES);
    set_opermodetask(OMT_VICTORY_POINTS);
  }
}


// SMB:83f6
// Signature: [] -> []
void PrintVictoryMessages(void) {
  if (SMB1_ONLY) {
    PrintVictoryMessages_smb1();
  } else {
    PrintVictoryMessages_smb2j();
  }
}


// SMB:8461
// SM2MAIN:63d2
// Signature: [] -> []
void PlayerEndWorld(void) {
  // For SMB2J, only used for worlds 1 thru 7
  if (WorldEndTimer != 0) {
    return;
  }

  if (SMB1_ONLY && WorldNumber >= 7) {
    if (((SavedJoypadBits1 | SavedJoypadBits2) & BUTTON_B) != 0) {
      WorldSelectEnableFlag = true;
      NumberofLives = -1;
      TerminateGame();
    }
    return;
  }

  AreaNumber = 0;
  LevelNumber = 0;
  WorldNumber += 1;

  if (SMB2J_ONLY) {
    if (WorldNumber >= 8) {
      WorldNumber = 8;
    }
  }

  LoadAreaPointer();
  FetchNewGameTimerFlag = true;
  set_opermodetask(SMB1_2J_SWITCH(OMT_GAME_INIT, OMT_GAME_LOADAREAS));
}


// SMB:84c3
// SM2MAIN:6421
// Signature: [X] -> []
void FloateyNumbersRoutine(struct SMB_actor *actor) {
  if (actor->floateynum_control == 0) {
    return;
  }

  u8 bVar2 = actor->floateynum_control;
  if (bVar2 >= 0xb) {
    bVar2 = 0xb;
  }
  actor->floateynum_control = bVar2;

  const u8 timer = actor->floateynum_timer;
  if (timer == 0) {
    actor->floateynum_control = 0;
    return;
  }
  actor->floateynum_timer -= 1;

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

  bool cond = false;

  switch (actor->kind) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GREEN_KOOPA_GLITCH:
  case A_PIRANHA_PLANT_UPSIDEDOWN:
  case A_GOOMBA:
  case A_BLOOBER:
  case A_BULLET_BILL:
  {
    // Note: this reads the actor state even if the slot is deactivated
    const u8 state = actor_state_get_raw_unchecked(actor);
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

  const u8 spridx = cond ? Blocks[BlockOffsetToggle].sprite_index : actor->sprite_index;

  static const enum SMB_tilesprite tiles[24] = {
    0xff, 0xff, // unused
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

  const u8 ctrl = actor->floateynum_control;

  expect(ctrl != 0);

  const u8 x = actor->floateynum_x;
  const u8 y = actor->floateynum_y - 9;

  if (actor->floateynum_y >= 0x18) {
    actor->floateynum_y -= 1;
  }

  draw_sprite(spridx + 0, x + 0, y, tiles[ctrl * 2 + 0], 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 1, x + 8, y, tiles[ctrl * 2 + 1], 2, SPRITE_FLAGS_NONE);
}


// SMB:8567
// SM2MAIN:64c5
// Signature: [] -> []
void ScreenRoutines(void) {
  switch (ScreenRoutineTask) {
  case SRT_TITLESCREEN_INIT:
    MoveAllSpritesOffscreen();
    InitializeNameTables();
    set_screenroutinetask(SRT_TITLESCREEN_SETUPINTERMEDIATE);
    break;

  case SRT_GAME_INIT:
    MoveAllSpritesOffscreen();
    InitializeNameTables();
    VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA;
    set_screenroutinetask(SRT_GAME_SETUPINTERMEDIATE);
    break;

  case SRT_GAMEOVER_INIT:
    MoveAllSpritesOffscreen();
    InitializeNameTables();
    VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA;
    set_screenroutinetask(SRT_GAMEOVER_SETUPINTERMEDIATE);
    break;

  case SRT_TITLESCREEN_SETUPINTERMEDIATE:
    SetupIntermediate();
    set_screenroutinetask(SRT_TITLESCREEN_STATUSBARTOP);
    break;

  case SRT_GAME_SETUPINTERMEDIATE:
    SetupIntermediate();
    set_screenroutinetask(SRT_GAME_STATUSBARTOP);
    break;

  case SRT_GAMEOVER_SETUPINTERMEDIATE:
    SetupIntermediate();
    set_screenroutinetask(SRT_GAMEOVER_STATUSBARTOP);
    break;

  case SRT_TITLESCREEN_STATUSBARTOP:
    draw_top_statusbar();
    set_screenroutinetask(SRT_TITLESCREEN_STATUSBARBOTTOM);
    break;

  case SRT_GAME_STATUSBARTOP:
    draw_top_statusbar();
    set_screenroutinetask(SRT_GAME_STATUSBARBOTTOM);
    break;

  case SRT_GAMEOVER_STATUSBARTOP:
    draw_top_statusbar();
    set_screenroutinetask(SRT_GAMEOVER_STATUSBARBOTTOM);
    break;

  case SRT_TITLESCREEN_STATUSBARBOTTOM:
    WriteBottomStatusLine();
    set_screenroutinetask(SRT_TITLESCREEN_TIMEUP);
    break;

  case SRT_GAME_STATUSBARBOTTOM:
    WriteBottomStatusLine();
    set_screenroutinetask(SRT_GAME_TIMEUP);
    break;

  case SRT_GAMEOVER_STATUSBARBOTTOM:
    WriteBottomStatusLine();
    set_screenroutinetask(SRT_GAMEOVER_TIMEUP);
    break;

  case SRT_TITLESCREEN_TIMEUP:
    // Inlined: DisplayTimeUp
    set_screenroutinetask(SRT_TITLESCREEN_INTERMEDIATE);
    break;

  case SRT_GAME_TIMEUP:
    // Inlined: DisplayTimeUp
    if (GameTimerExpiredFlag) {
      GameTimerExpiredFlag = false;
      draw_timeup();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_GAME_HIDESPRITES1);
      DisableScreenFlag = false;
    } else {
      set_screenroutinetask(SRT_GAME_INTERMEDIATE);
    }
    break;

  case SRT_GAMEOVER_TIMEUP:
    // Inlined: DisplayTimeUp
    if (GameTimerExpiredFlag) {
      GameTimerExpiredFlag = false;
      draw_timeup();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_GAMEOVER_HIDESPRITES1);
      DisableScreenFlag = false;
    } else {
      set_screenroutinetask(SRT_GAMEOVER_INTERMEDIATE);
    }
    break;

  case SRT_TITLESCREEN_HIDESPRITES1:
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_TITLESCREEN_INTERMEDIATE);
    }
    break;

  case SRT_GAME_HIDESPRITES1:
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_GAME_INTERMEDIATE);
    }
    break;

  case SRT_GAMEOVER_HIDESPRITES1:
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_GAMEOVER_INTERMEDIATE);
    }
    break;

  case SRT_TITLESCREEN_INTERMEDIATE:
    set_screenroutinetask(SRT_TITLESCREEN_AREACOLUMN);
    break;

  case SRT_GAME_INTERMEDIATE:
    if (AltEntranceControl != 0 || (AreaType != AREA_CASTLE && DisableIntermediate)) {
      set_screenroutinetask(SRT_GAME_AREACOLUMN);
    } else {
      DrawPlayer_Intermediate();
      draw_world_lives();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      DisableScreenFlag = false;
      set_screenroutinetask(SRT_GAME_HIDESPRITES2);
      if (SMB2J_ONLY) {
        if (WorldNumber == 8) {
          set_screenroutinetask(SRT_GAME_WORLD9MESSAGES);
          DisableScreenFlag = true;
        }
      }
    }
    break;

  case SRT_GAMEOVER_INTERMEDIATE:
    if (SMB1_ONLY) {
      ScreenTimer = 0x12;
    }
    draw_gameover();
    if (SMB1_ONLY) {
      set_opermodetask(OMT_GAMEOVER_END);
    }
    if (SMB2J_ONLY) {
      if (WorldNumber != 8) {
        set_opermodetask(OMT_GAMEOVER_END);
      } else {
        set_screenroutinetask(SRT_GAMEOVER_WORLD9MESSAGES);
      }
    }
    break;

  case SRT_TITLESCREEN_HIDESPRITES2:
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_TITLESCREEN_AREACOLUMN);
    }
    break;

  case SRT_GAME_HIDESPRITES2:
    // Inlined: ResetSpritesAndScreenTimer
    if (ScreenTimer == 0) {
      MoveAllSpritesOffscreen();
      // Inlined: ResetScreenTimer
      ScreenTimer = 7;
      set_screenroutinetask(SRT_GAME_AREACOLUMN);
    }
    break;

  case SRT_TITLESCREEN_AREACOLUMN:
    // Inlined: AreaParserTaskControl
    DisableScreenFlag = true;
    AreaParserTaskHandler_all();
    ColumnSets -= 1;
    if (ColumnSets < 0) {
      set_screenroutinetask(SRT_TITLESCREEN_AREAPALETTE);
    }
    break;

  case SRT_GAME_AREACOLUMN:
    // Inlined: AreaParserTaskControl
    DisableScreenFlag = true;
    AreaParserTaskHandler_all();
    ColumnSets -= 1;
    if (ColumnSets < 0) {
      set_screenroutinetask(SRT_GAME_AREAPALETTE);
    }
    break;

  case SRT_TITLESCREEN_AREAPALETTE:
    GetAreaPalette();
    set_screenroutinetask(SRT_TITLESCREEN_BGPALETTE);
    break;

  case SRT_GAME_AREAPALETTE:
    GetAreaPalette();
    set_screenroutinetask(SRT_GAME_BGPALETTE);
    break;

  case SRT_TITLESCREEN_BGPALETTE:
    GetBackgroundColor();
    set_screenroutinetask(SRT_TITLESCREEN_ALTPALETTE);
    break;

  case SRT_GAME_BGPALETTE:
    GetBackgroundColor();
    set_screenroutinetask(SRT_GAME_ALTPALETTE);
    break;

  case SRT_TITLESCREEN_ALTPALETTE:
    // Inlined: GetAlternatePalette1
    if (AreaStyle == 1) {
      VRAM_Buffer_AddrCtrl = ADDRCTRL_MUSHROOMPALETTEDATA;
    }
    set_screenroutinetask(SRT_TITLESCREEN_TITLESCREEN);
    break;

  case SRT_GAME_ALTPALETTE:
    // Inlined: GetAlternatePalette1
    if (AreaStyle == 1) {
      VRAM_Buffer_AddrCtrl = ADDRCTRL_MUSHROOMPALETTEDATA;
    }
    set_screenroutinetask(SRT_GAME_TITLESCREEN);
    break;

  case SRT_TITLESCREEN_TITLESCREEN:
    // Inlined: DrawTitleScreen
    // NES note: The original SMB1 copied data from CHRROM into $0300 - $0439.
    // This port avoids copying it to RAM entirely.
    // SMB2J keeps the data for the title screen graphics in PRGROM.
    VRAM_Buffer_AddrCtrl = ADDRCTRL_TITLESCREENGFXDATA;
    set_screenroutinetask(SRT_TITLESCREEN_MUSHROOMICON);
    break;

  case SRT_GAME_TITLESCREEN:
    // Inlined: DrawTitleScreen
    set_opermodetask(OMT_GAME_GAMESETUP);
    break;

  case SRT_TITLESCREEN_MUSHROOMICON:
    // Inlined: ClearBuffersDrawIcon
    clear_vram_page();
    clear_objects_page();

    DrawMushroomIcon();
    set_screenroutinetask(SRT_TITLESCREEN_TOPSCORE);
    break;

  case SRT_TITLESCREEN_TOPSCORE:
    // Inlined: WriteTopScore
    // Inlined: WriteDigits
    draw_top_score_digits();

    set_opermodetask(OMT_TITLESCREEN_GAMESETUP);
    break;

  case SRT_GAME_WORLD9MESSAGES:
    // SM2DATA3
    // Inlined: PrintWorld9Msgs

    if (FantasyW9MsgFlag == 0) {
      VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_FANTASYWORLD9;
      ScreenTimer = 0x10;
      FantasyW9MsgFlag += 1;
    }

    DisableScreenFlag = 0;

    set_screenroutinetask(SRT_GAME_HIDESPRITES2);
    break;

  case SRT_GAMEOVER_WORLD9MESSAGES:
    // SM2DATA3
    // Inlined: PrintWorld9Msgs
    // Inlined: W9GameOver
    ScreenTimer = 0x20;
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_SUPERPLAYER;
    set_opermodetask(OMT_GAMEOVER_END);
    break;

  default:
    unreachable();
  }
}


// SMB:859b
// SM2MAIN:64fb
// Signature: [] -> []
void SetupIntermediate(void) {
  const enum SMB_playerstatus old_status = Player.status;
  const u8 bStack0000 = BackgroundColorCtrl;
  Player.status = PLAYERSTATUS_SMALL;
  BackgroundColorCtrl = 2;
  GetPlayerColors();
  Player.status = old_status;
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

    switch (BackgroundColorCtrl) {
    case 4: use_vram1(); break;
    case 5: VRAM_Buffer_AddrCtrl = ADDRCTRL_DAYSNOWPALETTEDATA; break;
    case 6: VRAM_Buffer_AddrCtrl = ADDRCTRL_NIGHTSNOWPALETTEDATA; break;
    case 7: VRAM_Buffer_AddrCtrl = ADDRCTRL_CASTLEPALETTEDATA; break;
    }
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
  const bool mario = SMB1_2J_SWITCH(CurrentPlayer == 0, PatchCurrentPlayer == 0);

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

  if (Player.status == PLAYERSTATUS_FIREFLOWER) {
    // Fire flower (both Mario and Luigi)
    pal1 = 0x37; pal2 = 0x27; pal3 = 0x16;
  }

  drawlist_set_palette_spr0(bgpal, pal1, pal2, pal3);
}


// SMB:865a
// SM2MAIN:65af
// Signature: [] -> []
void WriteBottomStatusLine(void) {
  WriteScoreAndCoinTally();

  u8 world_number_display = WorldNumber + 1;

  if (SMB2J_ONLY) {
    // Inlined: GetWorldNumForDisplay
    if (HardWorldFlag) {
      world_number_display = (WorldNumber & 3) + 10;
    }
  }

  const u8 level_number_display = LevelNumber + 1;

  u8 *buf = drawlist_bgtiles_alloc(19, 3, 3);
  buf[0] = world_number_display;
  buf[1] = BGTILE_DASH;
  buf[2] = level_number_display;

  // Note: Moved ScreenRoutineTask increment to caller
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

  const u8 bg = palette_0[AreaType];
  const u8 pal1 = coin_palettes[ColorRotateOffset];
  const u8 pal2 = palette_2[AreaType];
  const u8 pal3 = palette_3[AreaType];

  // Rotate the second palette color in particular. This is the coin/block color.
  drawlist_set_palette_bg3(bg, pal1, pal2, pal3);

  ColorRotateOffset += 1;

  if (ColorRotateOffset >= 6) {
    ColorRotateOffset = 0;
  }
}

static inline void draw_blank_metatile(const u16 mt_x, const u16 mt_y) {
  u8 *buf1 = drawlist_bgtiles_alloc(mt_x * 2, (mt_y + MT_Y_TOP_MARGIN) * 2 + 0, 2);
  buf1[0] = BGTILE_BLANK_0;
  buf1[1] = BGTILE_BLANK_0;

  u8 *buf2 = drawlist_bgtiles_alloc(mt_x * 2, (mt_y + MT_Y_TOP_MARGIN) * 2 + 1, 2);
  buf2[0] = BGTILE_BLANK_0;
  buf2[1] = BGTILE_BLANK_0;
}


// SMB:8a4d
// SM2MAIN:692a
// Also known as: RemoveCoin_Axe
static void set_and_draw_blank_metatile(const u16 mt_x, const u16 mt_y) {
  // This is added for this port
  set_metatile(mt_x, mt_y, MT_0);

  const u16 x = mt_x * 2;
  const u16 y = (mt_y + MT_Y_TOP_MARGIN) * 2;

  const enum SMB_tilebg tile = AreaType != AREA_WATER ? BGTILE_BLANK_0 : BGTILE_BLANK_2;

  u8 *buf1 = drawlist_priority_bgtiles_alloc(x, y + 0, 2);
  u8 *buf2 = drawlist_priority_bgtiles_alloc(x, y + 1, 2);

  buf1[0] = tile;
  buf1[1] = tile;
  buf2[0] = tile;
  buf2[1] = tile;
}


// SMB:8e19
// SM2MAIN:6c92
// Signature: [] -> []
void InitializeNameTables(void) {
  if (SMB1_ONLY) {
    NameTableSelect = 0;
  }

  reset_nametables();

  reset_and_init_vram1();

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
  if (SMB1_ONLY) {
    TopScoreCheck(&ScoreDigits_Player2[0]);
  }
}


// SMB:8fcf
// SM2MAIN:c592
// Signature: [] -> []
void InitializeGame(void) {
  if (SMB2J_ONLY) {
    CompletedWorlds = 0;
    HardWorldFlag = false;
    CurrentPlayer = 0;
    PatchPlayerNamePal();

    // Inlined: SetupMenuCursor
    set_MenuCursorTemplate(3, get_MenuCursorTiles(0));
    set_MenuCursorTemplate(5, get_MenuCursorTiles(1));

    // Draw a star for each beaten game on the title screen

    for (usize i = 0; i < 12; i++) {
      set_TitleScreenGfxData(0x33 + i, i < GamesBeatenCount ? 0xf1 : 0x26);
    }
    for (usize i = 12; i < 24; i++) {
      set_TitleScreenGfxData(0x4d + i - 12, i < GamesBeatenCount ? 0xf1 : 0x26);
    }
  }

  // Inlined: InitializeMemory
  clear_zero_one_pages();
  clear_spritedata();
  clear_vram_page();
  clear_objects_page();
  clear_blockbuffers();
  clear_extra1();
  clear_extra2();
  initialize_sound_memory();

  TESTRUNNER_UNTAINTSMB2JMEMORY();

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

  TESTRUNNER_UNTAINTSMB2JMEMORY();

  ScreenLeft = HalfwayPage << 8;
  if (AltEntranceControl != 0) {
    ScreenLeft = EntrancePage << 8;
  }

  AreaDrawCursorRight_X = ScreenLeft;

  // Note: BackloadingFlag behaves like a boolean when read. The original would set this to exactly ScreenLeft_PageLoc. Our port tests non-zero and assigns a boolean (0 or 1).
  BackloadingFlag = ScreenLeft >= 0x0100;

  GetScreenPosition();

  for (int i = 0; i < 3; i++) {
    AreaObjectRenderState[i].remaining_length = -1;
  }

  ColumnSets = 11;

  GetAreaDataAddrs();

  if (SMB1_ONLY) {
    // If primary hard mode, or on World 5-3 and after
    if (PrimaryHardMode || WorldNumber >= 5 || (WorldNumber == 4 && LevelNumber >= 2)) {
      SecondaryHardMode = true;
    }
  }
  if (SMB2J_ONLY) {
    // If playing hard worlds, or on World 4-4 and after
    if (HardWorldFlag || WorldNumber >= 4 || (WorldNumber == 3 && LevelNumber >= 3)) {
      SecondaryHardMode = true;
    }
  }
  if (HalfwayPage != 0) {
    PlayerEntranceCtrl = 2;
  }
  AreaMusicQueue = MUSIC_AREA_SILENCE;
  DisableScreenFlag = true;
  if (SMB2J_ONLY) {
    LoadPhysicsData();
  }

  // Note: Moved OperMode_Task assignment to caller
}


// SMB:9061
// SM2MAIN:c5db
// Signature: [] -> []
void PrimaryGameSetup(void) {
  FetchNewGameTimerFlag = true;
  Player.is_small = true;
  NumberofLives = 2;
  if (SMB1_ONLY) {
    OffScr_NumberofLives = 2;
  }
  SecondaryGameSetup();
}


// SMB:9071
// SM2MAIN:6eb9
// Signature: [] -> []
void SecondaryGameSetup(void) {
  DisableScreenFlag = false;
  if (SMB2J_ONLY) {
    WindFlag = false;
    FlagpoleMusicFlag = 0;
  }

  clear_vram_page();

  GameTimerExpiredFlag = false;
  DisableIntermediate = false;
  BackloadingFlag = false;
  BalPlatformAlignment = -1;
  NameTableSelect = (ScreenLeft & 0x100) ? 1 : 0;
  GetAreaMusic();

  // Note: divided by 4 from the original
  SprShuffleAmt[2] = 14;
  SprShuffleAmt[1] = 18;
  SprShuffleAmt[0] = 22;

  Player.sprite_index = 1;
  for (int i = 0; i < 6; i++) {
    // 12 18 24 30 36 42
    Actors[i].sprite_index = 2*6 + i*6;
  }

  Actor_sprite_index_extra = 48;

  Blocks[0].sprite_index = 54;
  Blocks[1].sprite_index = 58;

  Bubbles[0].sprite_index = 9;
  Bubbles[1].sprite_index = 62;
  Bubbles[2].sprite_index = 63;

  Fireballs[0].sprite_index = 10;
  Fireballs[1].sprite_index = 11;
  // Shares same indices as Blocks[0] and Blocks[1]
  Fireballs[0].sprite_explosion_index = 54;
  Fireballs[1].sprite_explosion_index = 58;

  if (SMB1_ONLY) {
    draw_sprite(0, 88, 24, STILE_SPRITE0TEST, 3, SPRITE_FLAGS_DRAWBEHIND);

    // NES note: there was a call here to "DoNothing2", which, well, does nothing

    Sprite0HitDetectFlag = true;
  }
  if (SMB2J_ONLY) {
    IRQUpdateFlag += 1;
  }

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
  if (opermodetask_is_titlescreen()) {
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
  Player.facing_dir = DIR_RIGHT;
  Player.state = PLAYERSTATE_ONGROUND;

  // the memory was cleared from earlier in the original
  expect(Player.collision_bits == 0);
  Player.collision_bits = PLAYER_COLLISIONBIT_ALL;

  HalfwayPage = 0;
  SwimmingFlag = AreaType == AREA_WATER;

  expect(PlayerEntranceCtrl < 8);
  expect(AltEntranceControl < 4);

  Player.sprite_draw_behind = false;
  Player.sprite_palette = 0;

  switch (AltEntranceControl) {
  case 0:
  case 1:
  {
    static const u8 starting_xpos[2] = {0x28,0x18};
    static const u16 starting_ypos[8] = {0x0100,0x0120,0x01b0,0x0150,0x0100,0x0100,0x01b0,0x01b0};

    Player.x = ScreenLeft & 0xff00;
    Player.x += starting_xpos[AltEntranceControl];
    Player.y = starting_ypos[PlayerEntranceCtrl];

    if (PlayerEntranceCtrl == 1) {
      Player.sprite_draw_behind = true;
    }

    break;
  }

  case 2:
    Player.x = ScreenLeft & 0xff00;
    Player.x += 0x38;
    Player.y = 0x01f0;
    Player.sprite_draw_behind = true;
    break;

  case 3:
    Player.x = ScreenLeft & 0xff00;
    Player.x += 0x28;
    Player.y = 0x0100;
    break;
  }

  // NES note: The GetPlayerColors subroutine sets the X register to the vram offset.
  // The eventual call to SetupBubble is the only place that indirectly uses it.
  // This always seems to be 0.
  u8 buggy_argument_1 = 0;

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
    Player.state = PLAYERSTATE_CLIMBING;

    struct SMB_block *block = &Blocks[0];

    // Inlined: InitBlock_XY_Pos
    block->x = Player.x + 8;
    block->x &= 0xfff0;
    block->y = (Player.y & 0xff00) + 0xf0;

    Setup_Vine(&Actors[5], block);

    // The X register was set to 5 as an argument to Setup_Vine. It becomes the new buggy argument.
    // I'm unsure if this could ever be used, unless a modded ROM has Mario climbing a vine underwater or something.
    buggy_argument_1 = 5;
  }

  if (AreaType == AREA_WATER) {
    // $07 is passed here.
    const u8 buggy_argument_2 = SMB1_2J_SWITCH(0x91, 0x6f);
    SetupBubble_buggy(buggy_argument_1, buggy_argument_2);
  }

  GameEngineSubroutine = GR_ENTRANCE;
}


// SMB:91cd
// SM2MAIN:700f
// Signature: [] -> []
void PlayerLoseLife(void) {
  DisableScreenFlag = true;
  if (SMB1_ONLY) {
    Sprite0HitDetectFlag = false;
  }
  if (SMB2J_ONLY) {
    IRQUpdateFlag = 0;
  }
  EventMusicQueue = MUSIC_EVENT_STOP;
  NumberofLives -= 1;
  if (NumberofLives < 0) {
    set_opermodetask(OMT_GAMEOVER_INIT);
    return;
  }
  u8 bVar1 = WorldNumber * 2;
  if ((LevelNumber & 2) != 0) {
    bVar1 += 1;
  }

  // Note: The original SMB2J patched HalfwayPageNybbles, right after loading the hard world levels from disk.
  // This port instead checks if we're in hard worlds and uses the other lookup directly.

  if (SMB1_ONLY) {
    bVar1 = get_HalfwayPageNybbles(bVar1);
  }

  if (SMB2J_ONLY) {
    if (!HardWorldFlag) {
      bVar1 = get_HalfwayPageNybbles(bVar1);
    } else {
      bVar1 = get_AtoDHalfwayPages(bVar1);
    }
  }

  if ((LevelNumber & 1) == 0) {
    bVar1 >>= 4;
  }

  const u16 halfway_x = (bVar1 & 0xf) * 0x100;

  HalfwayPage = 0;
  if (ScreenLeft >= halfway_x) {
    HalfwayPage = halfway_x >> 8;
  }

  if (SMB1_ONLY) {
    TransposePlayers();
  }
  ContinueGame();
}


// SMB:9218
// SM2MAIN:7057
// Signature: [] -> []
void GameOverMode(void) {
  switch (OperMode_Task) {
  case OMT_GAMEOVER_INIT:
    SetupGameOver();
    break;

  case OMT_GAMEOVER_SR:
    ScreenRoutines();
    break;

  case OMT_GAMEOVER_END:
    RunGameOver();
    break;

  default:
    unreachable();
  }
}


// SMB:9224
// SM2MAIN:7063
// Signature: [] -> []
void SetupGameOver(void) {
  if (SMB1_ONLY) {
    Sprite0HitDetectFlag = false;
  }
  if (SMB2J_ONLY) {
    IRQUpdateFlag = 0;
    ContinueMenuSelect = 0;
  }
  EventMusicQueue = MUSIC_EVENT_GAMEOVER;
  DisableScreenFlag = true;
  expect(OperMode_Task == OMT_GAMEOVER_INIT);
  set_opermodetask(OMT_GAMEOVER_SR);
  set_screenroutinetask(SRT_GAMEOVER_INIT);
}


// SMB:9237
// SM2MAIN:7079
// Signature: [] -> []
void RunGameOver(void) {
  DisableScreenFlag = false;

  if (SMB1_ONLY) {
    if ((SavedJoypadBits1 & BUTTON_START) != 0) {
      TerminateGame();
      return;
    }
  }

  if (SMB2J_ONLY && WorldNumber != 8) {
    if ((SavedJoypadBits1 & BUTTON_START) == 0) {
      if (((SavedJoypadBits1 & BUTTON_SELECT) != 0) && (SelectTimer == 0)) {
        SelectTimer = 0x10;
        ContinueMenuSelect ^= 1;
      }

      expect(ContinueMenuSelect <= 1);

      // Platforms are drawn as mushrooms in SMB2J
      const u8 x = 72;
      const u8 y = ContinueMenuSelect == 0 ? 119 : 143;

      draw_sprite(0, x, y, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
      return;
    }

    // ContinueOrRetry

    if (ContinueMenuSelect != 0) {
      CompletedWorlds = 0;
      TerminateGame();
      return;
    }

    // Continue

    NumberofLives = 2;
    LevelNumber = 0;
    AreaNumber = 0;
    CoinTally = 0;
    for (int i = 0; i < 6; i++) {
      ScoreDigits_Player1[i] = 0;
    }
    for (int i = 0; i < 6; i++) {
      CoinDigits_Player1[i] = 0;
    }
    Hidden1UpFlag = true;
    ContinueGame();
    return;
  }

  if (ScreenTimer == 0) {
    TerminateGame();
  }
}


// SMB:9248
// SM2MAIN:708d
// Signature: [] -> []
void TerminateGame(void) {
  EventMusicQueue = MUSIC_EVENT_STOP;
  if (SMB1_ONLY) {
    if (!TransposePlayers()) {
      ContinueGame();
      return;
    }
    ContinueWorld = WorldNumber;
  }
  ScreenTimer = 0;
  set_opermodetask(SMB1_2J_SWITCH(OMT_TITLESCREEN_INIT, OMT_TITLESCREEN_DISKINIT));
}


// SMB:9264
// SM2MAIN:709d
// Signature: [] -> []
void ContinueGame(void) {
  LoadAreaPointer();
  Player.is_small = true;
  FetchNewGameTimerFlag = true;
  TimerControl = 0;
  Player.status = PLAYERSTATUS_SMALL;
  GameEngineSubroutine = GR_INIT;
  set_opermodetask(SMB1_2J_SWITCH(OMT_GAME_INIT, OMT_GAME_LOADAREAS));
}


// Switch between Mario and Luigi.
// Save and restore their states.
//
// SMB:9282
// Signature: [] -> [C]
bool TransposePlayers() {
  // If there are two players, and the other one isn't out of lives
  if ((NumberOfPlayers != 0) && (OffScr_NumberofLives >= 0)) {
    CurrentPlayer ^= 1;
    // We unrolled a loop here
    SWAP_i8(NumberofLives, OffScr_NumberofLives);
    SWAP(HalfwayPage, OffScr_HalfwayPage);
    SWAP(LevelNumber, OffScr_LevelNumber);
    SWAP(Hidden1UpFlag, OffScr_Hidden1UpFlag);
    SWAP(CoinTally, OffScr_CoinTally);
    SWAP(WorldNumber, OffScr_WorldNumber);
    SWAP(AreaNumber, OffScr_AreaNumber);

    return false;
  } else {
    return true;
  }
}


// SMB:9716
// SM2MAIN:756d
// Signature: [A] -> []
void KillEnemies(const enum SMB_actor_kind actor_kind) {
  for (int i = 0; i < 5; i++) {
    if (actor_is(&Actors[i], actor_kind)) {
      actor_deactivate(&Actors[i]);
    }
  }
}


// SMB:aedc
// SM2MAIN:7a37
// Signature: [] -> []
void GameMode(void) {
  switch (OperMode_Task) {
  case OMT_GAME_INIT:
    InitializeArea();
    expect(opermodetask_is_game());
    set_opermodetask(OMT_GAME_SR);
    set_screenroutinetask(SRT_GAME_INIT);
    break;

  case OMT_GAME_SR:
    ScreenRoutines();
    expect_omt_transition_opt(OMT_GAME_SR, OMT_GAME_GAMESETUP);
    break;

  case OMT_GAME_GAMESETUP:
    SecondaryGameSetup();
    expect(opermodetask_is_game());
    set_opermodetask(OMT_GAME_CORE);
    break;

  case OMT_GAME_CORE:
    GameCoreRoutine();
    expect_omt_transition_opt4(OMT_GAME_CORE,
        OMT_GAME_LOADAREAS,
        OMT_VICTORY_BRIDGECOLLAPSE,
        OMT_GAMEOVER_INIT,
        OMT_GAME_INIT);
    break;

  case OMT_GAME_LOADAREAS:
    GameModeDiskRoutines();
    expect_omt_transition_opt(OMT_GAME_LOADAREAS, OMT_GAME_INIT);
    break;

  default:
    unreachable();
  }
}


// SMB:aeea
// SM2MAIN:7a47
// Signature: [] -> []
void GameCoreRoutine(void) {
  if (SMB1_ONLY) {
    if (CurrentPlayer != 0) {
      // Assign joypad 2's inputs to joypad 1
      SavedJoypadBits1 = SavedJoypadBits2;
    }
  }
  poison_u8(SavedJoypadBits2);

  GameRoutines();

  poison_u8(SavedJoypadBits1);

  // NES note: this would compare OperMode_Task < 3, or OperMode_Task < 4 for SMB2J.
  // This is changed to be more explicit.
  // TODO: trim this down to eliminate needless checks.

#define CONTINUE_ON(opermodetask) \
    if (OperMode_Task == (opermodetask)) { doreturn = false; }

  bool doreturn = true;

  CONTINUE_ON(OMT_TITLESCREEN_MENU);
  CONTINUE_ON(OMT_GAME_CORE);
  CONTINUE_ON(OMT_VICTORY_MESSAGES);
  CONTINUE_ON(OMT_VICTORY_END);
  CONTINUE_ON(OMT_TITLESCREEN_LOADAREAS);
  CONTINUE_ON(OMT_VICTORY_POINTS);

  if (doreturn) {
    return;
  }

#undef CONTINUE_ON

  ProcFireball_Bubble();

  for (int i = 0; i < 6; i++) {
    struct SMB_actor *actor = &Actors[i];

    EnemiesAndLoopsCore(actor);
    FloateyNumbersRoutine(actor);
  }

  GetPlayerOffscreenBits();
  RelativePlayerPosition();
  PlayerGfxHandler();
  BlockObjMT_Updater();
  BlockObjectsCore(&Blocks[1]);
  BlockObjectsCore(&Blocks[0]);
  MiscObjectsCore();
  ProcessCannons();
  ProcessWhirlpools();
  FlagpoleRoutine();
  RunGameTimer();
  ColorRotation();
  if (SMB2J_ONLY) {
    if (FileListNumber != 0) {
      SimulateWind();
    }
  }

  bool do_cycle = true;

  // NES Note: The game intends to compare if the page is less than 2, with CMP #$02 and BPL.
  // The comparison to 0x8200 implements the likely unintended signed comparsion.

  if (Player.y < 0x200 || Player.y >= 0x8200) {
    if (StarInvincibleTimer == 0) {
      // Inlined: ResetPalStar
      Player.sprite_palette = 0;
      do_cycle = false;
    } else if ((StarInvincibleTimer == 4) && (IntervalTimerControl == 0)) {
      GetAreaMusic();
    }
  }

  if (do_cycle) {
    if (StarInvincibleTimer < 8) {
      Player.sprite_palette = (FrameCounter >> 3) & 3;
    } else {
      Player.sprite_palette = (FrameCounter >> 1) & 3;
    }
  }

  PreviousA_B_Buttons = A_B_Buttons;
  Left_Right_Buttons = BUTTON_NONE;
  DrawAreaOnSufficientScroll();
}


// SMB:af6f
// SM2MAIN:7acb
// Signature: [] -> []
// Also known as: UpdScrollVar
void DrawAreaOnSufficientScroll(void) {
  if (VRAM_Buffer_AddrCtrl == ADDRCTRL_VRAM_BUFFER2) {
    return;
  }

  if (AreaParserTaskNum == 0) {
    // NES note: This function normally returns early if >= 128+32
    // This case isn't likely or intentional (it might not even be possible)
    expect_weak(ScrollMod32 < 128+32);

    if (ScrollMod32 >= 32) {
      ScrollMod32 -= 32;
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
  ScrollMod32 += amount;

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
  const u8 bits = GetXOffscreenBits(Player.x);

  const bool b1 = (bits & 0x80) != 0;
  const bool b2 = (bits & 0x20) != 0;

  if (b1) {
    Player.x = ScreenLeft;

    if (Left_Right_Buttons != BUTTON_R) {
      Player.x_speed = 0;
    }
  } else if (b2) {
    Player.x = ScreenRight - 0x10;

    if (Left_Right_Buttons != BUTTON_L) {
      Player.x_speed = 0;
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
  switch (GameEngineSubroutine) {
  case GR_INIT:
    Entrance_GameTimerSetup();
    break;

  case GR_VINEAUTOCLIMB:
    Vine_AutoClimb();
    break;

  case GR_SIDEEXITPIPEENTRY:
    SideExitPipeEntry();
    break;

  case GR_VERTICALPIPEENTRY:
    VerticalPipeEntry();
    break;

  case GR_FLAGPOLESLIDE:
    FlagpoleSlide();
    break;

  case GR_ENDLEVEL:
    PlayerEndLevel();
    break;

  case GR_LOSELIFE:
    PlayerLoseLife();
    break;

  case GR_ENTRANCE:
    PlayerEntrance();
    break;

  case GR_CONTROL:
    PlayerCtrlRoutine();
    break;

  case GR_CHANGESIZE:
    PlayerChangeSize();
    break;

  case GR_INJURYBLINK:
    if (TimerControl < 200) {
      unreachable();
    }

    if (TimerControl > 0xf0) {
    } else if (TimerControl == 0xf0) {
      InitChangeSize();
    } else if (TimerControl > 200) {
      PlayerCtrlRoutine();
    } else if (TimerControl == 200) {
      DonePlayerTask();
    }
    break;

  case GR_DEATH:
    if (TimerControl < 0xf0) {
      PlayerCtrlRoutine();
    }
    break;

  case GR_FIREFLOWER:
    PlayerFireFlower();
    break;
  }
}


// SMB:b069
// SM2MAIN:7bc1
// Signature: [] -> []
void PlayerEntrance(void) {
  if (AltEntranceControl == 2) {
    if (JoypadOverride == 0) {
      // Inlined: MovePlayerYAxis
      add_low_wraparound(&Player.y, 0xff);

      if ((Player.y & 0xff) > 0x90) {
        return;
      }
    } else {
      if (VineHeight != 0x60) {
        return;
      }
      DisableCollisionDet = (Player.y & 0xff) > 0x98;

      if (DisableCollisionDet) {
        // Climb up vine
        Player.state = PLAYERSTATE_CLIMBING;
        set_metatile(4, 11, MT_MOUNTAIN_R);
        AutoControlPlayer(BUTTON_U);
      } else {
        // Go on right side of vine
        AutoControlPlayer(BUTTON_R);
      }

      if ((Player.x & 0xff) < 0x48) {
        return;
      }
    }
  } else {
    if ((Player.y & 0xff) < 0x30) {
      AutoControlPlayer(BUTTON_NONE);
      return;
    }
    if ((PlayerEntranceCtrl == 6) || (PlayerEntranceCtrl == 7)) {
      // Yes, the original game reads sprite attributes to determine behavior!
      if (!Player.sprite_draw_behind && Player.sprite_palette == 0) {
        AutoControlPlayer(BUTTON_R);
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
  Player.facing_dir = DIR_RIGHT;
  GameEngineSubroutine = GR_CONTROL;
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
  if (GameEngineSubroutine != GR_DEATH) {
    if ((AreaType == AREA_WATER) && ((Player.y < 0x100 || Player.y >= 0x1d0))) {
      SavedJoypadBits1 = BUTTON_NONE;
    }
    A_B_Buttons        = SavedJoypadBits1 & (BUTTON_A | BUTTON_B);
    Up_Down_Buttons    = SavedJoypadBits1 & (BUTTON_U | BUTTON_D);
    Left_Right_Buttons = SavedJoypadBits1 & (BUTTON_L | BUTTON_R);
    if ((((SavedJoypadBits1 & BUTTON_D) != 0) && (Player.state == PLAYERSTATE_ONGROUND)) && (Left_Right_Buttons != 0)) {
      Left_Right_Buttons = BUTTON_NONE;
      Up_Down_Buttons = BUTTON_NONE;
    }
  }
  PlayerMovementSubs();
  Player.bbox_ctrl = 1;
  if (!Player.is_small) {
    Player.bbox_ctrl = 0;
    if (Player.is_crouching) {
      Player.bbox_ctrl = 2;
    }
  }

  if (Player.x_speed != 0) {
    Player.moving_dir = (Player.x_speed >= 0) ? DIR_RIGHT : DIR_LEFT;
  }

  // This shouldn't be used for the rest of the frame
  poison_u8(SavedJoypadBits1);

  ScrollHandler();
  GetPlayerOffscreenBits();
  RelativePlayerPosition();

  set_player_boundingbox();

  PlayerBGCollision();

  if ((Player.y & 0xff) >= 0x40) {
    expect(is_gameroutine_valid(GameEngineSubroutine));

    switch (GameEngineSubroutine) {
    case GR_FLAGPOLESLIDE:
    case GR_LOSELIFE:
    case GR_CONTROL:
    case GR_CHANGESIZE:
    case GR_INJURYBLINK:
    case GR_DEATH:
    case GR_FIREFLOWER:
      Player.sprite_draw_behind = false;
      break;

    default:
      break;
    }
  }

  if ((i16)(Player.y - 0x200) >= 0) {
    ScrollLock = 1;
    u16 cVar1 = 0x400;
    const bool cVar2 = CloudTypeOverride && !GameTimerExpiredFlag;

    if (cVar2) {
      if ((i16)(Player.y - cVar1) >= 0) {
        JoypadOverride = 0;

        // Inlined: SetEntr
        AltEntranceControl = 3;
        ChgAreaMode();
      }
    } else {
      if (GameEngineSubroutine != GR_DEATH) {
        if (!DeathMusicLoaded) {
          EventMusicQueue = MUSIC_EVENT_DEATH;
          DeathMusicLoaded = true;
        }
        cVar1 = 0x600;
      }
      if ((i16)(Player.y - cVar1) >= 0) {
        if (EventMusicBuffer == MUSIC_EVENT_NONE) {
          GameEngineSubroutine = GR_LOSELIFE;
        }
      }
    }
  }
}


// SMB:b1c7
// SM2MAIN:7d1f
// Signature: [] -> []
void Vine_AutoClimb(void) {
  if (Player.y < 0xe4) {
    // Inlined: SetEntr
    AltEntranceControl = 2;
    ChgAreaMode();
  } else {
    JoypadOverride = 8;

    // Seems like a redundant assignment
    expect_weak(Player.state == PLAYERSTATE_CLIMBING);
    Player.state = PLAYERSTATE_CLIMBING;

    // Climb the vine
    AutoControlPlayer(BUTTON_U);
  }
}


// SMB:b1e5
// SM2MAIN:7d3d
// Signature: [] -> []
void VerticalPipeEntry(void) {
  // Inlined: MovePlayerYAxis
  add_low_wraparound(&Player.y, 1);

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
  expect(opermodetask_is_game());
  set_opermodetask(SMB1_2J_SWITCH(OMT_GAME_INIT, OMT_GAME_LOADAREAS));
  if (SMB1_ONLY) {
    Sprite0HitDetectFlag = false;
  }
  if (SMB2J_ONLY) {
    IRQUpdateFlag = 0;
  }
  return 0;
}


// SMB:b21f
// SM2MAIN:7d77
// Signature: [] -> []
void EnterSidePipe(void) {
  Player.x_speed = 8;
  const bool bVar1 = (Player.x & 0xf) == 0;
  if (bVar1) {
    Player.x_speed = 0;
    AutoControlPlayer(BUTTON_NONE);
  } else {
    AutoControlPlayer(BUTTON_R);
  }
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


// SMB:b255
// SM2MAIN:7dad
// Signature: [] -> []
void InitChangeSize(void) {
  if (!Player.is_changing_size) {
    Player.anim_ctrl = 0;
    Player.is_changing_size = true;
    Player.is_small = !Player.is_small;
  }
}


// SMB:b273
// SM2MAIN:7dcb
// Signature: [] -> []
void DonePlayerTask(void) {
  TimerControl = 0;
  GameEngineSubroutine = GR_CONTROL;
}


// SMB:b27d
// SM2MAIN:7dd5
// Signature: [] -> []
void PlayerFireFlower(void) {
  if (TimerControl != 0xc0) {
    Player.sprite_palette = (FrameCounter >> 2) & 3;
  } else {
    DonePlayerTask();
    // Inlined: ResetPalStar
    Player.sprite_palette = 0;
  }
}


// SMB:b2a4
// SM2MAIN:7dfb
// Signature: [] -> []
void FlagpoleSlide(void) {
  if (actor_is(&Actors[5], A_FLAGPOLE)) {
    Square1SoundQueue = FlagpoleSoundQueue;
    FlagpoleSoundQueue = SOUND_SQ1_NONE;
    if ((Player.y & 0xff) < 0x9e) {
      AutoControlPlayer(BUTTON_D);
    } else {
      AutoControlPlayer(BUTTON_NONE);
    }
  } else {
    expect(GameEngineSubroutine == GR_FLAGPOLESLIDE);
    GameEngineSubroutine = GR_ENDLEVEL;
  }
}


// SMB:b2ca
// SM2MAIN:7e19
// Signature: [] -> []
void PlayerEndLevel(void) {
  AutoControlPlayer(BUTTON_R);

  if (SMB1_ONLY) {
    if ((Player.y & 0xff) >= 0xae && ScrollLock != 0) {
      EventMusicQueue = MUSIC_EVENT_LEVELEND;
      ScrollLock = 0;
    }
  }

  if (SMB2J_ONLY) {
    if ((Player.y & 0xff) >= 0xae) {
      ScrollLock = 0;
      if (FlagpoleMusicFlag == 0) {
        EventMusicQueue = MUSIC_EVENT_LEVELEND;
        FlagpoleMusicFlag = 1;
      }
    }
  }

  if (!player_collides_dir(DIR_RIGHT)) {
    if (StarFlagTaskControl == STARFLAGTASK_INIT) {
      StarFlagTaskControl = STARFLAGTASK_GETFIREWORKSCOUNT;
    }
    Player.sprite_draw_behind = true;
    Player.sprite_palette = 0;
  }

  if (StarFlagTaskControl == STARFLAGTASK_NEXTLEVEL) {
    LevelNumber += 1;

    u8 min_coins_for_1ups = 10;

    if (SMB1_ONLY) {
      min_coins_for_1ups = get_Hidden1UpCoinAmts(WorldNumber);
    }

    if (LevelNumber == 3 && CoinTallyFor1Ups >= min_coins_for_1ups) {
      Hidden1UpFlag = true;
    }

    NextArea();
  }
}


// SMB:b315
// SM2MAIN:7e66
// Signature: [] -> []
void NextArea(void) {
  AreaNumber += 1;

  if (SMB2J_ONLY) {
    if (WorldNumber == 8 && LevelNumber == 4) {
      LevelNumber = 0;
      AreaNumber = 0;
    }
  }

  LoadAreaPointer();
  FetchNewGameTimerFlag = true;
  HalfwayPage = ChgAreaMode();
  EventMusicQueue = MUSIC_EVENT_STOP;
}


// SMB:b329
// SM2MAIN:7e90
// Signature: [] -> []
void PlayerMovementSubs(void) {
  if (!Player.is_small) {
    if (Player.state == PLAYERSTATE_ONGROUND) {
      Player.is_crouching = (Up_Down_Buttons & BUTTON_D) != 0;
    }
  } else {
    Player.is_crouching = false;
  }

  PlayerPhysicsSub();

  if (Player.is_changing_size) {
    return;
  }
  if (Player.state != PLAYERSTATE_CLIMBING) {
    ClimbSideTimer = 0x18;
  }

  switch (Player.state) {
  case PLAYERSTATE_ONGROUND:
    OnGroundStateSub();
    break;

  case PLAYERSTATE_JUMPINGORSWIMMING:
    JumpSwimSub();
    break;

  case PLAYERSTATE_FALLING:
    FallingSub();
    break;

  case PLAYERSTATE_CLIMBING:
    ClimbingSub();
    break;
  }
}


// SMB:b35a
// SM2MAIN:7ec1
// Signature: [] -> []
void OnGroundStateSub(void) {
  GetPlayerAnimSpeed();
  if (Left_Right_Buttons != 0) {
    Player.facing_dir = left_right_buttons_as_dir();
  }
  ImposeFriction(Left_Right_Buttons);
  Player_X_Scroll = MovePlayerHorizontally();

  if (SMB2J_ONLY) {
    if (FileListNumber != 0) {
      BlowPlayerAround();
    }
  }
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
  if ((Player.y_speed >= 0)
      || (((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0
           && (DiffToHaltJump <= (u8)(JumpOrigin_Y - Player.y))))) {
    VerticalForce = VerticalForceDown;
  }
  if (SwimmingFlag) {
    GetPlayerAnimSpeed();
    if ((Player.y & 0xff) < 0x14) {
      VerticalForce = 0x18;
    }
    if (Left_Right_Buttons != BUTTON_NONE) {
      Player.facing_dir = left_right_buttons_as_dir();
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

  if (SMB2J_ONLY) {
    if (FileListNumber != 0) {
      BlowPlayerAround();
    }
  }

  if (GameEngineSubroutine == GR_DEATH) {
    VerticalForce = 0x28;
  }
  MovePlayerVertically();
}


// SMB:b3cf
// SM2MAIN:7f3b
// Signature: [] -> []
void ClimbingSub(void) {
  add_16_8_frac(&Player.y, &Player.y_frac,
                Player.y_speed, Player.y_speed_frac);

  const u8 moving_dir = left_right_buttons_as_dir();

  if (player_collides_dir(moving_dir)) {
    if (ClimbSideTimer == 0) {
      ClimbSideTimer = 0x18;

      i8 add_by;

      if (player_collides_dir(moving_dir & DIR_RIGHT)) {
        add_by = Player.facing_dir == DIR_RIGHT ? 14 : 4;
      } else {
        add_by = Player.facing_dir != DIR_RIGHT ? -14 : -4;
      }

      Player.x += add_by;

      const bool left  = moving_dir & DIR_LEFT;
      const bool right = moving_dir & DIR_RIGHT;

      if (left) {
        Player.facing_dir = DIR_RIGHT;
      } else if (right) {
        Player.facing_dir = DIR_LEFT;
      }

      // Both left and right are pressed (a bug)
      if (left && right) {
        Player.facing_dir = DIR_INVALID;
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
  if (Player.state == PLAYERSTATE_CLIMBING) {
    const u8 vertdir = up_down_buttons_as_vertdir();

    if (player_collides_vertdir(vertdir)) {
      if (player_collides_vertdir(vertdir & VERTDIR_TOP)) {
        Player.y_speed_frac = 32;
        Player.y_speed = -1;
        Player.anim_timer_set = 8;
      } else {
        Player.y_speed_frac = -1;
        Player.y_speed = 1;
        Player.anim_timer_set = 4;
      }
    } else {
      Player.y_speed_frac = 0;
      Player.y_speed = 0;
      Player.anim_timer_set = 4;
    }

    return;
  }

  const bool button_a_newly_pressed = ((A_B_Buttons & BUTTON_A) != 0) && ((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0);
  if ((JumpspringAnimCtrl == 0) && button_a_newly_pressed) {
    if (Player.state == PLAYERSTATE_ONGROUND || (SwimmingFlag && (JumpSwimTimer != 0 || (Player.y_speed >= 0)))) {
      JumpSwimTimer = 0x20;
      Player.y_frac = 0;
      JumpOrigin_Y = Player.y;
      Player.state = PLAYERSTATE_JUMPINGORSWIMMING;

      u8 bVar1;
      if (!SwimmingFlag) {
        const u8 xs = Player.x_speed_absolute;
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

      Player.y_speed_frac = init_mforce_lookup[bVar1];
      Player.y_speed = player_yspd_lookup[bVar1];

      if (!SwimmingFlag) {
        Square1SoundQueue = Player.is_small ? SOUND_SQ1_JUMP_SMALL : SOUND_SQ1_JUMP_BIG;
      } else {
        Square1SoundQueue = SOUND_SQ1_SWIM_OR_SQUISH;
        if ((Player.y & 0xff) < 0x14) {
          Player.y_speed = 0;
        }
      }
    }
  }

  u8 bVar2 = 0;
  u8 bVar1 = 1;

  const bool same_direction = Left_Right_Buttons == Player.moving_dir;
  const bool holding_b = (A_B_Buttons & BUTTON_B) != 0;
  const bool running = same_direction && holding_b;

  if (Player.state == PLAYERSTATE_ONGROUND) {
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
  } else if (Player.x_speed_absolute > 0x18) {
    bVar1 = 0;
  }

  bVar2 = (Player.state == PLAYERSTATE_ONGROUND && AreaType == AREA_WATER) ? 1 : 0;

  if (bVar1) {
    bVar2 += 1;
    if ((RunningSpeed != 0) || (Player.x_speed_absolute > 0x20)) {
      bVar1 = 2;
    }
  }

  static const i8 max_left_xspd_lookup[3] = { -0x28, -0x18, -0x10 };
  static const i8 max_right_xspd_lookup[3] = { 0x28, 0x18, 0x10 };

  // getxphy
  MaximumLeftSpeed  = max_left_xspd_lookup[bVar2];
  MaximumRightSpeed = max_right_xspd_lookup[bVar2];
  if (GameEngineSubroutine == GR_ENTRANCE) {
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

    if (Player.facing_dir == Player.moving_dir) {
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
  if (Player.x_speed_absolute < 28) {
    Player.anim_timer_set = Player.x_speed_absolute < 14 ? 7 : 4;

    if ((SavedJoypadBits1 & INVBITS_u8(BUTTON_A)) != 0) {
      if ((SavedJoypadBits1 & (BUTTON_L | BUTTON_R)) == Player.moving_dir) {
        RunningSpeed = 0;
      } else if (Player.x_speed_absolute < 0xb) {
        Player.moving_dir = Player.facing_dir;
        Player.x_speed = 0;
        Player.x_speed_frac = 0;
      }
    }
  } else {
    Player.anim_timer_set = 2;
    RunningSpeed = (i8) Player.x_speed_absolute;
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
    if (Player.x_speed == 0) {
      Player.x_speed_absolute = 0;
      return;
    }

    go_left = Player.x_speed < 0;
  }

  if (go_left) {
    // LeftFrict
    ADD_16_16(Player.x_speed, Player.x_speed_frac,
              FrictionAdderHigh, FrictionAdderLow);

    if (Player.x_speed - MaximumRightSpeed >= 0) {
      Player.x_speed = MaximumRightSpeed;
      Player.x_speed_absolute = (u8)MaximumRightSpeed;
      return;
    }
  } else {
    // RghtFrict
    SUB_16_16(Player.x_speed, Player.x_speed_frac,
              FrictionAdderHigh, FrictionAdderLow);

    if ((i8)(Player.x_speed - MaximumLeftSpeed) < 0) {
      Player.x_speed = MaximumLeftSpeed;
    }
  }

  if (Player.x_speed < 0) {
    Player.x_speed_absolute = (u8)-Player.x_speed;
  } else {
    Player.x_speed_absolute = (u8) Player.x_speed;
  }
}


// SMB:b624
// SM2MAIN:8190
// Signature: [] -> []
void ProcFireball_Bubble(void) {
  if (Player.status == PLAYERSTATUS_FIREFLOWER) {
    bool cond = true;
    cond &= (A_B_Buttons & BUTTON_B) != 0;
    cond &= (A_B_Buttons & BUTTON_B & PreviousA_B_Buttons) == 0;
    cond &= Fireballs[FireballCounter & 1].state == 0;
    cond &= Player.y >= 0x100 && Player.y < 0x200;
    cond &= !Player.is_crouching;
    cond &= Player.state != PLAYERSTATE_CLIMBING;

    if (cond) {
      Square1SoundQueue = SOUND_SQ1_FIREBALL;
      Fireballs[FireballCounter & 1].state = 2;
      FireballThrowingTimer = Player.anim_timer_set;
      Player.anim_timer = Player.anim_timer_set - 1;
      FireballCounter += 1;
    }

    for (int i = 0; i < 2; i++) {
      FireballObjCore(&Fireballs[i]);
    }
  }

  if (AreaType == AREA_WATER) {
    for (int i = 2; i >= 0; i--) {
      struct SMB_bubble *bubble = &Bubbles[i];
      const bool random = PseudoRandomBitReg[i + 1] & 1;

      BubbleCheck(bubble, random);
      RelativeBubblePosition(bubble);
      GetBubbleOffscreenBits(bubble);
      DrawBubble(bubble);
    }
  }
}


static void draw_fireball(const u8 spridx, const u8 frame, const u8 x, const u8 y) {
  // As "frame" increments, the fireball rotates clockwise

  const bool rotate_90 = frame & 1;
  const bool rotate_180 = frame & 2;
  const enum SMB_tilesprite tile = !rotate_90 ? STILE_FIREBALL_0 : STILE_FIREBALL_1;

  draw_sprite(spridx, x, y, tile, 2, rotate_180 ? SPRITE_FLAGS_FLIP180 : SPRITE_FLAGS_NONE);
}


// SMB:b689
// SM2MAIN:81f5
// Signature: [X] -> []
void FireballObjCore(struct SMB_fireball *fireball) {
  if ((fireball->state & 0x80) != 0) {
    RelativeFireballPosition(fireball);
    DrawExplosion_Fireball(fireball);
    return;
  }

  if (fireball->state == 0) {
    return;
  }

  if (fireball->state != 1) {
    fireball->x = Player.x + 4;

    fireball->y = 0x0100 + (Player.y & 0xff);

    // NES note: xspd_lookup[0] and [3] are bugs.
    // Player.facing_dir may = 0 or 3 sometimes, so this goes out of bounds in the original.
    // The original lookup is FireballXSpdData[(u8)(Player.facing_dir - 1)].
    const i8 xspd_lookup[4] = { -87, 64, -64, -122 };
    expect(Player.facing_dir < 4);

    fireball->x_speed = xspd_lookup[Player.facing_dir];
    fireball->y_speed = 4;

    fireball->bbox_ctrl = 7;
    fireball->state -= 1;
  }

  const u8 in_r01 = 0;

  add_gravity_helper(
    &fireball->y, &fireball->y_frac,
    &fireball->y_speed, &fireball->y_speed_frac,
    0, 0x50, in_r01, 3
  );

  // Inlined: MoveObjectHorizontally
  add_16_8_frac_2(&fireball->x,
                  &fireball->x_frac,
                  fireball->x_speed * 16);

  RelativeFireballPosition(fireball);
  GetFireballOffscreenBits(fireball);
  GetFireballBoundBox(fireball);
  FireballBGCollision(fireball);
  if ((FBall_OffscreenBits & 0xcc) == 0) {
    FireballEnemyCollision(fireball);

    const u8 spridx = fireball->sprite_index;

    const u8 frame = FrameCounter >> 2;

    draw_fireball(spridx, frame, Fireball_Rel_XPos, Fireball_Rel_YPos);
    return;
  }
  fireball->state = 0;
}

static inline void check_and_setup_bubble(struct SMB_bubble *bubble, const bool random, const bool docheck, const bool bug) {
  bool setup_bubble = true;

  if (docheck) {
    if ((bubble->y & 0xff) != SPRITE_Y_OFFSCREEN) {
      setup_bubble = false;
    } else if (AirBubbleTimer != 0) {
      return;
    }
  }

  const u8 air_bubble_timer_lookup[] = {0x40, 0x20};
  const u8 bubble_mforce_data_lookup[] = {0xff, 0x50};

  const int idx = random ? 1 : 0;

  const u8 air_bubble_timer   = !bug ? air_bubble_timer_lookup[idx] : 4;
  const u8 bubble_mforce_data = !bug ? bubble_mforce_data_lookup[idx] : SMB1_2J_SWITCH(0xf9, 0x8d);

  if (setup_bubble) {
    const bool c = (Player.facing_dir & DIR_RIGHT) != 0;
    // NES note: The carry flag causes the constant to be incremented by 1
    const u8 a = c ? (8 + 1) : 0;

    bubble->x = Player.x;

    bubble->x += a;

    bubble->y = 0x0100 + ((Player.y + 8) & 0xff);

    AirBubbleTimer = air_bubble_timer;
  }

  // MoveBubl

  const u16 old_y = bubble->y;

  sub_16_8_frac_2(&bubble->y, &bubble->y_frac,
                  bubble_mforce_data);

  // Quirk: keep high byte unmodified
  set_16_hi(&bubble->y, old_y >> 8);

  if ((bubble->y & 0xff) < 0x20) {
    set_16_lo(&bubble->y, SPRITE_Y_OFFSCREEN);
  }
}

// SMB:b6f9
// SM2MAIN:8265
// Original signature: [X] -> []
void BubbleCheck(struct SMB_bubble *bubble, const bool random) {
  const bool docheck = true;
  const bool bug = false;
  check_and_setup_bubble(bubble, random, docheck, bug);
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
  check_and_setup_bubble(&Bubbles[buggy_argument_1], random_unused, docheck, bug);
}


// SMB:b74f
// SM2MAIN:82bb
// Signature: [] -> []
void RunGameTimer(void) {
  if (opermodetask_is_titlescreen()) {
    return;
  }

  if (GameTimerCtrlTimer != 0) {
    return;
  }


  if (SMB1_ONLY) {
    if (Player.y >= 0x200) {
      return;
    }
  }
  if (SMB2J_ONLY) {
    // NES note: For whatever reason, SMB2J decides to use BPL instead of BCS to branch.
    if (Player.y >= 0x200 && Player.y < 0x8200) {
      return;
    }
  }

  expect(is_gameroutine_valid(GameEngineSubroutine));

  // GameEngineSubroutine >= 8 and GameEngineSubroutine != 11
  switch (GameEngineSubroutine) {
  case GR_CONTROL:
  case GR_CHANGESIZE:
  case GR_INJURYBLINK:
  case GR_FIREFLOWER:
  {
    const bool is_time_up = GameTimerDisplay[0] == 0 && GameTimerDisplay[1] == 0 && GameTimerDisplay[2] == 0;
    if (is_time_up) {
      Player.status = PLAYERSTATUS_SMALL;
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

  default: break;
  }
}


// SMB:b7a4
// SM2MAIN:8310
// Signature: [X] -> []
void WarpZoneObject(struct SMB_actor *actor) {
  if (ScrollLock == 0) {
    return;
  }

  // This is strange, but it's how the original game does it.

  const u8 lock = (Player.y >> 8) & Player.y & 0xff;

  if (lock != 0) {
    return;
  }

  if (SMB1_ONLY) {
    WarpZoneControl += 1;
  }

  ScrollLock = 0;
  EraseEnemyObject(actor);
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

    const u16 player_x    = Player.x;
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
          Player.x -= 1;
        } else if (player_collides_dir(DIR_RIGHT)) {
          // On the left side of the whirlpool, with collision bit
          // Pull the player to the right
          Player.x += 1;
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
  struct SMB_actor *actor = &Actors[5];

  if (!actor_is(actor, A_FLAGPOLE)) {
    return;
  }

  static const i32 amounts[5] = { 500, 200, 80, 40, 10 };

  if ((GameEngineSubroutine == GR_FLAGPOLESLIDE) && (Player.state == PLAYERSTATE_CLIMBING)) {
    if (((actor->y & 0xff) >= 0xaa) || ((Player.y & 0xff) >= 0xa2)) {
      bool cond = false;

      if (SMB2J_ONLY) {
        cond = FlagpoleScore == 5;
      }

      if (cond) {
        NumberofLives += 1;
        Square2SoundQueue = SOUND_SQ2_1UP;
      } else {
        expect(FlagpoleScore < 5);

        AddToScore(amounts[FlagpoleScore]);
      }
      GameEngineSubroutine = GR_ENDLEVEL;
    } else {
      const bool bVar3 = (Player.y & 0xff) >= 0xa2;
      const u8 bVar1 = (actor->y_frac - 1) + bVar3;
      add_low_wraparound(&actor->y, 1);
      add_low_wraparound(&actor->y, (actor->y_frac != 0) || (bVar3 && bVar1 == 0));

      FlagpoleFNum_Y_f -= 0x1ff;

      actor->y_frac = bVar1;
    }
  }
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  FlagpoleGfxHandler(actor);
}


// SMB:b8ba
// SM2MAIN:8431
// Signature: [X] -> []
void JumpspringHandler(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);

  const u8 animctrl = JumpspringAnimCtrl;

  if ((TimerControl == 0) && (animctrl != 0)) {
    expect(animctrl < 5);

    if (animctrl <= 2) {
      add_low_wraparound(&Player.y, 2);
    } else {
      sub_low_wraparound(&Player.y, 2);
    }

    static const u8 ypos_lookup[4] = { 8, 16, 8, 0 };

    set_16_lo(&actor->y,
              actor->jumpspring_fixed_y + ypos_lookup[animctrl - 1]);

    if ((((animctrl != 1) && ((A_B_Buttons & BUTTON_A) != 0)) && ((A_B_Buttons & BUTTON_A & PreviousA_B_Buttons) == 0))) {
      JumpspringForce = -12;

      if (SMB2J_ONLY) {
        if (WorldNumber == 1 || WorldNumber == 2 || WorldNumber == 6) {
          JumpspringForce = -32;
        }
      }
    }

    if (animctrl == 4) {
      Player.y_speed = JumpspringForce;
      JumpspringAnimCtrl = 0;
    }
  }

  RelativeEnemyPosition(actor);
  EnemyGfxHandler(actor);
  OffscreenBoundsCheck(actor);
  if ((JumpspringAnimCtrl != 0) && (JumpspringTimer == 0)) {
    JumpspringTimer = 4;
    JumpspringAnimCtrl += 1;
  }
}


// SMB:b91e
// SM2MAIN:84aa
// Signature: [X, Y] -> []
void Setup_Vine(struct SMB_actor *actor, const struct SMB_block *block) {
  // NES note: Y=0x60 is passed by CheckpointEnemyID. This is a bug.
  const bool bug = !block;

  actor_activate(actor, A_VINE);

  if (!bug) {
    // Normal behavaior
    actor->x = block->x;
    actor->y &= 0xff00;
    actor->y |= block->y & 0xff;
  } else {
    // The workaround is to resolve as the variables that would be accessed in the original game.
    // If Y == 0x60, then Block_X_Position[param_2] accesses address $EF,
    // which we've designated as a temporary register used the Gfx subroutines.
    actor->x = ((Fireballs[1].y & 0xff) << 8) + rEF;
    actor->y &= 0xff00;   // The low byte of y is set to DigitModifier[3] in the original, which is always 0 unless preparing it for DigitsMathRoutine
  }

  if (VineFlagOffset == 0) {
    VineStart_Y_Position = (actor->y & 0xff);
  }

  VineObjOffset[VineFlagOffset] = actor->self_idx;
  VineFlagOffset += 1;
  Square2SoundQueue = SOUND_SQ2_VINE;
}


// SMB:b94b
// SM2MAIN:84d7
// Signature: [X] -> []
void VineObjectHandler(struct SMB_actor *actor) {
  // Note: moved actor offset check to caller

  // It's easier to assume these are the only two values.
  // It simplifies loops and lookups.
  expect(VineFlagOffset == 1 || VineFlagOffset == 2);

  const u8 checkheight = VineFlagOffset == 1 ? 0x30 : 0x60;

  if (VineHeight != checkheight) {
    if ((FrameCounter & 2) != 0) {
      sub_low_wraparound(&actor->y, 1);
      VineHeight += 1;
    }
  }

  if (VineHeight >= 8) {
    RelativeEnemyPosition(actor);
    GetEnemyOffscreenBits(actor);

    DrawVine(0);
    if (VineFlagOffset == 2) {
      DrawVine(1);
    }

    if ((Enemy_OffscreenBits & 0xc) != 0) {
      if (VineFlagOffset == 2) {
        EraseEnemyObject(&Actors[VineObjOffset[1]]);
      }
      EraseEnemyObject(&Actors[VineObjOffset[0]]);

      // NES note: these are set to 0 because EraseEnemyObject always set the A register to 0
      VineHeight = 0;
      VineFlagOffset = 0;
    }

    if (VineHeight >= 0x20) {
      // Inlined: BlockBufferCollision
      const u16 mt_x = (actor->x + 4) / 16;
      const u16 mt_y = ((actor->y & 0xff) + 16) / 16 - MT_Y_TOP_MARGIN;

      if (mt_y < 13) {
        if (get_metatile(mt_x, mt_y) == MT_0) {
          set_metatile(mt_x, mt_y, MT_SPECIAL_VINE);
        }
      }
    }
  }

  if (SMB2J_ONLY) {
    const u16 xpos = actor->x;

    const i16 diff = xpos - ScreenLeft;

    if (diff < 0 || (diff % 256) < 9) {
      actor_deactivate(actor);

      const u16 mt_x = xpos >> 4;

      for (int i = 0; i < 13; i++) {
        if (get_metatile(mt_x, i) == MT_SPECIAL_VINE) {
          set_metatile(mt_x, i, MT_0);
        }
      }
    }
  }
}


// SMB:b9bc
// SM2MAIN:8587
// Signature: [] -> []
void ProcessCannons(void) {
  if (AreaType == AREA_WATER) {
    return;
  }

  for (int i = 2; i >= 0; i--) {
    struct SMB_actor *actor = &Actors[i];

    bool chk_bb = true;

    if (!actor_is_active(actor)) {
      const u8 rng = PseudoRandomBitReg[i + 1] & (!SecondaryHardMode ? 15 : 7);

      if (rng < 6) {
        if (Cannons[rng].x >= 0x100) {
          if (Cannons[rng].timer != 0) {
            Cannons[rng].timer -= 1;
          } else if (TimerControl == 0) {
            // Fire cannon

            // Note: cannon timer is decremented after this
            Cannons[rng].timer = 14;

            actor->x = Cannons[rng].x;

            actor->y = 0x0100 + ((Cannons[rng].y - 8) & 0xff);
            actor_activate(actor, A_BULLET_BILL_CANNON);
            actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
            actor->bbox_ctrl = 9;

            chk_bb = false;
          }
        }
      }
    }

    if (chk_bb) {
      if (actor_is(actor, A_BULLET_BILL_CANNON)) {
        OffscreenBoundsCheck(actor);
        if (actor_is_active(actor)) {
          GetEnemyOffscreenBits(actor);
          BulletBillHandler(actor);
        }
      }
    }
  }
}


// SMB:ba33
// SM2MAIN:85fe
// Signature: [X] -> []
void BulletBillHandler(struct SMB_actor *actor) {
  if (TimerControl == 0) {
    if (actor_state_get_raw(actor) == ACTOR_STATE_NORMAL) {
      if ((Enemy_OffscreenBits & 0xc) == 0xc) {
        EraseEnemyObject(actor);
        return;
      }

      const struct_ncr00 sVar2 = PlayerEnemyDiff(actor);

      if (sVar2.n) {
        actor->moving_dir = DIR_RIGHT;
        actor->x_speed = 0x18;
      } else {
        actor->moving_dir = DIR_LEFT;
        actor->x_speed = -0x18;
      }

      if ((u8)(sVar2.r00 + 0x28 + sVar2.c) < 0x50) {
        EraseEnemyObject(actor);
        return;
      }
      actor_state_set_raw(actor, ACTOR_STATE_BULLETBILL_FIRING);
      actor->frame_timer = 10;
      Square2SoundQueue = SOUND_SQ2_KABOOM;
    }
    if (actor_state_is_defeated(actor)) {
      MoveD_EnemyVertically(actor);
    }
    MoveEnemyHorizontally(actor);
  }
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  GetEnemyBoundBox(actor);
  PlayerEnemyCollision(actor);
  EnemyGfxHandler(actor);
}


// SMB:ba94
// SM2MAIN:865f
// Signature: [r08] -> [C]
bool SpawnHammerObj(const struct SMB_actor *actor) {
  // Pick a random Misc object
  // Fun fact: This is not uniformly random.
  // There's a 1/16 chance of it being index 0, 1/16 of being index 8, and 1/8 for the remaining ones.
  u8 misc_idx = PseudoRandomBitReg[1] & 7;
  if (misc_idx == 0) {
    misc_idx = PseudoRandomBitReg[1] & 8;
  }

  // ofs = 4, 5, 6
  const u8 ofs = 4 + misc_idx / 3;

  // NES Note: `ofs < 6`, because the original would access Actors[6].flag (address $15) in this case,
  // which is out of bounds, yet does not overlap with other memory.
  // Address $15 is always set to 0.
  if (ofs < 6 && actor_is_active(&Actors[ofs])) {
    return false;
  }

  struct SMB_misc *misc = &Miscs[misc_idx];

  if (misc->state != 0) {
    return false;
  }

  misc->hammerenemy_offset = actor->self_idx;
  misc->state = 0x90;
  misc->bbox_ctrl = 7;
  return true;
}


// SMB:bb38
// SM2MAIN:8703
// Signature: [X] -> []
void CoinBlock(const struct SMB_block *block) {
  // NES Note: The carry flag is technically an input to this function. However, it's a bug.
  // This function is always called from a jumptable, which sets the carry flag (C) to false for jumptable indices < 0x80 (which CoinBlock always is)

  // Inlines FindEmptyMiscSlot

  JumpCoinMiscOffset = 8;

  for (int i = 8; i >= 6; i--) {
    if (Miscs[i].state == 0) {
      JumpCoinMiscOffset = i;
      break;
    }
  }

  Miscs[JumpCoinMiscOffset].x = block->x | 5;
  Miscs[JumpCoinMiscOffset].y = 0x0100 + ((block->y - 0x10) & 0xff);

  // NES Note: There's a bug where the carry flag is unmodified by FindEmptyMiscSlot.
  // It's usually set by this point, but in the below case, it's not.
  if (Miscs[8].state == 0) {
    sub_low_wraparound(&Miscs[JumpCoinMiscOffset].y, 1);
  }

  // Inlined: JCoinC
  Miscs[JumpCoinMiscOffset].y_speed = -5;
  Miscs[JumpCoinMiscOffset].state = 1;
  Square2SoundQueue = SOUND_SQ2_COIN;
  GiveOneCoin();
  CoinTallyFor1Ups += 1;
}


// SMB:bac3
// SM2MAIN:868e
// Signature: [X] -> []
static inline void ProcHammerObj(struct SMB_misc *misc) {
  if (TimerControl == 0) {
    if ((misc->state & 0x7f) < 2) {
      const u8 in_r01 = 0xf;
      imposegravity_misc(misc, 0, 0x10, in_r01, 4);

      // Inlined: MoveObjectHorizontally
      add_16_8_frac_2(&misc->x, &misc->x_frac,
                      misc->x_speed * 16);

      PlayerHammerCollision(misc);
    } else {
      // Note: this check can fail if a level has both mushroom ledges and hammer bros.
      // No level in SMB1 (or SMB2J) does. See MushroomLedge() for explanation.
      expect_is_enemyoff(misc->hammerenemy_offset);

      struct SMB_actor *owner = &Actors[misc->hammerenemy_offset];
      // owner is the wielder of the hammer.
      // It could be a hammer bro, bowser, or even a bloober (e.g. if you kill Bowser with a fireball at the end of World 6-4)

      if ((misc->state & 0x7f) == 2) {
        // SetHSpd
        misc->y_speed = -2;

        // Intended for a hammer bro, but could be other actor kinds (see above note)
        actor_state_clear_hammerbro_throw_unchecked(owner);

        expect(owner->moving_dir == DIR_RIGHT || owner->moving_dir == DIR_LEFT);

        misc->x_speed = owner->moving_dir == DIR_RIGHT ? 16 : -16;
      }

      // SetHPos
      misc->state -= 1;

      misc->x = owner->x + 2;

      misc->y = 0x0100 + ((owner->y - 10) & 0xff);
    }
  }

  GetMiscOffscreenBits(misc);
  RelativeMiscPosition(misc);
  GetMiscBoundBox(misc);
  DrawHammer(misc);
}

// SMB:bba7
// SM2MAIN:8772
// Signature: [X] -> []
static inline void ProcJumpCoin(struct SMB_misc *misc) {
  if (misc->state == 1) {
    // JCoinRun
    const u8 in_r01 = 3;
    imposegravity_misc(misc, 0, 0x50, in_r01, 6);

    if (misc->y_speed == 5) {
      misc->state += 1;
    }
  } else {
    misc->state += 1;

    misc->x += ScrollAmount;

    if (misc->state == 0x30) {
      misc->state = 0;
      return;
    }
  }

  RelativeMiscPosition(misc);
  GetMiscOffscreenBits(misc);
  GetMiscBoundBox(misc);
  JCoinGfxHandler(misc);
}

// SMB:bb96
// SM2MAIN:8761
// Signature: [] -> []
void MiscObjectsCore(void) {
  for (int i = 8; i >= 0; i--) {
    struct SMB_misc *misc = &Miscs[i];

    if (misc->state == 0) {
      continue;
    }

    if ((i8) misc->state < 0) {
      ProcHammerObj(misc);
    } else {
      ProcJumpCoin(misc);
    }
  }
}


// SMB:bbfe
// SM2MAIN:87c3
// Signature: [] -> []
void GiveOneCoin(void) {
  // Inlined: DigitsMathRoutine
  if (!opermodetask_is_titlescreen()) {
    if (SMB1_ONLY) {
      if (CurrentPlayer == 0) {
        add_to_digits_6(&CoinDigits_Player1[0], 1);
      } else {
        add_to_digits_6(&CoinDigits_Player2[0], 1);
      }
    }
    if (SMB2J_ONLY) {
      add_to_digits_6(&CoinDigits_Player1[0], 1);
    }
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
  if (!opermodetask_is_titlescreen()) {
    if (SMB1_ONLY) {
      if (CurrentPlayer == 0) {
        add_to_digits_6(&ScoreDigits_Player1[0], amount);
      } else {
        add_to_digits_6(&ScoreDigits_Player2[0], amount);
      }
    }

    if (SMB2J_ONLY) {
      add_to_digits_6(&ScoreDigits_Player1[0], amount);
    }
  }

  WriteScoreAndCoinTally();
}


// SMB:bc30
// SM2MAIN:87ed
// Signature: [] -> []
void WriteScoreAndCoinTally(void) {
  // Also called "GetSBNybbles" in the SMB1 disassembly

  if (SMB1_ONLY) {
    // Inlined: WriteDigits
    if (CurrentPlayer == 0) {
      draw_player1_coin_digits();
      draw_player1_score_digits();
    } else {
      draw_player2_coin_digits();
      draw_player2_score_digits();
    }
  }

  if (SMB2J_ONLY) {
    // Inlined: WriteDigits
    draw_player1_coin_digits();
    draw_player1_score_digits();
  }
}


// SMB:bc49
// SM2MAIN:8802
// Signature: [X] -> []
void SetupPowerUp(const struct SMB_block *block) {
  struct SMB_actor *actor = &Actors[5];

  actor->kind = A_POWERUP;
  actor->x = block->x;
  actor->y = 0x0100 + ((block->y - 8) & 0xff);
  PwrUpJmp();
}


// SMB:bc60
// SM2MAIN:8819
// Signature: [] -> []
void PwrUpJmp(void) {
  struct SMB_actor *actor = &Actors[5];

  expect(actor_is(actor, A_POWERUP));
  actor_activate(actor, A_POWERUP);
  actor_state_set_raw(actor, ACTOR_STATE_POWERUP_ACTIVE);
  actor->bbox_ctrl = 3;
  if (actor->powerup_type == POWERUP_MUSHROOM || actor->powerup_type == POWERUP_FIREFLOWER) {
    switch (Player.status) {
    case PLAYERSTATUS_SMALL:      actor->powerup_type = POWERUP_MUSHROOM; break;
    case PLAYERSTATUS_BIG:        actor->powerup_type = POWERUP_FIREFLOWER; break;
    case PLAYERSTATUS_FIREFLOWER: actor->powerup_type = POWERUP_FIREFLOWER; break;
    }
  }

  actor->sprite_powerup_draw_behind = true;

  Square2SoundQueue = SOUND_SQ2_POWERUP_BLOCK;
}


// SMB:bc85
// SM2MAIN:883e
void PowerUpObjHandler(struct SMB_actor *actor) {
  // Original signature: [] -> []
  // Note: This port accepts an argument. The original hard-coded Actors[5].

  if (actor_state_get_raw(actor) == 0) {
    return;
  }

  if (actor_state_powerup_is_emerged(actor)) {
    if (TimerControl == 0) {

      // NES note: The original SMB2J checks for powerup_type == 5,
      // but it doesn't exist.
      // This port ignores it.

      switch (actor->powerup_type) {
      case POWERUP_MUSHROOM:
      case POWERUP_1UP:
      case POWERUP_POISONSHROOM:
        // Sliding

        if (SMB1_ONLY && actor->powerup_type == POWERUP_POISONSHROOM) {
          // We can probably get rid of this, but it's here in case there are glitches in SMB1
          // that somehow set the type to 4
          break;
        }

        MoveNormalEnemy(actor);
        EnemyToBGCollisionDet(actor);
        break;

      case POWERUP_STAR:
        // Bouncing

        MoveJumpingEnemy(actor);
        EnemyJump(actor);
        break;

      case POWERUP_FIREFLOWER:
        break;
      }
    }
  } else {
    u8 counter = actor_state_get_raw(actor);

    if ((FrameCounter & 3) == 0) {
      sub_low_wraparound(&actor->y, 1);

      if (counter > 0x10) {
        counter = 0x80;
        actor->x_speed = 0x10;
        actor_state_powerup_set_emerged(actor);
        actor->sprite_powerup_draw_behind = false;
        actor->moving_dir = DIR_RIGHT;
      } else {
        counter += 1;
        actor_state_set_raw(actor, counter);
      }
    }

    if (counter < 6) {
      return;
    }
  }

  RelativeEnemyPosition(actor);
  GetEnemyOffscreenBits(actor);
  GetEnemyBoundBox(actor);
  DrawPowerUp(actor);
  PlayerEnemyCollision(actor);
  OffscreenBoundsCheck(actor);
}


// SMB:bced
// SM2MAIN:88ae
void PlayerHeadCollision(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [A, r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  struct SMB_block *block = &Blocks[BlockOffsetToggle];

  // Inlined: DestroyBlockMetatile
  draw_blank_metatile(mt_x, mt_y);

  // These are only read from BlockObjMT_Updater.
  block->mt_x = mt_x;
  block->mt_y = mt_y;

  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

  // Inlined: BlockBumpedChk

  if (metatile_is_itemblock(mt)) {
    block->state = BLOCK_STATE_BUMPED_1;
    if ((mt == MT_BRICK_2_COINS) || (mt == MT_BRICK_COINS)) {
      if (!BrickCoinTimerFlag) {
        BrickCoinTimer = 0xb;
        BrickCoinTimerFlag = true;
        block->metatile = mt;
      } else {
        block->metatile = (BrickCoinTimer == 0) ? MT_BLOCK_EMPTY : mt;
      }
    } else {
      block->metatile = MT_BLOCK_EMPTY;
    }
  } else {
    if (Player.is_small) {
      block->state = BLOCK_STATE_BUMPED_1;
      block->metatile = mt;
    } else {
      block->state = BLOCK_STATE_SHATTERED_1;
      block->metatile = MT_0;
    }
  }

  // Inlined: InitBlock_XY_Pos
  // Note: The original effectively did (Player.x + 8) & 0xfff0.
  // But this is always mt_x * 16 because mt_x = (Player.x + 8) / 16.
  // A similar story goes with the y coordinate.
  // It'd do checks with the crouching and small flags in the exact same way as the caller.
  block->x = mt_x * 16;
  block->y = (mt_y + MT_Y_TOP_MARGIN) * 16 + 0x100;

  set_metatile(mt_x, mt_y, MT_SPECIAL_BLOCKHIT);

  BlockBounceTimer = 0x10;

  if (block->state == BLOCK_STATE_BUMPED_1) {
    BumpBlock(mt_x, mt_y, mt, block);
  } else {
    BrickShatter(mt_x, mt_y, block);
  }
  BlockOffsetToggle ^= 1;
}


// SMB:bd9b
// SM2MAIN:895c
void BumpBlock(const u16 mt_x, const u16 mt_y, const enum SMB_metatile mt, struct SMB_block *block) {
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

  if (mt_y > 0) {
    const u16 mt_y_above = mt_y - 1;
    if (get_metatile(mt_x, mt_y_above) == MT_COIN) {
      bug = true;
    }
  }

  // End bug reimplementation here
#endif

  CheckTopOfBlock(mt_x, mt_y);

  Square1SoundQueue = SOUND_SQ1_BUMP;

  block->x_speed = 0;
  block->y_speed_frac = 0;
  Player.y_speed = 0;
  block->y_speed = -2;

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
    MushFlowerBlock(block);
    break;

  case MT_QUESTIONBLOCK_COIN:
  case MT_HIDDEN_1COIN:
  case MT_BRICK_2_COINS:
  case MT_BRICK_COINS:
    CoinBlock(block);
    break;

  case MT_HIDDEN_1UP:
  case MT_BRICK_2_1UP:
  case MT_BRICK_1UP:
    ExtraLifeMushBlock(block);
    break;

  case MT_BRICK_2_VINE:
  case MT_BRICK_VINE:
    VineBlock();
    break;

  case MT_BRICK_2_STAR:
  case MT_BRICK_STAR:
    StarBlock(block);
    break;

  case MT_HIDDEN_POWERUP:
    MushFlowerBlock(block);
    break;

  case MT_QUESTIONBLOCK_POISONSHROOM:
  case MT_HIDDEN_POISONSHROOM:
  case MT_BRICK_2_POISONSHROOM:
  case MT_BRICK_POISONSHROOM:
    PoisonMushBlock(block);
    break;

  default: break;
  }
}


// SMB:bdd2
// SM2MAIN:899b
// Signature: [X] -> []
void MushFlowerBlock(const struct SMB_block *block) {
  Actors[5].powerup_type = POWERUP_MUSHROOM;
  // Note: firebar_spin_direction and powerup_type occupy the same memory address in the original.
  poison_u8(Actors[5].firebar_spin_direction);
  SetupPowerUp(block);
}


// SMB:bdd5
// SM2MAIN:899e
// Signature: [X] -> []
void StarBlock(const struct SMB_block *block) {
  Actors[5].powerup_type = POWERUP_STAR;
  // Note: firebar_spin_direction and powerup_type occupy the same memory address in the original.
  poison_u8(Actors[5].firebar_spin_direction);
  SetupPowerUp(block);
}


// SMB:bdd8
// SM2MAIN:89a4
// Signature: [X] -> []
void ExtraLifeMushBlock(const struct SMB_block *block) {
  Actors[5].powerup_type = POWERUP_1UP;
  // Note: firebar_spin_direction and powerup_type occupy the same memory address in the original.
  poison_u8(Actors[5].firebar_spin_direction);
  SetupPowerUp(block);
}


// SMB:bddf
// SM2MAIN:89ab
// Signature: [] -> []
void VineBlock(void) {
  Setup_Vine(&Actors[5], &Blocks[BlockOffsetToggle]);
}


// SMB:be02
// SM2MAIN:89d3
void BrickShatter(const u16 mt_x, const u16 mt_y, struct SMB_block *block) {
  // Note: Old signature was [r02, r06, r07] -> []
  // Reworked to use metatile coordinates instead of pointer

  CheckTopOfBlock(mt_x, mt_y);

  block->is_metatile_replacement_queued = true;

  NoiseSoundQueue = SOUND_NOISE_BRICKSHATTER;

  block->x_speed = -16;

  block->y_speed = -6;
  block->y_speed_frac = 0;

  block->x_speed_2 = -16;

  block->y_speed_2 = -4;
  block->y_speed_frac_2 = 0;

  block->x_2 = block->x;
  set_16_lo(&block->y_2, block->y + 8);

  Player.y_speed = -2;

  AddToScore(5);
}


// SMB:be1f
// SM2MAIN:89f0
void CheckTopOfBlock(const u16 mt_x, const u16 mt_y) {
  // Note: Old signature was [r02, r06, r07] -> [X]
  // Reworked to use metatile coordinates instead of pointer

  if (mt_y == 0) {
    return;
  }

  const u16 mt_y_above = mt_y - 1;

  if (get_metatile(mt_x, mt_y_above) != MT_COIN) {
    return;
  }

  set_and_draw_blank_metatile(mt_x, mt_y_above);

  // Inlines SetupJumpCoin
  // Inlines FindEmptyMiscSlot

  JumpCoinMiscOffset = 8;

  for (int i = 8; i >= 6; i--) {
    if (Miscs[i].state == 0) {
      JumpCoinMiscOffset = i;
      break;
    }
  }

  // Note: The original uses a block's x coordinate to piece together the low and high bytes of the x coordinate.
  // This port represents it in an equivalent way.

  Miscs[JumpCoinMiscOffset].x = mt_x * 16 + 5;
  Miscs[JumpCoinMiscOffset].y = 0x0100 + (((mt_y_above + MT_Y_TOP_MARGIN) * 16) & 0xff);

  // NES note: carry quirk
  if (mt_x & 0x10) {
    add_low_wraparound(&Miscs[JumpCoinMiscOffset].y, 1);
  }

  // Inlined: JCoinC
  Miscs[JumpCoinMiscOffset].y_speed = -5;
  Miscs[JumpCoinMiscOffset].state = 1;
  Square2SoundQueue = SOUND_SQ2_COIN;
  GiveOneCoin();
  CoinTallyFor1Ups += 1;
}


// SMB:be70
// SM2MAIN:8a41
void BlockObjectsCore(struct SMB_block *block) {
  // Original signature: [X] -> []

  // block->state can only be: 0x00, 0x01, 0x02, 0x11, 0x12

  if (block->state == BLOCK_STATE_NONE) {
    return;
  }

  if (block->state == BLOCK_STATE_BUMPED_1 || block->state == BLOCK_STATE_BUMPED_2) {
    // Inlined: ImposeGravityBlock
    add_gravity_helper(&block->y, &block->y_frac,
                       &block->y_speed, &block->y_speed_frac,
                       0, 0x50, 0, 8);

    RelativeBlockPosition(block);
    GetBlockOffscreenBits(block);
    DrawBlock(block);

    if ((block->y & 0xf) <= 4) {
      block->is_metatile_replacement_queued = true;
      block->state = BLOCK_STATE_NONE;
    } else {
      block->state = BLOCK_STATE_BUMPED_2;
    }
  } else {
    // Inlined: ImposeGravityBlock
    add_gravity_helper(&block->y, &block->y_frac,
                       &block->y_speed, &block->y_speed_frac,
                       0, 0x50, 0, 8);

    // Inlined: MoveObjectHorizontally
    add_16_8_frac_2(&block->x, &block->x_frac,
                    block->x_speed * 16);

    // Inlined: ImposeGravityBlock
    add_gravity_helper(&block->y_2, &block->y_frac_2,
                       &block->y_speed_2, &block->y_speed_frac_2,
                       0, 0x50, 0, 8);

    // Inlined: MoveObjectHorizontally
    add_16_8_frac_2(&block->x_2,
                    &block->x_frac_2,
                    block->x_speed_2 * 16);

    RelativeBlockPosition(block);
    GetBlockOffscreenBits(block);
    DrawBrickChunks(block);

    block->state = BLOCK_STATE_SHATTERED_2;

    if (block->y < 0x100) {
      return;
    }

    if ((block->y_2 & 0xff) > 0xf0) {
      set_16_lo(&block->y_2, 0xf0);
    }

    if ((block->y & 0xff) >= 0xf0) {
      block->state = BLOCK_STATE_NONE;
    }
  }
}


// SMB:bed4
// SM2MAIN:8aa5
// Signature: [] -> []
void BlockObjMT_Updater(void) {
  if (!drawlist_is_empty()) {
    return;
  }

  struct SMB_block *block = nullptr;

  for (int i = 1; i >= 0; i--) {
    if (Blocks[i].is_metatile_replacement_queued) {
      block = &Blocks[i];
      break;
    }
  }

  if (block) {
    const enum SMB_metatile mt = block->metatile;

    const u16 mt_x = block->mt_x;
    const u16 mt_y = block->mt_y;

    set_metatile(mt_x, mt_y, mt);

    u16 x = mt_x * 2;
    u16 y = (mt_y + MT_Y_TOP_MARGIN) * 2;

    u8 *buf1 = drawlist_bgtiles_alloc(x, y + 0, 2);
    u8 *buf2 = drawlist_bgtiles_alloc(x, y + 1, 2);

    // Inlined: ReplaceBlockMetatile
    // Inlined: WriteBlockMetatile
    // Inlined: PutBlockMetatile
    switch (mt) {
    case MT_0:
      buf1[0] = BGTILE_BLANK_0;
      buf1[1] = BGTILE_BLANK_0;
      buf2[0] = BGTILE_BLANK_0;
      buf2[1] = BGTILE_BLANK_0;
      break;

    case MT_BRICK_2:
    case MT_BRICK_2_COINS:
      buf1[0] = BGTILE_BRICK_T;
      buf1[1] = BGTILE_BRICK_T;
      buf2[0] = BGTILE_BRICK;
      buf2[1] = BGTILE_BRICK;
      break;

    case MT_BRICK:
    case MT_BRICK_COINS:
      buf1[0] = BGTILE_BRICK;
      buf1[1] = BGTILE_BRICK;
      buf2[0] = BGTILE_BRICK;
      buf2[1] = BGTILE_BRICK;
      break;

    default:
      buf1[0] = BGTILE_BLOCK_EMPTY_TL;
      buf1[1] = BGTILE_BLOCK_EMPTY_TR;
      buf2[0] = BGTILE_BLOCK_EMPTY_BL;
      buf2[1] = BGTILE_BLOCK_EMPTY_BR;
      break;
    }

    Block_ResidualCounter += 1;

    block->is_metatile_replacement_queued = false;
  }
}


// SMB:bf02
// SM2MAIN:8ad3
// Signature: [X] -> [A]
i8 MoveEnemyHorizontally(struct SMB_actor *actor) {
  // Inlined: MoveObjectHorizontally

  const u8 old_x = actor->x & 0xff;

  const i32 speed_16 = actor->x_speed * 16;

  add_16_8_frac_2(&actor->x, &actor->x_frac,
                  speed_16);

  return (actor->x & 0xff) - old_x;
}


// SMB:bf09
// SM2MAIN:8ada
// Signature: [] -> [A]
i8 MovePlayerHorizontally(void) {
  if (JumpspringAnimCtrl != 0) {
    return (i8)JumpspringAnimCtrl;
  }

  // Inlined: MoveObjectHorizontally

  const u8 old_x = (Player.x & 0xff);

  const i32 speed_16 = Player.x_speed * 16;

  add_16_8_frac_2(&Player.x, &Player.x_frac,
                  speed_16);

  return (Player.x & 0xff) - old_x;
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
void MoveD_EnemyVertically(struct SMB_actor *actor) {
  if (actor_state_get_raw(actor) == ACTOR_STATE_SPINY_EGG) {
    expect_weak(actor_is(actor, A_SPINY));

    // Inlined: SetXMoveAmt
    // Inlined: ImposeGravitSprObj
    imposegravity_enemy(actor, 0, 0x20, 0, 3);
    return;
  }

  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor, 0, 0x3d, 0, 3);
}


// SMB:bf8c
// SM2MAIN:8b5d
// Signature: [X] -> []
void MoveEnemySlowVert(struct SMB_actor *actor) {
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor, 0, 0xf, 0, 2);
}


// SMB:bf92
// SM2MAIN:8b63
// Signature: [X] -> []
void MoveJ_EnemyVertically(struct SMB_actor *actor) {
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor, 0, 0x1c, 0, 3);
}


// SMB:bfb4
// SM2MAIN:8b85
// Signature: [X] -> []
void MovePlatformDown(struct SMB_actor *actor) {
  const u8 bVar1 = actor_is(actor, A_LARGEPLATFORM_DROP) ? 9 : 5;
  imposegravity_enemy(actor, 0, bVar1, 10, 3);
}


// SMB:bfb7
// SM2MAIN:8b88
// Signature: [X] -> []
void MovePlatformUp(struct SMB_actor *actor) {
  const u8 bVar1 = actor_is(actor, A_LARGEPLATFORM_DROP) ? 9 : 5;
  imposegravity_enemy(actor, 1, bVar1, 10, 3);
}


// SMB:c047
// SM2MAIN:8c23
// Signature: [X] -> []
void EnemiesAndLoopsCore(struct SMB_actor *actor) {
  struct SMB_actor *actor_original;
  if (actor_get_duplicate_backref(actor, &actor_original)) {
    // Deactivate the duplicate actor if the original is deactivated
    if (!actor_is_active(actor_original)) {
      actor_deactivate(actor);
    }
    return;
  }

  if (actor_is_active(actor)) {
    RunEnemyObjectsCore(actor);
    return;
  }

  if ((AreaParserTaskNum & 7) == 7) {
    return;
  }

  while (ProcLoopCommand(actor)) {
  }
}


static void CheckFrenzyBuffer(struct SMB_actor *actor) {
  enum SMB_actor_kind kind = EnemyFrenzyBuffer;
  if (EnemyFrenzyBuffer == FRENZYBUFFER_EMPTY) {
    if (VineFlagOffset != 1) {
      return;
    }
    kind = A_VINE;
  }
  actor->kind = kind;
  // Inlined: InitEnemyObject
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
  CheckpointEnemyID(actor);
}

bool ProcLoopCommand(struct SMB_actor *actor) {
  if (LoopCommand != 0 && (AreaDrawCursorRight_X & 0xf0) == 0) {
    int i;
    bool do_loopback = false;

    for (i = SMB1_2J_SWITCH(11,12)-1; i >= 0; i--) {
      const usize idx = (usize)i;
      if (WorldNumber == get_LoopCmdWorldNumber(idx)) {
        if ((AreaDrawCursorRight_X >> 8) == get_LoopCmdPageNumber(idx)) {
          break;
        }
      }
    }

    if (i >= 0) {
      LoopCommand = 0;

      const usize idx = (usize)i;

      const bool cond2 = (Player.y & 0xff) == get_LoopCmdYPosition(idx) && Player.state == PLAYERSTATE_ONGROUND;

      if (SMB1_ONLY && WorldNumber != 6) {
        if (!cond2) {
          do_loopback = true;
        }
        MultiLoopPassCntr = 0;
        MultiLoopCorrectCntr = 0;
      } else {
        if (cond2) {
          MultiLoopCorrectCntr += 1;
        }

        MultiLoopPassCntr += 1;

        u8 cmp_val = 3;

        if (SMB2J_ONLY) {
          cmp_val = get_MultiLoopCount(idx);
        }

        if (MultiLoopPassCntr == cmp_val) {
          if (MultiLoopCorrectCntr != cmp_val) {
            do_loopback = true;
          }
          MultiLoopPassCntr = 0;
          MultiLoopCorrectCntr = 0;
        }
      }

      if (do_loopback) {
        // Inlined: ExecGameLoopback
        Player.x -= 0x400;
        AreaDrawCursorRight_X -= 0x0400;

        ScreenLeft -= 0x400;
        ScreenRight -= 0x400;

        ActorDataIndex = 0;

        const u8 offset = get_AreaDataOfsLoopback(idx);
        expect(offset % 2 == 0);
        AreaDataIndex = offset / 2;
        KillAllEnemies();
      }
    }
  }

  if (EnemyFrenzyQueue != FRENZYQUEUE_EMPTY) {
    actor_activate(actor, EnemyFrenzyQueue);
    actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
    EnemyFrenzyQueue = FRENZYQUEUE_EMPTY;
    // Inlined: InitEnemyObject
    actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
    CheckpointEnemyID(actor);
    return false;
  }

  struct SMB_area_actorobject *obj = nullptr;

  if (ActorDataIndex < ActiveArea.num_actorobjects) {
    obj = &ActiveArea.actorobjects[ActorDataIndex];
  }

  if (!obj) {
    CheckFrenzyBuffer(actor);
    return false;
  }

  if (actor->self_idx >= 5) {
    if (obj->kind == AOA_ACTOR && obj->actor_kind != A_POWERUP) {
      return false;
    }

    // This is likely unintentional.
    // The original code compares two bytes, regardless of the kind of object.
    // This also includes AOA_GOTOPAGE.
    // The biggest pageloc value in original SMB1 and SMB2J is 0x18, so this always runs except for glitched levels.
    if (obj->kind == AOA_GOTOPAGE && obj->pageloc != 0x2e) {
      return false;
    }
  }

  if (obj->kind == AOA_GOTOPAGE) {
    ActorDataIndex += 1;
    return true;
  }

  actor->x = obj->x;

  const u16 sr = ScreenRight;
  const u16 ex = actor->x;

  if (ex >= sr) {
    const u16 sr_ahead = ((sr + 0x30) / 16) * 16;

    if (ex > sr_ahead) {
      CheckFrenzyBuffer(actor);
      return false;
    }

    actor->y = obj->y;
  }

  if (obj->kind == AOA_JUMP) {
    bool cond = WorldNumber == obj->world_number;

    if (SMB2J_ONLY) {
      cond |= WorldNumber == 8;
    }

    if (cond) {
      expect(load_area_from_areapointer(&LoadedArea, get_canonical_worldnumber(), AreaNumber, obj->area_pointer));

      EntrancePage = obj->entrance_page;
    }

    ActorDataIndex += 1;

    return false;
  }

  // obj->hardmode --> SecondaryHardMode

  if (!obj->hardmode || SecondaryHardMode) {
    if (ex >= sr) {
      if (obj->num_actors > 1) {
        // Inlined: HandleGroupEnemies

        enum SMB_actor_kind kind = obj->actor_kind;

        if (PrimaryHardMode && kind == A_GOOMBA) {
          kind = A_BUZZY_BEETLE;
        }

        u16 xpos = ScreenRight;

        for (usize i = 0; i < obj->num_actors; i++) {
          struct SMB_actor *other = actors_get_first_empty_slot_nonpowerup();

          if (other) {
            other->x = xpos;
            other->y = obj->group_y;

            actor_activate(other, kind);
            CheckpointEnemyID(other);

            xpos += 0x18;
          }
        }
      } else {
        enum SMB_actor_kind kind = obj->actor_kind;

        if (PrimaryHardMode && kind == A_GOOMBA) {
          kind = A_BUZZY_BEETLE;
        }

        actor_activate(actor, kind);
        // Inlined: InitEnemyObject
        actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
        CheckpointEnemyID(actor);
        if (!actor_is_active(actor)) {
          return false;
        }
      }
    }
  }

  ActorDataIndex += 1;

  return false;
}


// SMB:c26c
// SM2MAIN:8e50
// Signature: [X] -> []
void CheckpointEnemyID(struct SMB_actor *actor) {
  if (actor_is_enemy(actor)) {
    add_low_wraparound(&actor->y, 8);
    actor->offscr_bits_masked = 1;
  }

  switch (actor->kind) {
  case A_GREEN_KOOPA:
    InitNormalEnemy(actor);
    return;

  case A_RED_KOOPA_GREENLIKE:
    InitNormalEnemy(actor);
    return;

  case A_BUZZY_BEETLE:
    InitNormalEnemy(actor);
    return;

  case A_RED_KOOPA:
    InitRedKoopa(actor);
    return;

  case A_GREEN_KOOPA_GLITCH:
    return;

  case A_PIRANHA_PLANT_UPSIDEDOWN:
    InitPiranhaPlant(actor);
    return;

  case A_HAMMER_BRO:
    InitHammerBro(actor);
    return;

  case A_GOOMBA:
    InitGoomba(actor);
    return;

  case A_BLOOBER:
    InitBloober(actor);
    return;

  case A_BULLET_BILL:
    InitBulletBill(actor);
    return;

  case A_GREEN_PARATROOPA_INPLACE:
    return;

  case A_CHEEPCHEEP_GRAY:
    InitCheepCheep(actor);
    return;

  case A_CHEEPCHEEP_RED:
    InitCheepCheep(actor);
    return;

  case A_PODOBOO:
    InitPodoboo(actor);
    return;

  case A_PIRANHA_PLANT:
    InitPiranhaPlant(actor);
    return;

  case A_GREEN_PARATROOPA:
    InitJumpGPTroopa(actor);
    return;

  case A_RED_PARATROOPA:
    InitRedPTroopa(actor);
    return;

  case A_GREEN_PARATROOPA_HORIZONTAL:
    InitHorizFlySwimEnemy(actor);
    return;

  case A_LAKITU:
    InitLakitu(actor);
    return;

  case A_SPINY:
    InitEnemyFrenzy(actor);
    return;

  case A_UNK_0x13:
    return;

  case A_FLYING_CHEEPCHEEP:
    InitEnemyFrenzy(actor);
    return;

  case A_BOWSER_FLAME:
    InitEnemyFrenzy(actor);
    return;

  case A_FIREWORKS:
    InitEnemyFrenzy(actor);
    return;

  case A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY:
    InitEnemyFrenzy(actor);
    return;

  case A_STOP_FRENZY:
    EndFrenzy(actor);
    return;

  case A_UNK_0x19:
    return;

  case A_UNK_0x1A:
    return;

  case A_FIREBAR_1:
    InitShortFirebar(actor);
    return;

  case A_FIREBAR_2:
    InitShortFirebar(actor);
    return;

  case A_FIREBAR_3:
    InitShortFirebar(actor);
    return;

  case A_FIREBAR_4:
    InitShortFirebar(actor);
    return;

  case A_FIREBAR_5:
    InitLongFirebar(actor);
    return;

  case A_FIREBAR_6:
    return;

  case A_FIREBAR_7:
    return;

  case A_FIREBAR_8:
    return;

  case A_UNK_0x23:
    return;

  case A_LARGEPLATFORM_BALANCE:
    InitBalPlatform(actor);
    return;

  case A_LARGEPLATFORM_Y_MOVING:
    InitVertPlatform(actor);
    return;

  case A_LARGEPLATFORM_LIFT1:
    LargeLiftUp(actor);
    return;

  case A_LARGEPLATFORM_LIFT2:
    LargeLiftDown(actor);
    return;

  case A_LARGEPLATFORM_X_MOVING:
    InitHoriPlatform(actor);
    return;

  case A_LARGEPLATFORM_DROP:
    InitDropPlatform(actor);
    return;

  case A_LARGEPLATFORM_RIGHT:
    InitHoriPlatform(actor);
    return;

  case A_SMALLPLATFORM_1:
    PlatLiftUp(actor);
    return;

  case A_SMALLPLATFORM_2:
    PlatLiftDown(actor);
    return;

  case A_BOWSER:
    InitBowser(actor);
    return;

  case A_POWERUP:
    PwrUpJmp();
    return;

  case A_VINE:
    // NES note: Y is set to 0x60 by the jump engine and used by Setup_Vine. This is a bug.
    // The bug is worked around in Setup_Vine.
    // This port indicates the bug with a null pointer.
    Setup_Vine(actor, nullptr);
    return;

  case A_FLAGPOLE:
    return;

  case A_STARFLAG:
    return;

  case A_JUMPSPRING:
    return;

  case A_BULLET_BILL_CANNON:
    return;

  case A_WARPZONE:
    return;

  case A_RETAINER:
    InitRetainerObj(actor);
    return;

  case A_UNK_0x36:
    return;

  case A_INVALID:
   unreachable();
  }
}


// SMB:c2f1
// SM2MAIN:8ed5
// Signature: [X] -> []
void InitGoomba(struct SMB_actor *actor) {
  InitNormalEnemy(actor);
  SmallBBox(actor);
}


// SMB:c2f7
// SM2MAIN:8edb
// Signature: [X] -> []
void InitPodoboo(struct SMB_actor *actor) {
  actor->y = 0x0202;
  actor->interval_timer = 1;
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
  SmallBBox(actor);
}


// SMB:c307
// SM2MAIN:8eeb
// Signature: [X] -> []
void InitRetainerObj(struct SMB_actor *actor) {
  set_16_lo(&actor->y, 0xb8);
}


// SMB:c30e
// SM2MAIN:8ef2
// Signature: [X] -> []
void InitNormalEnemy(struct SMB_actor *actor) {
  actor->x_speed = PrimaryHardMode ? -12 : -8;
  actor->bbox_ctrl = 3;
  actor->moving_dir = DIR_LEFT;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
}


// SMB:c31e
// SM2MAIN:8f02
// Signature: [X] -> []
void InitRedKoopa(struct SMB_actor *actor) {
  InitNormalEnemy(actor);
  actor_state_set_raw(actor, ACTOR_STATE_FALLING);
}


// SMB:c328
// SM2MAIN:8f0c
// Signature: [X] -> []
void InitHammerBro(struct SMB_actor *actor) {
  actor->hammer_throwing_timer = 0;
  actor->x_speed = 0;

  bool set_timer = true;

  if (SMB2J_ONLY) {
    if (WorldNumber >= 6) { set_timer = false; }
  }

  if (set_timer) {
    actor->interval_timer = !SecondaryHardMode ? 0x80 : 0x50;
  }

  actor->bbox_ctrl = 0xb;
  actor->moving_dir = DIR_LEFT;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
}


// SMB:c33d
// SM2MAIN:8f28
// Signature: [X] -> []
void InitHorizFlySwimEnemy(struct SMB_actor *actor) {
  actor->x_speed = 0;
  actor->bbox_ctrl = 3;
  actor->moving_dir = DIR_LEFT;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
}


// SMB:c342
// SM2MAIN:8f2d
// Signature: [X] -> []
void InitBloober(struct SMB_actor *actor) {
  actor->bloober_move_speed = 0;
  SmallBBox(actor);
}


// SMB:c346
// SM2MAIN:8f31
// Signature: [X] -> []
void SmallBBox(struct SMB_actor *actor) {
  actor->bbox_ctrl = 9;
  actor->moving_dir = DIR_LEFT;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;

  // NES note: register A is set to 0. some callers use this.
}


// SMB:c34a
// SM2MAIN:8f35
// Signature: [X] -> []
void InitRedPTroopa(struct SMB_actor *actor) {
  i8 cVar1 = 0x30;
  actor->redptroopa_orig_x = (actor->y & 0xff);
  if ((actor->y & 0xff) >= 0x80) {
    cVar1 = -0x20;
  }

  // NES note: Carry flag is set to 0 by the caller. ADC without carry is here.
  actor->redptroopa_center_y = cVar1 + (actor->y & 0xff);

  actor->bbox_ctrl = 3;
  actor->moving_dir = DIR_LEFT;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
}


// SMB:c36b
// SM2MAIN:8f56
// Signature: [X] -> []
void InitBulletBill(struct SMB_actor *actor) {
  actor->moving_dir = DIR_LEFT;
  actor->bbox_ctrl = 9;
}


// SMB:c375
// SM2MAIN:8f60
// Signature: [X] -> []
void InitCheepCheep(struct SMB_actor *actor) {
  SmallBBox(actor);
  actor->cheepcheep_move_mflag = PseudoRandomBitReg[actor->self_idx] & 0x10;
  actor->cheepcheep_orig_y = (actor->y & 0xff);
}


// SMB:c385
// SM2MAIN:8f70
// Signature: [X] -> []
void InitLakitu(struct SMB_actor *actor) {
  if (EnemyFrenzyBuffer == FRENZYBUFFER_EMPTY) {
    SetupLakitu(actor);
  } else {
    EraseEnemyObject(actor);
  }
}


// SMB:c38a
// SM2MAIN:8f75
// Signature: [X] -> []
void SetupLakitu(struct SMB_actor *actor) {
  LakituReappearTimer = 0;
  InitHorizFlySwimEnemy(actor);
  actor->bbox_ctrl = 3;
}


// SMB:c3a4
// SM2MAIN:8f8f
// Signature: [X] -> []
void LakituAndSpinyHandler(struct SMB_actor *actor) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  if (actor->self_idx >= 5) {
    return;
  }

  static const u8 diff_adjust[3][4] = {
    { 0x26, 0x2c, 0x32, 0x38 },
    { 0x20, 0x22, 0x24, 0x26 },
    { 0x13, 0x14, 0x15, 0x16 },
  };

  FrenzyEnemyTimer = 0x80;

  for (int i = 4; i >= 0; i--) {
    struct SMB_actor *other = &Actors[i];

    if (actor_is(other, A_LAKITU)) {
      if ((Player.y & 0xff) < 0x2c) {
        return;
      }
      if (!actor_state_is_lakitu_normal(other)) {
        return;
      }

      actor->x = other->x;
      actor->y = 0x0100 + ((other->y - 8) & 0xff);

      const u8 rng = PseudoRandomBitReg[actor->self_idx] & 3;

      PlayerLakituDiff(actor,
                       diff_adjust[0][rng],
                       diff_adjust[1][rng],
                       diff_adjust[2][rng]);

      SmallBBox(actor);
      actor->x_speed = 0;
      actor->moving_dir = DIR_RIGHT;
      actor->y_speed = -3;
      expect(actor_is(actor, A_SPINY));
      actor_activate(actor, A_SPINY);
      actor_state_set_raw(actor, ACTOR_STATE_SPINY_EGG);
      return;
    }
  }

  LakituReappearTimer += 1;
  if (LakituReappearTimer > SMB1_2J_SWITCH(6, 2)) {
    for (int i = 4; i >= 0; i--) {
      struct SMB_actor *other = &Actors[i];

      if (!actor_is_active(other)) {
        actor_state_set_raw(other, ACTOR_STATE_NORMAL);
        other->kind = A_LAKITU;
        SetupLakitu(other);
        u8 bVar1 = 0x20;

        if (SMB2J_ONLY) {
          if (HardWorldFlag || WorldNumber >= 6) {
            bVar1 = 0x60;
          }
        }

        PutAtRightExtent(bVar1, other);
        expect(actor_is(other, A_LAKITU));
        actor_activate(other, A_LAKITU);
        return;
      }
    }
  }
}


// SMB:c459
// SM2MAIN:9052
// Signature: [X] -> []
void InitLongFirebar(struct SMB_actor *actor) {
  // Inlined: DuplicateEnemyObj

  struct SMB_actor *dup_actor = actors_get_first_empty_slot();

  // NES note: The original does not bounds-check the empty slot.
  // If all slots are non-empty, it attempts to access the out-of-bounds Actors[6].
  // Actors[6].flags (address $15) is initially 0 (empty) in the original.
  // This function would then write fields in Actors[6].
  // I'm unsure what the effects of this are, so don't allow it.
  expect(dup_actor);

  DuplicateObj_Offset = dup_actor->self_idx;

  actor_set_duplicate_backref(dup_actor, actor);

  dup_actor->x = actor->x;
  dup_actor->y = 0x0100 + (actor->y & 0xff);

  expect(actor_is(actor, A_FIREBAR_5));
  actor_activate(actor, A_FIREBAR_5);

  InitShortFirebar(actor);
}


// SMB:c45c
// SM2MAIN:9055
// Signature: [X] -> []
void InitShortFirebar(struct SMB_actor *actor) {
  i8 speed;
  u8 dir;

  switch (actor->kind) {
  case A_FIREBAR_1: speed = 0x28; dir = 0; break;
  case A_FIREBAR_2: speed = 0x38; dir = 0; break;
  case A_FIREBAR_3: speed = 0x28; dir = 16; break;
  case A_FIREBAR_4: speed = 0x38; dir = 16; break;
  case A_FIREBAR_5: speed = 0x28; dir = 0; break;
  default: unreachable(); break;
  }

  actor->firebar_spin_state_low = 0;
  actor->firebar_spin_speed = speed;
  actor->firebar_spin_direction = dir;

  // Note: firebar_spin_direction and powerup_type occupy the same memory address in the original.
  poison_u8_enum(actor->powerup_type, enum SMB_powerup);

  add_low_wraparound(&actor->y, 4);

  actor->x += 4;

  actor->bbox_ctrl = 3;
}


// SMB:c4a8
// SM2MAIN:90a1
// Signature: [X] -> []
void InitFlyingCheepCheep(struct SMB_actor *actor) {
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

  const u8 rng0 = PseudoRandomBitReg[actor->self_idx];
  const u8 rng1 = PseudoRandomBitReg[actor->self_idx + 1];

  SmallBBox(actor);

  FrenzyEnemyTimer = timer_lookup[rng1 & 3];

  if (actor->self_idx >= (SecondaryHardMode ? 4 : 3)) {
    return;
  }

  // This access would be out of bounds if defined earlier
  const u8 rng2 = PseudoRandomBitReg[actor->self_idx + 2];

  actor->y_speed = -5;

  u8 currng = rng0 & 3;
  u8 idx = 0;

  if (Player.x_speed == 0) {
    idx = 0;
  } else if (Player.x_speed > 0 && Player.x_speed <= 0x18) {
    idx = 1;
  } else {
    idx = 2;
  }

  actor->x_speed = speed_lookup[idx][currng];
  actor->moving_dir = DIR_RIGHT;

  if (Player.x_speed == 0) {
    if ((rng1 & 3) != 0) {
      currng = rng2 & 3;
      idx = (rng2 >> 2) & 3;
    }

    if (currng >= 2) {
      actor->x_speed *= -1;
      actor->moving_dir += 1;
    }
  }

  actor->x = Player.x;

  if (currng < 2) {
    actor->x -= position_lookup[idx][currng];
  } else {
    actor->x += position_lookup[idx][currng];
  }

  expect(actor_is(actor, A_FLYING_CHEEPCHEEP));
  actor_activate(actor, A_FLYING_CHEEPCHEEP);

  actor->y = 0x0100 + SPRITE_Y_OFFSCREEN;
}


// SMB:c549
// SM2MAIN:9142
// Signature: [X] -> []
void InitBowser(struct SMB_actor *actor) {
  if (SMB2J_ONLY) {
    for (int i = 0; i < 5; i++) {
      struct SMB_actor *other = &Actors[i];

      if (i == actor->self_idx) {
        continue;
      }
      if (actor_is(other, A_BOWSER)) {
        other->kind = A_GREEN_KOOPA;
        actor_deactivate(other);
      }
    }
  }

  // Inlined: DuplicateEnemyObj

  struct SMB_actor *dup_actor = actors_get_first_empty_slot();

  // NES note: The original does not bounds-check the empty slot.
  // If all slots are non-empty, it attempts to access the out-of-bounds Actors[6].
  // Actors[6].flags (address $15) is initially 0 (empty) in the original.
  // This function would then write fields in Actors[6].
  // I'm unsure what the effects of this are, so don't allow it.
  expect(dup_actor);

  DuplicateObj_Offset = dup_actor->self_idx;

  actor_set_duplicate_backref(dup_actor, actor);

  dup_actor->x = actor->x;
  dup_actor->y = 0x0100 + (actor->y & 0xff);

  expect(actor_is(actor, A_BOWSER));
  actor_activate(actor, A_BOWSER);

  BowserBodyControls = 0;
  BridgeCollapseOffset = 0;
  BowserOrigXPos = actor->x & 0xff;
  BowserFireBreathTimer = 0xdf;
  BowserFront_Offset = actor->self_idx;
  actor->moving_dir = 0xdf;
  BowserFeetCounter = 0x20;
  actor->frame_timer = 0x20;
  BowserHitPoints = 5;
  BowserMovementSpeed = 2;
}

static inline u8 flame_y_pos(u8 index) {
  static const u8 flame_y_pos_data[4] = {
    0x90, 0x80, 0x70, 0x90
  };
  return flame_y_pos_data[index & 3];
}

// SMB:c5a3
// SM2MAIN:91b4
// Signature: [X] -> []
void InitBowserFlame(struct SMB_actor *actor) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  struct SMB_actor *bowser_front = &Actors[BowserFront_Offset];

  actor->y_speed_frac = 0;
  NoiseSoundQueue |= SOUND_NOISE_BOWSERFLAME;

  if (!actor_is(bowser_front, A_BOWSER)) {
    const u8 bVar1 = SetFlameTimer();
    FrenzyEnemyTimer = bVar1 + 0x20;
    if (SecondaryHardMode) {
      FrenzyEnemyTimer = bVar1 + 0x10;
    }

    const u8 rng = PseudoRandomBitReg[actor->self_idx] & 3;
    actor->bowser_flame_rng = rng;
    PutAtRightExtent(flame_y_pos(rng), actor);
    expect(actor_is(actor, A_BOWSER_FLAME));
    actor_activate(actor, A_BOWSER_FLAME);
    return;
  }
  const u8 rng = PseudoRandomBitReg[actor->self_idx] & 3;

  actor->x = bowser_front->x;
  sub_low_wraparound(&actor->x, 0xe);

  actor->y = 0x0100 + ((bowser_front->y + 8) & 0xff);
  actor->y_speed_frac = (actor->y & 0xff) <= flame_y_pos(rng) ? 1 : -1;

  actor->bowser_flame_rng = rng;
  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
  actor->bbox_ctrl = 8;
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
  expect(actor_is(actor, A_BOWSER_FLAME));
  actor_activate(actor, A_BOWSER_FLAME);
  actor->x_frac = 0;
}


// SMB:c5d8
// SM2MAIN:91e9
// Signature: [A, X] -> []
void PutAtRightExtent(const u8 param_1, struct SMB_actor *actor) {
  u16 xpos = ScreenRight;
  xpos += 0x20;

  actor->x = xpos;

  actor->y = 0x0100 + param_1;

  actor->bbox_ctrl = 8;

  actor->x_frac = 0;
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);

  // NES note: The "A" register is set to 0 here. Used by BulletBillCheepCheep

  // Note: This port sets Actors.flag outside of this call
}


// SMB:c63d
// SM2MAIN:924e
// Signature: [X] -> []
void InitFireworks(struct SMB_actor *actor) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  FrenzyEnemyTimer = 0x20;
  FireworksCounter -= 1;

  struct SMB_actor *starflag = nullptr;

  // Find the star flag object
  for (int i = 5; i >= 0; i--) {
    if (actor_is(&Actors[i], A_STARFLAG)) {
      starflag = &Actors[i];
      break;
    }
  }

  assert_smb_crashbug(starflag, "A star flag object should exist. If not, the original game would loop infinitely or do something weird here");

  // The starflag actor state is set such that the initial counter puts us
  // at the end of the lookup (the 6th item).
  // It goes backwards as the counter decrements.
  // The mod 6 is not in the original, but is there for safety.
  const u8 j = (FireworksCounter + actor_state_get_raw(starflag)) % 6;

  static const u8 xpos_lookup[6] = { 0x00, 0x30, 0x60, 0x60, 0x00, 0x20 };
  static const u16 ypos_lookup[6] = { 0x160, 0x140, 0x170, 0x140, 0x160, 0x130 };

  actor->x = starflag->x + xpos_lookup[j] - 0x30;
  actor->y = ypos_lookup[j];

  expect(actor_is(actor, A_FIREWORKS));
  actor_activate(actor, A_FIREWORKS);

  actor->explosion_gfx_counter = 0;
  actor->explosion_timer_counter = 8;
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
void BulletBillCheepCheep(struct SMB_actor *actor) {
  if (FrenzyEnemyTimer != 0) {
    return;
  }

  enum SMB_actor_kind actor_kind;

  if (AreaType == AREA_WATER) {
    // Auto-appearing cheep cheeps (in SMB1 2-2 and 7-2)

    if (actor->self_idx >= 3) {
      return;
    }

    // Spawn a random cheep-cheep

    bool red_cheepcheep = PseudoRandomBitReg[actor->self_idx] >= 0xaa;

    if (WorldNumber != 1) {
      red_cheepcheep = !red_cheepcheep;
    }

    actor_kind = red_cheepcheep ? A_CHEEPCHEEP_RED : A_CHEEPCHEEP_GRAY;
  } else {
    // Auto-appearing bullet bills (in SMB1 5-3 and 6-3)

    // Prevent too many bullet bills from being spawned
    for (int i = 0; i < 5; i++) {
      struct SMB_actor *other = &Actors[i];

      if (actor_is_active(other) && actor_is(other, A_BULLET_BILL)) {
        return;
      }
    }

    // Bullet sound
    Square2SoundQueue |= SOUND_SQ2_KABOOM;

    // Spawn a bullet bill
    actor_kind = A_BULLET_BILL;
  }

  const u8 rng_bag = random_from_bag(PseudoRandomBitReg[actor->self_idx], &BitMFilter);

  // Inlining Enemy17YPosData, because it's only used in this subroutine
  static const u8 ypos_lookup[8] = {
    0x40, 0x30, 0x90, 0x50, 0x20, 0x60, 0xa0, 0x70
  };

  PutAtRightExtent(ypos_lookup[rng_bag], actor);
  actor_activate(actor, actor_kind);
  actor->y_frac = 0;

  FrenzyEnemyTimer = 0x20;
  CheckpointEnemyID(actor);
}


// SMB:c787
// SM2MAIN:9398
// Signature: [X] -> []
void InitPiranhaPlant(struct SMB_actor *actor) {
  // NES note: SMB2J sets EnemyAttributeData[13] to give the plants a different color on hard worlds,
  // but this port moves the logic into EnemyGfxHandler

  if (SMB2J_ONLY) {
    PiranhaPlantCompareOperand = 0x13;
    if (!HardWorldFlag && WorldNumber < 3) {
      PiranhaPlantCompareOperand = 0x21;
    }
  }
  actor->x_speed = 1;
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
  actor->piranha_plant_move_flag = 0;
  actor->piranha_plant_down_y = (actor->y & 0xff);
  actor->piranha_plant_up_y = (actor->y & 0xff) - 0x18;
  actor->bbox_ctrl = 9;
}


// SMB:c7a0
// SM2MAIN:93d5
// Signature: [X] -> []
void InitEnemyFrenzy(struct SMB_actor *actor) {
  EnemyFrenzyBuffer = actor->kind;

  if (actor->kind == A_SPINY) {
    LakituAndSpinyHandler(actor);
    return;
  }
  if (actor->kind == A_UNK_0x13) {
    return;
  }
  if (actor->kind == A_FLYING_CHEEPCHEEP) {
    InitFlyingCheepCheep(actor);
    return;
  }
  if (actor->kind == A_BOWSER_FLAME) {
    InitBowserFlame(actor);
    return;
  }
  if (actor->kind == A_FIREWORKS) {
    InitFireworks(actor);
    return;
  }
  if (actor->kind == A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY) {
    BulletBillCheepCheep(actor);
    return;
  }
  jmpengine_overflow(actor->kind - A_SPINY);
}


// SMB:c7b8
// SM2MAIN:93ed
// Signature: [X] -> []
void EndFrenzy(struct SMB_actor *actor) {
  for (int i = 0; i < 6; i++) {
    struct SMB_actor *lakitu = &Actors[i];

    if (actor_is(lakitu, A_LAKITU)) {
      actor_state_set_lakitu_leaving(lakitu);
    }
  }

  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
  actor_deactivate(actor);
}


// SMB:c7d1
// SM2MAIN:9406
// Signature: [X] -> []
void InitJumpGPTroopa(struct SMB_actor *actor) {
  actor->moving_dir = DIR_LEFT;
  actor->x_speed = SMB1_2J_SWITCH(-8, -12);
  actor->bbox_ctrl = 3;
}


// SMB:c7df
// SM2MAIN:9414
// Signature: [X] -> []
void InitBalPlatform(struct SMB_actor *actor) {
  sub_low_wraparound(&actor->y, 2);
  if (!SecondaryHardMode) {
    PosPlatform(actor, 2);
  }

  actor_state_set_raw(actor, (u8)BalPlatformAlignment);

  if (BalPlatformAlignment < 0) {
    BalPlatformAlignment = (i8)actor->self_idx;
  } else {
    BalPlatformAlignment = -1;
  }

  actor->moving_dir = 0;
  PosPlatform(actor, 0);
  InitDropPlatform(actor);
}


// SMB:c803
// SM2MAIN:9438
// Signature: [X] -> []
void InitDropPlatform(struct SMB_actor *actor) {
  actor->platform_collision_flag = 0xff;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
  // Inlined: SPBBox
  actor->bbox_ctrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c80b
// SM2MAIN:9440
// Signature: [X] -> []
void InitHoriPlatform(struct SMB_actor *actor) {
  actor->xmove_secondary_counter = 0;
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
  // Inlined: SPBBox
  actor->bbox_ctrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c812
// SM2MAIN:9447
// Signature: [X] -> []
void InitVertPlatform(struct SMB_actor *actor) {
  i8 bVar1 = (i8)(actor->y & 0xff);
  if (bVar1 >= 0) {
    actor->yplatform_top_y = (u8)bVar1;
    actor->yplatform_center_y = (actor->y & 0xff) + 0x40;
  } else {
    actor->yplatform_top_y = (u8)-bVar1;
    actor->yplatform_center_y = (actor->y & 0xff) - 0x40;
  }
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
  // Inlined: SPBBox
  actor->bbox_ctrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c83f
// SM2MAIN:9474
// Signature: [X] -> []
void LargeLiftUp(struct SMB_actor *actor) {
  PlatLiftUp(actor);
  // Inlined: SPBBox
  actor->bbox_ctrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c845
// SM2MAIN:947a
// Signature: [X] -> []
void LargeLiftDown(struct SMB_actor *actor) {
  PlatLiftDown(actor);
  // Inlined: SPBBox
  actor->bbox_ctrl = (AreaType != AREA_CASTLE && !SecondaryHardMode) ? 6 : 5;
}


// SMB:c84b
// SM2MAIN:9480
// Signature: [X] -> []
void PlatLiftUp(struct SMB_actor *actor) {
  actor->y_speed_frac = 0x10;
  actor->y_speed = -1;
  PosPlatform(actor, 1);
  actor->bbox_ctrl = 4;
}


// SMB:c857
// SM2MAIN:948c
// Signature: [X] -> []
void PlatLiftDown(struct SMB_actor *actor) {
  actor->y_speed_frac = -0x10;
  actor->y_speed = 0;
  PosPlatform(actor, 1);
  actor->bbox_ctrl = 4;
}


// SMB:c871
// SM2MAIN:94a6
// Signature: [X, Y] -> []
void PosPlatform(struct SMB_actor *actor, const u8 param_2) {
  static const i16 pos_lookup[3] = {8, 12, -8 };

  const i16 pos = pos_lookup[param_2];

  actor->x += pos;
}


// SMB:c882
// SM2MAIN:94b7
// Signature: [r08] -> []
void RunEnemyObjectsCore(struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GREEN_KOOPA_GLITCH:
  case A_PIRANHA_PLANT_UPSIDEDOWN:
  case A_HAMMER_BRO:
  case A_GOOMBA:
  case A_BLOOBER:
  case A_BULLET_BILL:
  case A_GREEN_PARATROOPA_INPLACE:
  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_PODOBOO:
  case A_PIRANHA_PLANT:
  case A_GREEN_PARATROOPA:
  case A_RED_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
  case A_LAKITU:
  case A_SPINY:
  case A_UNK_0x13:
  case A_FLYING_CHEEPCHEEP:
    RunNormalEnemies(actor);
    break;

  case A_BOWSER_FLAME:
    RunBowserFlame(actor);
    break;

  case A_FIREWORKS:
    RunFireworks(actor);
    break;

  case A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY:
    break;

  case A_STOP_FRENZY:
    break;

  case A_UNK_0x19:
    break;

  case A_UNK_0x1A:
    break;

  case A_FIREBAR_1:
  case A_FIREBAR_2:
  case A_FIREBAR_3:
  case A_FIREBAR_4:
  case A_FIREBAR_5:
  case A_FIREBAR_6:
  case A_FIREBAR_7:
  case A_FIREBAR_8:
    RunFirebarObj(actor);
    break;

  case A_UNK_0x23:
    break;

  case A_LARGEPLATFORM_BALANCE:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_Y_MOVING:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_LIFT1:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_LIFT2:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_X_MOVING:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_DROP:
    RunLargePlatform(actor);
    break;

  case A_LARGEPLATFORM_RIGHT:
    RunLargePlatform(actor);
    break;

  case A_SMALLPLATFORM_1:
    RunSmallPlatform(actor);
    break;

  case A_SMALLPLATFORM_2:
    RunSmallPlatform(actor);
    break;

  case A_BOWSER:
    RunBowser(actor);
    break;

  case A_POWERUP:
    // NES note: Power ups are always set to index 5.
    // The original makes this assumption in PowerUpObjHandler
    expect_is_powerupoff(actor->self_idx);
    PowerUpObjHandler(actor);
    break;

  case A_VINE:
    if (actor->self_idx == 5) {
      VineObjectHandler(actor);
    }
    break;

  case A_FLAGPOLE:
    break;

  case A_STARFLAG:
    RunStarFlagObj(actor);
    break;

  case A_JUMPSPRING:
    JumpspringHandler(actor);
    break;

  case A_BULLET_BILL_CANNON:
    break;

  case A_WARPZONE:
    WarpZoneObject(actor);
    break;

  case A_RETAINER:
    RunRetainerObj(actor);
    break;

  case A_UNK_0x36:
  case A_INVALID:
    unreachable();
  }
}


// SMB:c8d7
// SM2MAIN:950c
// Signature: [X] -> []
void RunRetainerObj(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  EnemyGfxHandler(actor);
}


// SMB:c8e0
// SM2MAIN:9515
// Signature: [X] -> []
void RunNormalEnemies(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  EnemyGfxHandler(actor);
  GetEnemyBoundBox(actor);

  EnemyToBGCollisionDet(actor);
  EnemiesCollision(actor);
  PlayerEnemyCollision(actor);
  if (TimerControl == 0) {
    EnemyMovementSubs(actor);
  }
  OffscreenBoundsCheck(actor);
}


// SMB:c905
// SM2MAIN:953a
// Signature: [X] -> []
void EnemyMovementSubs(struct SMB_actor *actor) {
  if (!actor_is_enemy(actor)) {
    jmpengine_overflow(actor->kind);
    return;
  }

  switch (actor->kind) {
  case A_GREEN_KOOPA:
    MoveNormalEnemy(actor);
    return;

  case A_RED_KOOPA_GREENLIKE:
    MoveNormalEnemy(actor);
    return;

  case A_BUZZY_BEETLE:
    MoveNormalEnemy(actor);
    return;

  case A_RED_KOOPA:
    MoveNormalEnemy(actor);
    return;

  case A_GREEN_KOOPA_GLITCH:
    MoveNormalEnemy(actor);
    return;

  case A_PIRANHA_PLANT_UPSIDEDOWN:
    MoveUpsideDownPiranhaP(actor);
    return;

  case A_HAMMER_BRO:
    ProcHammerBro(actor);
    return;

  case A_GOOMBA:
    MoveNormalEnemy(actor);
    return;

  case A_BLOOBER:
    MoveBloober(actor, false);
    return;

  case A_BULLET_BILL:
    MoveBulletBill(actor);
    return;

  case A_GREEN_PARATROOPA_INPLACE:
    return;

  case A_CHEEPCHEEP_GRAY:
    MoveSwimmingCheepCheep(actor);
    return;

  case A_CHEEPCHEEP_RED:
    MoveSwimmingCheepCheep(actor);
    return;

  case A_PODOBOO:
    MovePodoboo(actor);
    return;

  case A_PIRANHA_PLANT:
    MovePiranhaPlant(actor);
    return;

  case A_GREEN_PARATROOPA:
    MoveJumpingEnemy(actor);
    return;

  case A_RED_PARATROOPA:
    ProcMoveRedPTroopa(actor);
    return;

  case A_GREEN_PARATROOPA_HORIZONTAL:
    MoveFlyGreenPTroopa(actor);
    return;

  case A_LAKITU:
    MoveLakitu(actor);
    return;

  case A_SPINY:
    MoveNormalEnemy(actor);
    return;

  case A_UNK_0x13:
    return;

  case A_FLYING_CHEEPCHEEP:
    MoveFlyingCheepCheep(actor);
    return;

  default:
    unreachable();
  }
}


// SMB:c935
// SM2MAIN:956a
// Signature: [X] -> []
void RunBowserFlame(struct SMB_actor *actor) {
  ProcBowserFlame(actor);
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  GetEnemyBoundBox(actor);
  PlayerEnemyCollision(actor);
  OffscreenBoundsCheck(actor);
}


// SMB:c947
// SM2MAIN:957c
// Signature: [X] -> []
void RunFirebarObj(struct SMB_actor *actor) {
  ProcFirebar(actor);
  OffscreenBoundsCheck(actor);
}


// SMB:c94d
// SM2MAIN:9582
// Signature: [X] -> []
void RunSmallPlatform(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  SmallPlatformBoundBox(actor);
  SmallPlatformCollision(actor);
  RelativeEnemyPosition(actor);
  DrawSmallPlatform(actor);
  MoveSmallPlatform(actor);
  OffscreenBoundsCheck(actor);
}


// SMB:c965
// SM2MAIN:959a
// Signature: [X] -> []
void RunLargePlatform(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  LargePlatformBoundBox(actor);
  LargePlatformCollision(actor);
  if (TimerControl == 0) {
    LargePlatformSubroutines(actor);
  }
  RelativeEnemyPosition(actor);
  DrawLargePlatform(actor);
  OffscreenBoundsCheck(actor);
}


// SMB:c982
// SM2MAIN:95b7
// Signature: [X] -> []
void LargePlatformSubroutines(struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_LARGEPLATFORM_BALANCE:
    BalancePlatform(actor);
    break;

  case A_LARGEPLATFORM_Y_MOVING:
    YMovingPlatform(actor);
    break;

  case A_LARGEPLATFORM_LIFT1:
    MoveLargeLiftPlat(actor);
    break;

  case A_LARGEPLATFORM_LIFT2:
    MoveLargeLiftPlat(actor);
    break;

  case A_LARGEPLATFORM_X_MOVING:
    XMovingPlatform(actor);
    break;

  case A_LARGEPLATFORM_DROP:
    DropPlatform(actor);
    break;

  case A_LARGEPLATFORM_RIGHT:
    RightPlatform(actor);
    break;

  default:
    unreachable();
  }
}


// SMB:c998
// SM2MAIN:95cd
// Signature: [X] -> []
void EraseEnemyObject(struct SMB_actor *actor) {
  actor->kind = A_GREEN_KOOPA;
  actor_deactivate(actor);
  actor_state_set_raw(actor, 0);
  actor->floateynum_control = 0;
  actor->interval_timer = 0;
  actor->shell_chain_counter = 0;
  actor->sprite_powerup_draw_behind = false;
  actor->frame_timer = 0;

  // NES note: the A register is set to 0 here.
  // VineObjectHandler uses it
}


// SMB:c9b0
// SM2MAIN:95e5
// Signature: [X] -> []
void MovePodoboo(struct SMB_actor *actor) {
  if (actor->interval_timer == 0) {
    InitPodoboo(actor);

    const u8 rng = PseudoRandomBitReg[actor->self_idx + 1];

    // Always a negative value
    actor->y_speed_frac = (i8)(rng | 0x80);

    actor->interval_timer = (rng & 0xf) | 6;

    actor->y_speed = -7;
  }

  MoveJ_EnemyVertically(actor);
}


// SMB:c9d8
// SM2MAIN:960d
// Signature: [X] -> []
void ProcHammerBro(struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));

  if (actor_state_is_defeated(actor)) {
    MoveDefeatedEnemy(actor);
    return;
  }
  if (actor->hammerbro_jump_timer != 0) {
    actor->hammerbro_jump_timer -= 1;
    if ((Enemy_OffscreenBits & 0xc) != 0) {
      MoveHammerBroXDir(actor);
      return;
    }
    if (actor->hammer_throwing_timer == 0) {
      actor->hammer_throwing_timer = !SecondaryHardMode ? 0x30 : 0x1c;
      const bool sVar2 = SpawnHammerObj(actor);
      if (sVar2) {
        actor_state_set_hammerbro_throw(actor);
        MoveHammerBroXDir(actor);
        return;
      }
      actor->hammer_throwing_timer -= 1;
      MoveHammerBroXDir(actor);
      return;
    }
    actor->hammer_throwing_timer -= 1;
    MoveHammerBroXDir(actor);
    return;
  }
  if (actor_state_is_hammerbro_jump(actor)) {
    MoveHammerBroXDir(actor);
    return;
  }
  if ((actor->y & 0xff) >= 0x80) {
    SetHJ(actor, -6, false);
    return;
  }
  if ((actor->y & 0xff) < 0x70) {
    SetHJ(actor, -3, true);
    return;
  }
  if ((PseudoRandomBitReg[actor->self_idx + 1] & 1) != 0) {
    SetHJ(actor, -3, false);
    return;
  }
  SetHJ(actor, -6, false);
}


// SMB:ca37
// SM2MAIN:966c
// Signature: [X, Y, r00] -> []
void SetHJ(struct SMB_actor *actor, const i8 param_2, const bool param_3) {
  // param_3 is always 0 or 1

  actor->y_speed = param_2;
  actor_state_set_hammerbro_jump(actor);

  actor->frame_timer = 0x20;

  if (param_3 && SecondaryHardMode) {
    if (PseudoRandomBitReg[actor->self_idx + 2] & 1) {
      actor->frame_timer = 0x37;
    }
  }

  actor->hammerbro_jump_timer = PseudoRandomBitReg[actor->self_idx + 1] | 0xc0;
  MoveHammerBroXDir(actor);
}


// SMB:ca58
// SM2MAIN:968d
// Signature: [X] -> []
void MoveHammerBroXDir(struct SMB_actor *actor) {
  actor->x_speed = ((FrameCounter & 0x40) == 0) ? 4 : -4;
  const struct_ncr00 sVar2 = PlayerEnemyDiff(actor);
  if (!sVar2.n) {
    if (actor->interval_timer == 0) {
      actor->x_speed = -8;
    }
  }
  actor->moving_dir = (sVar2.n) ? 1 : 2;
  MoveNormalEnemy(actor);
}


// SMB:ca77
// SM2MAIN:96ac
// Signature: [X] -> []
void MoveNormalEnemy(struct SMB_actor *actor) {
  bool fall_e = true;

  // Note: this reads the actor state even if the slot is deactivated

  if (actor_state_is_falling_override_unchecked(actor)) {
    fall_e = true;
  } else if (actor_state_is_kicked_unchecked(actor)) {
    fall_e = false;
  } else if (actor_state_is_defeated_unchecked(actor)) {
    MoveDefeatedEnemy(actor);
    return;
  } else {
    // 000_ ____
    const u8 bVar1 = actor_state_get_raw_unchecked(actor) & 7;

    if (bVar1 == ACTOR_STATE_NORMAL) {
      fall_e = false;
    } else if (bVar1 == ACTOR_STATE_FALLING || bVar1 == ACTOR_STATE_STUN || bVar1 == ACTOR_STATE_SPINY_EGG) {
      fall_e = true;
    } else {
      if (actor->interval_timer == 0) {
        // Koopa or buzzy beetle comes out of its shell
        // May also be spiny, but I'm unsure why. Possibly a glitch.

        actor_state_set_raw(actor, ACTOR_STATE_NORMAL);

        const i8 speed = !PrimaryHardMode ? 8 : 12;

        if ((FrameCounter & 1) == 0) {
          actor->moving_dir = DIR_RIGHT;
          actor->x_speed = speed;
        } else {
          actor->moving_dir = DIR_LEFT;
          actor->x_speed = -speed;
        }

        return;
      }
      if ((actor->interval_timer == 0xe) && actor_is(actor, A_GOOMBA)) {
        EraseEnemyObject(actor);
      }
      return;
    }
  }

  u8 bVar2 = 0;

  // FallE
  if (fall_e) {
    MoveD_EnemyVertically(actor);

    if (actor_state_get_raw_unchecked(actor) == ACTOR_STATE_STUN) {
      // MEHor
      MoveEnemyHorizontally(actor);
      return;
    }

    if (actor_state_is_falling_override_unchecked(actor) && !actor_is(actor, A_POWERUP)) {
      bVar2 = 1;
    }
  }

  const i8 old_enemy_speed = actor->x_speed;

  if (old_enemy_speed >= 0) {
    actor->x_speed -= bVar2 == 0 ? 0 : 24;
  } else {
    actor->x_speed += bVar2 == 0 ? 0 : 24;
  }

  MoveEnemyHorizontally(actor);

  actor->x_speed = old_enemy_speed;
}


// SMB:cae5
// SM2MAIN:971a
// Signature: [X] -> []
void MoveDefeatedEnemy(struct SMB_actor *actor) {
  MoveD_EnemyVertically(actor);
  MoveEnemyHorizontally(actor);
}


// SMB:caf9
// SM2MAIN:972e
// Signature: [X] -> []
void MoveJumpingEnemy(struct SMB_actor *actor) {
  MoveJ_EnemyVertically(actor);
  MoveEnemyHorizontally(actor);
}


// SMB:caff
// SM2MAIN:9734
// Signature: [X] -> []
void ProcMoveRedPTroopa(struct SMB_actor *actor) {
  if (actor->y_speed == 0 && actor->y_speed_frac == 0) {
    actor->y_frac = 0;
    if ((actor->y & 0xff) < actor->redptroopa_orig_x) {
      if ((FrameCounter & 7) == 0) {
        add_low_wraparound(&actor->y, 1);
      }
      return;
    }
  }

  if (actor->redptroopa_center_y <= (actor->y & 0xff)) {
    // Move up
    imposegravity_enemy(actor, 1, 3, 6, 2);
  } else {
    // Move down
    imposegravity_enemy(actor, 0, 3, 6, 2);
  }
}


// SMB:cb25
// SM2MAIN:975a
// Signature: [X] -> []
void MoveFlyGreenPTroopa(struct SMB_actor *actor) {
  // Inlined: XMoveCntr_GreenPTroopa
  XMoveCntr_Platform(0x13, actor);
  MoveWithXMCntrs(actor);
  i8 cVar2 = 1;
  if ((FrameCounter & 3) == 0) {
    if ((FrameCounter & 0x40) == 0) {
      cVar2 = -1;
    }
    add_low_wraparound(&actor->y, cVar2);
  }
}


// SMB:cb47
// SM2MAIN:977c
// Signature: [A, X] -> []
void XMoveCntr_Platform(const u8 param_1, struct SMB_actor *actor) {
  if ((FrameCounter & 3) != 0) {
    return;
  }
  if ((actor->xmove_primary_counter & 1) != 0) {
    if (actor->xmove_secondary_counter != 0) {
      actor->xmove_secondary_counter -= 1;
      return;
    }
  } else if (actor->xmove_secondary_counter != param_1) {
    actor->xmove_secondary_counter += 1;
    return;
  }
  actor->xmove_primary_counter += 1;
}


// SMB:cb66
// SM2MAIN:979b
// Signature: [X] -> [r00]
i8 MoveWithXMCntrs(struct SMB_actor *actor) {
  const u8 bStack0000 = actor->xmove_secondary_counter;

  if ((actor->y_speed & 2) != 0) {
    actor->moving_dir = DIR_RIGHT;
  } else {
    actor->xmove_secondary_counter *= -1;
    actor->moving_dir = DIR_LEFT;
  }

  const i8 sVar2 = MoveEnemyHorizontally(actor);
  actor->xmove_secondary_counter = bStack0000;
  return sVar2;
}


// SMB:cb89
// SM2MAIN:97be
// Signature: [X, C] -> []
void MoveBloober(struct SMB_actor *actor, const bool param_2) {
  if (actor_state_is_defeated(actor)) {
    MoveEnemySlowVert(actor);
    return;
  }

  const u8 rng = PseudoRandomBitReg[actor->self_idx + 1] & (!SecondaryHardMode ? 63 : 3);

  if (rng == 0) {
    u8 dir;
    bool tmp2;

    if ((actor->self_idx & 1) != 0) {
      dir = Player.moving_dir;
      tmp2 = true;
    } else {
      const struct_ncr00 sVar3 = PlayerEnemyDiff(actor);
      dir = sVar3.n ? DIR_RIGHT : DIR_LEFT;
      tmp2 = sVar3.c;
    }
    actor->moving_dir = dir;
    ProcSwimmingB(actor, tmp2);
  } else {
    ProcSwimmingB(actor, param_2);
  }

  const u8 ydiff = (actor->y & 0xff) - actor->y_speed_frac;

  if (ydiff >= 0x20) {
    set_16_lo(&actor->y, ydiff);
  }

  if (actor->moving_dir == DIR_RIGHT) {
    actor->x += (u8) actor->bloober_move_speed;
  } else {
    actor->x -= (u8) actor->bloober_move_speed;
  }
}


// SMB:cbdf
// SM2MAIN:9814
// Signature: [X, C] -> []
void ProcSwimmingB(struct SMB_actor *actor, const bool param_2) {
  if ((actor->bloober_move_counter & 2) == 0) {
    if ((actor->bloober_move_counter & 1) == 0) {
      if ((FrameCounter & 7) == 0) {
        const i8 bVar1 = actor->y_speed_frac + 1;
        actor->y_speed_frac = bVar1;
        actor->bloober_move_speed = bVar1;
        if (bVar1 == 2) {
          actor->bloober_move_counter += 1;
        }
      }
    } else if ((FrameCounter & 7) == 0) {
      const i8 bVar1 = actor->y_speed_frac - 1;
      actor->y_speed_frac = bVar1;
      actor->bloober_move_speed = bVar1;
      if (bVar1 == 0) {
        actor->bloober_move_counter += 1;
        actor->interval_timer = 2;
      }
    }
  } else if ((actor->interval_timer == 0)
             && ((Player.y & 0xff) <= (u8)((actor->y & 0xff) + 0x10 + param_2))) {
    actor->bloober_move_counter = 0;
  } else if ((FrameCounter & 1) == 0) {
    add_low_wraparound(&actor->y, 1);
  }
}


// SMB:cc36
// SM2MAIN:986b
// Signature: [X] -> []
void MoveBulletBill(struct SMB_actor *actor) {
  if (actor_state_is_defeated(actor)) {
    MoveJ_EnemyVertically(actor);
  } else {
    actor->x_speed = -0x18;
    MoveEnemyHorizontally(actor);
  }
}


// SMB:cc4a
// SM2MAIN:987f
// Signature: [X] -> []
void MoveSwimmingCheepCheep(struct SMB_actor *actor) {
  if (actor_state_is_defeated(actor)) {
    MoveEnemySlowVert(actor);
    return;
  }

  const u8 cheepcheep_speed = actor_is(actor, A_CHEEPCHEEP_GRAY) ? 0x40 : 0x80;

  u32 x = ((u32) actor->x << 8) + actor->x_frac;
  x -= cheepcheep_speed;

  actor->x = x >> 8;
  actor->x_frac = x & 0xff;

  if (actor->self_idx > 1) {
    if (actor->cheepcheep_move_mflag < 0x10) {
      sub_16_8_frac_2(&actor->y, &actor->y_frac,
                      SMB1_2J_SWITCH(0x20, 0x40));
    } else {
      add_16_8_frac_2(&actor->y, &actor->y_frac,
                      SMB1_2J_SWITCH(0x20, 0x40));
    }

    const i8 bVar3 = (actor->y & 0xff) - actor->cheepcheep_orig_y;

    if (bVar3 > 0xe) {
      actor->cheepcheep_move_mflag = 0;
    } else if (bVar3 < -0xe) {
      actor->cheepcheep_move_mflag = 0x10;
    }
  }
}


// SMB:cd3c
// SM2MAIN:9971
// Signature: [X] -> []
void ProcFirebar(struct SMB_actor *actor) {
  GetEnemyOffscreenBits(actor);

  if ((Enemy_OffscreenBits & 8) != 0) {
    return;
  }

  if (TimerControl == 0) {
    // Inlined: FirebarSpin
    // NES note: it's only called once, and inlining reveals a full 16-bit addition and subtraction

    u16 val = LOAD_16(actor->firebar_spin_state_high,
                      actor->firebar_spin_state_low);

    if (actor->firebar_spin_direction == 0) {
      val += (u8) actor->firebar_spin_speed;
    } else {
      val -= (u8) actor->firebar_spin_speed;
    }

    val &= 0x1fff;

    STORE_16(actor->firebar_spin_state_high,
             actor->firebar_spin_state_low,
             val);
  }


  u8 tmp1 = actor->firebar_spin_state_high;

  expect(actor_is_firebar(actor));

  if (actor_is_firebar_long(actor)) {
    if (tmp1 == 8 || tmp1 == 0x18) {
      tmp1 += 1;
      actor->firebar_spin_state_high = tmp1;
    }
  }

  RelativeEnemyPosition(actor);
  // NES note: There's normally a call to GetFirebarPosition right after RelativeEnemyPosition,
  // but it does nothing. The results are unused.
  // This port omits it.

  u8 spridx = actor->sprite_index;

  const u8 frame = FrameCounter >> 2;

  draw_fireball(spridx, frame, Enemy_Rel_XPos, Enemy_Rel_YPos);

  FirebarCollision(Enemy_Rel_XPos, Enemy_Rel_YPos);
  spridx += 1;

  expect(actor_is_firebar(actor));

  const u8 firebar_length = actor_is_firebar_long(actor) ? 11 : 5;

  for (int i = 0; i < firebar_length; i++) {
    const struct_r01r02r03 sVar6 = GetFirebarPosition(tmp1, i);

    DrawFirebar_Collision(sVar6.r01, sVar6.r02, sVar6.r03, spridx);

    spridx += 1;

    if (i == 4) {
      spridx = Actors[DuplicateObj_Offset].sprite_index;
    }
  }

  // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
  rEF = tmp1;
}


// SMB:cdbb
// SM2MAIN:99f0
void DrawFirebar_Collision(const u8 param_2, const u8 param_3, const u8 param_4, const u8 spridx) {
  // Original signature: [r01, r02, r03, r06] -> [r06]
  // NES note: The original incremented r06 by 4 (repsents a sprite offset), which is moved to the caller.

  const u8 x = Enemy_Rel_XPos + ((param_4 & 1) != 0 ? param_2 : -param_2);

  u8 y;
  if (ABS_DIFF(x, Enemy_Rel_XPos) <= 0x58) {
    y = Enemy_Rel_YPos;
    if (Enemy_Rel_YPos != SPRITE_Y_OFFSCREEN) {
      y = Enemy_Rel_YPos + ((param_4 & 2) != 0 ? param_3 : -param_3);
    }
  } else {
    y = SPRITE_Y_OFFSCREEN;
  }

  const u8 frame = FrameCounter >> 2;

  draw_fireball(spridx, frame, x, y);

  FirebarCollision(x, y);
}


// SMB:ce08
// SM2MAIN:9a3d
void FirebarCollision(const u8 param_3, const u8 param_4) {
  // Original signature: [Y, r06, r07] -> [r06]
  // Note: DrawFirebar is done by the caller instead of here
  // NES note: The original also incremented Y by 4 (repsents a sprite offset), which is moved to the caller.

  if ((StarInvincibleTimer != 0 && TimerControl != 0) || (Player.y < 0x100 || Player.y >= 0x200)) {
    return;
  }

  static const u8 firebar_y_pos[3] = {0, 12, 24};

  for (int i = 0; i < 3; i++) {
    if (i < 2) {
      if (Player.is_small || Player.is_crouching) {
        continue;
      }
    }

    if (param_3 >= 0xf0) {
      continue;
    }

    // Note: The original would read the player sprite's X position.
    // The sprite's x position would normally be equal to Player.x - ScreenLeft, but it doesn't always.
    // Player.x might be updated both before this call, and before the sprite is written.
    const u8 x = Player.old_rel_x_workaround_for_firebar + 4;
    const u8 y = (Player.y & 0xff) + firebar_y_pos[i];

    const u8 diff_x = ABS_DIFF_SIGNED(x, param_3);
    const u8 diff_y = ABS_DIFF_SIGNED(y, param_4);

    if (diff_x < 8 && diff_y < 8) {
      Actors[0].moving_dir = x >= param_3 ? 1 : 2;
      InjurePlayer();
      break;
    }
  }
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
void MoveFlyingCheepCheep(struct SMB_actor *actor) {
  if (actor_state_is_defeated(actor)) {
    MoveJ_EnemyVertically(actor);
    return;
  }

  static const i8 ypos_sub_lookup[16] = {
    -8, -96, 112, -67, 0, 32, 32, 32, 0, 0, -75, 30, 41, 32, -16, 8
  };

  MoveEnemyHorizontally(actor);
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor, 0, 0xd, 0, 5);
  u8 bVar3 = ((u8) actor->y_speed_frac >> 4) & 0xf;

  i8 bVar1 = (actor->y & 0xff) - ypos_sub_lookup[bVar3];

  if (bVar1 < 0) {
    bVar1 *= -1;
  }
  if (bVar1 >= 0 && bVar1 < 8) {
    actor->y_speed_frac += 0x10;
  }

  // NES note: There's an assignment to the actor sprite attribute in the original here.
  // It looked up FlyCCBPriority, which accessed code.
  // It's ultimately unused by the time it reaches the drawing code, however.
}


// SMB:cf28
// SM2MAIN:9b5d
// Signature: [X] -> []
void MoveLakitu(struct SMB_actor *actor) {
  if (actor_state_is_defeated(actor)) {
    MoveD_EnemyVertically(actor);
    return;
  }

  if (actor_state_is_lakitu_normal(actor)) {
    EnemyFrenzyBuffer = A_SPINY;
    actor->lakitu_move_speed = PlayerLakituDiff(actor, 21, 48, 64);
  } else {
    // The lakitu is leaving

    actor->lakitu_move_direction = 0;
    EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
    actor->lakitu_move_speed = 0x10;
  }

  if ((actor->lakitu_move_direction & 1) != 0) {
    actor->moving_dir = DIR_RIGHT;
  } else {
    actor->lakitu_move_speed *= -1;
    actor->moving_dir = DIR_LEFT;
  }

  MoveEnemyHorizontally(actor);
}


// SMB:cf6c
// SM2MAIN:9ba1
// Signature: [X, r01, r02, r03] -> [A]
i8 PlayerLakituDiff(struct SMB_actor *actor, const u8 param_2, const u8 param_3, const u8 param_4) {
  u8 bVar2 = 0;
  const struct_ncr00 sVar4 = PlayerEnemyDiff(actor);
  u8 bVar1 = sVar4.r00;
  if (sVar4.n) {
    bVar2 = 1;
    bVar1 *= -1;
  }

  if (bVar1 >= 0x3c) {
    bVar1 = 0x3c;
    if (actor_is(actor, A_LAKITU)) {
      if (bVar2 != actor->lakitu_move_direction) {
        if (actor->lakitu_move_direction != 0) {
          actor->lakitu_move_speed -= 1;
          if (actor->lakitu_move_speed != 0) {
            return actor->lakitu_move_speed;
          }
        }
        actor->lakitu_move_direction = bVar2;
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

  if ((Player.x_speed == 0) || (ScrollAmount == 0)) {
    return param_2 - bVar1;
  } else if (!actor_is(actor, A_SPINY) && (actor->lakitu_move_direction == 0)) {
    return param_2 - bVar1;
  } else if ((Player.x_speed > 0 && Player.x_speed <= 0x18) || (ScrollAmount <= 1)) {
    return param_3 - bVar1;
  } else {
    return param_4 - bVar1;
  }
}


// SMB:cfec
// SM2MAIN:9c21
// Signature: [] -> []
void BridgeCollapse(void) {
  const u8 objoff = BowserFront_Offset;
  // Note: this is probably not needed. Assumed by EnemyGfxHandler_bowser
  expect(objoff < 0xeb - 0xcf);

  struct SMB_actor *bowser_front = &Actors[BowserFront_Offset];

  if (actor_is(bowser_front, A_BOWSER)) {
    if (actor_state_get_raw(bowser_front) == 0) {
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
        draw_blank_metatile(mt_x, mt_y);

        Square2SoundQueue = SOUND_SQ2_KABOOM;
        NoiseSoundQueue = SOUND_NOISE_BRICKSHATTER;
        BridgeCollapseOffset += 1;
        if (BridgeCollapseOffset == 0xf) {
          // Inlined: InitVStf
          bowser_front->y_speed = 0;
          bowser_front->y_speed_frac = 0;

          expect(actor_state_get_raw(bowser_front) == 0);
          actor_state_set_falling_override(bowser_front);

          Square2SoundQueue = SOUND_SQ2_BOWSERFALL;
        }
      }
      BowserGfxHandler(bowser_front);
      return;
    }
    if (actor_state_is_falling_override(bowser_front) && ((bowser_front->y & 0xff) < 0xe0)) {
      MoveD_Bowser(bowser_front);
      return;
    }
  }
  EventMusicQueue = MUSIC_EVENT_STOP;
  expect(OperMode_Task == OMT_VICTORY_BRIDGECOLLAPSE);
  set_opermodetask(OMT_VICTORY_SETUP);
  KillAllEnemies();
}


// SMB:d00f
// SM2MAIN:9c44
// Signature: [X] -> []
void MoveD_Bowser(struct SMB_actor *actor) {
  MoveEnemySlowVert(actor);
  BowserGfxHandler(actor);
}


// SMB:d065
// SM2MAIN:9c9a
// Signature: [X] -> []
void RunBowser(struct SMB_actor *actor) {
  u8 bVar1;
  struct_ncr00 sVar4;

  static const u8 random_lookup[4] = { 0x21, 0x41, 0x11, 0x31 };

  if (actor_state_is_defeated(actor)) {
    if ((actor->y & 0xff) >= 0xe0) {
      KillAllEnemies();
      return;
    }
    MoveD_Bowser(actor);
    return;
  }
  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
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
      actor->moving_dir = DIR_LEFT;
    }
    if ((actor->frame_timer != 0)) {
      sVar4 = PlayerEnemyDiff(actor);
      if (sVar4.n) {
        actor->moving_dir = DIR_RIGHT;
        BowserMovementSpeed = 2;
        actor->frame_timer = 0x20;
        BowserFireBreathTimer = 0x20;
        if ((actor->x & 0xff) >= 0xc8) {
          goto HammerChk;
        }
      }
    }
    if ((FrameCounter & 3) == 0) {
      if ((actor->x & 0xff) == BowserOrigXPos) {
        MaxRangeFromOrigin = random_lookup[PseudoRandomBitReg[actor->self_idx] & 3];
      }
      bVar1 = (actor->x & 0xff) + BowserMovementSpeed;
      set_16_lo(&actor->x, bVar1);
      if (actor->moving_dir != 1) {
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
  if (actor->frame_timer == 0) {
    MoveEnemySlowVert(actor);
    if ((WorldNumber >= 5) && ((FrameCounter & 3) == 0)) {
      SpawnHammerObj(actor);
    }
    if ((actor->y & 0xff) >= 0x80) {
      actor->frame_timer = random_lookup[PseudoRandomBitReg[actor->self_idx] & 3];
    }
  } else if (actor->frame_timer == 1) {
    sub_low_wraparound(&actor->y, 1);
    // Inlined: InitVStf
    actor->y_speed_frac = 0;
    actor->y_speed = -2;
  }
ChkFireB:

  if ((WorldNumber != 7) && (WorldNumber >= 5)) {
    BowserGfxHandler(actor);
    return;
  }
  if (BowserFireBreathTimer != 0) {
    BowserGfxHandler(actor);
    return;
  }
  BowserFireBreathTimer = 0x20;
  BowserBodyControls ^= 0x80;

  if ((BowserBodyControls & 0x80) == 0) {
    BowserGfxHandler(actor);
    return;
  }

  BowserFireBreathTimer = SetFlameTimer();

  if (SecondaryHardMode) {
    BowserFireBreathTimer -= 0x10;
  }
  EnemyFrenzyBuffer = A_BOWSER_FLAME;
  BowserGfxHandler(actor);
}


// SMB:d071
// SM2MAIN:9ca6
// Signature: [] -> []
void KillAllEnemies(void) {
  for (int i = 0; i < 5; i++) {
    EraseEnemyObject(&Actors[i]);
  }

  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
}


static void EnemyGfxHandler_bowser(struct SMB_actor *actor, const u8 bowser_gfx_flag);


// SMB:d17b
// SM2MAIN:9db0
// Signature: [X] -> []
void BowserGfxHandler(struct SMB_actor *actor) {
  expect(actor_is(actor, A_BOWSER));

  expect(BowserGfxFlag == 0);

  // NES note: BowserGfxFlag ($036a) is only used here and the EnemyGfxHandler tree.
  // It's been optimized away.
  // Between the increment and its uses, there are no accidental array reads/writes in the original that could access it.

  // Inlined: ProcessBowserHalf
  // Inlined: RunRetainerObj

  // Inlined: RunRetainerObj
  GetEnemyOffscreenBits(actor);
  RelativeEnemyPosition(actor);
  EnemyGfxHandler_bowser(actor, 1);

  if (actor_state_is_bowser_normal(actor)) {
    actor->bbox_ctrl = 10;
    GetEnemyBoundBox(actor);
    PlayerEnemyCollision(actor);
  }

  const u8 dup_objoff = DuplicateObj_Offset;
  // Note: this is probably not needed. Assumed by EnemyGfxHandler_bowser
  expect(dup_objoff < 0xeb - 0xcf);
  struct SMB_actor *dup_actor = &Actors[DuplicateObj_Offset];

  const i8 cVar3 = ((actor->moving_dir & 1) != 0) ? -0x10 : 0x10;
  set_16_lo(&dup_actor->x, actor->x + cVar3);
  set_16_lo(&dup_actor->y, actor->y + 8);
  actor_state_set_raw(dup_actor,
                      actor_state_get_raw(actor));
  dup_actor->moving_dir = actor->moving_dir;

  dup_actor->kind = A_BOWSER;

  GetEnemyOffscreenBits(dup_actor);
  RelativeEnemyPosition(dup_actor);
  EnemyGfxHandler_bowser(dup_actor, 2);

  if (actor_state_is_bowser_normal(dup_actor)) {
    dup_actor->bbox_ctrl = 10;
    GetEnemyBoundBox(dup_actor);
    PlayerEnemyCollision(dup_actor);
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
void ProcBowserFlame(struct SMB_actor *actor) {
  if (TimerControl == 0) {
    u32 x = ((u32) actor->x << 8) + actor->x_frac;

    x -= SecondaryHardMode ? 0x160 : 0x140;

    actor->x = x >> 8;
    actor->x_frac = x & 0xff;

    if ((actor->y & 0xff) != flame_y_pos(actor->bowser_flame_rng)) {
      add_low_wraparound(&actor->y,
                         actor->y_speed_frac);
    }
  }

  RelativeEnemyPosition(actor);

  if (actor_state_get_raw(actor) != 0) {
    return;
  }

  const u8 sprite_flags = (FrameCounter & 2) != 0 ? SPRITE_FLAGS_FLIPVERT : SPRITE_FLAGS_NONE;
  const u8 spridx = actor->sprite_index;

  const u8 x = Enemy_Rel_XPos;
  const u8 y = Enemy_Rel_YPos;

  draw_sprite(spridx + 0, x + 0, y, STILE_BOWSER_FLAME_0, 2,  sprite_flags);
  draw_sprite(spridx + 1, x + 8, y, STILE_BOWSER_FLAME_1, 2,  sprite_flags);
  draw_sprite(spridx + 2, x + 16, y, STILE_BOWSER_FLAME_2, 2, sprite_flags);

  Enemy_Rel_XPos += 24;

  GetEnemyOffscreenBits(actor);

  const u8 bits = Enemy_OffscreenBits;

  if ((bits & 1) != 0) {
    hide_sprite(spridx + 3);
  }
  if ((bits & 2) != 0) {
    hide_sprite(spridx + 2);
  }
  if ((bits & 4) != 0) {
    hide_sprite(spridx + 1);
  }
  if ((bits & 8) != 0) {
    hide_sprite(spridx + 0);
  }
}


// SMB:d295
// SM2MAIN:9eca
// Signature: [X] -> []
void RunFireworks(struct SMB_actor *actor) {
  const u8 bVar1 = actor->explosion_timer_counter - 1;
  actor->explosion_timer_counter = bVar1;
  if (bVar1 == 0) {
    actor->explosion_timer_counter = 8;
    actor->explosion_gfx_counter += 1;
    if (actor->explosion_gfx_counter > 2) {
      actor_deactivate(actor);
      Square2SoundQueue = SOUND_SQ2_KABOOM;
      EndAreaPoints(50);
      return;
    }
  }
  RelativeEnemyPosition(actor);
  Fireball_Rel_YPos = Enemy_Rel_YPos;
  Fireball_Rel_XPos = Enemy_Rel_XPos;
  DrawExplosion_Fireworks(actor->explosion_gfx_counter, actor->sprite_index);
}


// SMB:d2d9
// SM2MAIN:9f0e
// Signature: [X] -> []
void RunStarFlagObj(struct SMB_actor *actor) {
  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;


  switch (StarFlagTaskControl) {
  case STARFLAGTASK_INIT:
    break;

  case STARFLAGTASK_GETFIREWORKSCOUNT:
    GameTimerFireworks(actor);
    StarFlagTaskControl = STARFLAGTASK_POINTS;
    break;

  case STARFLAGTASK_POINTS:
    // AwardGameTimerPoints
    if (GameTimerDisplay[0] == 0 && GameTimerDisplay[1] == 0 && GameTimerDisplay[2] == 0) {
      StarFlagTaskControl = STARFLAGTASK_RAISEFLAG;
    } else {
      AwardTimerCastle();
    }
    break;

  case STARFLAGTASK_RAISEFLAG:
    // RaiseFlagSetoffFWorks
    if ((actor->y & 0xff) >= 0x72) {
      sub_low_wraparound(&actor->y, 1);
      DrawStarFlag(actor);
    } else if ((FireworksCounter != 0) && (FireworksCounter < 0x80)) {
      EnemyFrenzyBuffer = A_FIREWORKS;
      DrawStarFlag(actor);
    } else {
      DrawStarFlag(actor);
      actor->interval_timer = 6;
      StarFlagTaskControl = STARFLAGTASK_WAIT;
    }
    break;

  case STARFLAGTASK_WAIT:
    // DelayToAreaEnd

    DrawStarFlag(actor);
    if ((actor->interval_timer == 0) && (EventMusicBuffer == MUSIC_EVENT_NONE)) {
      StarFlagTaskControl = STARFLAGTASK_NEXTLEVEL;
    }
    break;

  case STARFLAGTASK_NEXTLEVEL: break;
  }
}


// SMB:d2f2
// SM2MAIN:9f27
// Signature: [X] -> []
void GameTimerFireworks(struct SMB_actor *actor) {
  expect(actor_is(actor, A_STARFLAG));

  const u8 last_digit = GameTimerDisplay[2];

  // Between 0 and 127 inclusive
  u8 counter = 0;

  if (SMB1_ONLY) {
    if (last_digit == 1) {
      counter = 1;
    } else if (last_digit == 3) {
      counter = 3;
    } else if (last_digit == 6) {
      counter = 6;
    }
  }

  if (SMB2J_ONLY) {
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
  }

  // Set the starflag actor state to a lookup offset:
  // initial fireworks counter + starflag state = 6
  if (counter > 0 && counter < 128) {
    FireworksCounter = counter;
    actor_state_set_raw(actor, 6 - counter);
  } else {
    // No fireworks
    FireworksCounter = 0xff;
    actor_state_set_raw(actor, 0);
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
  if (!opermodetask_is_titlescreen()) {
    add_to_digits_6(&TimerDigits[0], -1);
  }

  EndAreaPoints(5);
}


// SMB:d336
// SM2MAIN:9f70
void EndAreaPoints(i32 amount) {
  // Old signature: [] -> []
  // Modified to accept addend

  if (SMB1_ONLY) {
    // Inlined: DigitsMathRoutine
    if (!opermodetask_is_titlescreen()) {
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
  }

  if (SMB2J_ONLY) {
    // Inlined: DigitsMathRoutine
    if (!opermodetask_is_titlescreen()) {
      add_to_digits_6(&ScoreDigits_Player1[0], amount);
    }
    // Inlined: WriteDigits
    draw_timer_digits();
    draw_player1_score_digits();
  }
}


// SMB:d365
// SM2MAIN:9f91
// Signature: [X] -> []
void DrawStarFlag(const struct SMB_actor *actor) {
  RelativeEnemyPosition(actor);

  const u8 spridx = actor->sprite_index;

  const u8 x = Enemy_Rel_XPos;
  const u8 y = Enemy_Rel_YPos;

  draw_sprite(spridx + 0, x + 8, y + 8, STILE_FLAG_BR, 2, SPRITE_FLAGS_DRAWBEHIND);
  draw_sprite(spridx + 1, x + 0, y + 8, STILE_FLAG_BL, 2, SPRITE_FLAGS_DRAWBEHIND);
  draw_sprite(spridx + 2, x + 8, y + 0, STILE_FLAG_TR, 2, SPRITE_FLAGS_DRAWBEHIND);
  draw_sprite(spridx + 3, x + 0, y + 0, STILE_FLAG_TL, 2, SPRITE_FLAGS_DRAWBEHIND);
}


// SMB:d3b0
// SM2MAIN:9fdc
// Signature: [X] -> []
void MovePiranhaPlant(struct SMB_actor *actor) {
  // NES Note: the original would set the actor sprite attribute field to draw behind.
  // However, this value is unused, so it's left out.

  if ((actor_state_get_raw(actor) == 0) && (actor->frame_timer == 0)) {
    if (actor->piranha_plant_move_flag == 0) {
      if (actor->piranha_plant_y_speed >= 0) {
        const struct_ncr00 sVar4 = PlayerEnemyDiff(actor);
        const u8 bVar3 = sVar4.n ? -sVar4.r00 : sVar4.r00;

        if (SMB1_ONLY) {
          if (bVar3 < 0x21) {
            return;
          }
        }
        if (SMB2J_ONLY) {
          if (bVar3 < PiranhaPlantCompareOperand) {
            // PutinPipe
            return;
          }
        }
      }

      actor->piranha_plant_y_speed *= -1;
      actor->piranha_plant_move_flag += 1;
    }

    const u8 bVar3 = actor->piranha_plant_y_speed < 0
      ? actor->piranha_plant_up_y
      : actor->piranha_plant_down_y;

    if (TimerControl == 0) {
      bool cond1 = (FrameCounter & 1) != 0;

      // NES note: The original SMB2J compared EnemyAttributeData[13],
      // but it's a value in code that's changed by InitPiranhaPlant.
      // It's indirectly checking for World 4 or hard worlds.
      if (SMB2J_ONLY) {
        cond1 |= PiranhaPlantHardMode;
      }

      if (cond1) {
        add_low_wraparound(&actor->y,
                           actor->piranha_plant_y_speed);

        if ((actor->y & 0xff) == bVar3) {
          actor->piranha_plant_move_flag = 0;
          actor->frame_timer = 0x40;
        }
      }
    }
  }
}


// SMB:d541
// SM2MAIN:a17b
static inline void get_platform_rope_position(bool going_down, u16 x, u16 y, u16 *rx, u16 *ry) {
  // Note: Reworked just to return the x/y position
  // Original Signature: [A, Y] -> [X, r00, r01]
  // Also known as SetupPlatformRope

  u16 xpos = x;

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

  u16 x_tile_pos = (xpos / 16) * 2;
  u16 y_tile_pos = y / 8 + (going_down ? 0 : 1);

  if ((y & 0xff) >= 0xe8) {
    // Note: the original clears bit 6 of the PPU nametable address.
    // This corresponds with bit 1 of the y position.
    // It doesn't clear bit 0, likely because it assumes bit 0 is also cleared.
    // This is not always true, so it's probably an oversight.

    y_tile_pos &= (u16)(~2);
  }

  *rx = x_tile_pos;
  *ry = y_tile_pos;
}


// SMB:d432
// SM2MAIN:a065
// Signature: [X] -> []
void BalancePlatform(struct SMB_actor *actor) {
  if ((actor->y >> 8) == 3) {
    EraseEnemyObject(actor);
    return;
  }

  // The actor state is the index of the other platform
  const u8 idx = actor_state_get_raw(actor);

  if ((i8)idx < 0) {
    // No other platform is defined
    return;
  }

  expect_is_enemyoff(idx);
  struct SMB_actor *other = &Actors[idx];

  if (SMB2J_ONLY) {
    if (!actor_is(other, A_LARGEPLATFORM_BALANCE)) {
      return;
    }
  }

  if (actor->moving_dir != 0) {
    PlatformFall(actor, other);
    return;
  }

  if ((actor->y & 0xff) < 0x2e) {
    if (other->self_idx != actor->platform_collision_flag) {
      set_16_lo(&actor->y, 0x2f);
      StopPlatforms(actor, other);
      return;
    }
    InitPlatformFall(other, actor);
    return;
  }

  if ((other->y & 0xff) < 0x2e) {
    if (actor->self_idx != actor->platform_collision_flag) {
      set_16_lo(&other->y, 0x2f);
      StopPlatforms(actor, other);
      return;
    }
    InitPlatformFall(other, actor);
    return;
  }

  // 0 = stop
  // 1 = up
  // 2 = down
  int platform_mode = 1;

  const u8 bVar2 = actor->platform_collision_flag;

  if ((bVar2 & 0x80) == 0) {
    if (bVar2 == actor->self_idx) {
      platform_mode = 2;
    }
  } else {
    i16 yvel = LOAD_i16(actor->y_speed,
                        actor->y_speed_frac);
    yvel += 5;

    if (yvel < 0) {
      platform_mode = 2;
    }
    if (yvel >= 0 && yvel <= 10) {
      platform_mode = 0;
    }
  }

  const u8 bStack0000 = (actor->y & 0xff);

  switch (platform_mode) {
  case 0:
    StopPlatforms(actor, other);
    break;

  case 1:
    MovePlatformUp(actor);
    break;

  case 2:
    MovePlatformDown(actor);
    break;
  }

  expect(actor_state_get_raw(actor) == idx);

  add_low_wraparound(&other->y, (bStack0000 - (actor->y & 0xff)));

  if ((actor->platform_collision_flag & 0x80) == 0) {
    PositionPlayerOnVPlat(&Actors[actor->platform_collision_flag]);
  }

  const i16 yspeed = LOAD_i16(actor->y_speed, actor->y_speed_frac);

  if ((yspeed != 0) && (VRAM_Buffer1_Offset < 32)) {
    // Draw or erase both ends of the platform ropes

    // Note: This whole block is reworked to be easier to understand.

    const bool going_down = yspeed >= 0;

    u16 x1, y1;
    u16 x2, y2;

    get_platform_rope_position(going_down, actor->x, actor->y, &x1, &y1);

    get_platform_rope_position(!going_down, other->x, other->y, &x2, &y2);

    u8 *buf1 = drawlist_bgtiles_alloc(x1, y1, 2);
    u8 *buf2 = drawlist_bgtiles_alloc(x2, y2, 2);

    if (going_down) {
      buf1[0] = BGTILE_FLAGPOLE_ROPE_L;
      buf1[1] = BGTILE_FLAGPOLE_ROPE_R;
      buf2[0] = BGTILE_BLANK_0;
      buf2[1] = BGTILE_BLANK_0;
    } else {
      buf1[0] = BGTILE_BLANK_0;
      buf1[1] = BGTILE_BLANK_0;
      buf2[0] = BGTILE_FLAGPOLE_ROPE_L;
      buf2[1] = BGTILE_FLAGPOLE_ROPE_R;
    }
  }
}


// SMB:d598
// SM2MAIN:a1d2
// Signature: [Y, r08] -> []
void InitPlatformFall(const struct SMB_actor *actor1, struct SMB_actor *actor2) {
  GetEnemyOffscreenBits(actor1);

  SetupFloateyNumber(6, actor2);
  actor2->floateynum_x = Player_Rel_XPos;
  actor2->floateynum_y = (Player.y & 0xff);
  actor2->moving_dir = DIR_RIGHT;

  // NES note: GetEnemyOffscreenBits sets Y=1. This is later used by StopPlatforms.
  // This is either a bug, or just a way to reuse the value. Either way, it's best extracted out to the caller (here).
  StopPlatforms(actor2, &Actors[1]);
}


// SMB:d5b1
// SM2MAIN:a1eb
// Signature: [X, Y] -> []
void StopPlatforms(struct SMB_actor *actor1, struct SMB_actor *actor2) {
  // Inlined: InitVStf
  actor1->y_speed = 0;
  actor1->y_speed_frac = 0;
  actor2->y_speed = 0;
  actor2->y_speed_frac = 0;
}


// SMB:d5bb
// SM2MAIN:a1f5
// Signature: [X, Y] -> []
void PlatformFall(struct SMB_actor *actor1, struct SMB_actor *actor2) {
  // Inlined: MoveFallingPlatform
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor1, 0, 0x20, 0, 3);
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor2, 0, 0x20, 0, 3);

  if (actor1->platform_collision_flag < 0x80) {
    PositionPlayerOnVPlat(&Actors[actor1->platform_collision_flag]);
  }
}


// SMB:d5d3
// SM2MAIN:a20d
// Signature: [X] -> []
void YMovingPlatform(struct SMB_actor *actor) {
  if (actor->y_speed == 0 && actor->y_speed_frac == 0) {
    actor->y_frac = 0;
    if ((actor->y & 0xff) < actor->yplatform_top_y) {
      if ((FrameCounter & 7) == 0) {
        add_low_wraparound(&actor->y, 1);
      }
      ChkYPCollision(actor);
      return;
    }
  }
  if (actor->yplatform_center_y <= (actor->y & 0xff)) {
    MovePlatformUp(actor);
    ChkYPCollision(actor);
    return;
  }
  MovePlatformDown(actor);
  ChkYPCollision(actor);
}


// SMB:d5fe
// SM2MAIN:a238
// Signature: [X] -> []
void ChkYPCollision(const struct SMB_actor *actor) {
  if (actor->platform_collision_flag < 0x80) {
    PositionPlayerOnVPlat(actor);
  }
}


// SMB:d607
// SM2MAIN:a241
// Signature: [X] -> []
void XMovingPlatform(struct SMB_actor *actor) {
  XMoveCntr_Platform(0xe, actor);
  const i8 sVar2 = MoveWithXMCntrs(actor);
  if (actor->platform_collision_flag < 0x80) {
    PositionPlayerOnHPlat(actor, sVar2);
  }
}


// SMB:d614
// SM2MAIN:a24e
// Signature: [X, r00] -> []
void PositionPlayerOnHPlat(const struct SMB_actor *actor, const i8 param_2) {
  Player.x += param_2;

  Platform_X_Scroll = param_2;
  PositionPlayerOnVPlat(actor);
}


// SMB:d631
// SM2MAIN:a26b
// Signature: [X] -> []
void DropPlatform(struct SMB_actor *actor) {
  if (actor->platform_collision_flag >= 0x80) {
    return;
  }

  // Inlined: MoveDropPlatform
  // Inlined: SetXMoveAmt
  // Inlined: ImposeGravitySprObj
  imposegravity_enemy(actor, 0, 0x7f, 0, 2);
  PositionPlayerOnVPlat(actor);
}


// SMB:d63d
// SM2MAIN:a277
// Signature: [X] -> []
void RightPlatform(struct SMB_actor *actor) {
  const i8 sVar2 = MoveEnemyHorizontally(actor);
  if (actor->platform_collision_flag < 0x80) {
    actor->x_speed = 0x10;
    PositionPlayerOnHPlat(actor, sVar2);
  }
}


// SMB:d64f
// SM2MAIN:a289
// Signature: [X] -> []
void MoveLargeLiftPlat(struct SMB_actor *actor) {
  MoveLiftPlatforms(actor);
  ChkYPCollision(actor);
}


// SMB:d655
// SM2MAIN:a28f
// Signature: [X] -> []
void MoveSmallPlatform(struct SMB_actor *actor) {
  MoveLiftPlatforms(actor);
  ChkSmallPlatCollision(actor);
}


// SMB:d65b
// SM2MAIN:a295
// Signature: [X] -> []
void MoveLiftPlatforms(struct SMB_actor *actor) {
  if (TimerControl != 0) {
    return;
  }

  const u16 old_y = actor->y;

  add_16_8_frac(&actor->y, &actor->y_frac,
                actor->y_speed,
                actor->y_speed_frac);

  // Quirk: keep high byte unmodified
  set_16_hi(&actor->y, old_y >> 8);
}


// SMB:d671
// SM2MAIN:a2ab
// Signature: [X] -> []
void ChkSmallPlatCollision(const struct SMB_actor *actor) {
  if (actor->platform_collision_flag != 0) {
    PositionPlayerOnS_Plat(actor->platform_collision_flag, actor);
  }
}

// Return true if the actor at the given index should be erased.
static inline bool offscreenboundscheck_condition(const struct SMB_actor *actor) {
  // NES note: the original had _tons_ of quirks with the carry flag,
  // because ADC and SBC were not accompanied with a CLC or SEC.
  // These quirks are separated in case a feature-enhancing port wants to remove them.

  if (actor->kind == A_FLYING_CHEEPCHEEP) {
    return false;
  }

  const i16 sl = (i16)ScreenLeft;
  const i16 sr = (i16)ScreenRight;
  const i16 e  = (i16)actor->x;

  i16 left_bound  = sl - 0x48;
  i16 right_bound = sr + 0x48;

  switch (actor->kind) {
  case A_HAMMER_BRO:
  case A_PIRANHA_PLANT:
  case A_PIRANHA_PLANT_UPSIDEDOWN:

    left_bound = sl - 0x10;

    // carry quirk
    if ((sl & 0xff) >= 0x100 - (0x48 - 0x10) - 1) {
      left_bound -= 0xff;
    }

    break;

  default: break;
  }

  // carry quirk, only for these enemies
  // NES note: These are all less than A_PIRANHA_PLANT.
  // CPY #13 clears the carry bit because actor->kind < 13.
  // SBC #$48 then subtracts 0x48+1 because carry = 0.
  switch (actor->kind) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GREEN_KOOPA_GLITCH:
  case A_GOOMBA:
  case A_BLOOBER:
  case A_BULLET_BILL:
  case A_GREEN_PARATROOPA_INPLACE:
  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_PODOBOO:

    left_bound -= 1;

    break;

  default: break;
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

    if (actor_state_get_raw_unchecked(actor) == ACTOR_STATE_SPINY_EGG) { return false; }
    if (actor->kind == A_PIRANHA_PLANT) { return false; }
    if (actor->kind == A_FLAGPOLE) { return false; }
    if (actor->kind == A_STARFLAG) { return false; }
    if (actor->kind == A_JUMPSPRING) { return false; }
    if (actor->kind == A_PIRANHA_PLANT_UPSIDEDOWN) { return false; }

    return true;
  }

  // Object is between the bounds. Don't erase.
  return false;
}

// SMB:d67a
// SM2MAIN:a2b4
// Signature: [X] -> []
void OffscreenBoundsCheck(struct SMB_actor *actor) {
  if (offscreenboundscheck_condition(actor)) {
    EraseEnemyObject(actor);
  }
}


// SMB:d6d9
// SM2MAIN:a319
// Signature: [X] -> []
void FireballEnemyCollision(struct SMB_fireball *fireball) {
  if (fireball->state == 0) { return; }
  if ((fireball->state & 0x80) != 0) { return; }
  if ((FrameCounter & 1) != 0) { return; }

  for (int i = 4; i >= 0; i--) {
    struct SMB_actor *other = &Actors[i];

    if (!actor_is_active(other)) { continue; }
    if (actor_state_is_defeated(other)) { continue; }
    if (actor_is_platform_large(other)) { continue; }
    if (other->kind == A_GOOMBA && actor_state_get_raw(other) >= 2) { continue; }
    if (other->offscr_bits_masked != 0) { continue; }

    if (boundingbox_overlaps(&other->bbox, &fireball->bbox)) {
      fireball->state = 0x80;
      HandleEnemyFBallCol(other);
    }
  }
}

static void bowser_hit_fireball(struct SMB_actor *actor, struct SMB_actor *floatey) {
  expect(actor_is(actor, A_BOWSER));

  BowserHitPoints -= 1;
  if (BowserHitPoints > 0) {
    return;
  }

  // Inlined: InitVStf
  actor->y_speed_frac = 0;
  EnemyFrenzyBuffer = FRENZYBUFFER_EMPTY;
  actor->x_speed = 0;
  actor->y_speed = -2;
  actor->kind = actor_id_deserialize(get_BowserIdentities(WorldNumber));

  actor_state_set_raw(actor, (WorldNumber < 3) ? 3 : 0);
  actor_state_set_defeated(actor);

  Square2SoundQueue = SOUND_SQ2_BOWSERFALL;
  EnemySmackScore(9, floatey);
}

// SMB:d73e
// SM2MAIN:a37f
// Signature: [X+r01] -> []
void HandleEnemyFBallCol(struct SMB_actor *actor) {
  RelativeEnemyPosition(actor);

  struct SMB_actor *actor_original;

  if (actor_get_duplicate_backref(actor, &actor_original) && actor_is(actor_original, A_BOWSER)) {
    bowser_hit_fireball(actor_original, actor);
    return;
  }

  if (actor_is(actor, A_BOWSER)) {
    bowser_hit_fireball(actor, actor);
    return;
  }

  if (actor_is(actor, A_BUZZY_BEETLE)) {
    return;
  }
  if (actor_is(actor, A_BULLET_BILL)) {
    return;
  }
  if (actor_is(actor, A_PODOBOO)) {
    return;
  }

  if (actor_is_enemy(actor)) {
    ShellOrBlockDefeat(actor);
  }
}


// SMB:d795
// SM2MAIN:a3d6
// Signature: [X] -> []
void ShellOrBlockDefeat(struct SMB_actor *actor) {
  if (actor->kind == A_PIRANHA_PLANT_UPSIDEDOWN) {
    // +1 is possible oversight in original game, didn't clc before adc
    add_low_wraparound(&actor->y, 0x18 + 1 - 0x31);
  }

  if (actor->kind == A_PIRANHA_PLANT) {
    // +1 is possible oversight in original game, didn't clc before adc
    add_low_wraparound(&actor->y, 0x18 + 1);
  }

  if (SMB1_ONLY && actor->kind == A_PIRANHA_PLANT) {
    // this reimplements a bug in SMB1
    // NES note: The "A" register is overwritten by the Piranha plant case
    ChkToStunEnemies(actor_id_deserialize(actor->y & 0xff), actor);
  } else {
    ChkToStunEnemies(actor->kind, actor);
  }

  actor_state_clear_kicked(actor);
  actor_state_clear_falling_override(actor);
  actor_state_set_defeated(actor);

  if (actor_is(actor, A_GOOMBA)) {
    EnemySmackScore(1, actor);
  } else if (actor_is(actor, A_HAMMER_BRO)) {
    EnemySmackScore(6, actor);
  } else {
    EnemySmackScore(2, actor);
  }
}


// SMB:d7bc
// SM2MAIN:a408
// Signature: [A, X] -> []
void EnemySmackScore(const u8 param_1, struct SMB_actor *actor) {
  SetupFloateyNumber(param_1, actor);
  Square1SoundQueue = SOUND_SQ1_KICK;
}


// SMB:d7c4
// SM2MAIN:a410
// Signature: [X] -> []
void PlayerHammerCollision(struct SMB_misc *misc) {
  if ((FrameCounter & 1) == 0) {
    return;
  }

  if (SMB2J_ONLY) {
    if (Player_OffscreenBits != 0) {
      // If any part of the player is clipping the top/bottom or left/right edges of the screen
      return;
    }
  }

  if (TimerControl != 0) {
    return;
  }

  if (Misc_OffscreenBits != 0) {
    return;
  }

  // Inlined: PlayerCollisionCore
  const bool bVar2 = boundingbox_overlaps(&Player.bbox,
                                          &misc->bbox);

  if (bVar2) {
    if (!misc->collision_flag) {
      misc->collision_flag = true;
      misc->x_speed *= -1;
      if (StarInvincibleTimer == 0) {
        InjurePlayer();
      }
    }
  } else {
    misc->collision_flag = false;
  }
}


// SMB:d800
// SM2MAIN:a44f
// Signature: [X] -> []
void HandlePowerUpCollision(struct SMB_actor *actor) {
  // note: the caller always set X to r08

  EraseEnemyObject(actor);

  if (SMB2J_ONLY) {
    if (actor->powerup_type == POWERUP_POISONSHROOM) {
      InjurePlayer();
      return;
    }
  }

  SetupFloateyNumber(6, actor);

  Square2SoundQueue = SOUND_SQ2_POWERUP_GRAB;

  if (actor->powerup_type == POWERUP_1UP) {
    actor->floateynum_control = 0xb;
  } else if (actor->powerup_type == POWERUP_STAR) {
    StarInvincibleTimer = 0x23;
    AreaMusicQueue = MUSIC_AREA_STAR;
  } else if (Player.status == PLAYERSTATUS_SMALL) {
    Player.status = PLAYERSTATUS_BIG;
    GameEngineSubroutine = GR_CHANGESIZE;
    Player.state = PLAYERSTATE_ONGROUND;
    TimerControl = 0xff;
    ScrollAmount = 0;
  } else if (Player.status == PLAYERSTATUS_BIG) {
    Player.status = PLAYERSTATUS_FIREFLOWER;
    GetPlayerColors();
    GameEngineSubroutine = GR_FIREFLOWER;
    Player.state = PLAYERSTATE_ONGROUND;
    TimerControl = 0xff;
    ScrollAmount = 0;
  }
}


// SMB:d853
// SM2MAIN:a4ab
// Signature: [X] -> []
void PlayerEnemyCollision(struct SMB_actor *actor) {
  // Note: X is always equal to r08 at the caller

  if (FrameCounter & 1) {
    return;
  }
  if (CheckPlayerVertical()) {
    return;
  }
  if (actor->offscr_bits_masked != 0) {
    return;
  }
  if (GameEngineSubroutine != GR_CONTROL) {
    return;
  }
  if (actor_state_is_defeated(actor)) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs
  // Inlined: PlayerCollisionCore
  const bool bVar3 = boundingbox_overlaps(&Player.bbox,
                                          &actor->bbox);
  if (!bVar3) {
    actor_collideswith_player_clear(actor);
    return;
  }

  if (actor->kind == A_POWERUP) {
    expect_is_powerupoff(actor->self_idx);
    HandlePowerUpCollision(actor);
    return;
  }

  if (StarInvincibleTimer != 0) {
    ShellOrBlockDefeat(actor);
    return;
  }

  if (actor_collideswith_player(actor)) {
    return;
  }

  if (actor->offscr_bits_masked != 0) {
    return;
  }

  actor_collideswith_player_set(actor);

  if (actor->kind == A_PODOBOO || actor->kind == A_PIRANHA_PLANT) {
    InjurePlayer();
    return;
  }

  if (actor->kind == A_PIRANHA_PLANT_UPSIDEDOWN) {
    InjurePlayer();
    return;
  }

  if ((actor->kind != A_SPINY) && (actor->kind != A_BULLET_BILL_CANNON)) {
    if (!actor_is_enemy(actor)) {
      InjurePlayer();
      return;
    }

    if (AreaType == AREA_WATER) {
      InjurePlayer();
      return;
    }

    if (!actor_state_is_kicked(actor) && (actor_state_get_raw(actor) & 6) != 0) {
      if (actor->kind == A_GOOMBA) {
        return;
      }
      Square1SoundQueue = SOUND_SQ1_KICK;
      actor_state_set_kicked(actor);
      actor->x_speed = EnemyFacePlayer(actor) ? -0x30 : 0x30;

      const u8 interval_timer = actor->interval_timer;

      u8 points;

      switch (interval_timer) {
      case 0:  points = 10; break;
      case 1:  points = 6; break;
      case 2:  points = 4; break;
      default: points = StompChainCounter + 3; break;
      }

      SetupFloateyNumber(points, actor);
      return;
    }
  }

  expect(actor_is_enemy(actor) || actor->kind == A_BULLET_BILL_CANNON);

  if (StompTimer == 0) {
    bool cond1 = false;

    switch (actor->kind) {
    case A_GREEN_KOOPA:
    case A_RED_KOOPA_GREENLIKE:
    case A_BUZZY_BEETLE:
    case A_RED_KOOPA:
    case A_GREEN_KOOPA_GLITCH:
    case A_PIRANHA_PLANT_UPSIDEDOWN:
    case A_HAMMER_BRO:
    case A_GOOMBA:
      cond1 = true;
      break;

    default:
      cond1 = (actor->y & 0xff) <= (u8)((Player.y & 0xff) + 0xC);
      break;
    }

    bool cond2 = Player.y_speed <= 0;

    if (SMB2J_ONLY) {
      cond2 = Player.y_speed <= 0 && Player.y_speed != -128;
    }

    if (cond1 && cond2) {
      if (InjuryTimer != 0) {
        return;
      }

      // Inlined: ChkEnemyFaceRight
      // Inlined: LInj

      const bool right_of_enemy = Player_Rel_XPos >= Enemy_Rel_XPos;
      const bool enemy_facing_left = actor->moving_dir != DIR_RIGHT;

      if (right_of_enemy && enemy_facing_left) {
        EnemyTurnAround(actor);
      }
      if (!right_of_enemy && !enemy_facing_left) {
        EnemyTurnAround(actor);
      }

      InjurePlayer();

      return;
    }
  }

  if (actor->kind == A_SPINY) {
    InjurePlayer();
    return;
  }
  Square1SoundQueue = SOUND_SQ1_SWIM_OR_SQUISH;

  bool cond3 = true;

  u8 points;

  switch (actor->kind) {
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

  default:
    cond3 = true;
    break;
  }

  if (cond3) {
    bool cond4 = false;

    switch (actor->kind) {
    case A_GREEN_KOOPA:
    case A_RED_KOOPA_GREENLIKE:
    case A_BUZZY_BEETLE:
    case A_RED_KOOPA:
    case A_GREEN_KOOPA_GLITCH:
    case A_PIRANHA_PLANT_UPSIDEDOWN:
    case A_GOOMBA:
      cond4 = true;
      break;

    default:
      cond4 = false;
      break;
    }

    if (cond4) {
      actor_state_set_raw(actor, ACTOR_STATE_STOMPED);
      StompChainCounter += 1;
      SetupFloateyNumber(StompChainCounter + StompTimer, actor);
      StompTimer += 1;

      actor->interval_timer = !PrimaryHardMode ? 16 : 11;

      if (SMB1_ONLY) {
        Player.y_speed = -4;
      }
      if (SMB2J_ONLY) {
        SetBounce(actor);
      }
    } else {
      if (SMB2J_ONLY) {
        SetBounce(actor);
      }

      actor->kind = actor_is_even(actor) ? A_GREEN_KOOPA : A_RED_KOOPA_GREENLIKE;
      actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
      SetupFloateyNumber(3, actor);
      // Inlined: InitVStf
      actor->y_speed = 0;
      actor->y_speed_frac = 0;
      actor->x_speed = EnemyFacePlayer(actor) ? -8 : 8;
      if (SMB1_ONLY) {
        Player.y_speed = -4;
      }
    }
  } else {
    SetupFloateyNumber(points, actor);
    const u8 old_movingdir = actor->moving_dir;

    // Inlined: SetStun (SMB1), NoDemote (SMB2J)
    // Note: removing an Actors.state assignment here because it's not read until it's written to again

    SetStun2(actor);
    actor->moving_dir = old_movingdir;
    actor_state_set_raw(actor, 0);
    actor_state_set_defeated(actor);
    // Inlined: InitVStf
    actor->y_speed = 0;
    actor->y_speed_frac = 0;
    actor->x_speed = 0;

    if (SMB1_ONLY) {
      Player.y_speed = -3;
    }
    if (SMB2J_ONLY) {
      SetBounce(actor);
    }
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

  if (SMB2J_ONLY) {
    if (StarInvincibleTimer != 0) {
      return;
    }
  }

  ForceInjury();
}


// SMB:d931
// SM2MAIN:a58f
// Signature: [] -> []
void ForceInjury(void) {
  // NES note: The caller always sets register "A" to 0, so we're omitting a parameter.

  if (Player.status == PLAYERSTATUS_SMALL) {
    EventMusicQueue = MUSIC_EVENT_DEATH;
    Player.y_speed = -4;
    Player.x_speed = 0;
    GameEngineSubroutine = GR_DEATH;
  } else {
    InjuryTimer = 8;
    Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;
    Player.status = PLAYERSTATUS_SMALL;
    GetPlayerColors();
    GameEngineSubroutine = GR_INJURYBLINK;
  }
  Player.state = PLAYERSTATE_JUMPINGORSWIMMING;
  TimerControl = 0xff;
  ScrollAmount = 0;
}


// SMB:da05
// SM2MAIN:a66e
// Signature: [X] -> [Y]
bool EnemyFacePlayer(struct SMB_actor *actor) {
  const struct_ncr00 sVar2 = PlayerEnemyDiff(actor);
  actor->moving_dir = sVar2.n ? 2 : 1;
  return sVar2.n;
}


// SMB:da11
// SM2MAIN:a67a
// Signature: [A, X] -> []
void SetupFloateyNumber(const u8 param_1, struct SMB_actor *actor) {
  actor->floateynum_control = param_1;
  actor->floateynum_timer = 0x30;
  actor->floateynum_y = (actor->y & 0xff);
  actor->floateynum_x = Enemy_Rel_XPos;
}


static inline bool EnemiesCollision_condition(const struct SMB_actor *actor) {
  if (!actor_is_enemy(actor)) { return true; }
  if (actor->kind == A_LAKITU) { return true; }
  if (actor->kind == A_PIRANHA_PLANT) { return true; }
  if (actor->kind == A_PIRANHA_PLANT_UPSIDEDOWN) { return true; }

  if (actor->offscr_bits_masked != 0) { return true; }

  return false;
}

// SMB:da33
// SM2MAIN:a69c
// Signature: [X] -> []
void EnemiesCollision(struct SMB_actor *actor) {
  if ((FrameCounter & 1) == 0) {
    return;
  }

  if (AreaType == AREA_WATER) {
    return;
  }

  if (EnemiesCollision_condition(actor)) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs

  for (int i = actor->self_idx - 1; i >= 0; i--) {
    struct SMB_actor *other = &Actors[i];

    if (!actor_is_active(other)) {
      continue;
    }

    if (EnemiesCollision_condition(other)) {
      continue;
    }

    const bool bVar2 = boundingbox_overlaps(&other->bbox, &actor->bbox);

    if (!bVar2) {
      actor_collideswith_actor_clear(other, actor);
    } else if (actor_state_is_kicked(actor) || actor_state_is_kicked(other)) {
      ProcEnemyCollisions(actor, other);
    } else if (!actor_collideswith_actor(other, actor)) {
      actor_collideswith_actor_set(other, actor);
      ProcEnemyCollisions(actor, other);
    }
  }
}


// SMB:dab4
// SM2MAIN:a725
// Signature: [X, Y+r01] -> []
void ProcEnemyCollisions(struct SMB_actor *actor1, struct SMB_actor *actor2) {
  if (actor_state_is_defeated(actor1) || actor_state_is_defeated(actor2)) {
    return;
  }

  if (actor_state_get_raw(actor1) < 6) {
    if (actor_state_get_raw(actor2) < 6) {
      EnemyTurnAround(actor2);
      EnemyTurnAround(actor1);
      return;
    }

    if (actor_is(actor2, A_HAMMER_BRO)) {
      return;
    }

    ShellOrBlockDefeat(actor1);
    SetupFloateyNumber(actor2->shell_chain_counter + 4,
                       actor1);
    actor2->shell_chain_counter += 1;
    return;
  }

  if (actor_is(actor1, A_HAMMER_BRO)) {
    return;
  }

  if (actor_state_is_kicked(actor2)) {
    SetupFloateyNumber(6, actor1);
    ShellOrBlockDefeat(actor1);
  }

  ShellOrBlockDefeat(actor2);
  SetupFloateyNumber(actor1->shell_chain_counter + 4, actor2);
  actor1->shell_chain_counter += 1;
}


// SMB:db1c
// SM2MAIN:a78d
// Signature: [X] -> []
void EnemyTurnAround(struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GREEN_KOOPA_GLITCH:
  case A_GOOMBA:
  case A_GREEN_PARATROOPA:
  case A_SPINY:
    // Inlined: RXSpd
    actor->x_speed *= -1;
    actor->moving_dir ^= 3;
    break;

  default: break;
  }
}


static inline void ChkForPlayerC_LargeP(const struct SMB_actor *actor1, struct SMB_actor *actor2);

// SMB:db45
// SM2MAIN:a7ba
// Signature: [X] -> []
void LargePlatformCollision(struct SMB_actor *actor) {
  actor->platform_collision_flag = 0xff;
  if ((TimerControl == 0) && (actor_state_get_raw(actor) < 0x80)) {
    if (actor_is(actor, A_LARGEPLATFORM_BALANCE)) {
      ChkForPlayerC_LargeP(&Actors[actor_state_get_raw(actor)], actor);
    }
    ChkForPlayerC_LargeP(actor, actor);
  }
}


// SMB:db5f
// SM2MAIN:a7d4
// Signature: [X, r08] -> []
static inline void ChkForPlayerC_LargeP(const struct SMB_actor *actor1, struct SMB_actor *actor2) {
  if (CheckPlayerVertical()) {
    return;
  }

  // Inlined: GetEnemyBoundBoxOfs

  const u8 bVar1 = (actor1->y & 0xff);
  // Inlined: PlayerCollisionCore
  const bool bVar3 = boundingbox_overlaps(&Player.bbox,
                                          &actor1->bbox);
  if (bVar3) {
    ProcLPlatCollisions(actor1, bVar1, actor2);
  }
}


// SMB:db7b
// SM2MAIN:a7f0
// Signature: [X] -> []
void SmallPlatformCollision(struct SMB_actor *actor) {
  if (TimerControl != 0) {
    return;
  }

  actor->platform_collision_flag = 0;

  if (CheckPlayerVertical()) {
    return;
  }

  for (int i = 2; i > 0; i--) {
    // Inlined: GetEnemyBoundBoxOfs
    // NES note: (Enemy_OffscreenBits & 0x2) came from GetEnemyBoundBoxOfs. We're inlining it here.
    if ((Enemy_OffscreenBits & 0x2) != 0) {
      return;
    }

    if ((actor->bbox.tl_y >= 0x20)) {
      // Inlined: PlayerCollisionCore
      const bool bVar3 = boundingbox_overlaps(&Player.bbox,
                                              &actor->bbox);
      if (bVar3) {
        ProcLPlatCollisions(actor, i, actor);
        return;
      }
    }

    actor->bbox.tl_y += 0x80;
    actor->bbox.br_y += 0x80;
  }
}


// SMB:dbbc
// SM2MAIN:a831
// Signature: [X, r00, r08] -> []
void ProcLPlatCollisions(const struct SMB_actor *actor1, const u8 param_3, struct SMB_actor *actor2) {
  if (((u8)(actor1->bbox.br_y - Player.bbox.tl_y) < 4) && (Player.y_speed < 0)) {
    Player.y_speed = 1;
  }

  if (((u8)(Player.bbox.br_y - actor1->bbox.tl_y) < 6) && (Player.y_speed >= 0)) {
    u8 tmp3 = param_3;
    if (!actor_is(actor1, A_SMALLPLATFORM_1) && (!actor_is(actor1, A_SMALLPLATFORM_2))) {
      tmp3 = actor1->self_idx;
    }
    actor2->platform_collision_flag = tmp3;
    Player.state = PLAYERSTATE_ONGROUND;
  } else if ((u8)(Player.bbox.br_x - actor1->bbox.tl_x) <= 7) {
    ImpedePlayerMove(DIR_RIGHT);
  } else if ((u8)(actor1->bbox.br_x - Player.bbox.tl_x - 1) <= 8) {
    ImpedePlayerMove(DIR_LEFT);
  }
}


// SMB:dc19
// SM2MAIN:a88e
// Signature: [A, X] -> []
void PositionPlayerOnS_Plat(const u8 param_1, const struct SMB_actor *actor) {
  expect(param_1 == 1 || param_1 == 2);

  if ((GameEngineSubroutine != GR_DEATH) && ((actor->y >> 8) == 1)) {
    u16 ypos = actor->y;
    if (param_1 == 1) {
      add_low_wraparound(&ypos, 0x80);
    }
    ypos -= 32;

    Player.y = ypos;

    Player.y_speed = 0;
    Player.y_speed_frac = 0;
  }
}


// SMB:dc21
// SM2MAIN:a896
// Signature: [X] -> []
void PositionPlayerOnVPlat(const struct SMB_actor *actor) {
  if (GameEngineSubroutine == GR_DEATH) {
    return;
  }

  const u16 e = actor->y;

  if (e >= 0x100 && e < 0x200) {
    Player.y = e - 0x20;

    Player.y_speed = 0;
    Player.y_speed_frac = 0;
  }
}


// Return true if the player is vertically off the screen.
//
// SMB:dc41
// SM2MAIN:a8b6
// Signature: [] -> [C]
bool CheckPlayerVertical(void) {
  if (SMB1_ONLY) {
    if ((Player_OffscreenBits & 0xf0) == 0xf0) {
      // Player is completely above or below the screen
      return true;
    }
    if (Player.y >= 0x1d0 && Player.y < 0x200) {
      return true;
    }
  }

  if (SMB2J_ONLY) {
    if ((Player_OffscreenBits & 0xf0) != 0) {
      // Player is partially above or below the screen
      return true;
    }
  }

  return false;
}


static inline bool handle_coin_metatile(const u16 mt_x, const u16 mt_y) {
  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);
  if (mt == MT_COIN || mt == MT_COIN_UNDERWATER) {
    Square2SoundQueue = SOUND_SQ2_COIN;

    set_and_draw_blank_metatile(mt_x, mt_y);

    CoinTallyFor1Ups += 1;
    GiveOneCoin();
    return true;
  }

  return false;
}


static void handle_vertical_pipe(void) {
  ChangeAreaTimer = 0x30;
  GameEngineSubroutine = GR_VERTICALPIPEENTRY;
  Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;

  Player.sprite_draw_behind = true;
  Player.sprite_palette = 0;

  if (WarpZoneControl != 0) {
    u8 bVar1;

    if (SMB1_ONLY) {
      if ((Player.x & 0xff) < 0x60) {
        bVar1 = get_WarpZoneNumbers((WarpZoneControl & 3) * 4);
      } else if ((Player.x & 0xff) < 0xa0) {
        bVar1 = get_WarpZoneNumbers((WarpZoneControl & 3) * 4 + 1);
      } else {
        bVar1 = get_WarpZoneNumbers((WarpZoneControl & 3) * 4 + 2);
      }
      WorldNumber = bVar1 - 1;
    }

    if (SMB2J_ONLY) {
      if (HardWorldFlag) {
        bVar1 = get_WarpZoneNumbers(WarpZoneControl & 0xf) - 9;
      } else {
        bVar1 = get_WarpZoneNumbers(WarpZoneControl & 0xf);
      }
      WorldNumber = bVar1 - 1;
    }

    expect(load_area(&LoadedArea, get_canonical_worldnumber(), 0));

    EventMusicQueue = MUSIC_EVENT_STOP;
    EntrancePage = 0;
    AreaNumber = 0;
    LevelNumber = 0;
    AltEntranceControl = 0;
    Hidden1UpFlag = true;
    FetchNewGameTimerFlag = true;
  }
}

static bool handle_climbing(const u16 mt_x, const u16 mt_y) {
  // Slightly modified from HandleClimbing
  // SMB:de2e
  // SM2MAIN:aa9f

  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

  if (!metatile_is_climbable(mt)) {
    return false;
  }
  if (!((Player.x & 0xf) >= 6 && (Player.x & 0xf) < 10)) {
    return true;
  }

  expect_weak(Player.y >= 0x100 && Player.y < 0x200);

  if ((mt == MT_FLAGPOLE_T) || (mt == MT_FLAGPOLE_M)) {
    if (GameEngineSubroutine != GR_ENDLEVEL) {
      Player.facing_dir = DIR_RIGHT;
      ScrollLock += 1;
      if (GameEngineSubroutine != GR_FLAGPOLESLIDE) {
        KillEnemies(A_BULLET_BILL_CANNON);
        EventMusicQueue = MUSIC_EVENT_STOP;
        FlagpoleSoundQueue = SOUND_SQ1_FLAGPOLE;
        FlagpoleCollisionYPos = (Player.y & 0xff);

        FlagpoleScore = 0;

        static const u8 flagpole_score_y_pos[] = {24, 34, 80, 104, 144};

        // Award the player points depending on how far up the flag pole they are
        for (int i = 4; i > 0; i--) {
          if (flagpole_score_y_pos[i] <= (Player.y & 0xff)) {
            FlagpoleScore = i;
            break;
          }
        }

        // In SMB2J, if the coins are a multiple of 11 and have the same digit as the last digit of the timer,
        // then award a 1-up.

        if (SMB2J_ONLY) {
          if (CoinDisplay[0] == CoinDisplay[1] && CoinDisplay[0] == GameTimerDisplay[2]) {
            FlagpoleScore = 5;
          }
        }
      }
      GameEngineSubroutine = GR_FLAGPOLESLIDE;
    }
  } else if ((mt == MT_SPECIAL_VINE) && ((Player.y & 0xff) < 0x20)) {
    GameEngineSubroutine = GR_VINEAUTOCLIMB;
  }
  Player.state = PLAYERSTATE_CLIMBING;
  Player.x_speed = 0;
  Player.x_speed_frac = 0;
  if ((u8)((Player.x & 0xff) - (ScreenLeft & 0xff)) < 0x10) {
    Player.facing_dir = DIR_LEFT;
  }

  // NES note: The game assumes Player.facing_dir is >= 1, but that's not always the case.
  // It can = 0, and when it is, it references a 6502 instruction operand ($8A in SMB1, $69 in SMB2J).
  // It occurs in level 2-1 in this SMB1 TAS: https://tasvideos.org/6913S
  //
  // It sometimes = 3 as well.
  // It occurs in level 8-2 in this SMB2J TAS: https://tasvideos.org/5394S

  i8 x_add = 0;
  i8 x_page_add = 0;
  switch (Player.facing_dir) {
  case 0:
    x_add = SMB1_2J_SWITCH((i8)0x8a, (i8)0x69);
    x_page_add = 7;
    break;

  case DIR_RIGHT:
    x_add = -7;
    x_page_add = -1;
    break;

  case DIR_LEFT:
    x_add = 7;
    x_page_add = 0;
    break;

  case 3:
    x_add = -1;
    x_page_add = 24;
    break;
  }

  Player.x &= 0xff00;
  Player.x += ((u8)(mt_x * 16) + x_add) & 0xff;

  if ((mt_x % 32) == 0) {
    // mt_x is the first column of an even page

    Player.x &= 0x00ff;
    Player.x += ScreenRight & 0xff00;
    Player.x += (x_page_add) << 8;
  }

  return true;
}

static bool handle_sideways_pipe(const enum SMB_metatile mt) {
  if ((mt == MT_WATERPIPE_B || mt == MT_PIPE_SIDEWAYS_BL) && (Player.state == PLAYERSTATE_ONGROUND) && (Player.facing_dir == DIR_RIGHT)) {
    // Yes, the original game reads sprite attributes to determine behavior!
    if (!Player.sprite_draw_behind && Player.sprite_palette == 0) {
      Square1SoundQueue = SOUND_SQ1_PIPE_OR_INJURY;
    }

    Player.sprite_draw_behind = true;

    if ((Player.x & 0xf) != 0) {
      const bool first_page = ScreenLeft >= 0 && ScreenLeft < 256;
      ChangeAreaTimer = first_page ? 0xa0 : 0x34;
    }

    if (GameEngineSubroutine == GR_CONTROL) {
      GameEngineSubroutine = GR_SIDEEXITPIPEENTRY;
    }
    return true;
  }

  return false;
}

static bool handle_side_metatiles(const u16 mt_x, const u16 mt_y, const bool top, const u8 dir) {
  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

  if (mt == MT_0) {
    return false;
  }

  if (top) {
    // Don't handle if these are the metatiles

    if (mt == MT_PIPE_SIDEWAYS_TL || mt == MT_WATERPIPE_T) {
      return false;
    }

    if (metatile_is_climbable(mt)) {
      return false;
    }
  }

  // All of the cases below are mutually exclusive, so we can freely reorder them.

  if (handle_coin_metatile(mt_x, mt_y)) {
    return true;
  }

  if (handle_climbing(mt_x, mt_y)) {
    return true;
  }

  if (metatile_is_hidden(mt)) {
    return true;
  }

  if (metatile_is_jumpspring(mt)) {
    if (JumpspringAnimCtrl != 0) {
      return true;
    }
  }

  if (handle_sideways_pipe(mt)) {
    return true;
  }

  ImpedePlayerMove(dir);

  return true;
}

static bool handle_top_metatiles(const u16 mt_x, const u16 mt_y) {
  if (handle_coin_metatile(mt_x, mt_y)) {
    return true;
  }

  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

  if (mt != MT_0 && Player.y_speed < 0 && (Player.y & 0xf) >= 4) {
    if (metatile_is_bumpable_for_player(mt)) {
      if ((AreaType != AREA_WATER) && (BlockBounceTimer == 0)) {
        const u16 old_y = Player.y;
        PlayerHeadCollision(mt_x, mt_y);

        // Sanity check, because this function assumes y is within [0x100, 0x1ce].
        // Might not be needed.
        expect_weak(Player.y == old_y);
      } else {
        Player.y_speed = 1;
      }
    } else {
      if (mt != MT_SPECIAL_VINE) {
        Square1SoundQueue = SOUND_SQ1_BUMP;
      }
      Player.y_speed = 1;
    }
  }

  return false;
}

static bool handle_bottom_metatiles(const u16 mt_x_1, const u16 mt_x_2, const u16 mt_y) {
  const enum SMB_metatile mt_1 = get_metatile(mt_x_1, mt_y);
  const enum SMB_metatile mt_2 = get_metatile(mt_x_2, mt_y);

  // mt_1 (left) takes priority, then mt_2 (right)
  const enum SMB_metatile mt = mt_1 != MT_0 ? mt_1 : mt_2;
  const u8 mt_x = mt_1 != MT_0 ? mt_x_1 : mt_x_2;

  if (handle_coin_metatile(mt_x, mt_y)) {
    return true;
  }

  if (mt == MT_AXE && Player.y_speed >= 0) {
    set_opermodetask(OMT_VICTORY_BRIDGECOLLAPSE);
    if (SMB2J_ONLY) {
      LoadMarioPhysics();
    }
    Player.x_speed = 0x18;

    // Yes, this always clears the right metatile.
    // If the axe was on the left, it's not cleared.
    set_and_draw_blank_metatile(mt_x_2, mt_y);
    return true;
  }

  if (mt != MT_0 && Player.y_speed >= 0 && !metatile_is_hidden(mt) && !metatile_is_climbable(mt)) {
    if (JumpspringAnimCtrl == 0) {
      if ((Player.y & 0xf) >= 5) {
        ImpedePlayerMove(Player.moving_dir);
        return true;
      }
      if (metatile_is_jumpspring(mt)) {
        VerticalForce = 0x70;
        if (SMB2J_ONLY) {
          VerticalForceDown = 0x70;
        }
        JumpspringForce = -7;
        JumpspringTimer = 3;
        JumpspringAnimCtrl = 1;
      }

      if (mt_1 == MT_PIPE_VERT_WARP_TL && mt_2 == MT_PIPE_VERT_WARP_TR && (Up_Down_Buttons & BUTTON_D) != 0) {
        handle_vertical_pipe();
      }

      Player.y &= 0xfff0;
      Player.y_speed = 0;
      Player.y_speed_frac = 0;
      StompChainCounter = 0;
    }
    Player.state = PLAYERSTATE_ONGROUND;
  }

  return false;
}


// SMB:dc64
// SM2MAIN:a8d2
// Signature: [] -> []
void PlayerBGCollision(void) {
  if (DisableCollisionDet) {
    return;
  }

  // GameEngineSubroutine < 4 or GameEngineSubroutine == 11
  switch (GameEngineSubroutine) {
  case GR_INIT:
  case GR_VINEAUTOCLIMB:
  case GR_SIDEEXITPIPEENTRY:
  case GR_VERTICALPIPEENTRY:
  case GR_DEATH:
    return;

  default: break;
  }

  if (!SwimmingFlag) {
    if ((Player.state == PLAYERSTATE_ONGROUND) || (Player.state == PLAYERSTATE_CLIMBING)) {
      Player.state = PLAYERSTATE_FALLING;
    }
  } else {
    Player.state = PLAYERSTATE_JUMPINGORSWIMMING;
  }

  if (Player.y < 0x100 || Player.y >= 0x200) {
    return;
  }

  Player.collision_bits = PLAYER_COLLISIONBIT_ALL;

  if (Player.y > 0x1ce) {
    return;
  }

  u8 tmp1;

  if (Player.is_crouching || Player.is_small) {
    tmp1 = 2;
  } else {
    if (SwimmingFlag) {
      tmp1 = 1;
    } else {
      tmp1 = 0;
    }
  }

  // Note: assuming these both cannot be non-zero. it simplifies a lookup.
  expect(!Player.is_small || !Player.is_crouching);

  const u16 upperextent = tmp1 == 2 ? 0x110 : 0x120;

  const u8 yadder_top = tmp1 == 2 ? 18 : (tmp1 == 0 ? 4 : 2);
  const u8 yadder_top_side = tmp1 == 2 ? 24 : 8;

  if (Player.y >= upperextent) {
    // Inlined: BlockBufferColli_Head
    // head collision
    // Player + (8, 4) or Player + (8, 2) or Player + (8, 18)

    // 4 2 18
    const u16 mt_x = (Player.x + 8) / 16;
    const u16 mt_y = (Player.y + yadder_top - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_top_metatiles(mt_x, mt_y)) {
      return;
    }
  }

  // DoFootCheck

  if (Player.y < 0x1cf) {
    // Inlined: BlockBufferColli_Feet
    // foot check 1: Player + (3, 32)
    // foot check 2: Player + (12, 32)

    const u16 mt_x_1 = (Player.x + 3) / 16;
    const u16 mt_x_2 = (Player.x + 12) / 16;
    const u16 mt_y = (Player.y + 32 - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_bottom_metatiles(mt_x_1, mt_x_2, mt_y)) {
      return;
    }
  }

  // DoPlayerSideCheck

  if (Player.y >= 0x120 && Player.y < 0x1e4) {
    // Inlined: BlockBufferColli_Side
    // side check 1
    // Player + (2, 8) or Player + (2, 24)

    const u16 mt_x = (Player.x + 2) / 16;
    const u16 mt_y = (Player.y + yadder_top_side - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_side_metatiles(mt_x, mt_y, true, DIR_LEFT)) {
      return;
    }
  }

  if (Player.y >= 0x108 && Player.y < 0x1d0) {
    // Inlined: BlockBufferColli_Side
    // side check 2
    // Player + (2, 24)

    const u16 mt_x = (Player.x + 2) / 16;
    const u16 mt_y = (Player.y + 24 - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_side_metatiles(mt_x, mt_y, false, DIR_LEFT)) {
      return;
    }
  }

  if (Player.y >= 0x120 && Player.y < 0x1d0) {
    // Inlined: BlockBufferColli_Side
    // side check 1
    // Player + (13, 8) or Player + (13, 24)

    const u16 mt_x = (Player.x + 13) / 16;
    const u16 mt_y = (Player.y + yadder_top_side - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_side_metatiles(mt_x, mt_y, true, DIR_RIGHT)) {
      return;
    }
  }

  if (Player.y >= 0x108 && Player.y < 0x1d0) {
    // Inlined: BlockBufferColli_Side
    // side check 2
    // Player + (13, 24)

    const u16 mt_x = (Player.x + 13) / 16;
    const u16 mt_y = (Player.y + 24 - 0x100) / 16 - MT_Y_TOP_MARGIN;

    if (handle_side_metatiles(mt_x, mt_y, false, DIR_RIGHT)) {
      return;
    }
  }
}


// SMB:df4b
// SM2MAIN:abd4
// Signature: [r00] -> []
void ImpedePlayerMove(const u8 dir) {
  if (dir == DIR_RIGHT) {
    if (Player.x_speed >= 0) {
      SideCollisionTimer = 0x10;
      Player.x_speed = 0;
      Player.x -= 1;
    }

    player_collides_right_clear();
  } else {
    if ((i8)(Player.x_speed - 1) < 0) {
      SideCollisionTimer = 0x10;
      Player.x_speed = 0;
      Player.x += 1;
    }

    player_collides_left_clear();
  }
}


// SMB:dfc1
// SM2MAIN:ac4a
// Signature: [X] -> []
void EnemyToBGCollisionDet(struct SMB_actor *actor) {
  // Note: this reads the actor state even if the slot is deactivated

  if (actor_state_is_defeated_unchecked(actor)) {
    return;
  }

  // Inlined: SubtEnemyYPos
  const bool bVarDD = (u8)((actor->y & 0xff) + 0x3e) > 0x43;
  if (!bVarDD) {
    return;
  }

  switch (actor->kind) {
  case A_GREEN_PARATROOPA:
    EnemyJump(actor);
    return;

  case A_HAMMER_BRO:
    HammerBroBGColl(actor);
    return;

  case A_SPINY:
    if ((actor->y & 0xff) < 0x25) {
      return;
    }
    break;

  case A_POWERUP:
  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_BUZZY_BEETLE:
  case A_RED_KOOPA:
  case A_GREEN_KOOPA_GLITCH:
  case A_GOOMBA:
    break;

  default:
    return;
  }

  // Inlined: ChkUnderEnemy
  const u16 mt_x = (actor->x + 8) / 16;
  const u16 mt_y = ((actor->y & 0xff) + 24) / 16 - MT_Y_TOP_MARGIN;

  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);
  const u8 y_lower = actor->y & 0xf;

  if (!metatile_is_solid_for_actor(mt)) {
    ChkForRedKoopa(actor);
    return;
  }

  if (mt == MT_SPECIAL_BLOCKHIT) {
    if (SMB1_ONLY) {
      set_metatile(mt_x, mt_y, MT_0);
    }

    const bool is_enemy = actor_is_enemy(actor);

    if (is_enemy) {
      if (actor->kind == A_GOOMBA) {
        // Inlined: KillEnemyAboveBlock
        ShellOrBlockDefeat(actor);
        actor->y_speed = -4;
      }
      SetupFloateyNumber(1, actor);
    }

    if (SMB1_ONLY && is_enemy) {
      // this reimplements a bug in SMB1
      // NES note: The "A" register is overwritten by the call to SetupFloateyNumber.
      // The value happens to be Enemy_Rel_XPos
      ChkToStunEnemies(actor_id_deserialize(Enemy_Rel_XPos), actor);
    } else {
      ChkToStunEnemies(actor->kind, actor);
    }

    return;
  }

  if ((u8)(y_lower - 8) > 4) {
    ChkForRedKoopa(actor);
    return;
  }
  if (!actor_state_is_falling_override(actor)) {
    const u8 tmp1 = actor_state_get_raw(actor);
    if (actor_state_is_kicked(actor)) {
      DoEnemySideCheck(actor);
      return;
    }
    if (tmp1 == ACTOR_STATE_NORMAL) {
      DoEnemySideCheck(actor);
      return;
    }
    if (tmp1 == ACTOR_STATE_STUN) {
      actor->interval_timer = actor_is(actor, A_SPINY) ? 0 : 0x10;
      actor_state_set_raw(actor, ACTOR_STATE_UPSIDEDOWN);
      EnemyLanding(actor);
      return;
    }
    if (tmp1 != ACTOR_STATE_SPINY_EGG) {
      if (tmp1 != ACTOR_STATE_NORMAL && tmp1 != ACTOR_STATE_FALLING) {
        return;
      }
    }

    bool cond = true;

    if (actor->kind == A_SPINY) {
      actor->moving_dir = DIR_RIGHT;
      actor->x_speed = 8;
      cond = (FrameCounter & 7) != 0;
    }

    if (actor->kind == A_GOOMBA) {
      cond = false;
    }

    if (cond) {
      const struct_ncr00 sVar5 = PlayerEnemyDiff(actor);

      const u8 tmp2 = sVar5.n ? DIR_LEFT : DIR_RIGHT;

      if (actor->moving_dir == tmp2) {
        ChkForBump_HammerBroJ(actor);
      }
    }
  }

  EnemyLanding(actor);
  if (actor_state_is_kicked(actor)) {
    actor_state_clear_falling_override(actor);
    return;
  }
  actor_state_set_raw(actor, ACTOR_STATE_NORMAL);
}


// SMB:e01b
// SM2MAIN:aca3
// Signature: [A, X] -> []
// SMB2J signature: [X] -> []
void ChkToStunEnemies(const enum SMB_actor_kind actor_kind, struct SMB_actor *actor) {
  if (SMB1_ONLY) {
    // Turn these enemies into koopas
    switch (actor_kind) {
    case A_GREEN_PARATROOPA_INPLACE:
    case A_RED_PARATROOPA:
    case A_PIRANHA_PLANT:
      actor->kind = A_RED_KOOPA_GREENLIKE;
      break;

    case A_GREEN_PARATROOPA:
    case A_GREEN_PARATROOPA_HORIZONTAL:
      actor->kind = A_GREEN_KOOPA;
      break;

    default:
      break;
    }

    // Inlined: SetStun

    actor_state_set_stun(actor);
  } else {
    // The port inlines NoDemote, because it more clearly reveals what's actually going on here.
    // The NES implementation did a bunch of compares to hoan in on the object types,
    // but it's more obvious to just do the comparisons directly.

    // Note: does NOT use the actor_kind parameter.
    // SMB2J does not implement the quirk.
    switch (actor->kind) {
    case A_GOOMBA:
    case A_POWERUP:
      break;

    case A_GREEN_PARATROOPA_INPLACE:
    case A_RED_PARATROOPA:
      actor->kind = A_RED_KOOPA_GREENLIKE;
      actor_state_set_raw(actor, ACTOR_STATE_STUN);
      break;

    case A_GREEN_PARATROOPA:
    case A_GREEN_PARATROOPA_HORIZONTAL:
      actor->kind = A_GREEN_KOOPA;
      actor_state_set_raw(actor, ACTOR_STATE_STUN);
      break;

    default:
      actor_state_set_raw(actor, ACTOR_STATE_STUN);
      break;
    }
  }

  SetStun2(actor);
}


// SMB:e037
// SM2MAIN:accd
// Signature: [X] -> []
void SetStun2(struct SMB_actor *actor) {
  sub_low_wraparound(&actor->y, 2);

  if (actor_is(actor, A_BLOOBER) || (AreaType == AREA_WATER)) {
    actor->y_speed = -1;
  } else {
    actor->y_speed = -3;
  }

  const struct_ncr00 sVar2 = PlayerEnemyDiff(actor);

  if (!actor_is(actor, A_BULLET_BILL_CANNON) && !actor_is(actor, A_BULLET_BILL)) {
    actor->moving_dir = sVar2.n ? 2 : 1;
  }
  actor->x_speed = sVar2.n ? -16 : 16;
}


// SMB:e0e2
// SM2MAIN:ad78
// Signature: [X] -> []
void ChkForRedKoopa(struct SMB_actor *actor) {
  if (actor_is(actor, A_RED_KOOPA) && (actor_state_get_raw(actor) == 0)) {
    // Inlined: ChkForBump_HammerBroJ

    // Turn the enemy around
    actor->x_speed *= -1;
    actor->moving_dir ^= 3;
    return;
  }

  if (actor_state_is_kicked(actor)) {
    actor_state_set_falling_override(actor);
  } else {
    expect(actor_state_get_raw(actor) < 6);

    if (actor_state_get_raw(actor) == ACTOR_STATE_NORMAL) {
      actor_state_set_raw(actor, ACTOR_STATE_FALLING);
    }
    if (actor_state_get_raw(actor) == ACTOR_STATE_UPSIDEDOWN) {
      actor_state_set_raw(actor, ACTOR_STATE_STUN);
    }
    if (actor_state_get_raw(actor) == ACTOR_STATE_STOMPED) {
      actor_state_set_raw(actor, ACTOR_STATE_STUN);
    }
  }

  DoEnemySideCheck(actor);
}


// SMB:e0fe
// SM2MAIN:ad94
// Signature: [X] -> []
void DoEnemySideCheck(struct SMB_actor *actor) {
  if ((actor->y & 0xff) < 0x20) {
    return;
  }

  const u8 dir = actor->moving_dir;

  if (dir != 1 && dir != 2) {
    return;
  }

  // Inlined: BlockBufferChk_Enemy
  const u8 xadder = dir == 1 ? 16 : 0;
  const u16 mt_x = (actor->x + xadder) / 16;
  const u16 mt_y = ((actor->y & 0xff) + 20) / 16 - MT_Y_TOP_MARGIN;

  const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

  if (metatile_is_solid_for_actor(mt)) {
    ChkForBump_HammerBroJ(actor);
    return;
  }
}


// SMB:e124
// SM2MAIN:adba
// Signature: [X] -> []
void ChkForBump_HammerBroJ(struct SMB_actor *actor) {
  if (actor->self_idx != 5 && actor_state_is_kicked(actor)) {
    Square1SoundQueue = SOUND_SQ1_BUMP;
  }

  if (actor_is(actor, A_HAMMER_BRO)) {
    SetHJ(actor, -6, false);
  } else {
    // Turn the enemy around

    // Inlined: RXSpd
    actor->x_speed *= -1;
    actor->moving_dir ^= 3;
  }
}


// SMB:e143
// SM2MAIN:add9
// Signature: [X] -> [N, C, r00]
struct_ncr00 PlayerEnemyDiff(const struct SMB_actor *actor) {
  const u16 player_pos = Player.x;
  const u16 enemy_pos  = actor->x;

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
void EnemyLanding(struct SMB_actor *actor) {
  // Inlined: InitVStf
  actor->y_speed = 0;
  actor->y_speed_frac = 0;
  actor->y &= 0xfff0;
  actor->y |= 8;
}


// SMB:e163
// SM2MAIN:adf9
// Signature: [X] -> []
void EnemyJump(struct SMB_actor *actor) {
  // Inlined: SubtEnemyYPos
  const bool bVar2 = (u8)((actor->y & 0xff) + 0x3e) > 0x43;

  if ((bVar2) && ((u8)(actor->y_speed + 2) > 2)) {
    // Inlined: ChkUnderEnemy
    const u16 mt_x = (actor->x + 8) / 16;
    const u16 mt_y = ((actor->y & 0xff) + 24) / 16 - MT_Y_TOP_MARGIN;

    const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

    if (metatile_is_solid_for_actor(mt)) {
      EnemyLanding(actor);
      actor->y_speed = -3;
    }
  }
  DoEnemySideCheck(actor);
}


// SMB:e185
// SM2MAIN:ae1b
// Signature: [X] -> []
void HammerBroBGColl(struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));

  // Inlined: ChkUnderEnemy
  const u16 mt_x = (actor->x + 8) / 16;
  const u16 mt_y = ((actor->y & 0xff) + 24) / 16 - MT_Y_TOP_MARGIN;

  const enum SMB_metatile sVar2_a = get_metatile(mt_x, mt_y);

  if (sVar2_a == MT_SPECIAL_BLOCKHIT) {
    // Inlined: KillEnemyAboveBlock
    ShellOrBlockDefeat(actor);
    actor->y_speed = -4;
    return;
  }

  if (sVar2_a == MT_0 || actor->frame_timer != 0) {
    actor_state_set_hammerbro_jump(actor);
  } else {
    actor_state_clear_hammerbro_jump(actor);
    EnemyLanding(actor);
    DoEnemySideCheck(actor);
  }
}


// SMB:e1c8
// SM2MAIN:ae66
// Signature: [X] -> []
void FireballBGCollision(struct SMB_fireball *fireball) {
  if ((fireball->y & 0xff) >= 24) {
    // Inlined: BlockBufferChk_FBall
    const u16 mt_x = (fireball->x + 4) / 16;
    const u16 mt_y = ((fireball->y & 0xff) + 8) / 16 - MT_Y_TOP_MARGIN;

    // Note: If the fireball's Y position is 232 or greater, it overflows the Block_Buffers array in the original. This port handles the quirks in get_metatile().

    const enum SMB_metatile mt = get_metatile(mt_x, mt_y);

    if (metatile_is_solid_for_actor(mt)) {
      if (fireball->y_speed < 0 || fireball->is_bounced) {
        fireball->state = 0x80;
        Square1SoundQueue = SOUND_SQ1_BUMP;
      } else {
        fireball->y_speed = -3;
        fireball->is_bounced = true;
        fireball->y &= 0xfff8;
      }
      return;
    }
  }

  fireball->is_bounced = false;
}


// SMB:e22d
// SM2MAIN:aecb
// Signature: [X] -> []
void GetFireballBoundBox(struct SMB_fireball *fireball) {
  // Inlined: BoundingBoxCore
  const u8 ctrl = fireball->bbox_ctrl;
  struct SMB_boundingbox *bbox = &fireball->bbox;
  const u16 x = fireball->x;
  const u16 y = fireball->y;

  // Every caller sets these values
  expect(Fireball_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Fireball_Rel_YPos == (y & 0xff));

  set_entity_boundingbox_helper(bbox, x, y, bbox_lookup(ctrl), x);
}


// SMB:e236
// SM2MAIN:aed4
// Signature: [X] -> []
void GetMiscBoundBox(struct SMB_misc *misc) {
  // Inlined: BoundingBoxCore
  const u8 ctrl = misc->bbox_ctrl;
  struct SMB_boundingbox *bbox = &misc->bbox;
  const u16 x = misc->x;
  const u16 y = misc->y;

  // Every caller sets these values
  expect(Misc_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Misc_Rel_YPos == (y & 0xff));

  u16 x_quirk;

  // NES note: This is a likely oversight in the original
  if (misc->self_idx < 2) {
    x_quirk = Blocks[misc->self_idx].x;
  } else if (misc->self_idx < 4) {
    x_quirk = Blocks[misc->self_idx - 2].x_2;
  } else {
    x_quirk = Miscs[misc->self_idx - 4].x;
  }

  set_entity_boundingbox_helper(bbox, x, y, bbox_lookup(ctrl), x_quirk);
}


// SMB:e243
// SM2MAIN:aee1
// Signature: [X] -> []
void GetEnemyBoundBox(struct SMB_actor *actor) {
  GetMaskedOffScrBits(actor, 0x44, 0x48);
}


// SMB:e24c
// SM2MAIN:aeea
// Signature: [X] -> []
void SmallPlatformBoundBox(struct SMB_actor *actor) {
  GetMaskedOffScrBits(actor, 4, 8);
}


// SMB:e252
// SM2MAIN:aef0
// Signature: [X, Y, r00] -> []
void GetMaskedOffScrBits(struct SMB_actor *actor, const u8 param_2, const u8 param_3) {
  const i16 e = (i16) actor->x;
  const i16 sl = (i16)ScreenLeft;

  u8 bits = Enemy_OffscreenBits;

  if (e - sl > 0) {
    bits &= param_3;
  } else {
    bits &= param_2;
  }

  actor->offscr_bits_masked = bits;

  if (bits != 0) {
    MoveBoundBoxOffscreen(actor);
  } else {
    SetupEOffsetFBBox(actor);
  }
}


// SMB:e273
// SM2MAIN:af11
// Signature: [X] -> []
void LargePlatformBoundBox(struct SMB_actor *actor) {
  const u8 bVar1 = GetXOffscreenBits(actor->x);
  if (bVar1 >= 0xfe) {
    MoveBoundBoxOffscreen(actor);
  } else {
    SetupEOffsetFBBox(actor);
  }
}


// SMB:e27c
// SM2MAIN:af1a
// Signature: [X] -> []
void SetupEOffsetFBBox(struct SMB_actor *actor) {
  // Inlined: BoundingBoxCore
  const u8 ctrl = actor->bbox_ctrl;
  struct SMB_boundingbox *bbox = &actor->bbox;
  const u16 x = actor->x;
  const u16 y = actor->y;

  // Every caller sets these values
  expect(Enemy_Rel_XPos == ((x - ScreenLeft) & 0xff));
  expect(Enemy_Rel_YPos == (y & 0xff));

  set_entity_boundingbox_helper(bbox, x, y, bbox_lookup(ctrl), x);
}


// SMB:e289
// SM2MAIN:af27
// Signature: [X] -> []
void MoveBoundBoxOffscreen(struct SMB_actor *actor) {
  actor->bbox.tl_x = 0xff;
  actor->bbox.tl_y = 0xff;
  actor->bbox.br_x = 0xff;
  actor->bbox.br_y = 0xff;
}


// SMB:e435
// SM2MAIN:b0d9
// Signature: [Y] -> []
void DrawVine(const u8 vineoff) {
  // vineoff is either 0 or 1

  const u8 spridx = Actors[VineObjOffset[vineoff]].sprite_index;

  const u8 xpos = Enemy_Rel_XPos;
  const u8 ypos = Enemy_Rel_YPos + (vineoff == 0 ? 0 : 0x30);

  for (int i = 0; i < 6; i++) {
    const bool even = i % 2 == 0;

    const u8 x = xpos + (even ? 0 : 6);
    const u8 y = ypos + i * 8;

    enum SMB_tilesprite tile = STILE_VINE;

    if (vineoff == 0 && i == 0) {
      tile = STILE_VINE_T;
    }

    draw_sprite(spridx + i, x, y, tile, 1, SPRITE_FLAGS_DRAWBEHIND | (even ? 0 : SPRITE_FLAGS_FLIPHORZ));
  }

  for (int i = 0; i < 6; i++) {
    const u8 diff = VineStart_Y_Position - (ypos + i * 8);
    if (diff >= 100) {
      hide_sprite(spridx + i);
    }
  }
}


// SMB:e4dc
// SM2MAIN:b180
// Signature: [X] -> []
void DrawHammer(struct SMB_misc *misc) {
  static const u8 xpos1_lookup[4] = { 4, 0, 4, 0 };
  static const u8 ypos1_lookup[4] = { 0, 4, 0, 4 };
  static const enum SMB_tilesprite tilenum1_lookup[4] = { STILE_HAMMER_HEAD, STILE_HAMMER_HEAD_ROTATED, STILE_HAMMER_HANDLE, STILE_HAMMER_HANDLE_ROTATED };
  // 0 2 1 3

  static const u8 xpos2_lookup[4] = { 0, 8, 0, 8 };
  static const u8 ypos2_lookup[4] = { 8, 0, 8, 0 };
  static const enum SMB_tilesprite tilenum2_lookup[4] = { STILE_HAMMER_HANDLE, STILE_HAMMER_HANDLE_ROTATED, STILE_HAMMER_HEAD, STILE_HAMMER_HEAD_ROTATED };
  // 1 3 0 2

  const u8 spridx = misc->sprite_index;

  u8 i;
  if ((TimerControl == 0) && ((misc->state & 0x7f) == 1)) {
    i = (FrameCounter >> 2) & 3;
  } else {
    i = 0;
  }

  const u8 x = Misc_Rel_XPos + xpos1_lookup[i];
  const u8 y = Misc_Rel_YPos + ypos1_lookup[i];

  const bool rotate_180 = i >= 2;

  draw_sprite(spridx + 0, x, y, tilenum1_lookup[i], 3, rotate_180 ? SPRITE_FLAGS_FLIP180 : SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 1, x + xpos2_lookup[i], y + ypos2_lookup[i], tilenum2_lookup[i], 3, rotate_180 ? SPRITE_FLAGS_FLIP180 : SPRITE_FLAGS_NONE);

  if ((Misc_OffscreenBits & 0xfc) != 0) {
    misc->state = 0;

    hide_sprite(spridx + 0);
    hide_sprite(spridx + 1);
  }
}


// SMB:e54b
// SM2MAIN:b1f1
// Signature: [X] -> []
void FlagpoleGfxHandler(const struct SMB_actor *actor) {
  const u8 spridx = actor->sprite_index;

  const u8 xpos = Enemy_Rel_XPos;
  const u8 ypos = (actor->y & 0xff);
  // NES note: There's a carry bug after adding 8 and 12 to Enemy_Rel_XPos
  const bool carry_bug = xpos >= 236 && xpos < 248;

  draw_sprite(spridx + 0, xpos + 0, ypos + 0,             STILE_FLAGPOLE_FLAG_TRIANGLE, 1, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 1, xpos + 8, ypos + 0,             STILE_FLAGPOLE_FLAG_SKULL,    1, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 2, xpos + 8, ypos + 8 + carry_bug, STILE_FLAGPOLE_FLAG_TRIANGLE, 1, SPRITE_FLAGS_NONE);

  static const enum SMB_tilesprite score_tiles[][2] = {
    { STILE_SCORE_50,    STILE_SCORE_00 },        // 5000
    { STILE_SCORE_20,    STILE_SCORE_00 },        // 2000
    { STILE_SCORE_80,    STILE_SCORE_0 },         // 800
    { STILE_SCORE_40,    STILE_SCORE_0 },         // 400
    { STILE_SCORE_10,    STILE_SCORE_0 },         // 100
    { STILE_SCORE_1UP_0, STILE_SCORE_1UP_1 },     // 1-UP (SMB2J only)
  };

  if (FlagpoleCollisionYPos != 0) {
    if (SMB1_ONLY) {
      expect(FlagpoleScore < 5);
    }
    if (SMB2J_ONLY) {
      expect(FlagpoleScore < 6);
    }

    const enum SMB_tilesprite left_tileidx  = score_tiles[FlagpoleScore][0];
    const enum SMB_tilesprite right_tileidx = score_tiles[FlagpoleScore][1];
    const u8 xposN = xpos + 20;
    const u8 yposN = FlagpoleFNum_Y_f >> 8;
    const u8 palette = 1;
    draw_sprite(spridx + 3, xposN + 0, yposN, left_tileidx, palette, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 4, xposN + 8, yposN, right_tileidx, palette, SPRITE_FLAGS_NONE);
  }

  if ((Enemy_OffscreenBits & 0xe) != 0) {
    // The flag and score are only 5 sprites. The 6th one is unused.
    for (int i = 0; i < 6; i++) {
      hide_sprite(spridx + i);
    }
  }
}


// SMB:e5c8
// SM2MAIN:b26e
// Signature: [X] -> []
void DrawLargePlatform(const struct SMB_actor *actor) {
  const u8 spridx = actor->sprite_index;

  const u8 x = Enemy_Rel_XPos;
  const u8 y = (actor->y & 0xff);

  const enum SMB_tilesprite tile = CloudTypeOverride ? STILE_BALL : STILE_PLATFORM;

  for (int i = 0; i < 6; i++) {
    draw_sprite(spridx + i, x + i * 8, y, tile, 2, SPRITE_FLAGS_NONE);
  }

  const u8 xoffscrbits = GetXOffscreenBits(actor->x);

  if (AreaType == AREA_CASTLE || SecondaryHardMode) {
    hide_sprite(spridx + 4);
    hide_sprite(spridx + 5);
  }

  // NES version is unrolled. We rolled up the loop in this port
  for (int i = 0; i < 6; i++) {
    // 0x80, 0x40, 0x20, 0x10, 0x08, 0x04
    const u8 mask = 1 << (7-i);
    if (xoffscrbits & mask) {
      hide_sprite(spridx + i);
    }
  }

  if (Enemy_OffscreenBits & 0x80) {
    for (int i = 0; i < 6; i++) {
      hide_sprite(spridx + i);
    }
  }
}


// SMB:e686
// SM2MAIN:b32c
// Signature: [X] -> []
void JCoinGfxHandler(struct SMB_misc *misc) {
  static const enum SMB_tilesprite jumping_coin_tiles[4] = { STILE_JUMPING_COIN_0, STILE_JUMPING_COIN_1, STILE_JUMPING_COIN_2, STILE_JUMPING_COIN_3 };

  const u8 spridx = misc->sprite_index;

  if (misc->state < 2) {
    const u8 x = Misc_Rel_XPos;
    const u8 y = (misc->y & 0xff);
    const enum SMB_tilesprite tile = jumping_coin_tiles[(FrameCounter >> 1) & 3];

    draw_sprite(spridx + 0, x, y + 0, tile, 2, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 1, x, y + 8, tile, 2, SPRITE_FLAGS_FLIPVERT);
  } else {
    if ((FrameCounter & 1) == 0) {
      sub_low_wraparound(&misc->y, 1);
    }

    const u8 x = Misc_Rel_XPos;
    const u8 y = (misc->y & 0xff);

    draw_sprite(spridx + 0, x + 0, y, STILE_SCORE_20, 2, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 1, x + 8, y, STILE_SCORE_0, 2, SPRITE_FLAGS_NONE);
  }
}


// SMB:e6d2
// SM2MAIN:b37d
void DrawPowerUp(struct SMB_actor *actor) {
  // Original signature: [] -> []
  // Note: This port accepts an argument. The original hard-coded Actors[5].

  const u8 spridx = actor->sprite_index;

  const u8 x = Enemy_Rel_XPos;
  const u8 y = Enemy_Rel_YPos + 8;
  const u8 sprite_flags = actor->sprite_powerup_draw_behind ? SPRITE_FLAGS_DRAWBEHIND : SPRITE_FLAGS_NONE;

  switch (actor->powerup_type) {
  case POWERUP_MUSHROOM: {
    const u8 palette = 2;
    draw_sprite(spridx + 0, x + 0, y + 0, STILE_MUSHROOM_TL, palette, sprite_flags);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_MUSHROOM_TR, palette, sprite_flags);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_MUSHROOM_BL, palette, sprite_flags);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_MUSHROOM_BR, palette, sprite_flags);
    break;
  }

  case POWERUP_FIREFLOWER: {
    // Flicker the powerup by cycling its palette
    // Only flicker the top half of the fire flower
    // Flip the right half horizontally

    const u8 palette = 1;
    const u8 palette_top = (FrameCounter >> 1) & 3;

    draw_sprite(spridx + 0, x + 0, y + 0, STILE_FIREFLOWER_T, palette_top, sprite_flags);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_FIREFLOWER_T, palette_top, sprite_flags | SPRITE_FLAGS_FLIPHORZ);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_FIREFLOWER_B, palette, sprite_flags);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_FIREFLOWER_B, palette, sprite_flags | SPRITE_FLAGS_FLIPHORZ);
    break;
  }

  case POWERUP_STAR: {
    // Flicker the powerup by cycling its palette
    // Flip the right half horizontally

    const u8 palette = (FrameCounter >> 1) & 3;

    draw_sprite(spridx + 0, x + 0, y + 0, STILE_STAR_T, palette, sprite_flags);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_STAR_T, palette, sprite_flags | SPRITE_FLAGS_FLIPHORZ);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_STAR_B, palette, sprite_flags);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_STAR_B, palette, sprite_flags | SPRITE_FLAGS_FLIPHORZ);
    break;
  }

  case POWERUP_1UP: {
    const u8 palette = 1;
    draw_sprite(spridx + 0, x + 0, y + 0, STILE_MUSHROOM_TL, palette, sprite_flags);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_MUSHROOM_TR, palette, sprite_flags);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_MUSHROOM_BL, palette, sprite_flags);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_MUSHROOM_BR, palette, sprite_flags);
    break;
  }

  // SMB2J only
  case POWERUP_POISONSHROOM: {
    const u8 palette = 3;
    draw_sprite(spridx + 0, x + 0, y + 0, STILE_MUSHROOM_TL, palette, sprite_flags);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_MUSHROOM_TR, palette, sprite_flags);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_MUSHROOM_BL, palette, sprite_flags);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_MUSHROOM_BR, palette, sprite_flags);
    break;
  }
  }

  SprObjectOffscrChk(actor);
}


static inline void draw_enemy_object_2x3(const u8 tableoff, const u8 spridx,
                                         const u8 xpos, const u8 ypos,
                                         const u8 palette,
                                         const bool draw_behind,
                                         bool flip_horz,
                                         const bool flip_vert,
                                         const bool tall,
                                         const bool mirror_horz,
                                         const bool flip_bottom_rows)
{
  u8 tableoff_tmp = tableoff;

  const enum SMB_tilesprite left_tileidx_1  = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp));
  const enum SMB_tilesprite right_tileidx_1 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp + 1));
  tableoff_tmp += 2;
  const enum SMB_tilesprite left_tileidx_2  = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp));
  const enum SMB_tilesprite right_tileidx_2 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp + 1));
  tableoff_tmp += 2;
  const enum SMB_tilesprite left_tileidx_3  = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp));
  const enum SMB_tilesprite right_tileidx_3 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff_tmp + 1));

  enum SMB_tilesprite t0 = left_tileidx_1;
  enum SMB_tilesprite t1 = right_tileidx_1;
  enum SMB_tilesprite t2 = left_tileidx_2;
  enum SMB_tilesprite t3 = right_tileidx_2;
  enum SMB_tilesprite t4 = left_tileidx_3;
  enum SMB_tilesprite t5 = right_tileidx_3;

  if (flip_horz) {
    SWAP_tilesprite(t0, t1);
    SWAP_tilesprite(t2, t3);
    SWAP_tilesprite(t4, t5);
  }

  if (flip_vert) {
    if (tall) {
      SWAP_tilesprite(t0, t4);
      SWAP_tilesprite(t1, t5);
    } else {
      SWAP_tilesprite(t2, t4);
      SWAP_tilesprite(t3, t5);
    }
  }

  u8 sprite_flags_l = SPRITE_FLAGS_NONE;
  u8 sprite_flags_r = SPRITE_FLAGS_NONE;

  if (draw_behind) { sprite_flags_l |= SPRITE_FLAGS_DRAWBEHIND; }
  if (draw_behind) { sprite_flags_r |= SPRITE_FLAGS_DRAWBEHIND; }

  if (flip_vert) { sprite_flags_l |= SPRITE_FLAGS_FLIPVERT; }
  if (flip_vert) { sprite_flags_r |= SPRITE_FLAGS_FLIPVERT; }

  if (mirror_horz) {
    sprite_flags_r |= SPRITE_FLAGS_FLIPHORZ;
  } else {
    if (flip_horz) { sprite_flags_l |= SPRITE_FLAGS_FLIPHORZ; }
    if (flip_horz) { sprite_flags_r |= SPRITE_FLAGS_FLIPHORZ; }
  }

  u8 sprite_flags_l_bottom_rows = sprite_flags_l;
  if (flip_bottom_rows) { sprite_flags_l_bottom_rows |= SPRITE_FLAGS_FLIPVERT; }

  u8 sprite_flags_r_bottom_rows = sprite_flags_r;
  if (flip_bottom_rows) { sprite_flags_r_bottom_rows |= SPRITE_FLAGS_FLIPVERT; }

  draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t0, palette, sprite_flags_l);
  draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t1, palette, sprite_flags_r);
  draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, sprite_flags_l_bottom_rows);
  draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, sprite_flags_r_bottom_rows);
  draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t4, palette, sprite_flags_l_bottom_rows);
  draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t5, palette, sprite_flags_r_bottom_rows);
}


enum gfx_table_offsets {
  TOFF_BUZZY_BEETLE_1=0x00,
  TOFF_BUZZY_BEETLE_2=0x06,

  TOFF_KOOPA_1=0x0c,
  TOFF_KOOPA_2=0x12,

  TOFF_PARATROOPA_1=0x18,
  TOFF_PARATROOPA_2=0x1e,

  TOFF_SPINY_1=0x24,
  TOFF_SPINY_2=0x2a,

  TOFF_SPINY_EGG_1=0x30,
  TOFF_SPINY_EGG_2=0x36,

  TOFF_BLOOBER_1=0x3c,
  TOFF_BLOOBER_2=0x42,

  TOFF_CHEEPCHEEP_1=0x48,
  TOFF_CHEEPCHEEP_2=0x4e,

  TOFF_GOOMBA=0x54,

  TOFF_KOOPA_SHELL_UPSIDEDOWN_1=0x5a,
  TOFF_KOOPA_SHELL_UPSIDEDOWN_2=0x60,

  TOFF_KOOPA_SHELL_1=0x66,
  TOFF_KOOPA_SHELL_2=0x6c,

  TOFF_BUZZY_BEETLE_SHELL_UPSIDEDOWN_1=0x72,
  TOFF_BUZZY_BEETLE_SHELL_UPSIDEDOWN_2=0x78,

  TOFF_BUZZY_BEETLE_SHELL_1=0x7e,
  TOFF_BUZZY_BEETLE_SHELL_2=0x84,

  TOFF_STOMPED_GOOMBA=0x8a,

  TOFF_LAKITU_1=0x90,
  TOFF_LAKITU_2=0x96,

  TOFF_PRINCESS_OR_DOOR=0x9c,

  TOFF_MUSHROOM_RETAINER=0xa2,

  TOFF_HAMMER_BRO_1=0xa8,
  TOFF_HAMMER_BRO_2=0xae,
  TOFF_HAMMER_BRO_3=0xb4,
  TOFF_HAMMER_BRO_4=0xba,

  TOFF_PIRANHA_PLANT_1=0xc0,
  TOFF_PIRANHA_PLANT_2=0xc6,

  TOFF_PODOBOO=0xcc,

  TOFF_BOWSER_FRONT_1=0xd2,
  TOFF_BOWSER_REAR_1=0xd8,
  TOFF_BOWSER_FRONT_2=0xde,
  TOFF_BOWSER_REAR_2=0xe4,

  TOFF_BULLET_BILL=0xea,

  TOFF_JUMPSPRING_1=0xf0,
  TOFF_JUMPSPRING_2=0xf6,
  TOFF_JUMPSPRING_3=0xfc,

  TOFF_GLITCH_0x05=0x05,
  TOFF_GLITCH_0xFF=0xff
};

// SMB:e87d
// SM2MAIN:b52c
// Signature: [X] -> []
void EnemyGfxHandler(struct SMB_actor *actor) {
  // Renders the actor to tiles.
  // This is heavily refactored and doesn't closely resemble the original machine code.
  //
  // We compare Actors.id instead of the intermediate table index that the original used.
  // This should make the code more approachable to modification!
  //
  // Note that all Bowser paths have been extracted out to EnemyGfxHandler_bowser.

  expect(BowserGfxFlag == 0);

  expect(actor_is_enemy(actor) || actor->kind == A_JUMPSPRING || actor->kind == A_BULLET_BILL_CANNON || actor->kind == A_RETAINER);

  if (actor->kind == A_PIRANHA_PLANT) {
    if ((actor->piranha_plant_y_speed >= 0) && (actor->frame_timer != 0)) {
      return;
    }
  }

  // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
  expect(actor->kind != A_INVALID);
  rEF = actor_id_serialize(actor->kind);

  const u8 xpos = Enemy_Rel_XPos;
  u8 ypos = (actor->y & 0xff);

  const u8 spridx = actor->sprite_index;
  const u8 interval_timer = actor->interval_timer;
  const u8 enemy_state = actor_state_get_raw(actor);
  const u8 st = enemy_state & 0x1f;

  const bool st_normallike = st == ACTOR_STATE_NORMAL || st == ACTOR_STATE_FALLING;

  const bool is_defeated = actor_state_is_defeated(actor);
  const bool is_kicked = actor_state_is_kicked(actor);

  bool flip_horz = (actor->moving_dir & 2) != 0;

  bool draw_behind = false;

  bool flip_vert = is_defeated;

  enum gfx_table_offsets tableoff;
  enum gfx_table_offsets next_tableoff;

  bool mirror_horz = false;
  u8 palette = 1;
  bool tall = false;
  bool flip_bottom_rows = false;

  const bool cond1 = TimerControl == 0 && !is_kicked && !is_defeated;

  switch (actor->kind) {
  case A_LAKITU: {
    palette = 1;
    tall = true;

    if (flip_vert || FrenzyEnemyTimer >= 16) {
      tableoff = TOFF_LAKITU_1;
    } else {
      tableoff = TOFF_LAKITU_2;
    }

    enum SMB_tilesprite t0 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 0));
    enum SMB_tilesprite t1 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 1));
    enum SMB_tilesprite t2 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 2));
    enum SMB_tilesprite t3 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 3));
    enum SMB_tilesprite t4 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 4));
    enum SMB_tilesprite t5 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 5));

    if (flip_horz) {
      SWAP_tilesprite(t0, t1);
      SWAP_tilesprite(t2, t3);
      SWAP_tilesprite(t4, t5);
    }

    u8 sprite_flags = SPRITE_FLAGS_NONE;
    if (flip_horz) { sprite_flags |= SPRITE_FLAGS_FLIPHORZ; }
    if (flip_vert) { sprite_flags |= SPRITE_FLAGS_FLIPVERT; }

    if (!flip_vert) {
      draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t0, palette, sprite_flags);
      draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t1, palette, sprite_flags);

      if (FrenzyEnemyTimer < 16) {
        draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, SPRITE_FLAGS_FLIPHORZ);
      } else {
        draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, sprite_flags);
        draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, sprite_flags);
      }

      draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t4, palette, SPRITE_FLAGS_NONE);
      draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t5, palette, SPRITE_FLAGS_FLIPHORZ);
    } else {
      draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t4, palette, SPRITE_FLAGS_FLIPVERT);
      draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t5, palette, SPRITE_FLAGS_FLIP180);

      draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, sprite_flags);
      draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, sprite_flags);

      draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t0, palette, sprite_flags);
      draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t1, palette, sprite_flags);
    }
    break;
  }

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

    if (st == ACTOR_STATE_SPINY_EGG) {
      // Spiny eggs shouldn't be "defeated". They'd appear as regular spinys once defeated.
      expect_weak(!is_defeated);

      enum SMB_tilesprite t0 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 1));
      enum SMB_tilesprite t1 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 0));
      enum SMB_tilesprite t2 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 3));
      enum SMB_tilesprite t3 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 2));
      enum SMB_tilesprite t4 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 5));
      enum SMB_tilesprite t5 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 4));

      draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t0, palette, SPRITE_FLAGS_NONE);
      draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t1, palette, SPRITE_FLAGS_FLIP180);
      draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, SPRITE_FLAGS_NONE);
      draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, SPRITE_FLAGS_FLIP180);
      draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t4, palette, SPRITE_FLAGS_NONE);
      draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t5, palette, SPRITE_FLAGS_FLIP180);
    } else {
      draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, false, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    }

    break;

  case A_GREEN_KOOPA:
  case A_RED_KOOPA_GREENLIKE:
  case A_RED_KOOPA: {
    palette = 1;

    if (actor->kind == A_RED_KOOPA || actor->kind == A_RED_KOOPA_GREENLIKE) {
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
    flip_bottom_rows = st == ACTOR_STATE_STOMPED;

    if (!st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

    break;
  }

  case A_GREEN_KOOPA_GLITCH:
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

    flip_bottom_rows = st == ACTOR_STATE_STOMPED;

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

    break;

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
    flip_bottom_rows = st == ACTOR_STATE_STOMPED;

    if (!st_normallike) { mirror_horz = true; }

    if (interval_timer < 5) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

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

    flip_bottom_rows = enemy_state != ACTOR_STATE_NORMAL && enemy_state != ACTOR_STATE_FALLING;

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

    break;

  case A_HAMMER_BRO:
    palette = 1;
    tall = true;

    tableoff = TOFF_HAMMER_BRO_1;
    next_tableoff = TOFF_HAMMER_BRO_2;

    expect_weak(st != ACTOR_STATE_STOMPED);

    if (actor_state_is_hammerbro_throw(actor)) {
        tableoff = TOFF_HAMMER_BRO_3;
        next_tableoff = TOFF_HAMMER_BRO_4;
    }

    if (enemy_state == 0 || actor_state_is_hammerbro_throw(actor)) {
      if (cond1) {
        if ((FrameCounter & 0x8) == 0) {
          tableoff = next_tableoff;
        }
      }
    }


    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_CHEEPCHEEP_GRAY:
  case A_CHEEPCHEEP_RED:
  case A_FLYING_CHEEPCHEEP:
    palette = 2;

    if (actor->kind == A_CHEEPCHEEP_GRAY) {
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

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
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


    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_BULLET_BILL_CANNON:
    // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
    rEF = 0x8;

    palette = 3;

    tableoff = TOFF_BULLET_BILL;

    ypos -= 1;
    draw_behind = actor->frame_timer != 0;

    flip_vert = false;

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_BULLET_BILL:
    palette = 3;

    tableoff = TOFF_BULLET_BILL;

    draw_behind = false;
    expect_weak(st != ACTOR_STATE_STOMPED);

    flip_vert = false;

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_PODOBOO:
    palette = 2;

    tableoff = TOFF_PODOBOO;

    expect_weak(st != ACTOR_STATE_STOMPED);

    mirror_horz = true;

    if (actor->y_speed >= 0) {
      flip_vert = true;
    }

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_JUMPSPRING: {
    static const enum gfx_table_offsets jumpspring_offsets[5] = {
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

    if (SMB2J_ONLY) {
      if (((WorldNumber == 1) || (WorldNumber == 2)) || (WorldNumber == 6)) {
        palette = 1;
      }
    }

    // Workaround for CheckpointEnemyID() -> Setup_Vine() bug
    rEF = jumpspring_indices[JumpspringAnimCtrl];

    mirror_horz = true;

    flip_bottom_rows = true;

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

    break;
  }

  case A_RETAINER: {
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
      draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, false, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    } else {
      tableoff = TOFF_PRINCESS_OR_DOOR;

      // In SMB2J, it's a door, which has mirrored tiles
      if (SMB2J_ONLY) {
        mirror_horz = true;
        draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, false, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
      }

      if (SMB1_ONLY) {
        enum SMB_tilesprite t0 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 0));
        enum SMB_tilesprite t1 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 1));
        enum SMB_tilesprite t2 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 2));
        enum SMB_tilesprite t3 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 3));
        enum SMB_tilesprite t4 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 4));
        enum SMB_tilesprite t5 = tilesprite_deserialize(get_EnemyGraphicsTable(tableoff + 5));

        // Only for world 8. For worlds 9 and greater (in glitched levels), the last sprite is not flipped
        const u8 last_sprite_flags = WorldNumber == 7 ? SPRITE_FLAGS_FLIPHORZ : SPRITE_FLAGS_NONE;

        draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t0, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t1, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t4, palette, SPRITE_FLAGS_NONE);
        draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t5, palette, last_sprite_flags);
      }
    }

    break;
  }

  case A_PIRANHA_PLANT_UPSIDEDOWN:

    flip_vert = true;
    tall = true;
  case A_PIRANHA_PLANT:
    tableoff = TOFF_PIRANHA_PLANT_1;
    next_tableoff = TOFF_PIRANHA_PLANT_2;
    palette = 1;
    draw_behind = true;

    if (SMB2J_ONLY) {
      if (PiranhaPlantHardMode) {
        palette = 2;
      }
    }

    expect_weak(st != ACTOR_STATE_STOMPED);

    mirror_horz = true;

    expect_weak(interval_timer == 0);

    if (cond1) {
      if ((FrameCounter & 0x8) == 0) {
        tableoff = next_tableoff;
      }
    }

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_GREEN_PARATROOPA:
  case A_RED_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
  case A_GREEN_PARATROOPA_INPLACE:
    tableoff = TOFF_PARATROOPA_1;
    next_tableoff = TOFF_PARATROOPA_2;
    palette = 1;

    if (actor->kind == A_RED_PARATROOPA) {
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

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  case A_UNK_0x13:
    // This is a glitch. table offset and attributes are literally 0xff.

    tableoff = TOFF_GLITCH_0xFF;
    next_tableoff = TOFF_GLITCH_0x05;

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

    draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);
    break;

  default:
    // Any remaining actors should be unreachable
    expect(false);

    break;
  }

  SprObjectOffscrChk(actor);
}

static void EnemyGfxHandler_bowser(struct SMB_actor *actor, const u8 bowser_gfx_flag) {
  expect(actor_is(actor, A_BOWSER));

  const u8 xpos = Enemy_Rel_XPos;
  const bool tall = true;
  const bool mirror_horz = false;
  const u8 palette = 1;
  const bool draw_behind = false;

  u8 ypos = (actor->y & 0xff);

  // sproff @ $eb
  const u8 spridx = actor->sprite_index;

  const bool is_defeated = actor_state_is_defeated(actor);

  // Bowser can turn upside down in World 8-4
  const bool flip_vert = is_defeated;

  const bool flip_horz = (actor->moving_dir & DIR_LEFT) != 0;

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

  const bool flip_bottom_rows = false;

  draw_enemy_object_2x3(tableoff, spridx, xpos, ypos, palette, draw_behind, flip_horz, flip_vert, tall, mirror_horz, flip_bottom_rows);

  SprObjectOffscrChk(actor);
}


// SMB:eb64
// SM2MAIN:b83f
// Signature: [r08] -> []
void SprObjectOffscrChk(struct SMB_actor *actor) {
  const u8 original_bits = Enemy_OffscreenBits;

  const u8 spridx = actor->sprite_index;

  if ((original_bits & 4) != 0) {
    hide_sprite(spridx + 1);
    hide_sprite(spridx + 3);
    hide_sprite(spridx + 5);
  }

  if ((original_bits & 8) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 2);
    hide_sprite(spridx + 4);
  }

  if ((original_bits & 0x20) != 0) {
    hide_sprite(spridx + 4);
    hide_sprite(spridx + 5);
  }

  if ((original_bits & 0x40) != 0) {
    hide_sprite(spridx + 2);
    hide_sprite(spridx + 3);
  }

  if ((original_bits & 0x80) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 1);

    if (!actor_is(actor, A_PODOBOO)) {
      if (actor->y >= 0x200 && actor->y < 0x300) {
        EraseEnemyObject(actor);
      }
    }
  }
}


// SMB:ebd1
// SM2MAIN:b8ac
// Signature: [X] -> []
void DrawBlock(const struct SMB_block *block) {
  const u8 spridx = block->sprite_index;

  const u8 x = Block_Rel_XPos;
  const u8 y = Block_Rel_YPos;

  if (block->metatile == MT_BLOCK_EMPTY) {
    const u8 palette = (AreaType != AREA_GROUND) ? 1 : 3;
    draw_sprite(spridx + 0, x + 0, y + 0, STILE_BLOCK_EMPTY, palette, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 1, x + 8, y + 0, STILE_BLOCK_EMPTY, palette, SPRITE_FLAGS_FLIPHORZ);
    draw_sprite(spridx + 2, x + 0, y + 8, STILE_BLOCK_EMPTY, palette, SPRITE_FLAGS_FLIPVERT);
    draw_sprite(spridx + 3, x + 8, y + 8, STILE_BLOCK_EMPTY, palette, SPRITE_FLAGS_FLIP180);
  } else {
    enum SMB_tilesprite t0 = STILE_BRICK_T;
    enum SMB_tilesprite t1 = STILE_BRICK_T;
    enum SMB_tilesprite t2 = STILE_BRICK;
    enum SMB_tilesprite t3 = STILE_BRICK;

    if (AreaType != AREA_GROUND) {
      t0 = STILE_BRICK;
      t1 = STILE_BRICK;
    }

    const u8 palette = 3;
    draw_sprite(spridx + 0, x + 0, y + 0, t0, palette, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 1, x + 8, y + 0, t1, palette, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 2, x + 0, y + 8, t2, palette, SPRITE_FLAGS_NONE);
    draw_sprite(spridx + 3, x + 8, y + 8, t3, palette, SPRITE_FLAGS_NONE);
  }

  if ((Block_OffscreenBits & 4) != 0) {
    hide_sprite(spridx + 1);
    hide_sprite(spridx + 3);
  }

  // Inlined: ChkLeftCo
  if ((Block_OffscreenBits & 8) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 2);
  }
}


// SMB:ec53
// SM2MAIN:b92e
// Signature: [X] -> []
void DrawBrickChunks(const struct SMB_block *block) {
  // NES note: There's leftover code to draw a ball instead of a brick chunk.
  // This doesn't seem to get used in practice.

  const bool draw_brick_chunk = GameEngineSubroutine != GR_ENDLEVEL;

  const u8 palette = draw_brick_chunk ? 3 : 2;
  const enum SMB_tilesprite tile = draw_brick_chunk ? STILE_BRICK_CHUNK : STILE_BALL;

  // Cycle through flipping them vertically and horizontally based on the frame counter
  // None -> Horz -> Vert -> Vert+Horz -> None -> ...
  const u8 frame = (FrameCounter >> 2) & 3;
  const bool flip_horz = (frame & 1) != 0;
  const bool flip_vert = (frame & 2) != 0;

  u8 sprite_flags = SPRITE_FLAGS_NONE;
  if (flip_horz) { sprite_flags |= SPRITE_FLAGS_FLIPHORZ; }
  if (flip_vert) { sprite_flags |= SPRITE_FLAGS_FLIPVERT; }

  const u8 spridx = block->sprite_index;

  const u8 x1 = Block_Rel_XPos;
  const u8 x2 = Block_Rel_XPos_2;

  const u8 b = block->mt_x * 16 - ScreenLeft;

  u8 spr_x0 = x1;
  u8 spr_x1 = 6 + 2 * b - x1;
  u8 spr_x2 = x2;
  u8 spr_x3 = 6 + 2 * b - x2;

  // NES note: The carry additions here are probably an oversight in the original
  // It's separated out here in case a feature-enhancing port wants to remove it
  spr_x1 += (b >= x1) + (2*b - x1 + (b >= x1) >= 0x100);
  spr_x3 += (b >= x2) + (2*b - x2 + (b >= x2) >= 0x100);

  const u8 y1 = Block_Rel_YPos;
  const u8 y2 = Block_Rel_YPos_2;

  draw_sprite(spridx + 0, spr_x0, y1, tile, palette, sprite_flags);
  draw_sprite(spridx + 1, spr_x1, y1, tile, palette, sprite_flags);
  draw_sprite(spridx + 2, spr_x2, y2, tile, palette, sprite_flags);
  draw_sprite(spridx + 3, spr_x3, y2, tile, palette, sprite_flags);

  // Inlined: ChkLeftCo
  if ((Block_OffscreenBits & 8) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 2);
  }

  if ((Block_OffscreenBits & 0x80) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 1);
  }

  if (((i8)b < 0) && (spr_x1 <= spr_x0)) {
    // Sprites +1 and +3 are offscreen
    hide_sprite(spridx + 1);
    hide_sprite(spridx + 3);
  }
}


// SMB:ed09
// SM2MAIN:b9e4
// Signature: [X] -> []
void DrawExplosion_Fireball(struct SMB_fireball *fireball) {
  u8 bVar1 = fireball->state;
  fireball->state += 1;
  bVar1 = (bVar1 >> 1) & 7;
  if (bVar1 < 3) {
    DrawExplosion_Fireworks(bVar1, fireball->sprite_explosion_index);
  } else {
    fireball->state = 0;
  }
}


// SMB:ed17
// SM2MAIN:b9f2
void DrawExplosion_Fireworks(const u8 param_1, const u8 spridx) {
  // Original signature: [A, Y] -> []
  expect(param_1 < 3);

  static const enum SMB_tilesprite tiles[3] = { STILE_EXPLOSION_0, STILE_EXPLOSION_1, STILE_EXPLOSION_2 };

  const u8 x = Fireball_Rel_XPos;
  const u8 y = Fireball_Rel_YPos;

  draw_sprite(spridx + 0, x - 4, y - 4, tiles[param_1], 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 1, x - 4, y + 4, tiles[param_1], 2, SPRITE_FLAGS_FLIPVERT);
  draw_sprite(spridx + 2, x + 4, y - 4, tiles[param_1], 2, SPRITE_FLAGS_FLIPHORZ);
  draw_sprite(spridx + 3, x + 4, y + 4, tiles[param_1], 2, SPRITE_FLAGS_FLIP180);
}


// SMB:ed66
// SM2MAIN:ba41
// Signature: [X] -> []
void DrawSmallPlatform(const struct SMB_actor *actor) {
  const u8 spridx = actor->sprite_index;

  const u8 x = Enemy_Rel_XPos;
  const u8 y1 = (actor->y & 0xff);
  const u8 y2 = y1 + 0x80;

  draw_sprite(spridx + 0, x + 0,  y1, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 1, x + 8,  y1, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 2, x + 16, y1, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 3, x + 0,  y2, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 4, x + 8,  y2, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);
  draw_sprite(spridx + 5, x + 16, y2, STILE_PLATFORM, 2, SPRITE_FLAGS_NONE);

  if (y1 < 0x20) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 1);
    hide_sprite(spridx + 2);
  }

  if (y2 < 0x20) {
    hide_sprite(spridx + 3);
    hide_sprite(spridx + 4);
    hide_sprite(spridx + 5);
  }

  if ((Enemy_OffscreenBits & 8) != 0) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 3);
  }
  if ((Enemy_OffscreenBits & 4) != 0) {
    hide_sprite(spridx + 1);
    hide_sprite(spridx + 4);
  }
  if ((Enemy_OffscreenBits & 2) != 0) {
    hide_sprite(spridx + 2);
    hide_sprite(spridx + 5);
  }
}


// SMB:ede1
// SM2MAIN:babc
// Signature: [X] -> []
void DrawBubble(const struct SMB_bubble *bubble) {
  if ((Player.y >= 0x100 && Player.y < 0x200) && ((Bubble_OffscreenBits & 8) == 0)) {
    const u8 spridx = bubble->sprite_index;
    draw_sprite(spridx + 0, Bubble_Rel_XPos, Bubble_Rel_YPos, STILE_BUBBLE, 2, SPRITE_FLAGS_NONE);
  }
}


static void draw_player(const u8 spridx, u8 frame, const u8 xpos, const u8 ypos, const bool facing_left, const bool facing_right, const bool draw_behind, const u8 palette, const bool throw_fireball, const bool moving, const bool swimming_tile_change) {
  // Inlined: DrawPlayerLoop

  // From PlayerGraphicsTable
  static const enum SMB_tilesprite tiles[NUM_PLAYERFRAMES][8] = {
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

  if (throw_fireball && !moving) {
    frame = PLAYERFRAME_BIG_FIREBALL_THROW;
  }

  enum SMB_tilesprite t0 = tiles[frame][0];
  enum SMB_tilesprite t1 = tiles[frame][1];
  enum SMB_tilesprite t2 = tiles[frame][2];
  enum SMB_tilesprite t3 = tiles[frame][3];
  enum SMB_tilesprite t4 = tiles[frame][4];
  enum SMB_tilesprite t5 = tiles[frame][5];
  enum SMB_tilesprite t6 = tiles[frame][6];
  enum SMB_tilesprite t7 = tiles[frame][7];

  if (facing_left) {
    SWAP_tilesprite(t0, t1);
    SWAP_tilesprite(t2, t3);
    SWAP_tilesprite(t4, t5);
    SWAP_tilesprite(t6, t7);
  }

  bool row2_symmetric = false;
  bool row3_symmetric = false;

  if (frame == PLAYERFRAME_DEAD) {
    row2_symmetric = true;
    row3_symmetric = true;
  } else if (frame == PLAYERFRAME_BIG_CROUCH || frame == PLAYERFRAME_SMALL_STAND || frame == PLAYERFRAME_GROW) {
    row2_symmetric = false;
    row3_symmetric = true;
  } else if (frame == PLAYERFRAME_BIG_STAND) {
    row2_symmetric = true;
    row3_symmetric = true;
  }

  if (swimming_tile_change) {
    // Note: not the same as !facing_left
    // TODO: simplify this
    if (facing_right) {
      if (Player.is_small) {
        // 0x48 belongs to PLAYERFRAME_SMALL_SWIM_2
        if (t6 != STILE_PLAYER__0x48) {
          t6 = STILE_PLAYER__0x46;
        }
      } else {
        t6 = STILE_PLAYER__0x31;
      }
    } else {
      if (Player.is_small) {
        // 0x48 belongs to PLAYERFRAME_SMALL_SWIM_2
        if (t7 != STILE_PLAYER__0x48) {
          t7 = STILE_PLAYER__0x46;
        }
      } else {
        t7 = STILE_PLAYER__0x31;
      }
    }
  }

  if (throw_fireball && moving) {
    // Overwrite the tiles with the fireball throwing tiles, except for the feet
    t0 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][0];
    t1 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][1];
    t2 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][2];
    t3 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][3];
    t4 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][4];
    t5 = tiles[PLAYERFRAME_BIG_FIREBALL_THROW][5];

    if (facing_left) {
      SWAP_tilesprite(t0, t1);
      SWAP_tilesprite(t2, t3);
      SWAP_tilesprite(t4, t5);
    }

    row2_symmetric = false;
  }

  // Works around behavior in FirebarCollision()
  Player.old_rel_x_workaround_for_firebar = xpos;

  u8 sprite_flags = SPRITE_FLAGS_NONE;
  if (draw_behind) { sprite_flags |= SPRITE_FLAGS_DRAWBEHIND; }
  if (facing_left) { sprite_flags |= SPRITE_FLAGS_FLIPHORZ; }

  u8 f0 = sprite_flags;
  u8 f1 = sprite_flags;
  u8 f2 = sprite_flags;
  u8 f3 = sprite_flags;
  u8 f4 = sprite_flags;
  u8 f5 = sprite_flags;
  u8 f6 = sprite_flags;
  u8 f7 = sprite_flags;

  const u8 df = draw_behind ? SPRITE_FLAGS_DRAWBEHIND : 0;

  if (row2_symmetric) {
    f4 = df;
    f5 = df | SPRITE_FLAGS_FLIPHORZ;
  }
  if (row3_symmetric) {
    f6 = df;
    f7 = df | SPRITE_FLAGS_FLIPHORZ;
  }

  draw_sprite(spridx + 0, xpos + 0, ypos + 0 * 8, t0, palette, f0);
  draw_sprite(spridx + 1, xpos + 8, ypos + 0 * 8, t1, palette, f1);
  draw_sprite(spridx + 2, xpos + 0, ypos + 1 * 8, t2, palette, f2);
  draw_sprite(spridx + 3, xpos + 8, ypos + 1 * 8, t3, palette, f3);
  draw_sprite(spridx + 4, xpos + 0, ypos + 2 * 8, t4, palette, f4);
  draw_sprite(spridx + 5, xpos + 8, ypos + 2 * 8, t5, palette, f5);
  draw_sprite(spridx + 6, xpos + 0, ypos + 3 * 8, t6, palette, f6);
  draw_sprite(spridx + 7, xpos + 8, ypos + 3 * 8, t7, palette, f7);
}


static inline u8 handle_change_sizeof(void) {
  if ((FrameCounter & 3) == 0) {
    Player.anim_ctrl += 1;
    if (Player.anim_ctrl >= 10) {
      Player.anim_ctrl = 0;
      Player.is_changing_size = false;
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

  expect(Player.anim_ctrl < 10);

  if (Player.is_small) {
    return frames_down[Player.anim_ctrl];
  } else {
    return frames_up[Player.anim_ctrl];
  }
}


static inline u8 process_player_action(void) {
  u8 play_frames = 0;
  u8 idx = 0;

  const bool big = !Player.is_small;

  expect(Player.state <= PLAYERSTATE_CLIMBING);

  if (Player.state == PLAYERSTATE_CLIMBING) {
    if (Player.y_speed != 0) {
      play_frames = 2;
    } else {
      Player.anim_ctrl = 0;
    }
    idx = big ? PLAYERFRAME_BIG_CLIMB_0
              : PLAYERFRAME_SMALL_CLIMB_0;
  } else if (Player.state == PLAYERSTATE_FALLING) {
    idx = big ? PLAYERFRAME_BIG_WALK_0
              : PLAYERFRAME_SMALL_WALK_0;
  } else if (Player.state == PLAYERSTATE_JUMPINGORSWIMMING) {
    if (SwimmingFlag) {
      if (JumpSwimTimer != 0 || Player.anim_ctrl != 0 || (A_B_Buttons & BUTTON_A)) {
        play_frames = 3;
      }
      idx = big ? PLAYERFRAME_BIG_SWIM_0
                : PLAYERFRAME_SMALL_SWIM_0;
    } else if (Player.is_crouching) {
      Player.anim_ctrl = 0;
      // NES note: The small "dead" variant shouldn't happen normally
      idx = big ? PLAYERFRAME_BIG_CROUCH
                : PLAYERFRAME_DEAD;
    } else {
      Player.anim_ctrl = 0;
      idx = big ? PLAYERFRAME_BIG_JUMP
                : PLAYERFRAME_SMALL_JUMP;
    }
  } else {
    if (!Player.is_crouching) {
      if (Player.x_speed != 0 || Left_Right_Buttons != 0) {
        if (Player.x_speed_absolute < 9 || (Player.moving_dir & Player.facing_dir) != 0) {
          play_frames = 3;
          idx = big ? PLAYERFRAME_BIG_WALK_0
                    : PLAYERFRAME_SMALL_WALK_0;
        } else {
          if (SMB2J_ONLY) {
            expect(is_gameroutine_valid(GameEngineSubroutine));
            // GameEngineSubroutine < 9
            // TODO: is this the right way to express "< 9"?
            switch (GameEngineSubroutine) {
              case GR_CHANGESIZE:
              case GR_INJURYBLINK:
              case GR_DEATH:
              case GR_FIREFLOWER:
                break;

              default:
                NoiseSoundQueue = SOUND_NOISE_SKID;
                break;
            }
          }

          Player.anim_ctrl = 0;
          idx = big ? PLAYERFRAME_BIG_SKID
                    : PLAYERFRAME_SMALL_SKID;
        }
      } else {
        Player.anim_ctrl = 0;
        idx = big ? PLAYERFRAME_BIG_STAND
                  : PLAYERFRAME_SMALL_STAND;
      }
    } else {
      Player.anim_ctrl = 0;
      // NES note: The small "dead" variant shouldn't happen normally
      idx = big ? PLAYERFRAME_BIG_CROUCH
                : PLAYERFRAME_DEAD;
    }
  }

  // Note: Player.anim_ctrl might be >= play_frames > 0
  // Example: https://tasvideos.org/6280M at Fantasy World 9-4, when the player grabs the flag pole underwater

  u8 res = Player.anim_ctrl + idx;

  // NES note: the < 0x20 check is here because the original (from GetOffsetFromAnimCtrl) has a likely unencounterable carry bug where it adds 1 if bit 0x20 (bit 5) is set.
  expect(Player.anim_ctrl < 0x20);
  expect(res < NUM_PLAYERFRAMES);

  if (play_frames != 0) {
    if (Player.anim_timer == 0) {
      Player.anim_timer = Player.anim_timer_set;
      Player.anim_ctrl += 1;
      if (Player.anim_ctrl >= play_frames) {
        Player.anim_ctrl = 0;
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

  u8 frame;

  if (GameEngineSubroutine == GR_DEATH) {
    frame = PLAYERFRAME_DEAD;
  } else if (Player.is_changing_size) {
    frame = handle_change_sizeof();
  } else {
    frame = process_player_action();
  }

  // These two conditions are equivalent.
  // It's useful to assume this to simplify the code.
  expect_weak((GameEngineSubroutine == GR_DEATH) == (frame == PLAYERFRAME_DEAD));

  const u8 spridx = Player.sprite_index;
  const u8 x = Player_Rel_XPos;
  const u8 y = Player_Rel_YPos;
  const bool draw_behind = Player.sprite_draw_behind;
  const u8 palette = Player.sprite_palette;

  // Note: it's possible for both of these to be true, or both to be false
  const bool facing_left = (Player.facing_dir & DIR_LEFT) != 0;
  const bool facing_right = (Player.facing_dir & DIR_RIGHT) != 0;

  Player_Pos_ForScroll = x;

  const bool throw_fireball = FireballThrowingTimer > Player.anim_timer;
  const bool moving = Player.x_speed != 0 || Left_Right_Buttons != 0;

  if (throw_fireball) {
    FireballThrowingTimer = Player.anim_timer;
  } else {
    FireballThrowingTimer = 0;
  }

  bool swimming_tile_change = false;

  if (GameEngineSubroutine != GR_DEATH && !Player.is_changing_size) {
    // frame comes from process_player_action()
    // Foot may be from one of those frames, or the fireball throw frame

    if (SwimmingFlag && Player.state != PLAYERSTATE_ONGROUND && (FrameCounter & 4) == 0) {
      // Player.state is usually PLAYERSTATE_UNK_1, but it might be different for unusual game states.
      // e.g. if the player slides down a flagpole underwater.

      // throw_fireball feet are changed if: throw_fireball && !moving

      swimming_tile_change = true;
    }
  }

  draw_player(spridx, frame, x, y, facing_left, facing_right, draw_behind, palette, throw_fireball, moving, swimming_tile_change);

  if (Player_OffscreenBits & 0x80) {
    hide_sprite(spridx + 0);
    hide_sprite(spridx + 1);
  }

  if (Player_OffscreenBits & 0x40) {
    hide_sprite(spridx + 2);
    hide_sprite(spridx + 3);
  }

  if (Player_OffscreenBits & 0x20) {
    hide_sprite(spridx + 4);
    hide_sprite(spridx + 5);
  }

  if (Player_OffscreenBits & 0x10) {
    hide_sprite(spridx + 6);
    hide_sprite(spridx + 7);
  }
}


// SMB:efa4
// SM2MAIN:bc7f
// Signature: [] -> []
void DrawPlayer_Intermediate(void) {
  // Draw the player on the intermediate screen

  const u8 ypos = 0x58;
  const u8 facing_left = false;
  const u8 facing_right = true;
  const bool draw_behind = false;
  const u8 palette = 0;
  const u8 xpos = 0x60;

  draw_player(1, PLAYERFRAME_SMALL_STAND, xpos, ypos, facing_left, facing_right, draw_behind, palette, false, false, false);

  // NES note: the original did a strange sprite attribute access for the 10th sprite - which doesn't even belong to the player.
}


// SMB:f12a
// SM2MAIN:be0f
// Signature: [] -> []
void RelativePlayerPosition(void) {
  // Inlined: GetObjRelativePosition
  Player_Rel_YPos = (Player.y & 0xff);
  Player_Rel_XPos = (Player.x & 0xff) - (ScreenLeft & 0xff);

  // Note: Register Y is set to 0. Some callers assume this.
}


// SMB:f131
// SM2MAIN:be16
// Signature: [X] -> []
void RelativeBubblePosition(const struct SMB_bubble *bubble) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Bubble_Rel_XPos = (bubble->x & 0xff) - (ScreenLeft & 0xff);
  Bubble_Rel_YPos = (bubble->y & 0xff);
}


// SMB:f13b
// SM2MAIN:be20
// Signature: [X] -> []
void RelativeFireballPosition(const struct SMB_fireball *fireball) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Fireball_Rel_YPos = (fireball->y & 0xff);
  Fireball_Rel_XPos = (fireball->x & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f148
// SM2MAIN:be2d
// Signature: [X] -> []
void RelativeMiscPosition(const struct SMB_misc *misc) {
  // Inlined: GetProperObjOffset
  // Inlined: GetObjRelativePosition
  Misc_Rel_YPos = (misc->y & 0xff);
  Misc_Rel_XPos = (misc->x & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f152
// SM2MAIN:be37
// Signature: [X] -> []
void RelativeEnemyPosition(const struct SMB_actor *actor) {
  // Inlined: GetObjRelativePosition
  Enemy_Rel_YPos = (actor->y & 0xff);
  Enemy_Rel_XPos = (actor->x & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f159
// SM2MAIN:be3e
// Signature: [X] -> []
void RelativeBlockPosition(const struct SMB_block *block) {
  // Inlined: GetObjRelativePosition
  Block_Rel_YPos   = (block->y & 0xff);
  Block_Rel_XPos   = (block->x & 0xff) - (ScreenLeft & 0xff);
  Block_Rel_YPos_2 = (block->y_2 & 0xff);
  Block_Rel_XPos_2 = (block->x_2 & 0xff) - (ScreenLeft & 0xff);
}


// SMB:f180
// SM2MAIN:be65
// Signature: [] -> []
void GetPlayerOffscreenBits(void) {
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(Player.x);
  const u8 ybits = GetYOffscreenBits(Player.y);
  Player_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f187
// SM2MAIN:be6c
// Signature: [X] -> []
void GetFireballOffscreenBits(const struct SMB_fireball *fireball) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(fireball->x);
  const u8 ybits = GetYOffscreenBits(fireball->y);
  FBall_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f191
// SM2MAIN:be76
// Signature: [X] -> []
void GetBubbleOffscreenBits(const struct SMB_bubble *bubble) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(bubble->x);
  const u8 ybits = GetYOffscreenBits(bubble->y);
  Bubble_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f19b
// SM2MAIN:be80
// Signature: [X] -> []
void GetMiscOffscreenBits(const struct SMB_misc *misc) {
  // Inlined: GetProperObjOffset
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(misc->x);
  const u8 ybits = GetYOffscreenBits(misc->y);
  Misc_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f1af
// SM2MAIN:be94
// Signature: [X] -> []
void GetEnemyOffscreenBits(const struct SMB_actor *actor) {
  // NES note: GetEnemyOffscreenBits sets Y=1. Used by InitPlatformFall.
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(actor->x);
  const u8 ybits = GetYOffscreenBits(actor->y);
  Enemy_OffscreenBits = (ybits << 4) | (xbits >> 4);
}


// SMB:f1b6
// SM2MAIN:be9b
// Signature: [X] -> []
void GetBlockOffscreenBits(const struct SMB_block *block) {
  // Inlined: GetOffScreenBitsSet
  const u8 xbits = GetXOffscreenBits(block->x);
  const u8 ybits = GetYOffscreenBits(block->y);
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
