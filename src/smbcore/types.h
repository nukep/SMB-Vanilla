#ifndef SMBCORE_TYPES_H
#define SMBCORE_TYPES_H

#include "vars.h"

static inline enum SMB_actor_id actor_id_deserialize(const u8 value) {
  // just a simple cast
  return (enum SMB_actor_id)value;
}

static inline enum SMB_metatile metatile_deserialize(const u8 value) {
  // just a simple cast
  return (enum SMB_metatile)value;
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


// #define _sprite_offset_assert(offset) expect(((offset) % 4) == 0),
#define _sprite_offset_assert(offset)

// Calculate a sprite offset that wraparounds: offset + n*4, modulo 256.
//
// NES note: The sprite data is page $0200 in memory. It's 256 bytes.
// The accesses should be constrained there, but edge cases could possibly occur
// in the SPRITE_* macros we have where it goes into $0300.
// (TODO: find such cases)
//
// It's common to see something like this in the disassembly:
//
//     STA $021A, Y
//
// which would access the 5th tile's attribute component ($021A = $0200 + 6*4 + 2).
// The Y register is a multiple of 4 that offsets this.
// But if Y is sufficiently large, it can cross into page $0300, which contains the VRAM buffer.
//
// Because of that, we're careful about wrapping the value whenever the NES does.
#define SPRITE_calculate_wrap(offset, n) ((u8)((offset) + (n)*4))

#define SPRITE_Y(offset, n)    (_sprite_offset_assert(offset) Sprite_Data[(u8)(offset) + (n)*4 + 0])
#define SPRITE_TILE(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)(offset) + (n)*4 + 1])
#define SPRITE_ATTR(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)(offset) + (n)*4 + 2])
#define SPRITE_X(offset, n)    (_sprite_offset_assert(offset) Sprite_Data[(u8)(offset) + (n)*4 + 3])

// Keeps in the $0200 page and never leaves.

#define SPRITE_Y_strict(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)((offset) + (n)*4 + 0)])
#define SPRITE_X_strict(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)((offset) + (n)*4 + 3)])

// semistrict is like strict, but the component part may be out of bounds.

#define SPRITE_TILE_semistrict(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)((offset) + (n)*4) + 1])
#define SPRITE_ATTR_semistrict(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)((offset) + (n)*4) + 2])
#define SPRITE_X_semistrict(offset, n) (_sprite_offset_assert(offset) Sprite_Data[(u8)((offset) + (n)*4) + 3])

#define SPRITE_Y_OFFSCREEN 0xf8


#define SPRATTR_FLIPVERT 0x80
#define SPRATTR_FLIPHORZ 0x40
#define SPRATTR_DRAWBEHIND 0x20

enum ADDRCTRL {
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
};

enum ADDRCTRL_SMB1 {
  ADDRCTRL_SMB1_THANKYOUMARIO = 12,
  ADDRCTRL_SMB1_THANKYOULUIGI,
  ADDRCTRL_SMB1_BUTOURPRINCESSISINANOTHERCASTLE,
  ADDRCTRL_SMB1_YOURQUESTISOVER,
  ADDRCTRL_SMB1_WEPRESENTYOUANEWQUEST,
  ADDRCTRL_SMB1_PUSHBUTTONB,
  ADDRCTRL_SMB1_TOSELECTAWORLD,
};

enum ADDRCTRL_SMB2J {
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

  ADDRCTRL_SMB2J_DISKERRORMAIN,
  ADDRCTRL_SMB2J_DISKSCREENPALETTE,
  ADDRCTRL_SMB2J_PRINCESSPEACHSROOM,

  ADDRCTRL_SMB2J_MENUCURSORTEMPLATE,

  // Note: These two are used in SMB2J subroutines that are not ported over yet
  ADDRCTRL_SMB2J_FANTASYWORLD9,
  ADDRCTRL_SMB2J_SUPERPLAYER,
};


// Draw vertically
#define DRAW_FLAG_VERTICAL 0x80

// Run-length encoding
#define DRAW_FLAG_RLE 0x40

static inline void vram_buffer1_draw(u16 ppu_addr, bool vertical, unsigned int count, const u8 *items) {
  const u8 flags = (vertical ? DRAW_FLAG_VERTICAL : 0);
  const u8 vramoff = VRAM_Buffer1_Offset;

  VRAM_Buffer1[vramoff + 0] = ppu_addr >> 8;
  VRAM_Buffer1[vramoff + 1] = ppu_addr & 0xff;
  VRAM_Buffer1[vramoff + 2] = flags | (count & 0x3f);
  for (unsigned int i = 0; i < count; i++) {
    VRAM_Buffer1[vramoff + 3 + i] = items[i];
  }
  VRAM_Buffer1[vramoff + 3 + count] = 0;
  VRAM_Buffer1_Offset += 3 + count;
}

static inline void vram_buffer1_rle(u16 ppu_addr, bool vertical, int count, u8 value) {
  const u8 flags = DRAW_FLAG_RLE | (vertical ? DRAW_FLAG_VERTICAL : 0);
  const u8 vramoff = VRAM_Buffer1_Offset;
  VRAM_Buffer1[vramoff + 0] = ppu_addr >> 8;
  VRAM_Buffer1[vramoff + 1] = ppu_addr & 0xff;
  VRAM_Buffer1[vramoff + 2] = flags | (count & 0x3f);
  VRAM_Buffer1[vramoff + 3] = value;
  VRAM_Buffer1[vramoff + 4] = 0;
  VRAM_Buffer1_Offset += 4;
}

#ifdef __cplusplus

  static inline void vram_buffer1_draw_int(u16 ppu_addr, bool vertical, unsigned int count, const int *items) {
    // This exists solely because of the VRAM1_DRAW macro. C++ forbids integer narrowing in constant literals. In C, this wouldn't be necessary.
    u8 arr[count];
    for (unsigned int i = 0; i < count; i++) {
      arr[i] = items[i];
    }

    vram_buffer1_draw(ppu_addr, vertical, count, &arr[0]);
  }

#define _VRAM_DRAW_COUNT(...) (sizeof((const int[]){__VA_ARGS__}) / sizeof(int))

// Draws a list of items to VRAM_Buffer1.
// Assumes no wraparound behavior
#define VRAM1_DRAW(ppu_addr, ...) \
  vram_buffer1_draw_int(ppu_addr, false, _VRAM_DRAW_COUNT(__VA_ARGS__), (const int[]){ __VA_ARGS__ })

#define VRAM1_DRAW_VERTICAL(ppu_addr, ...) \
vram_buffer1_draw_int(ppu_addr, true, _VRAM_DRAW_COUNT(__VA_ARGS__), (const int[]){ __VA_ARGS__ })

#else

#define _VRAM_DRAW_COUNT(...) (sizeof((const u8[]){__VA_ARGS__}) / sizeof(u8))

// Draws a list of items to VRAM_Buffer1.
// Assumes no wraparound behavior
#define VRAM1_DRAW(ppu_addr, ...) \
  vram_buffer1_draw(ppu_addr, false, _VRAM_DRAW_COUNT(__VA_ARGS__), (const u8[]){ __VA_ARGS__ })

#define VRAM1_DRAW_VERTICAL(ppu_addr, ...) \
  vram_buffer1_draw(ppu_addr, true, _VRAM_DRAW_COUNT(__VA_ARGS__), (const u8[]){ __VA_ARGS__ })

#endif


// Draws a single item "length" times to VRAM_Buffer1. Run-length encoding.
// Assumes no wraparound behavior
#define VRAM1_DRAW_RLE(ppu_addr, length, value) \
  vram_buffer1_rle(ppu_addr, false, length, value)

// Get the PPU address for the tile at nametable 0, position (x, y).
#define PPU_ADDR_NT0_XY(x, y) (0x2000 | ((y)*32) | (x))

#define PPU_ADDR_PALETTE_BG(palette, i) (0x3f00 | ((palette)*4 + (i)))
#define PPU_ADDR_PALETTE_SPR(palette, i) (0x3f10 | ((palette)*4 + (i)))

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

    // cannot be >= 0x1d0
    expect(blockoff < 0x1d0);

#define X(addr, var) if (blockoff == (addr)-0x500) { return metatile_deserialize(var); }
#define XARRAY(addr, var) if (blockoff >= (addr)-0x500) { return metatile_deserialize(var[blockoff - ((addr) - 0x500)]); }

// struct-of-arrays access
#define XSOA(addr, sname, var) if (blockoff >= (addr)-0x500) { return metatile_deserialize(sname[blockoff - ((addr) - 0x500)].var); }

    // mt_y = 15

    X(0x06CF, DuplicateObj_Offset);
    X(0x06CE, FireballCounter);
    X(0x06CD, EnemyFrenzyQueue);
    X(0x06CC, SecondaryHardMode);
    X(0x06CB, EnemyFrenzyBuffer);
    XARRAY(0x06C7, Unused_0x6C7);

    // mt_y = 14

    XSOA(0x06BE, Miscs, collision_flag);
    X(0x06BC, BrickCoinTimerFlag);
    X(0x06B7, JumpCoinMiscOffset);

    // mt_y = 13

    XSOA(0x06AE, Miscs, hammerenemy_offset);
    XARRAY(0x06A1, MetatileBuffer);
    X(0x06A0, BlockBufferColumnPos);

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

static inline bool actor_is_valid(const struct SMB_actor *actor) {
  return actor->id <= 0x3f;
}

static inline bool actor_is_enemy(const struct SMB_actor *actor) {
  return actor->id <= A_FLYING_CHEEPCHEEP;
}

static inline bool actor_is_unknown_class(const struct SMB_actor *actor) {
  // I'm not sure what this is
  return actor->id >= 0x18;
}

static inline bool actor_is_even(const struct SMB_actor *actor) {
  return (actor->id & 1) == 0;
}

static inline bool actor_is_firebar(const struct SMB_actor *actor) {
  return actor->id >= A_FIREBAR_1 && actor->id <= A_FIREBAR_8;
}

static inline bool actor_is_firebar_short(const struct SMB_actor *actor) {
  return actor->id >= A_FIREBAR_1 && actor->id <= A_FIREBAR_4;
}

static inline bool actor_is_firebar_long(const struct SMB_actor *actor) {
  return actor->id >= A_FIREBAR_5 && actor->id <= A_FIREBAR_8;
}

static inline bool actor_is_platform_large(const struct SMB_actor *actor) {
  return actor->id >= A_LARGEPLATFORM_BALANCE && actor->id <= A_LARGEPLATFORM_RIGHT;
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

static inline void actor_activate(struct SMB_actor *actor, const enum SMB_actor_id id) {
  actor->flag = 1;
  actor->id = id;
}

static inline bool actor_is_active(const struct SMB_actor *actor) {
  // also returns true if a tagged value is set
  return actor->flag != 0;
}

static inline bool actor_is(const struct SMB_actor *actor, const enum SMB_actor_id id) {
  return actor->id == id;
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

  _PLAYERFRAME_NUM
};


#endif
