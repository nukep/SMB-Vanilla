// Utilities to serialize/deserialize from this port's memory layout to the NES memory layout

#include "api.h"
#include "vars.h"

#include <string.h>

bool SMB_deserialize_vars_from_nes(struct SMB_vars *vars, u8 *buf, usize len, int which_game) {
  if (len < 0x800) {
    return false;
  }

  memset(vars, 0, sizeof(*vars));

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

  BBOX_D(vars->Player_BoundingBox, 0x04ac);

  for (int i = 0; i < 6; i++) {
    BBOX_D(vars->Enemy_BoundingBox[i], 0x4b0 + i*4);
  }
  for (int i = 0; i < 2; i++) {
    BBOX_D(vars->Fireball_BoundingBox[i], 0x4b0 + 6*4 + i*4);
  }
  for (int i = 0; i < 9; i++) {
    BBOX_D(vars->Misc_BoundingBox[i], 0x4b0 + 6*4 + 2*4 + i*4);
  }

  return true;
}

