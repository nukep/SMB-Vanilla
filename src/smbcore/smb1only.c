#include "ctx.h"
#include "vars.h"
#include "util.h"


// SMB:8000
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
  OperMode = OM_UNK_0;
  apu_dmc_raw(0);
  WarmBootValidation = 0xa5;
  PseudoRandomBitReg[0] = 0xa5;
  apu_snd_chn(0xf);
  ppu_screen_off();
  MoveAllSpritesOffscreen();
  InitializeNameTables();
  DisableScreenFlag = true;

  // There was an infinite do-nothing loop here for the NES.
  // At this point, the NMI would interrupt the loop each frame.
  // But as for the port, we just call the NMI ourselves.
}

static const u8 * vram_buffer(u8 addr_ctrl, u16 *length) {
  // The VRAM buffers are tightly coupled with the code, so those are hard-coded in here.

  switch (addr_ctrl) {
  case ADDRCTRL_VRAM_BUFFER1:
    *length = 0x10000 - 0x301;
    return &VRAM_Buffer1[0];

  case ADDRCTRL_TITLESCREENGFXDATA:
    // This addr_ctrl is only ever used for the title screen, and it's exactly this length
    // It's not different unless the ROM is modded
    *length = 0x13A;
    return &CHRROM(0x1EC0);

  case ADDRCTRL_VRAM_BUFFER2:
  case ADDRCTRL_VRAM_BUFFER2_unused:
    *length = 0x10000 - 0x341;
    return &VRAM_Buffer2[0];

  default:
    {
      // Get the other ones from ROM

      const u8 hi = VRAM_AddrTable_High[addr_ctrl];
      const u8 lo = VRAM_AddrTable_Low[addr_ctrl];
      const u16 addr = (hi << 8) | lo;

      // TODO - get actual length of the arrays
      *length = 0x10000 - addr;

      return rom_ptr(addr);
    }
  }
}

// SMB:8082
// Signature: [] -> []
void NMI(void) {
  const bool turn_screen_on = !DisableScreenFlag;

  ppu_screen_off();

  u16 vram_length = 0;
  const u8 *buf = vram_buffer(VRAM_Buffer_AddrCtrl, &vram_length);
  update_screen(buf, vram_length);
  
  if (VRAM_Buffer_AddrCtrl != ADDRCTRL_VRAM_BUFFER2) {
    VRAM_Buffer1_Offset = 0;
    VRAM_Buffer1[0] = 0;
  } else {
    VRAM_Buffer2_Offset = 0;
    VRAM_Buffer2[0] = 0;
  }

  VRAM_Buffer_AddrCtrl = ADDRCTRL_VRAM_BUFFER1;

  if (turn_screen_on) {
    ppu_screen_on();
  } else {
    ppu_screen_off();
  }

  SoundEngine();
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

  if ((GamePauseStatus & 1) == 0) {
    OperModeExecutionTree();
  }

  // NES note: the original would enable NMI again (our port ignores this)
}


// Switch between Mario and Luigi.
// Save and restore their states.
//
// SMB:9282
// Signature: [] -> [C]
bool TransposePlayers() {
  // If there are two players, and the other one isn't out of lives
  if ((NumberOfPlayers != 0) && (OffScr_NumberofLives < 0x80)) {
    CurrentPlayer ^= 1;
    // We unrolled a loop here
    SWAP(NumberofLives, OffScr_NumberofLives);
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


// SMB:83f6
// Signature: [] -> []
void PrintVictoryMessages(void) {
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

    expect(OperMode_Task == OMT_2_UNK_3);
    OperMode_Task = OMT_2_UNK_4;
  }
}

static void write_topstatusbarline(void) {
  // Specialized from WriteGameText

  // TopStatusBarLine
  //   0x2043, 0x05
  //     0x16, 0x0a, 0x1b, 0x12, 0x18
  //   0x2052, 0x0b
  //     0x20, 0x18, 0x1b, 0x15, 0x0d
  //     0x24, 0x24, 0x1d, 0x12, 0x16, 0x0e
  //   0x2068, 0x05
  //     0x00, 0x24, 0x24, 0x2e, 0x29
  //   0x23c0, 0x7f, 0xaa
  //   0x23c2, 0x01, 0xea

  expect(VRAM_Buffer1_Offset == 0);

  const bool set_name_to_luigi = NumberOfPlayers != 0 && (CurrentPlayer & 1) != 0;

  if (!set_name_to_luigi) {
    draw_text(3, 2, "MARIO");
  } else {
    draw_text(3, 2, "LUIGI");
  }

  draw_text(18, 2, "WORLD  TIME");

  VRAM1_DRAW(PPU_ADDR_NT0_XY(8, 3),
             BGTILE_0, BGTILE_BLANK_0, BGTILE_BLANK_0,
             BGTILE_STATUS_COIN, BGTILE_MULTIPLY);

  VRAM1_DRAW_RLE(PPU_ADDR_NT0_XY_ATTR(0, 0), 0x3f, PPU_NT_ATTR(2, 2, 2, 2));

  VRAM1_DRAW(PPU_ADDR_NT0_XY_ATTR(8, 0),
             PPU_NT_ATTR(2, 2, 2, 3));

  VRAM_Buffer1_Offset = 0;
}

static void write_worldlivesdisplay(void) {
  // Specialized from WriteGameText

  // WorldLivesDisplay:
  //   0x21cd, 0x07,
  //     0x24, 0x24, 0x29, 0x24, 0x24, 0x24, 0x24
  //   0x214b, 0x09,
  //     0x20, 0x18, 0x1b, 0x15, 0x0d, 0x24, 0x24, 0x28, 0x24
  //   0x220c, 0x47, 0x24,
  //   0x23dc, 0x01, 0xba

  expect(VRAM_Buffer1_Offset == 0);

  const u8 lives = NumberofLives + 1;

  enum SMB_tilebg lives_tens_tile;
  enum SMB_tilebg lives_ones_tile;

  if (lives < 10) {
    // Draw the number of lives if under 10
    lives_tens_tile = BGTILE_BLANK_0;
    lives_ones_tile = number_to_tile(lives);
  } else {
    // Draw crown tile, then the number of lives
    lives_tens_tile = BGTILE_CROWN;
    lives_ones_tile = number_to_tile(lives - 10);
  }

  const u8 world = WorldNumber + 1;
  const u8 level = LevelNumber + 1;
  const enum SMB_tilebg world_tile = number_to_tile(world);
  const enum SMB_tilebg level_tile = number_to_tile(level);

  // x ##
  VRAM1_DRAW(PPU_ADDR_NT0_XY(13, 14),
             BGTILE_BLANK_0, BGTILE_BLANK_0, BGTILE_MULTIPLY, BGTILE_BLANK_0,
             lives_tens_tile, lives_ones_tile,
             BGTILE_BLANK_0);

  // WORLD #-#
  VRAM1_DRAW(PPU_ADDR_NT0_XY(11, 10),
             BGTILE_W, BGTILE_O, BGTILE_R, BGTILE_L, BGTILE_D,
             BGTILE_BLANK_0,
             world_tile, BGTILE_DASH, level_tile);

  VRAM1_DRAW_RLE(PPU_ADDR_NT0_XY(12, 16), 7, BGTILE_BLANK_0);

  VRAM1_DRAW(PPU_ADDR_NT0_XY_ATTR(16,12),
             PPU_NT_ATTR(2, 2,
                         3, 2));

  VRAM_Buffer1_Offset = 0;
}

static inline void write_timeup(void) {
  // Specialized from WriteGameText

  expect(VRAM_Buffer1_Offset == 0);

  if (NumberOfPlayers != 0) {
    // Print player name

    bool luigi = (CurrentPlayer & 1) != 0;

    if (OperMode != OM_UNK_3) {
      luigi = !luigi;
    }

    if (!luigi) {
      draw_text(13, 14, "MARIO");
    } else {
      draw_text(13, 14, "LUIGI");
    }
  }

  draw_text(12, 16, "TIME UP");

  VRAM_Buffer1_Offset = 0;
}

static inline void write_gameover(void) {
  // Specialized from WriteGameText

  expect(VRAM_Buffer1_Offset == 0);

  if (NumberOfPlayers != 0) {
    // Print player name

    bool luigi = (CurrentPlayer & 1) != 0;

    if (!luigi) {
      draw_text(13, 14, "MARIO");
    } else {
      draw_text(13, 14, "LUIGI");
    }
  }

  draw_text(11, 16, "GAME OVER");

  VRAM_Buffer1_Offset = 0;
}

static inline void write_welcometowarpzone(const u8 offset) {
  // Specialized from WriteGameText, WarpZoneWelcome

  VRAM_Buffer1_Offset = 0;

  draw_text(32 + 4, 12, "WELCOME TO WARP ZONE!");

  // Draw the warp zone numbers

  draw_bgtile(32 + 5 + 0,  17, number_to_tile(WarpZoneNumbers[offset * 4 + 0]));
  draw_bgtile(32 + 5 + 8,  17, number_to_tile(WarpZoneNumbers[offset * 4 + 1]));
  draw_bgtile(32 + 5 + 16, 17, number_to_tile(WarpZoneNumbers[offset * 4 + 2]));

  // Draw the attribute data

  VRAM1_DRAW_RLE(PPU_ADDR_NT1_XY_ATTR(4, 12), 6,
                 PPU_NT_ATTR(2, 2, 2, 2));

  VRAM1_DRAW_RLE(PPU_ADDR_NT1_XY_ATTR(4, 16), 5,
                 PPU_NT_ATTR(2, 2, 2, 2));
}

// SMB:8808
// Signature: [A] -> []
void WriteGameText(const u8 param_1) {
  if (param_1 == 0) {
    write_topstatusbarline();
    return;
  }
  if (param_1 == 1) {
    write_worldlivesdisplay();
    return;
  }
  if (param_1 == 2) {
    write_timeup();
    return;
  }
  if (param_1 == 3) {
    write_gameover();
    return;
  }

  write_welcometowarpzone(param_1 - 4);
}


// SMB:e01b
// Signature: [A, X] -> []
void ChkToStunEnemies(const u8 actor_id, struct SMB_actor *actor) {
  // Turn these enemies into koopas
  switch (actor_id) {
  case A_GREEN_PARATROOPA_INPLACE:
  case A_RED_PARATROOPA:
  case A_PIRANHA_PLANT:
    actor->id = A_RED_KOOPA_GREENLIKE;
    break;

  case A_GREEN_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
    actor->id = A_GREEN_KOOPA;
    break;
  }

  // Inlined: SetStun

  actor_state_set_stun(actor);

  SetStun2(actor);
}
