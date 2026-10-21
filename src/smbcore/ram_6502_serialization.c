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
#define   V_u8_array(addr, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = buf[addr + i]; }
#define   V_i8_array(addr, len, name) for (int i = 0; i < (len); i++) { vars->name[i] = (i8)buf[addr + i]; }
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
#undef V_u8_array
#undef V_i8_array
#undef V_bool_array

  return true;
}

