// Utilities to serialize/deserialize from this port's memory layout to the NES memory layout

#include "api.h"
#include "deserialize.h"
#include "vars.h"

#include <string.h>

bool SMB_deserialize_vars_from_nes(struct SMB_vars *vars, const u8 *buf, usize len, enum SMB_gamekind which_game) {
  if (len < 0x800) {
    return false;
  }

  memset(vars, 0, sizeof(*vars));

#define DESERIALIZE(type, v) type##_deserialize(v)
#define DESERIALIZE2(type, v) (which_game == GAME_SMB1 ? type##_deserialize_smb1(v) : type##_deserialize_smb2j(v))

#define         V_u8(addr, name) vars->name = buf[addr];
#define         V_i8(addr, name) vars->name = (i8)buf[addr];
#define       V_bool(addr, name) vars->name = (buf[addr] != 0);
#define        V_u16(addr_hi, addr_lo, name) vars->name = (buf[addr_hi] << 8) | (buf[addr_lo]);
#define        V_i16(addr_hi, addr_lo, name) vars->name = (i16)((buf[addr_hi] << 8) | (buf[addr_lo]));
#define   V_u8_array(addr, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = buf[addr + i]; }
#define   V_i8_array(addr, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = (i8)buf[addr + i]; }
#define   V_u16_array(addr_hi, addr_lo, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = (buf[addr_hi + i] << 8) | (buf[addr_lo + i]); }
#define   V_i16_array(addr_hi, addr_lo, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = (i16)((buf[addr_hi + i] << 8) | (buf[addr_lo + i])); }
#define V_bool_array(addr, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = (buf[addr + i] != 0); }
#define         V_u8_enum(addr, name, type) vars->name = type##_deserialize(buf[addr]);
#define   V_u8_enum_array(addr, len, name, type) for (int i = 0; i < (len); i++) { vars->name[i] = type##_deserialize(buf[addr + i]); }
#define         V_u8_enum2(addr, name, type) vars->name = DESERIALIZE2(type, buf[addr]);
#define   V_u8_enum2_array(addr, len, name, type) for (int i = 0; i < (len); i++) { vars->name[i] = DESERIALIZE2(type, buf[addr + i]); }

  // struct of arrays (SoA) fields

#define   V_soa_u8(addr, name) item->name = buf[(addr) + s_i];
#define   V_soa_i8(addr, name) item->name = (i8)buf[(addr) + s_i];
#define V_soa_bool(addr, name) item->name = (buf[(addr) + s_i] != 0);
#define  V_soa_u16(addr_hi, addr_lo, name) item->name = (buf[(addr_hi) + s_i] << 8) | (buf[(addr_lo) + s_i]);
#define  V_soa_i16(addr_hi, addr_lo, name) item->name = (i16)((buf[(addr_hi) + s_i] << 8) | (buf[(addr_lo) + s_i]));
#define   V_soa_u8_enum(addr, name, type) item->name = type##_deserialize(buf[(addr) + s_i]);
#define   V_soa_u8_enum2(addr, name, type) item->name = DESERIALIZE2(type, buf[(addr) + s_i]);

#define V_struct_begin(len, name, typ) \
  for (int s_i = 0; s_i < (len); s_i++) { \
    typ *item = &vars->name[s_i]; \

#define V_struct_end }

  if (which_game == GAME_SMB1) {
#define SMB1_LAYOUT
#include "ram_6502_serialization.inc"
#undef SMB1_LAYOUT
  } else if (which_game == GAME_SMB2J) {
#define SMB2J_LAYOUT
#include "ram_6502_serialization.inc"
#undef SMB2J_LAYOUT
  }

#undef V_u8
#undef V_i8
#undef V_bool
#undef V_u16
#undef V_i16
#undef V_u8_array
#undef V_i8_array
#undef V_u16_array
#undef V_i16_array
#undef V_bool_array

  // Specialized deserialization

#define BBOX_D(dst, addr) \
  dst.tl_x = buf[(addr)]; \
  dst.tl_y = buf[(addr) + 1]; \
  dst.br_x = buf[(addr) + 2]; \
  dst.br_y = buf[(addr) + 3]; \

  BBOX_D(vars->Player.bbox, 0x04ac);

  for (int i = 0; i < 6; i++) {
    BBOX_D(vars->Actors[i].bbox, 0x4b0 + i*4);
  }
  for (int i = 0; i < 2; i++) {
    BBOX_D(vars->Fireballs[i].bbox, 0x4b0 + 6*4 + i*4);
  }
  for (int i = 0; i < 9; i++) {
    BBOX_D(vars->Miscs[i].bbox, 0x4b0 + 6*4 + 2*4 + i*4);
  }

  const u8 player_sprattr = buf[0x3C4];
  vars->Player.sprite_draw_behind = (player_sprattr & 0x20) != 0;
  vars->Player.sprite_palette = player_sprattr & 3;

  for (int i = 0; i < 6; i++) {
    const u8 sprattr = buf[0x3C5+i];
    vars->Actors[i].sprite_powerup_draw_behind = (sprattr & 0x20) != 0;
  }

  return true;
}

