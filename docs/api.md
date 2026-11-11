
## Data types

###  `struct SMB_state`

Encapsulates the state of the game.

### `struct SMB_consts`

Contains references to data from the ROM, such as lookups, levels, music. Does not own the data.

### `struct SMB_romdata`

A handle to a ROM file. Data is lazy-loaded. Is aware of which game variant it is (SMB1, SMB2J, SMB1 FDS, etc)

## Minimal example

```c
#include "smbcore/api.h"

struct SMB_romdata *romdata;
struct SMB_consts *consts;
struct SMB_state_options opts;
struct SMB_state *state;

// Note: In-place _init/_fini variants exist as an alterative to _create/_destroy,
//   if you'd rather let the caller allocate memory

romdata = SMB_romdata_create_from_file("smb.nes");

if (!romdata) {
  printf("Error opening ROM: %s\n", SMB_error_string());
  return;
}

// Load portions of ROM, up to 256 bytes per lookup. Simulates out-of-bounds lookups.
// Managed by romdata
consts = SMB_romdata_get_consts(romdata);

// Alternative: Load smaller portions of the ROM. Only loads intended bounds.
// consts = SMB_romdata_get_consts_slim(romdata);

state = SMB_state_create();

if (!state) {
  printf("Error creating SMB_state: %s\n", SMB_error_string());
  SMB_romdata_destroy(romdata);
  return;
}

opts = SMB_state_get_opts(state);

opts.which_game = SMB_romdata_which_game(romdata);
opts.consts = consts;

// Run the game for 1000 frames
for (int i = 0; i < 1000; i++) {
  SMB_state_set_buttons(SMB_BUTTON_UP | SMB_BUTTON_A);
  SMB_state_tick(state);
}

struct SMB_vars *vars;
vars = SMB_get_vars(state);

printf("Player location: %d x %d\n", vars->Player.x, vars->Player.y);

SMB_state_destroy(state);

SMB_romdata_destroy(romdata);

```

