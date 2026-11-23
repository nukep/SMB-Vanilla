#include "deserialize.h"
#include "consts.h"

enum SMB_metatile SMB_metatile_deserialize_smb1(const u8 val) {
  switch (val) {
  case 0x00: return MT_0;
  case 0x01: return MT_BLACK;
  case 0x02: return MT_BUSH_L;
  case 0x03: return MT_BUSH_M;
  case 0x04: return MT_BUSH_R;
  case 0x05: return MT_MOUNTAIN_L;
  case 0x06: return MT_MOUNTAIN_DOTS_1;
  case 0x07: return MT_MOUNTAIN_TOP;
  case 0x08: return MT_MOUNTAIN_R;
  case 0x09: return MT_MOUNTAIN_DOTS_2;
  case 0x0a: return MT_MOUNTAIN_GREEN;
  case 0x0b: return MT_BRIDGE_RAILING;
  case 0x0c: return MT_BOWSERBRIDGE_CHAIN;
  case 0x0d: return MT_TREE_TALL_1;
  case 0x0e: return MT_TREE_SHORT;
  case 0x0f: return MT_TREE_TALL_2;
  case 0x10: return MT_PIPE_VERT_WARP_TL;
  case 0x11: return MT_PIPE_VERT_WARP_TR;
  case 0x12: return MT_PIPE_VERT_DECO_TL;
  case 0x13: return MT_PIPE_VERT_DECO_TR;
  case 0x14: return MT_PIPE_VERT_UNDER_L;
  case 0x15: return MT_PIPE_VERT_UNDER_R;
  case 0x16: return MT_TREELEDGE_L;
  case 0x17: return MT_TREELEDGE_M;
  case 0x18: return MT_TREELEDGE_R;
  case 0x19: return MT_MUSHROOMLEDGE_L;
  case 0x1a: return MT_MUSHROOMLEDGE_M;
  case 0x1b: return MT_MUSHROOMLEDGE_R;
  case 0x1c: return MT_PIPE_SIDEWAYS_TL;
  case 0x1d: return MT_PIPE_SIDEWAYS_MIDDLE_T;
  case 0x1e: return MT_PIPE_CONNECTED_T;
  case 0x1f: return MT_PIPE_SIDEWAYS_BL;
  case 0x20: return MT_PIPE_SIDEWAYS_MIDDLE_B;
  case 0x21: return MT_PIPE_CONNECTED_B;
  case 0x22: return MT_CORAL;
  case 0x23: return MT_SPECIAL_BLOCKHIT;
  case 0x24: return MT_FLAGPOLE_T;
  case 0x25: return MT_FLAGPOLE_M;
  case 0x26: return MT_SPECIAL_VINE;
  case 0x40: return MT_ROPE_VERT;
  case 0x41: return MT_PULLEY_ROPE_HORZ;
  case 0x42: return MT_PULLEY_ROPE_TL;
  case 0x43: return MT_PULLEY_ROPE_TR;
  case 0x44: return MT_ROPE_NONE;
  case 0x45: return MT_CASTLE_TOP;
  case 0x46: return MT_CASTLE_WINDOW_L;
  case 0x47: return MT_CASTLE_BRICK;
  case 0x48: return MT_CASTLE_WINDOW_R;
  case 0x49: return MT_CASTLE_NOTCH;
  case 0x4a: return MT_CASTLE_DOOR_T;
  case 0x4b: return MT_CASTLE_DOOR_B;
  case 0x4c: return MT_TREELEDGE_TRUNK;
  case 0x4d: return MT_FENCE;
  case 0x4e: return MT_TREE_TRUNK;
  case 0x4f: return MT_MUSHROOMLEDGE_STEM_T;
  case 0x50: return MT_MUSHROOMLEDGE_STEM_UNDER;
  case 0x51: return MT_BRICK_2;
  case 0x52: return MT_BRICK;
  case 0x53: return MT_BRICK_UNUSED;
  case 0x54: return MT_STONE;
  case 0x55: return MT_BRICK_2_POWERUP;
  case 0x56: return MT_BRICK_2_VINE;
  case 0x57: return MT_BRICK_2_STAR;
  case 0x58: return MT_BRICK_2_COINS;
  case 0x59: return MT_BRICK_2_1UP;
  case 0x5a: return MT_BRICK_POWERUP;
  case 0x5b: return MT_BRICK_VINE;
  case 0x5c: return MT_BRICK_STAR;
  case 0x5d: return MT_BRICK_COINS;
  case 0x5e: return MT_BRICK_1UP;
  case 0x5f: return MT_HIDDEN_1COIN;
  case 0x60: return MT_HIDDEN_1UP;
  case 0x61: return MT_STAIR_BLOCK;
  case 0x62: return MT_CASTLE_INSIDE_WALL;
  case 0x63: return MT_BRIDGE_BLOCK;
  case 0x64: return MT_BULLETBILL_CANNON_T;
  case 0x65: return MT_BULLETBILL_CANNON_BODY;
  case 0x66: return MT_BULLETBILL_CANNON_B;
  case 0x67: return MT_JUMPSPRING_T;
  case 0x68: return MT_JUMPSPRING_B;
  case 0x69: return MT_UNDERWATER_GROUND;
  case 0x6a: return MT_unk18;
  case 0x6b: return MT_WATERPIPE_T;
  case 0x6c: return MT_WATERPIPE_B;
  case 0x6d: return MT_FLAGBALL;
  case 0x80: return MT_CLOUD_TL;
  case 0x81: return MT_CLOUD_TM;
  case 0x82: return MT_CLOUD_TR;
  case 0x83: return MT_CLOUD_BL;
  case 0x84: return MT_CLOUD_BM;
  case 0x85: return MT_CLOUD_BR;
  case 0x86: return MT_WATER_TOP;
  case 0x87: return MT_WATER_BLANK;
  case 0x88: return MT_CLOUD_BLOCK;
  case 0x89: return MT_BOWSERBRIDGE_BLOCK;
  case 0xc0: return MT_QUESTIONBLOCK_COIN;
  case 0xc1: return MT_QUESTIONBLOCK_POWERUP;
  case 0xc2: return MT_COIN;
  case 0xc3: return MT_COIN_UNDERWATER;
  case 0xc4: return MT_BLOCK_EMPTY;
  case 0xc5: return MT_AXE;

  default:
    if (val >= 0xc0) {
      return MT_INVALID_AFTER_0xC0;
    }
    return MT_INVALID;
  }
}

enum SMB_metatile SMB_metatile_deserialize_smb2j(const u8 val) {
  switch (val) {
  case 0x00: return MT_0;
  case 0x01: return MT_BLACK;
  case 0x02: return MT_BUSH_L;
  case 0x03: return MT_BUSH_M;
  case 0x04: return MT_BUSH_R;
  case 0x05: return MT_MOUNTAIN_L;
  case 0x06: return MT_MOUNTAIN_DOTS_1;
  case 0x07: return MT_MOUNTAIN_TOP;
  case 0x08: return MT_MOUNTAIN_R;
  case 0x09: return MT_MOUNTAIN_DOTS_2;
  case 0x0a: return MT_MOUNTAIN_GREEN;
  case 0x0b: return MT_BRIDGE_RAILING;
  case 0x0c: return MT_BOWSERBRIDGE_CHAIN;
  case 0x0d: return MT_TREE_TALL_1;
  case 0x0e: return MT_TREE_SHORT;
  case 0x0f: return MT_TREE_TALL_2;
  case 0x10: return MT_PIPE_VERT_WARP_TL;
  case 0x11: return MT_PIPE_VERT_WARP_TR;
  case 0x12: return MT_PIPE_VERT_DECO_TL;
  case 0x13: return MT_PIPE_VERT_DECO_TR;
  case 0x14: return MT_PIPE_VERT_UNDER_L;
  case 0x15: return MT_PIPE_VERT_UNDER_R;
  case 0x16: return MT_TREELEDGE_L;
  case 0x17: return MT_TREELEDGE_M;
  case 0x18: return MT_TREELEDGE_R;
  case 0x19: return MT_PIPE_SIDEWAYS_TL;
  case 0x1a: return MT_PIPE_SIDEWAYS_MIDDLE_T;
  case 0x1b: return MT_PIPE_CONNECTED_T;
  case 0x1c: return MT_PIPE_SIDEWAYS_BL;
  case 0x1d: return MT_PIPE_SIDEWAYS_MIDDLE_B;
  case 0x1e: return MT_PIPE_CONNECTED_B;
  case 0x1f: return MT_CORAL;
  case 0x20: return MT_SPECIAL_BLOCKHIT;
  case 0x21: return MT_FLAGPOLE_T;
  case 0x22: return MT_FLAGPOLE_M;
  case 0x23: return MT_SPECIAL_VINE;
  case 0x40: return MT_ROPE_VERT;
  case 0x41: return MT_PULLEY_ROPE_HORZ;
  case 0x42: return MT_PULLEY_ROPE_TL;
  case 0x43: return MT_PULLEY_ROPE_TR;
  case 0x44: return MT_ROPE_NONE;
  case 0x45: return MT_CASTLE_TOP;
  case 0x46: return MT_CASTLE_WINDOW_L;
  case 0x47: return MT_CASTLE_BRICK;
  case 0x48: return MT_CASTLE_WINDOW_R;
  case 0x49: return MT_CASTLE_NOTCH;
  case 0x4a: return MT_CASTLE_DOOR_T;
  case 0x4b: return MT_CASTLE_DOOR_B;
  case 0x4c: return MT_TREELEDGE_TRUNK;
  case 0x4d: return MT_FENCE;
  case 0x4e: return MT_TREE_TRUNK;
  case 0x4f: return MT_BRICK_2;
  case 0x50: return MT_BRICK;
  case 0x51: return MT_BRICK_UNUSED;
  case 0x52: return MT_BRICK_2_POWERUP;
  case 0x53: return MT_BRICK_2_POISONSHROOM;
  case 0x54: return MT_BRICK_2_VINE;
  case 0x55: return MT_BRICK_2_STAR;
  case 0x56: return MT_BRICK_2_COINS;
  case 0x57: return MT_BRICK_2_1UP;
  case 0x58: return MT_BRICK_POWERUP;
  case 0x59: return MT_BRICK_POISONSHROOM;
  case 0x5a: return MT_BRICK_VINE;
  case 0x5b: return MT_BRICK_STAR;
  case 0x5c: return MT_BRICK_COINS;
  case 0x5d: return MT_BRICK_1UP;
  case 0x5e: return MT_HIDDEN_1COIN;
  case 0x5f: return MT_HIDDEN_1UP;
  case 0x60: return MT_HIDDEN_POISONSHROOM;
  case 0x61: return MT_HIDDEN_POWERUP;
  case 0x62: return MT_STAIR_BLOCK;
  case 0x63: return MT_CASTLE_INSIDE_WALL;
  case 0x64: return MT_BRIDGE_BLOCK;
  case 0x65: return MT_BULLETBILL_CANNON_T;
  case 0x66: return MT_BULLETBILL_CANNON_BODY;
  case 0x67: return MT_BULLETBILL_CANNON_B;
  case 0x68: return MT_JUMPSPRING_T;
  case 0x69: return MT_JUMPSPRING_B;
  case 0x6a: return MT_UNDERWATER_GROUND;
  case 0x6b: return MT_STONE;
  case 0x6c: return MT_unk18;
  case 0x6d: return MT_WATERPIPE_T;
  case 0x6e: return MT_WATERPIPE_B;
  case 0x6f: return MT_FLAGBALL;
  case 0x80: return MT_CLOUD_TL;
  case 0x81: return MT_CLOUD_TM;
  case 0x82: return MT_CLOUD_TR;
  case 0x83: return MT_CLOUD_BL;
  case 0x84: return MT_CLOUD_BM;
  case 0x85: return MT_CLOUD_BR;
  case 0x86: return MT_WATER_TOP;
  case 0x87: return MT_WATER_BLANK;
  case 0x88: return MT_CLOUD_BLOCK;
  case 0x89: return MT_BOWSERBRIDGE_BLOCK;
  case 0x8a: return MT_CLOUDLEDGE_L;
  case 0x8b: return MT_CLOUDLEDGE_M;
  case 0x8c: return MT_CLOUDLEDGE_R;
  case 0xc0: return MT_QUESTIONBLOCK_COIN;
  case 0xc1: return MT_QUESTIONBLOCK_POWERUP;
  case 0xc2: return MT_QUESTIONBLOCK_POISONSHROOM;
  case 0xc3: return MT_COIN;
  case 0xc4: return MT_COIN_UNDERWATER;
  case 0xc5: return MT_BLOCK_EMPTY;
  case 0xc6: return MT_AXE;

  default:
    if (val >= 0xc0) {
      return MT_INVALID_AFTER_0xC0;
    }
    return MT_INVALID;
  }
}

enum SMB_powerup SMB_powerup_deserialize(const u8 val) {
  return (enum SMB_powerup)val;
}

enum SMB_playerstate SMB_playerstate_deserialize(const u8 val) {
  return (enum SMB_playerstate)val;
}

enum SMB_sound_sq1 SMB_sound_sq1_deserialize(const u8 val) {
  return (enum SMB_sound_sq1)val;
}

enum SMB_sound_sq2 SMB_sound_sq2_deserialize(const u8 val) {
  return (enum SMB_sound_sq2)val;
}

enum SMB_musicevent SMB_musicevent_deserialize(const u8 val) {
  return (enum SMB_musicevent)val;
}

enum SMB_musicarea SMB_musicarea_deserialize(const u8 val) {
  return (enum SMB_musicarea)val;
}

enum SMB_starflagtask SMB_starflagtask_deserialize(const u8 val) {
  return (enum SMB_starflagtask)val;
}

enum SMB_opermode SMB_opermode_deserialize(const u8 val) {
  return (enum SMB_opermode)val;
}

enum SMB_vram_addrctrl SMB_vram_addrctrl_deserialize(const u8 val) {
  return (enum SMB_vram_addrctrl)val;
}

enum SMB_playerstatus SMB_playerstatus_deserialize(const u8 val) {
  return (enum SMB_playerstatus)val;
}

enum SMB_areatype SMB_areatype_deserialize(const u8 val) {
  return (enum SMB_areatype)val;
}

enum SMB_actor_kind SMB_actor_kind_deserialize_smb1(const u8 val) {
  switch (val) {
  case 0x00: return A_GREEN_KOOPA;
  case 0x01: return A_RED_KOOPA_GREENLIKE;
  case 0x02: return A_BUZZY_BEETLE;
  case 0x03: return A_RED_KOOPA;
  case 0x04: return A_GREEN_KOOPA_GLITCH;
  case 0x05: return A_HAMMER_BRO;
  case 0x06: return A_GOOMBA;
  case 0x07: return A_BLOOBER;
  case 0x08: return A_BULLET_BILL;
  case 0x09: return A_GREEN_PARATROOPA_INPLACE;
  case 0x0a: return A_CHEEPCHEEP_GRAY;
  case 0x0b: return A_CHEEPCHEEP_RED;
  case 0x0c: return A_PODOBOO;
  case 0x0d: return A_PIRANHA_PLANT;
  case 0x0e: return A_GREEN_PARATROOPA;
  case 0x0f: return A_RED_PARATROOPA;
  case 0x10: return A_GREEN_PARATROOPA_HORIZONTAL;
  case 0x11: return A_LAKITU;
  case 0x12: return A_SPINY;
  case 0x13: return A_UNK_0x13;
  case 0x14: return A_FLYING_CHEEPCHEEP;
  case 0x15: return A_BOWSER_FLAME;
  case 0x16: return A_FIREWORKS;
  case 0x17: return A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY;
  case 0x18: return A_STOP_FRENZY;
  case 0x19: return A_UNK_0x19;
  case 0x1a: return A_UNK_0x1A;
  case 0x1b: return A_FIREBAR_1;
  case 0x1c: return A_FIREBAR_2;
  case 0x1d: return A_FIREBAR_3;
  case 0x1e: return A_FIREBAR_4;
  case 0x1f: return A_FIREBAR_5;
  case 0x20: return A_FIREBAR_6;
  case 0x21: return A_FIREBAR_7;
  case 0x22: return A_FIREBAR_8;
  case 0x23: return A_UNK_0x23;
  case 0x24: return A_LARGEPLATFORM_BALANCE;
  case 0x25: return A_LARGEPLATFORM_Y_MOVING;
  case 0x26: return A_LARGEPLATFORM_LIFT1;
  case 0x27: return A_LARGEPLATFORM_LIFT2;
  case 0x28: return A_LARGEPLATFORM_X_MOVING;
  case 0x29: return A_LARGEPLATFORM_DROP;
  case 0x2a: return A_LARGEPLATFORM_RIGHT;
  case 0x2b: return A_SMALLPLATFORM_1;
  case 0x2c: return A_SMALLPLATFORM_2;
  case 0x2d: return A_BOWSER;
  case 0x2e: return A_POWERUP;
  case 0x2f: return A_VINE;
  case 0x30: return A_FLAGPOLE;
  case 0x31: return A_STARFLAG;
  case 0x32: return A_JUMPSPRING;
  case 0x33: return A_BULLET_BILL_CANNON;
  case 0x34: return A_WARPZONE;
  case 0x35: return A_RETAINER;
  case 0x36: return A_UNK_0x36;

  default: return A_INVALID;
  }
}

enum SMB_actor_kind SMB_actor_kind_deserialize_smb2j(const u8 val) {
  switch (val) {
  case 0x00: return A_GREEN_KOOPA;
  case 0x01: return A_RED_KOOPA_GREENLIKE;
  case 0x02: return A_BUZZY_BEETLE;
  case 0x03: return A_RED_KOOPA;
  case 0x04: return A_PIRANHA_PLANT_UPSIDEDOWN;
  case 0x05: return A_HAMMER_BRO;
  case 0x06: return A_GOOMBA;
  case 0x07: return A_BLOOBER;
  case 0x08: return A_BULLET_BILL;
  case 0x09: return A_GREEN_PARATROOPA_INPLACE;
  case 0x0a: return A_CHEEPCHEEP_GRAY;
  case 0x0b: return A_CHEEPCHEEP_RED;
  case 0x0c: return A_PODOBOO;
  case 0x0d: return A_PIRANHA_PLANT;
  case 0x0e: return A_GREEN_PARATROOPA;
  case 0x0f: return A_RED_PARATROOPA;
  case 0x10: return A_GREEN_PARATROOPA_HORIZONTAL;
  case 0x11: return A_LAKITU;
  case 0x12: return A_SPINY;
  case 0x13: return A_UNK_0x13;
  case 0x14: return A_FLYING_CHEEPCHEEP;
  case 0x15: return A_BOWSER_FLAME;
  case 0x16: return A_FIREWORKS;
  case 0x17: return A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY;
  case 0x18: return A_STOP_FRENZY;
  case 0x19: return A_UNK_0x19;
  case 0x1a: return A_UNK_0x1A;
  case 0x1b: return A_FIREBAR_1;
  case 0x1c: return A_FIREBAR_2;
  case 0x1d: return A_FIREBAR_3;
  case 0x1e: return A_FIREBAR_4;
  case 0x1f: return A_FIREBAR_5;
  case 0x20: return A_FIREBAR_6;
  case 0x21: return A_FIREBAR_7;
  case 0x22: return A_FIREBAR_8;
  case 0x23: return A_UNK_0x23;
  case 0x24: return A_LARGEPLATFORM_BALANCE;
  case 0x25: return A_LARGEPLATFORM_Y_MOVING;
  case 0x26: return A_LARGEPLATFORM_LIFT1;
  case 0x27: return A_LARGEPLATFORM_LIFT2;
  case 0x28: return A_LARGEPLATFORM_X_MOVING;
  case 0x29: return A_LARGEPLATFORM_DROP;
  case 0x2a: return A_LARGEPLATFORM_RIGHT;
  case 0x2b: return A_SMALLPLATFORM_1;
  case 0x2c: return A_SMALLPLATFORM_2;
  case 0x2d: return A_BOWSER;
  case 0x2e: return A_POWERUP;
  case 0x2f: return A_VINE;
  case 0x30: return A_FLAGPOLE;
  case 0x31: return A_STARFLAG;
  case 0x32: return A_JUMPSPRING;
  case 0x33: return A_BULLET_BILL_CANNON;
  case 0x34: return A_WARPZONE;
  case 0x35: return A_RETAINER;
  case 0x36: return A_UNK_0x36;

  default: return A_INVALID;
  }
}

u8 SMB_actor_kind_serialize_smb1(const enum SMB_actor_kind val) {
  switch (val) {
  case A_GREEN_KOOPA:                      return 0x00;
  case A_RED_KOOPA_GREENLIKE:              return 0x01;
  case A_BUZZY_BEETLE:                     return 0x02;
  case A_RED_KOOPA:                        return 0x03;
  case A_GREEN_KOOPA_GLITCH:               return 0x04;
  case A_HAMMER_BRO:                       return 0x05;
  case A_GOOMBA:                           return 0x06;
  case A_BLOOBER:                          return 0x07;
  case A_BULLET_BILL:                      return 0x08;
  case A_GREEN_PARATROOPA_INPLACE:         return 0x09;
  case A_CHEEPCHEEP_GRAY:                  return 0x0a;
  case A_CHEEPCHEEP_RED:                   return 0x0b;
  case A_PODOBOO:                          return 0x0c;
  case A_PIRANHA_PLANT:                    return 0x0d;
  case A_GREEN_PARATROOPA:                 return 0x0e;
  case A_RED_PARATROOPA:                   return 0x0f;
  case A_GREEN_PARATROOPA_HORIZONTAL:      return 0x10;
  case A_LAKITU:                           return 0x11;
  case A_SPINY:                            return 0x12;
  case A_UNK_0x13:                         return 0x13;
  case A_FLYING_CHEEPCHEEP:                return 0x14;
  case A_BOWSER_FLAME:                     return 0x15;
  case A_FIREWORKS:                        return 0x16;
  case A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY: return 0x17;
  case A_STOP_FRENZY:                      return 0x18;
  case A_UNK_0x19:                         return 0x19;
  case A_UNK_0x1A:                         return 0x1a;
  case A_FIREBAR_1:                        return 0x1b;
  case A_FIREBAR_2:                        return 0x1c;
  case A_FIREBAR_3:                        return 0x1d;
  case A_FIREBAR_4:                        return 0x1e;
  case A_FIREBAR_5:                        return 0x1f;
  case A_FIREBAR_6:                        return 0x20;
  case A_FIREBAR_7:                        return 0x21;
  case A_FIREBAR_8:                        return 0x22;
  case A_UNK_0x23:                         return 0x23;
  case A_LARGEPLATFORM_BALANCE:            return 0x24;
  case A_LARGEPLATFORM_Y_MOVING:           return 0x25;
  case A_LARGEPLATFORM_LIFT1:              return 0x26;
  case A_LARGEPLATFORM_LIFT2:              return 0x27;
  case A_LARGEPLATFORM_X_MOVING:           return 0x28;
  case A_LARGEPLATFORM_DROP:               return 0x29;
  case A_LARGEPLATFORM_RIGHT:              return 0x2a;
  case A_SMALLPLATFORM_1:                  return 0x2b;
  case A_SMALLPLATFORM_2:                  return 0x2c;
  case A_BOWSER:                           return 0x2d;
  case A_POWERUP:                          return 0x2e;
  case A_VINE:                             return 0x2f;
  case A_FLAGPOLE:                         return 0x30;
  case A_STARFLAG:                         return 0x31;
  case A_JUMPSPRING:                       return 0x32;
  case A_BULLET_BILL_CANNON:               return 0x33;
  case A_WARPZONE:                         return 0x34;
  case A_RETAINER:                         return 0x35;
  case A_UNK_0x36:                         return 0x36;

  case A_PIRANHA_PLANT_UPSIDEDOWN: return 0xff;   // Not in SMB1
  case A_INVALID: return 0xff;
  }
}

u8 SMB_actor_kind_serialize_smb2j(const enum SMB_actor_kind val) {
  switch (val) {
  case A_GREEN_KOOPA:                      return 0x00;
  case A_RED_KOOPA_GREENLIKE:              return 0x01;
  case A_BUZZY_BEETLE:                     return 0x02;
  case A_RED_KOOPA:                        return 0x03;
  case A_PIRANHA_PLANT_UPSIDEDOWN:         return 0x04;
  case A_HAMMER_BRO:                       return 0x05;
  case A_GOOMBA:                           return 0x06;
  case A_BLOOBER:                          return 0x07;
  case A_BULLET_BILL:                      return 0x08;
  case A_GREEN_PARATROOPA_INPLACE:         return 0x09;
  case A_CHEEPCHEEP_GRAY:                  return 0x0a;
  case A_CHEEPCHEEP_RED:                   return 0x0b;
  case A_PODOBOO:                          return 0x0c;
  case A_PIRANHA_PLANT:                    return 0x0d;
  case A_GREEN_PARATROOPA:                 return 0x0e;
  case A_RED_PARATROOPA:                   return 0x0f;
  case A_GREEN_PARATROOPA_HORIZONTAL:      return 0x10;
  case A_LAKITU:                           return 0x11;
  case A_SPINY:                            return 0x12;
  case A_UNK_0x13:                         return 0x13;
  case A_FLYING_CHEEPCHEEP:                return 0x14;
  case A_BOWSER_FLAME:                     return 0x15;
  case A_FIREWORKS:                        return 0x16;
  case A_BULLET_BILL_OR_CHEEPCHEEP_FRENZY: return 0x17;
  case A_STOP_FRENZY:                      return 0x18;
  case A_UNK_0x19:                         return 0x19;
  case A_UNK_0x1A:                         return 0x1a;
  case A_FIREBAR_1:                        return 0x1b;
  case A_FIREBAR_2:                        return 0x1c;
  case A_FIREBAR_3:                        return 0x1d;
  case A_FIREBAR_4:                        return 0x1e;
  case A_FIREBAR_5:                        return 0x1f;
  case A_FIREBAR_6:                        return 0x20;
  case A_FIREBAR_7:                        return 0x21;
  case A_FIREBAR_8:                        return 0x22;
  case A_UNK_0x23:                         return 0x23;
  case A_LARGEPLATFORM_BALANCE:            return 0x24;
  case A_LARGEPLATFORM_Y_MOVING:           return 0x25;
  case A_LARGEPLATFORM_LIFT1:              return 0x26;
  case A_LARGEPLATFORM_LIFT2:              return 0x27;
  case A_LARGEPLATFORM_X_MOVING:           return 0x28;
  case A_LARGEPLATFORM_DROP:               return 0x29;
  case A_LARGEPLATFORM_RIGHT:              return 0x2a;
  case A_SMALLPLATFORM_1:                  return 0x2b;
  case A_SMALLPLATFORM_2:                  return 0x2c;
  case A_BOWSER:                           return 0x2d;
  case A_POWERUP:                          return 0x2e;
  case A_VINE:                             return 0x2f;
  case A_FLAGPOLE:                         return 0x30;
  case A_STARFLAG:                         return 0x31;
  case A_JUMPSPRING:                       return 0x32;
  case A_BULLET_BILL_CANNON:               return 0x33;
  case A_WARPZONE:                         return 0x34;
  case A_RETAINER:                         return 0x35;
  case A_UNK_0x36:                         return 0x36;

  case A_GREEN_KOOPA_GLITCH: return 0xff;   // Not in SMB2J
  case A_INVALID: return 0xff;
  }
}


enum SMB_block_state SMB_block_state_deserialize(const u8 val) {
  return (enum SMB_block_state)val;
}

enum SMB_gameroutine SMB_gameroutine_deserialize(const u8 val) {
  return (enum SMB_gameroutine)val;
}

enum SMB_sound_noise SMB_sound_noise_deserialize(const u8 val) {
  return (enum SMB_sound_noise)val;
}

