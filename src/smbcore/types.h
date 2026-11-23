#ifndef SMBCORE_TYPES_H
#define SMBCORE_TYPES_H

#include "consts.h"
#include "vars.h"
#include "vars_redefs.h"
#include "deserialize.h"

static inline enum SMB_actor_kind actor_id_deserialize(const u8 value) {
  if (SMB1_ONLY) {
    return SMB_actor_kind_deserialize_smb1(value);
  } else {
    return SMB_actor_kind_deserialize_smb2j(value);
  }
}

static inline u8 actor_id_serialize(const enum SMB_actor_kind value) {
  if (SMB1_ONLY) {
    return SMB_actor_kind_serialize_smb1(value);
  } else {
    return SMB_actor_kind_serialize_smb2j(value);
  }
}

static inline enum SMB_metatile metatile_deserialize(const u8 value) {
  // SMB1 and SMB2J encode different values

  if (SMB1_ONLY) {
    return SMB_metatile_deserialize_smb1(value);
  } else {
    return SMB_metatile_deserialize_smb2j(value);
  }
}

static inline enum SMB_tilesprite tilesprite_deserialize(const u8 value) {
  if (SMB1_ONLY) {
    return SMB_tilesprite_deserialize_smb1(value);
  } else {
    return SMB_tilesprite_deserialize_smb2j(value);
  }
}

static inline u8 tilesprite_serialize(const enum SMB_tilesprite value) {
  if (SMB1_ONLY) {
    return SMB_tilesprite_serialize_smb1(value);
  } else {
    return SMB_tilesprite_serialize_smb2j(value);
  }
}

static inline enum SMB_areatype areatype_deserialize(const u8 value) {
  // just a simple cast
  return (enum SMB_areatype)value;
}

#define BUTTON_A 0x80
#define BUTTON_B 0x40
#define BUTTON_SELECT 0x20
#define BUTTON_START 0x10
#define BUTTON_U 0x08
#define BUTTON_D 0x04
#define BUTTON_L 0x02
#define BUTTON_R 0x01
#define BUTTON_NONE 0x00

#define BLOCK_BUFFER_1_OFFSET 0x00
#define BLOCK_BUFFER_2_OFFSET 0xd0

#define SPRITE_Y_OFFSCREEN 0xf8

// The status bar takes up this many metatiles worth of space
#define MT_Y_TOP_MARGIN 2

static inline u16 MTX_MTY_TO_BLOCKOFF(const u16 mt_x, const u16 mt_y) {
  const u16 off = (mt_x % 32) < 16 ? BLOCK_BUFFER_1_OFFSET : BLOCK_BUFFER_2_OFFSET;

  return off + (mt_x % 16) + (mt_y & 0xf) * 16;
}

static inline u8 MTX_TO_R06(const u16 mt_x) {
  return MTX_MTY_TO_BLOCKOFF(mt_x, 0);
}

static inline u16 R06_TO_MTX_lossy(const u8 r06) {
  if (r06 < BLOCK_BUFFER_2_OFFSET) {
    return r06;
  } else {
    return 16 + r06 - BLOCK_BUFFER_2_OFFSET;
  }
}

static inline enum SMB_metatile get_metatile(const u16 mt_x, const u16 mt_y) {
  const u16 blockoff = MTX_MTY_TO_BLOCKOFF(mt_x, mt_y);

  if (blockoff >= 0x1a0) {
    // Block_Buffers overlaps with other variables, and they're accidentally accessed regularly.
    // This access would be out of bounds
    // Read whichever variable would be read in the original memory layout

    // This happens when mt_y mod 16 = 13, 14, or 15.
    // Common cases include:
    // - Powerups on the top of the screen (e.g. the 1-UP in World 1-2), which use mt_y = -1 ~= 15.
    // - Fireballs that hit the bottom of the screen, which often use mt_y = 13

    // It would be possible to fix this by returning a value like MT_0, but this breaks some TAS runs.
    // e.g. https://tasvideos.org/7094S, which acceses 0x6AD and reads MetatileBuffer[12] = 0x54 = MT_STONE

    // cannot be >= 0x1d0
    expect(blockoff < 0x1d0);

#define X(addr, var) if (blockoff == (addr)-0x500) { return metatile_deserialize(var); }
#define XARRAY(addr, var) if (blockoff >= (addr)-0x500) { return metatile_deserialize(var[blockoff - ((addr) - 0x500)]); }

// struct-of-arrays access
#define XSOA(addr, sname, var) if (blockoff >= (addr)-0x500) { return metatile_deserialize(sname[blockoff - ((addr) - 0x500)].var); }

    X(0x06CF, DuplicateObj_Offset);                     // 31,15
    X(0x06CE, FireballCounter);                         // 30,15
    X(0x06CD, actor_id_serialize(EnemyFrenzyQueue));    // 29,15
    X(0x06CC, SecondaryHardMode);                       // 28,15
    X(0x06CB, actor_id_serialize(EnemyFrenzyBuffer));   // 27,15
    XARRAY(0x06C7, Unused_0x6C7);                       // 23-26,15
    XSOA(0x06BE, Miscs, collision_flag);                // 30-31,14 and 16-22,15
    X(0x06BC, BrickCoinTimerFlag);                      // 28,14
    X(0x06BB, 0);                                       // 27,14
    X(0x06BA, 0);                                       // 26,14
    X(0x06B9, 0);                                       // 25,14
    X(0x06B8, 0);                                       // 24,14
    X(0x06B7, JumpCoinMiscOffset);                      // 23,14
    XSOA(0x06AE, Miscs, hammerenemy_offset);            // 30-31,13 and 16-22,14
    if (blockoff >= (0x06A1 - 0x500)) {                 // 17-29,13
      // These metatiles are already deserialized
      return MetatileBuffer[blockoff - (0x06A1 - 0x500)];
    }
    X(0x06A0, ((AreaDrawCursorRight_X / 16) % 32)); // 16,13    - BlockBufferColumnPos in the original

#undef XSOA
#undef XARRAY
#undef X

  }
  return Block_Buffers[blockoff];
}

static inline void set_metatile(const u16 mt_x, const u16 mt_y, const enum SMB_metatile mt) {
  const u16 blockoff = MTX_MTY_TO_BLOCKOFF(mt_x, mt_y);
  if (blockoff >= 0x1a0) {
    warning("SET METATILE OVERFLOW: (%d,%d) <- 0x%02X\n", mt_x, mt_y, mt);
    return;
  }
  Block_Buffers[blockoff] = mt;
}


// "Direction" and "Vertical direction" are separate concepts for now.
// Horizontal directions in the code are more common, hence the shorthand.
// This may change.

#define DIR_INVALID 0
#define DIR_RIGHT 1
#define DIR_LEFT 2

#define VERTDIR_TOP 8
#define VERTDIR_BOTTOM 4

#define PLAYER_COLLISIONBIT_NONE 0
#define PLAYER_COLLISIONBIT_RIGHT 1
#define PLAYER_COLLISIONBIT_LEFT 2
#define PLAYER_COLLISIONBIT_DOWN 4
#define PLAYER_COLLISIONBIT_UP 8
#define PLAYER_COLLISIONBIT_ALL 0xff

static inline u8 left_right_buttons_as_dir(void) {
  expect((Left_Right_Buttons & INVBITS_u8(BUTTON_R | BUTTON_L)) == 0);

  // It's the same
  return Left_Right_Buttons;
}

static inline u8 up_down_buttons_as_vertdir(void) {
  expect((Up_Down_Buttons & INVBITS_u8(BUTTON_U | BUTTON_D)) == 0);

  // It's the same
  return Up_Down_Buttons;
}

static inline bool player_collides_dir(u8 dir) {
  // Any direction in dir
  // (if dir == DIR_LEFT | DIR_RIGHT, this'll return true if it's either)
  return (Player.collision_bits & dir) != 0;
}

static inline bool player_collides_vertdir(u8 side) {
  // Any side
  return (Player.collision_bits & side) != 0;
}

static inline void player_collides_right_clear(void) {
  Player.collision_bits &= INVBITS_u8(PLAYER_COLLISIONBIT_RIGHT);
}
static inline void player_collides_left_clear(void) {
  Player.collision_bits &= INVBITS_u8(PLAYER_COLLISIONBIT_LEFT);
}

static inline bool actor_is_enemy(const struct SMB_actor *actor) {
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
    return true;

  default:
    return false;
  }
}

// Returns true if the integer value of the actor kind from the original games is an even number
static inline bool actor_is_even(const struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_GREEN_KOOPA:
  case A_BUZZY_BEETLE:
  case A_GREEN_KOOPA_GLITCH:
  case A_PIRANHA_PLANT_UPSIDEDOWN:
  case A_GOOMBA:
  case A_BULLET_BILL:
  case A_CHEEPCHEEP_GRAY:
  case A_PODOBOO:
  case A_GREEN_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
  case A_SPINY:
  case A_FLYING_CHEEPCHEEP:
  case A_FIREWORKS:
  case A_STOP_FRENZY:
  case A_UNK_0x1A:
  case A_FIREBAR_2:
  case A_FIREBAR_4:
  case A_FIREBAR_6:
  case A_FIREBAR_8:
  case A_LARGEPLATFORM_BALANCE:
  case A_LARGEPLATFORM_LIFT1:
  case A_LARGEPLATFORM_X_MOVING:
  case A_LARGEPLATFORM_RIGHT:
  case A_SMALLPLATFORM_2:
  case A_POWERUP:
  case A_FLAGPOLE:
  case A_JUMPSPRING:
  case A_WARPZONE:
  case A_UNK_0x36:
    return true;

  default:
    return false;
  }
}

static inline bool actor_is_firebar(const struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_FIREBAR_1:
  case A_FIREBAR_2:
  case A_FIREBAR_3:
  case A_FIREBAR_4:
  case A_FIREBAR_5:
  case A_FIREBAR_6:
  case A_FIREBAR_7:
  case A_FIREBAR_8:
    return true;

  default:
    return false;
  }
}

static inline bool actor_is_firebar_short(const struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_FIREBAR_1:
  case A_FIREBAR_2:
  case A_FIREBAR_3:
  case A_FIREBAR_4:
    return true;

  default:
    return false;
  }
}

static inline bool actor_is_firebar_long(const struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_FIREBAR_5:
  case A_FIREBAR_6:
  case A_FIREBAR_7:
  case A_FIREBAR_8:
    return true;

  default:
    return false;
  }
}

static inline bool actor_is_platform_large(const struct SMB_actor *actor) {
  switch (actor->kind) {
  case A_LARGEPLATFORM_BALANCE:
  case A_LARGEPLATFORM_Y_MOVING:
  case A_LARGEPLATFORM_LIFT1:
  case A_LARGEPLATFORM_LIFT2:
  case A_LARGEPLATFORM_X_MOVING:
  case A_LARGEPLATFORM_DROP:
  case A_LARGEPLATFORM_RIGHT:
    return true;

  default:
    return false;
  }
}



#define ACTOR_COLLISIONBIT_PLAYER 1

// Actors[n].collision_bits has this layout:
//   012345_P
// where 0-5 is if it's colliding with that actor
// and P is if it's colliding with the player
#define ACTOR_COLLISIONBIT_ACTOR(i) (1 << (7 - (i)))

static inline bool actor_collideswith_player(const struct SMB_actor *a) {
  return (a->collision_bits & ACTOR_COLLISIONBIT_PLAYER) != 0;
}

static inline void actor_collideswith_player_set(struct SMB_actor *a) {
  a->collision_bits |= ACTOR_COLLISIONBIT_PLAYER;
}

static inline void actor_collideswith_player_clear(struct SMB_actor *a) {
  a->collision_bits &= INVBITS_u8(ACTOR_COLLISIONBIT_PLAYER);
}

static inline bool actor_collideswith_actor(const struct SMB_actor *a, const struct SMB_actor *b) {
  return (a->collision_bits & ACTOR_COLLISIONBIT_ACTOR(b->self_idx)) != 0;
}

static inline void actor_collideswith_actor_set(struct SMB_actor *a, const struct SMB_actor *b) {
  a->collision_bits |= ACTOR_COLLISIONBIT_ACTOR(b->self_idx);
}

static inline void actor_collideswith_actor_clear(struct SMB_actor *a, const struct SMB_actor *b) {
  a->collision_bits &= INVBITS_u8(ACTOR_COLLISIONBIT_ACTOR(b->self_idx));
}

// Assigns a back-reference from a duplicate actor to its original
static inline void actor_set_duplicate_backref(struct SMB_actor *actor_dup, struct SMB_actor *actor_original) {
  const u8 idx_original = actor_original->self_idx;
  expect((idx_original & 0xf0) == 0);
  actor_dup->flag = 0x80 | (idx_original & 0xf);
}

// Reads a back-reference from a duplicate actor to its original, if it exists.
// Returns true and sets actor_original if it does.
static inline bool actor_get_duplicate_backref(const struct SMB_actor *actor_dup, struct SMB_actor **actor_original) {
  if (actor_dup->flag & 0x80) {
    const u8 idx_original = actor_dup->flag & 0xf;
    expect(idx_original < 6);
    *actor_original = &Actors[idx_original];
    return true;
  }
  return false;
}

static inline void actor_deactivate(struct SMB_actor *actor) {
  actor->flag = 0;
}

static inline void actor_activate(struct SMB_actor *actor, const enum SMB_actor_kind kind) {
  actor->flag = 1;
  actor->kind = kind;
}

static inline bool actor_is_active(const struct SMB_actor *actor) {
  // also returns true if a tagged value is set
  return actor->flag != 0;
}

static inline bool actor_is(const struct SMB_actor *actor, const enum SMB_actor_kind kind) {
  return actor->kind == kind;
}


#define ACTOR_STATE_NORMAL 0
#define ACTOR_STATE_FALLING 1
#define ACTOR_STATE_STUN 2
#define ACTOR_STATE_UPSIDEDOWN 3
#define ACTOR_STATE_STOMPED 4
#define ACTOR_STATE_SPINY_EGG 5

#define ACTOR_STATE_BULLETBILL_FIRING 1
#define ACTOR_STATE_POWERUP_ACTIVE 1

static inline u8 actor_state_get_raw(const struct SMB_actor *actor) {
  // 99% of the time, we expect the actor to be active
  expect_weak(actor_is_active(actor));
  return actor->state;
}
static inline u8 actor_state_get_raw_unchecked(const struct SMB_actor *actor) {
  return actor->state;
}

static inline void actor_state_set_raw(struct SMB_actor *actor, const u8 val) {
  // This doesn't do an active check, because writing doesn't do anything that bad
  actor->state = val;
}

static inline bool actor_state_is_hammerbro_jump(const struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));
  return (actor_state_get_raw(actor) & 7) == 1;
}

static inline void actor_state_set_hammerbro_jump(struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));
  actor->state |= 0x01;
}

static inline void actor_state_clear_hammerbro_jump(struct SMB_actor *actor) {
  // This clears more bits because it's what the game did
  // just keeps bit 7 and bit 3
  actor->state &= 0x88;
}

static inline void actor_state_set_stun(struct SMB_actor *actor) {
  // Note: can be called for A_HAMMER_BRO

  actor->state &= 0xf0;
  actor->state |= ACTOR_STATE_STUN;
}

static inline bool actor_state_is_hammerbro_throw(const struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));
  return (actor_state_get_raw(actor) & 0x08) != 0;
}

static inline void actor_state_set_hammerbro_throw(struct SMB_actor *actor) {
  expect(actor_is(actor, A_HAMMER_BRO));
  actor->state |= 0x08;
}
static inline void actor_state_clear_hammerbro_throw_unchecked(struct SMB_actor *actor) {
  actor->state &= (u8)(~0x08);
}

static inline bool actor_state_is_lakitu_normal(const struct SMB_actor *actor) {
  expect(actor_is(actor, A_LAKITU));
  return actor_state_get_raw(actor) == 0;
}

static inline void actor_state_set_lakitu_leaving(struct SMB_actor *actor) {
  expect(actor_is(actor, A_LAKITU));
  actor_state_set_raw(actor, 1);
}

static inline bool actor_state_is_kicked(const struct SMB_actor *actor) {
  return (actor_state_get_raw(actor) & 0x80) != 0;
}
static inline bool actor_state_is_kicked_unchecked(const struct SMB_actor *actor) {
  return (actor->state & 0x80) != 0;
}

static inline void actor_state_set_kicked(struct SMB_actor *actor) {
  actor->state |= 0x80;
}
static inline void actor_state_clear_kicked(struct SMB_actor *actor) {
  actor->state &= (u8)(~0x80);
}

// This is different from ACTOR_STATE_FALLING.
static inline bool actor_state_is_falling_override(const struct SMB_actor *actor) {
  return (actor_state_get_raw(actor) & 0x40) != 0;
}
static inline bool actor_state_is_falling_override_unchecked(const struct SMB_actor *actor) {
  return (actor->state & 0x40) != 0;
}

// known actors to use this:
// A_GREEN_KOOPA
// A_BUZZY_BEETLE
// A_RED_KOOPA
// A_BOWSER
// A_POWERUP
static inline void actor_state_set_falling_override(struct SMB_actor *actor) {
  actor->state |= 0x40;
}
static inline void actor_state_clear_falling_override(struct SMB_actor *actor) {
  actor->state &= (u8)(~0x40);
}

static inline bool actor_state_is_defeated(const struct SMB_actor *actor) {
  return (actor_state_get_raw(actor) & 0x20) != 0;
}
static inline bool actor_state_is_defeated_unchecked(const struct SMB_actor *actor) {
  return (actor->state & 0x20) != 0;
}

static inline void actor_state_set_defeated(struct SMB_actor *actor) {
  actor->state |= 0x20;
}

static inline bool actor_state_powerup_is_emerged(const struct SMB_actor *actor) {
  expect(actor_is(actor, A_POWERUP));
  return (actor_state_get_raw(actor) & 0x80) != 0;
}

static inline void actor_state_powerup_set_emerged(struct SMB_actor *actor) {
  expect(actor_is(actor, A_POWERUP));
  actor->state = 0x80;
}

static inline bool actor_state_is_bowser_normal(const struct SMB_actor *actor) {
  expect(actor_is(actor, A_BOWSER));
  return actor_state_get_raw(actor) == 0;
}


enum playerframe {
  PLAYERFRAME_BIG_WALK_0 = 0,
  PLAYERFRAME_BIG_WALK_1,
  PLAYERFRAME_BIG_WALK_2,
  PLAYERFRAME_BIG_SKID,
  PLAYERFRAME_BIG_JUMP,
  PLAYERFRAME_BIG_SWIM_0,
  PLAYERFRAME_BIG_SWIM_1,
  PLAYERFRAME_BIG_SWIM_2,
  PLAYERFRAME_BIG_CLIMB_0,
  PLAYERFRAME_BIG_CLIMB_1,
  PLAYERFRAME_BIG_CROUCH,
  PLAYERFRAME_BIG_FIREBALL_THROW,

  PLAYERFRAME_SMALL_WALK_0,
  PLAYERFRAME_SMALL_WALK_1,
  PLAYERFRAME_SMALL_WALK_2,
  PLAYERFRAME_SMALL_SKID,
  PLAYERFRAME_SMALL_JUMP,
  PLAYERFRAME_SMALL_SWIM_0,
  PLAYERFRAME_SMALL_SWIM_1,
  PLAYERFRAME_SMALL_SWIM_2,
  PLAYERFRAME_SMALL_CLIMB_0,
  PLAYERFRAME_SMALL_CLIMB_1,

  PLAYERFRAME_DEAD,

  PLAYERFRAME_SMALL_STAND,
  PLAYERFRAME_GROW,
  PLAYERFRAME_BIG_STAND,
};

// The number of player frames in the original version of the games
#define NUM_PLAYERFRAMES (PLAYERFRAME_BIG_STAND + 1)


#endif
