#include "deserialize.h"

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

enum SMB_actor_id SMB_actor_id_deserialize(const u8 val) {
  return (enum SMB_actor_id)val;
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

