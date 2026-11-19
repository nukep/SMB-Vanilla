#include "consts2.h"
#include "ctx.h"
#include "vars.h"
#include "util.h"
#include "vars_redefs.h"


static void initialize_leaves_positions(void) {
  // In the original SMB2J, these lookups were mutable!

  static const u8 x[12] = {
    0x30, 0x30, 0x30, 0x60, 0x60, 0xa0,
    0xa0, 0xa0, 0xd0, 0xd0, 0xd0, 0x60,
  };
  static const u8 y[12] = {
    0x30, 0x70, 0xb8, 0x50, 0x98, 0x30,
    0x70, 0xb8, 0x50, 0x98, 0x30, 0x70,
  };

  for (int i = 0; i < 12; i++) {
    LeavesXPos[i] = x[i];
    LeavesYPos[i] = y[i];
  }
}

// SM2MAIN:c0f4
void LoadFiles(const u8 file_list_number) {
  // Original signature: [] -> [A, Y, Z]
  // Changed to take a file list number parameter, and to always succeed

  // The FDS version calls FDS BIOS subroutines to read the files from disk, but in the port, we're just gonna load from a buffer.
  // The BIOS call is responsible for a lot of lag frames on the original hardware! Fortunately we don't deal with those here.

  switch (FileListNumber) {
  case 0: // Worlds 1-4: SM2CHAR1, SM2MAIN, SM2SAVE
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_CHAR1)) { return; }
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_MAIN)) { return; }

    Sm2Data3Loaded = false;

    // TODO - check for other values
    Left_Right_Buttons = 0xFF;        // RAM 0x0c

    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_SAVE)) { return; }

    break;
  case 1: // Worlds 5-8: SM2DATA2
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_DATA2)) { return; }

    // SM2DATA3 should not be loaded
    expect(!Sm2Data3Loaded);

    // TODO - check for other values
    Left_Right_Buttons = 0xFF;        // RAM 0x0c

    initialize_leaves_positions();

    break;
  case 2: // Ending, w9: SM2CHAR2, SM2DATA3, SM2SAVE
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_CHAR2)) { return; }
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_DATA3)) { return; }
    if (!smb2j_load_file(SMB_STATE, SMB2J_FILE_SAVE)) { return; }
    Sm2Data3Loaded = true;

    // The FDS BIOS call overwrites some zero-page variables that are used during the ending.
    // This is a supremely gross hack.
    // Omitting this hack doesn't break the game, but it'd cause different conditionals to occur regarding Mario's sprites and fail RAM regression tests.

    // This isn't an issue for the other file loads, because when the worlds are loaded,
    // the memory is unused and is cleared on the next frame with InitializeMemory.

    // These are values when FileListNumber = 2.
    // These values appear to be the same across different runs.

    FrameCounter = 0;                 // RAM 0x09
    A_B_Buttons = 0xA0;               // RAM 0x0a
    Up_Down_Buttons = 0xD2;           // RAM 0x0b
    Left_Right_Buttons = 0xFF;        // RAM 0x0c
    PreviousA_B_Buttons = 0xFF;       // RAM 0x0d
    GameEngineSubroutine = GR_UNK_3;  // RAM 0x0e

    // These values seem to change by having their bits sets and cleared.
    // Surrounding variables are unchanged.
    // I'm unsure if the logic below is exhaustively true, but I tried it with a bunch of prior values (00, 55, 77, 99, AA, FF), and they all follow the pattern

    MusicOffset_Triangle |= 0x80;     // RAM 0xf9

    PauseSoundQueue &= 0x08;          // RAM 0xfa
    PauseSoundQueue |= 0x27;

    Square2SoundQueue &= 0xE7;        // RAM 0xfe
    break;
  case 3: // Worlds A-D: SM2DATA4
    smb2j_load_file(SMB_STATE, SMB2J_FILE_DATA4);

    // SM2DATA3 should not be loaded
    expect(!Sm2Data3Loaded);

    // TODO - check for other values
    Left_Right_Buttons = 0xFF;        // RAM 0x0c

    initialize_leaves_positions();

    break;
  default:
    break;
  }
}

// SM2MAIN:6000
// Signature: [] -> []
void Reset(void) {
  // On a hard reset, the World number is a value such as 0xFF
  // assuming a hard reset:
  WorldNumber = 0xFF;

  u8 const last_worldnumber = WorldNumber;

  bool warmboot = WarmBootValidation == 0xa5;

  for (int i = 0; i < 6; i++) {
    if (ScoreDigits_Top[i] > 9) {
      warmboot = false;
      break;
    }
  }

  InitializeMemory_boot(warmboot);
  apu_dmc_raw(0);
  WorldNumber = last_worldnumber;
  WarmBootValidation = 0xa5;
  PseudoRandomBitReg[0] = 0xa5;
  apu_snd_chn(0xf);
  ppu_screen_off();
  DiskIOTask = 0;
  MoveAllSpritesOffscreen();
  InitializeNameTables();
  DisableScreenFlag = true;

  FDSBIOS_IRQFlag = 0xc0;

  // There was an infinite do-nothing loop here for the FDS.
  // At this point, the NMI would interrupt the loop each frame.
  // But as for the port, we just call the NMI ourselves.
}

static const u8 * vram_buffer(u8 addr_ctrl, u16 *length) {
  // The VRAM buffers are tightly coupled with the code, so those are hard-coded in here.

  // Unlike SMB1, SMB2J's address table is 16-bit words, not segmented in hi and lo portions
  // Also unlike SMB1, index 5 (the title screen) is from the ROM.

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

  // NES note: This doesn't exist here in SMB2J.
  // This replaces the much more involved and complicated IRQ handler.
  if (IRQUpdateFlag != 0) {
    ppuscroll_xy(NameTableSelect * 256 + HorizontalScroll, VerticalScroll);
  } else {
    ppuscroll_xy(0, 0);
  }

  if ((GamePauseStatus & 1) == 0) {
    if (IRQUpdateFlag != 0) {
      MoveSpritesOffscreen();
      SpriteShuffler();
    }
    if (WorldNumber > 8) {
      TerminateGame();
    }
    OperModeExecutionTree();
  }

  // NES note: the original would enable NMI again (our port ignores this)
}


// SM2MAIN:n/a
// Signature: [A] -> []
void jumptable_VictoryModeSubroutines_forW8(const u8 param_1) {
  if (param_1 == OMT_VICTORY_BRIDGECOLLAPSE) {
    BridgeCollapse();
    return;
  }
  if (param_1 == OMT_VICTORY_SETUP) {
    SetupVictoryMode();
    return;
  }
  if (param_1 == OMT_VICTORY_PLAYERWALK) {
    PlayerVictoryWalk();
    if (OperMode_Task == OMT_VICTORY_MESSAGES) {
      OperMode_Task = OMT_VICTORY_SMB2J_INIT;
    }
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_INIT) {
    // Inlined: StartVMDelay
    WorldEndTimer = 0x10;
    expect(OperMode == OM_VICTORY);
    set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_ATDOOR);
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_ATDOOR) {
    // Inlined: ContinueVMDelay
    if (WorldEndTimer == 0) {
      expect(OperMode == OM_VICTORY);
      set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_LOAD);
    }
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_LOAD) {
    VictoryModeDiskRoutines();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_SR) {
    ScreenSubsForFinalRoom();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_MESSAGES) {
    PrintVictoryMsgsForWorld8();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_POINTS) {
    EndCastleAward();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_1UPS) {
    AwardExtraLives();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_FADETOBLUE) {
    FadeToBlue();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_ERASELIVES) {
    EraseLivesLines();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_TOADS) {
    RunMushroomRetainers();
    return;
  }
  if (param_1 == OMT_VICTORY_SMB2J_END) {
    EndingDiskRoutines();
    return;
  }
  jmpengine_overflow(param_1);
}


// SM2MAIN:636d
// Signature: [] -> []
void PrintVictoryMessages(void) {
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
    expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_MESSAGES);
    set_opermodetask(OM_VICTORY, OMT_VICTORY_POINTS);
  }
}


// SM2MAIN:63af
// Signature: [] -> []
void EndCastleAward(void) {
  if (WorldEndTimer < 6) {
    AwardTimerCastle();
    if ((u8)(GameTimerDisplay[0] | GameTimerDisplay[1] | GameTimerDisplay[2]) == 0) {
      SelectTimer = 0x30;
      WorldEndTimer = 6;
      expect(OperMode == OM_VICTORY);
      if (WorldNumber == 7) {
        expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_POINTS);
        set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_1UPS);
      } else {
        expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_POINTS);
        set_opermodetask(OM_VICTORY, OMT_VICTORY_END);
      }
    }
  }
}


// SM2MAIN:89a1
// Signature: [X] -> []
void PoisonMushBlock(const struct SMB_block *block) {
  Actors[5].powerup_type = POWERUP_POISONSHROOM;
  SetupPowerUp(block);
}


// SM2MAIN:a64e
// Signature: [X] -> []
void SetBounce(const struct SMB_actor *actor) {
  Player.y_speed = -6;

  if ((actor->id == A_RED_PARATROOPA) || (actor->id == A_GREEN_PARATROOPA_HORIZONTAL)) {
    Player.y_speed = -8;
  }
}


// SM2MAIN:aca3
// Signature: [X] -> []
void ChkToStunEnemies(struct SMB_actor *actor) {
  // The port inlines NoDemote, because it more clearly reveals what's actually going on here.
  // The NES implementation did a bunch of compares to hoan in on the object types,
  // but it's more obvious to just do the comparisons directly.

  switch (actor->id) {
  case A_GOOMBA:
  case A_POWERUP:
    break;

  case A_GREEN_PARATROOPA_INPLACE:
  case A_RED_PARATROOPA:
    actor->id = A_RED_KOOPA_GREENLIKE;
    actor_state_set_raw(actor, ACTOR_STATE_STUN);
    break;

  case A_GREEN_PARATROOPA:
  case A_GREEN_PARATROOPA_HORIZONTAL:
    actor->id = A_GREEN_KOOPA;
    actor_state_set_raw(actor, ACTOR_STATE_STUN);
    break;

  default:
    actor_state_set_raw(actor, ACTOR_STATE_STUN);
    break;
  }

  SetStun2(actor);
}


// SM2MAIN:bfc2
// Signature: [] -> []
void HardWorldsCheckpoint(void) {
  expect(DiskIOTask <= 1);
  if (DiskIOTask == 0) {
    DiskScreen();
    return;
  }

  DiskIOTask = 0;

  // Inlined: LoadHardWorlds

  if (HardWorldFlag) {
    FileListNumber = 3;
    LoadFiles(3);
  }

  LoadAreaPointer();
  Hidden1UpFlag = true;
  FetchNewGameTimerFlag = true;
  expect(OperMode == OM_TITLESCREEN);
  set_opermodetask(OM_GAME, OMT_GAME_LOADAREAS);
  DemoTimer = 0;
}


// SM2MAIN:c006
// Signature: [] -> []
void AttractModeDiskRoutines(void) {
  // Note: This is related to TitleScreenMode

  expect(DiskIOTask <= 1);
  if (DiskIOTask == 0) {
    DiskScreen();
    return;
  }

  DiskIOTask = 0;

  expect(OperMode == OM_TITLESCREEN && OperMode_Task == OMT_TITLESCREEN_DISKINIT);

  set_opermodetask(OM_TITLESCREEN, OMT_TITLESCREEN_INIT);

  // Inlined: LoadWorlds1Thru4

  if (NotColdFlag != 0 && (HardWorldFlag || WorldNumber >= 4)) {
    FileListNumber = 0;
    LoadFiles(0);
  }

  NotColdFlag = 1;
  WorldNumber = 0;
  HardWorldFlag = false;
}


// SM2MAIN:c04d
// Signature: [] -> []
void GameModeDiskRoutines(void) {
  expect(DiskIOTask <= 1);
  if (DiskIOTask == 0) {
    DiskScreen();
    return;
  }

  DiskIOTask = 0;

  // Inlined: LoadWorlds5Thru8

  expect(OperMode == OM_GAME && OperMode_Task == OMT_GAME_LOADAREAS);

  set_opermodetask(OM_GAME, OMT_GAME_INIT);

  if (FileListNumber == 0 && WorldNumber >= 4) {
    FileListNumber = 1;
    LoadFiles(1);
  }
}


// SM2MAIN:c08e
// Signature: [] -> []
void VictoryModeDiskRoutines(void) {
  expect(DiskIOTask <= 1);
  if (DiskIOTask == 0) {
    DiskScreen();
    return;
  }

  DiskIOTask = 0;

  // Inlined: LoadEnding

  FileListNumber = 2;
  LoadFiles(2);

  GamesBeatenCount += 1;
  if (GamesBeatenCount > 0x18) {
    GamesBeatenCount = 0x18;
  }
  InitializeNameTables();
  expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_LOAD);
  set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_SR);
  WriteNameToVictoryMsg();
}


// SM2MAIN:c113
// Signature: [] -> []
void DiskScreen(void) {
  ppu_screen_off();
  DisableScreenFlag = true;
  VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_DISKSCREENPALETTE;
  DiskIOTask = 1;
}


// SM2MAIN:c1c2
// Signature: [] -> []
void GameOverMenu(void) {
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
}

static void LoadLuigiPhysics(void);

// SM2MAIN:c241
// Signature: [] -> []
void LoadPhysicsData(void) {
  if (CurrentPlayer == 0) {
    LoadMarioPhysics();
  } else {
    LoadLuigiPhysics();
  }
}


// SM2MAIN:c24a
// Signature: [] -> []
void LoadMarioPhysics(void) {
  // The original game modifies an instruction to "ASL" (restores a bitshift instruction that's there by default)
  PhysicsInstructionOpcode = 0x0e;

  // NES note: This originally updated lookup tables used by PlayerPhysicsSub.
  // The logic is moved there.
}

static void LoadLuigiPhysics(void) {
  // The original game modifies an instruction to "RTS" (early-returns from that subroutine)
  PhysicsInstructionOpcode = 0x60;

  // NES note: This originally updated lookup tables used by PlayerPhysicsSub.
  // The logic is moved there.
}


// SM2MAIN:c5ff
// Signature: [] -> []
void PatchPlayerNamePal(void) {
  expect(CurrentPlayer <= 1);

  // Note: The original overwrites the following:
  // - Player's palette - used by GetPlayerColors
  // - Player's name in status bar - used by draw_top_statusbar
  // - Player's name in "Thank you" speech - TODO

  // This is removed in favor of just checking a variable in the above functions to do what this function _would_ have done.
  // TODO: This subroutine name is now a misnomer. Change it.

  PatchCurrentPlayer = CurrentPlayer;

  if (CurrentPlayer == 0) {
    for (usize i = 0; i < 5; i++) {
      set_ThankYouMessage(i + 13, get_PlayerNameMario(i));
    }
  } else {
    for (usize i = 0; i < 5; i++) {
      set_ThankYouMessage(i + 13, get_PlayerNameLuigi(i));
    }
  }
}


// SM2DATA2+SM2DATA4:c4c0
// Signature: [X] -> []
void MoveUpsideDownPiranhaP(struct SMB_actor *actor) {
  if (actor_state_get_raw(actor) != 0) { return; }
  if (actor->frame_timer != 0) { return; }

  if (actor->piranha_plant_move_flag == 0) {
    actor->piranha_plant_y_speed *= -1;
    actor->piranha_plant_move_flag += 1;
  }

  if (TimerControl == 0) {
    u8 bVar3 = actor->piranha_plant_up_y;
    if (actor->piranha_plant_y_speed < 0) {
      bVar3 = actor->piranha_plant_down_y;
    }

    add_low_wraparound(&actor->y,
                       actor->piranha_plant_y_speed);

    if ((actor->y & 0xff) == bVar3) {
      actor->piranha_plant_move_flag = 0;
      actor->frame_timer = 0x20;
    }
  }
}


// SM2DATA2+SM2DATA4:c4fe
// Signature: [] -> []
void BlowPlayerAround(void) {
  if (WindFlag && AreaType == AREA_GROUND) {
    const u8 mask = (FrameCounter & 0x80) ? 1 : 3;
    if ((FrameCounter & mask) == 0) {
      Player_X_Scroll += 1;
      Player.x += 1;
    }
  }
}


// SM2DATA2+SM2DATA4:c550
// Signature: [] -> []
void SimulateWind(void) {
  static const u8 tile[12] = {
    STILE_LEAF_1, STILE_LEAF_1, STILE_LEAF_1, STILE_LEAF_1, STILE_LEAF_0, STILE_LEAF_0,
    STILE_LEAF_1, STILE_LEAF_1, STILE_LEAF_1, STILE_LEAF_0, STILE_LEAF_1, STILE_LEAF_0,
  };

  static const u8 posadder[12] = {
    0x57, 0x57, 0x56, 0x56, 0x58, 0x58,
    0x56, 0x56, 0x57, 0x58, 0x57, 0x58,
  };

  if (!WindFlag) {
    return;
  }

  NoiseSoundQueue = SOUND_NOISE_WIND;

  // Inlined: ModifyLeavesPos
  for (int i = 0; i < 12; i++) {
    // The carry seems like an oversight in the original game,
    // because the intent is to double the adder for the X axis
    // (The disassembly has two ADC instructions in a row)
    const u8 adder = posadder[i];
    LeavesXPos[i] += adder + adder + (((u16)LeavesXPos[i] + (u16)adder) >= 256);
    LeavesYPos[i] += adder;
  }

  const u8 spridx1 = Actor_sprite_index_extra;
  const u8 spridx2 = Alt_SpriteIndex(0);

  for (int i = 0; i < 6; i++) {
    draw_sprite(spridx1 + i, LeavesXPos[i], LeavesYPos[i], tile[i], 1, SPRITE_FLAGS_FLIPHORZ);
  }

  for (int i = 6; i < 12; i++) {
    draw_sprite(spridx2 + i - 6, LeavesXPos[i], LeavesYPos[i], tile[i], 1, SPRITE_FLAGS_FLIPHORZ);
  }
}


// SM2DATA3:c5fe
// Signature: [] -> []
void ScreenSubsForFinalRoom(void) {
  if (ScreenRoutineTask == SRT_SMB2J_SCREENPALETTE) {
    // Inlined: InitScreenPalette
    VRAM_Buffer_AddrCtrl = ADDRCTRL_UNDERGROUNDPALETTEDATA;
    ScreenRoutineTask = SRT_SMB2J_STATUSBARTOP;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_STATUSBARTOP) {
    // Inlined: WriteTopStatusLine
    draw_top_statusbar();
    ScreenRoutineTask = SRT_SMB2J_STATUSBARBOTTOM;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_STATUSBARBOTTOM) {
    // Inlined: WriteBottomStatusLine
    WriteBottomStatusLine();
    ScreenRoutineTask = SRT_SMB2J_FINALROOM;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_FINALROOM) {
    // Inlined: DrawFinalRoom
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_PRINCESSPEACHSROOM;
    IRQUpdateFlag = 0x1b;
    ScreenRoutineTask = SRT_SMB2J_AREAPALETTE;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_AREAPALETTE) {
    // Inlined: GetAreaPalette
    GetAreaPalette();
    ScreenRoutineTask = SRT_SMB2J_BGPALETTE;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_BGPALETTE) {
    // Inlined: GetBackgroundColor
    GetBackgroundColor();
    ScreenRoutineTask = SRT_SMB2J_PRINCESS;
    return;
  }
  if (ScreenRoutineTask == SRT_SMB2J_PRINCESS) {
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
    expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_SR);
    set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_MESSAGES);
    return;
  }
  jmpengine_overflow(ScreenRoutineTask);
}


// SM2DATA3:c642
// Signature: [] -> []
void PrintVictoryMsgsForWorld8(void) {
  // Note: The logic is effectively the same as the original, but is simplified with an assumption that this is the only function updating MsgCounter

  bool inc_msg_counter = true;
  bool finish = false;

  switch (MsgCounter) {
  case 0x000: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_FINALROOMPALETTE; break;
  case 0x100: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_THANKYOUMESSAGEFINAL; break;
  case 0x200:
    VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_PEACEISPAVED;
    EventMusicQueue = MUSIC_EVENT_PRINCESS;
    break;

  case 0x300: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_WITHKINGDOMSAVED; break;
  case 0x400: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_HURRAH; break;
  case 0x500: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_OURONLYHERO; break;
  case 0x600: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_THISENDSYOURTRIP; break;
  case 0x700: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_OFALONGFRIENDSHIP; break;
  case 0x800: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_POINTSADDED; break;
  case 0x900: VRAM_Buffer_AddrCtrl = ADDRCTRL_SMB2J_FOREACHPLAYERLEFT; break;

  case 0xa00:
    inc_msg_counter = false;
    finish = true;
    break;
  }

  if (inc_msg_counter) {
    MsgCounter += 4;
  }

  if (finish) {
    WorldEndTimer = 0xc;
    expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_MESSAGES);
    set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_POINTS);
    EraseEndingCounters();
  }
}


// SM2DATA3:c67a
// Signature: [] -> []
void EraseEndingCounters(void) {
  EndControlCntr = 0;
  MRetainerOffset = 0;
  CurrentFlashMRet = 0;
}


// SM2DATA3:c686
// Signature: [] -> []
void AwardExtraLives(void) {
  if (WorldEndTimer == 0) {
    if (NumberofLives >= 0x80) {
      expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_1UPS);
      set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_FADETOBLUE);
      EraseEndingCounters();
      return;
    }
    if (SelectTimer == 0) {
      SelectTimer = 0x30;
      Square2SoundQueue = SOUND_SQ2_1UP;
      NumberofLives -= 1;

      EndAreaPoints(10000);
      return;
    }
  }
}


// SM2DATA3:c6ca
// Signature: [] -> []
void FadeToBlue(void) {
  EndControlCntr += 1;

  if (BlueDelayFlag == 0) {
    if (EndControlCntr != 0) {
      return;
    }
    BlueDelayFlag = 1;
  } else if ((EndControlCntr & 0xf) != 0) {
    return;
  }

  const u8 blue_tints[4] = { 0x01, 0x02, 0x11, 0x21 };

  const u8 val = blue_tints[BlueColorOfs];

  drawlist_set_palette_bg_all(
    val,
    0x30, 0x0f, 0x0f,
    0x30, 0x10, 0x00,
    0x21, 0x12, 0x21,
    0x27, 0x17, 0x00
  );

  BlueColorOfs += 1;

  if (BlueColorOfs == 4) {
    expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_FADETOBLUE);
    set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_ERASELIVES);
  }
}


// SM2DATA3:c710
// Signature: [] -> []
void EraseLivesLines(void) {
  // Inlining TwoBlankRows, because it's tightly coupled to the code

  const u8 length = 21;

  drawlist_set_bgtiles_rle(6, 20, length, BGTILE_BLANK_0);
  drawlist_set_bgtiles_rle(6, 21, length, BGTILE_BLANK_0);

  expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_ERASELIVES);
  set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_TOADS);

  EraseEndingCounters();
  MushroomRetDelay = 0x60;
}


// SM2DATA3:c727
// Signature: [] -> []
void RunMushroomRetainers(void) {
  MushroomRetainersForW8();

  if (AltMusicBuffer != MUSIC_AREA_NONE) {
    return;
  }

  if (HardWorldFlag) {
    BackToNormal();
    return;
  }

  expect(OperMode == OM_VICTORY && OperMode_Task == OMT_VICTORY_SMB2J_TOADS);
  set_opermodetask(OM_VICTORY, OMT_VICTORY_SMB2J_END);
}


// SM2DATA3:c76a
// Signature: [] -> []
void BackToNormal(void) {
  // NES note: This reverts the `JSR SoundEngine` patch done from earlier.
  AltSoundEngineLoaded = false;

  if (!HardWorldFlag && CompletedWorlds == 0xff) {
    // Fantasy World 9
    // Activated if not playing hard worlds, and if the player completed worlds 1-8

    CompletedWorlds = 0;
    NumberofLives = 0;
    FantasyW9MsgFlag = 0;
    AreaNumber = 0;
    LevelNumber = 0;
    WorldNumber += 1;
    if (WorldNumber >= 8) {
      WorldNumber = 8;
    }
    LoadAreaPointer();
    FetchNewGameTimerFlag = true;
    set_opermodetask(OM_GAME, OMT_GAME_LOADAREAS);
  } else {
    CompletedWorlds = 0;
    set_opermodetask(OM_TITLESCREEN, OMT_TITLESCREEN_DISKINIT);
    TitleScreenMode();
  }
}


// SM2DATA3:c738
// Signature: [] -> []
void EndingDiskRoutines(void) {
  expect(DiskIOTask <= 1);
  if (DiskIOTask == 0) {
    DiskScreen();
    return;
  }

  DiskIOTask = 0;

  // Inlined: UpdateGamesBeaten

  // The FDS version would use an FDS BIOS subroutine
  smb2j_save_games_beaten(GamesBeatenCount);

  // The FDS BIOS unfortunately corrupts some memory when it saves the number of games.
  // TODO: identify which ones are corrupted
  Left_Right_Buttons = 0xff;

  BackToNormal();
}


// SM2DATA3:c7bd
// Signature: [] -> []
void MushroomRetainersForW8(void) {
  static const u8 sprite_indices[8] = {
    0x20, 0x14, 0x1a, 0x20, 0x26, 0x2c, 0x32, 0x38
  };
  static const u8 flash_sprite_indices[7] = {
    0x14, 0x2c, 0x38, 0x1a, 0x26, 0x32, 0x20
  };

  static const u8 x_lookup[8] = {
    0xb8, 0x38, 0x48, 0x60, 0x80, 0xa0, 0xb8, 0xc8
  };
  static const u8 y_lookup[8] = {
    0xe0, 0xb8, 0x90, 0x70, 0x68, 0x70, 0x90, 0xb8
  };

  if (MushroomRetDelay != 0) {
    MushroomRetDelay -= 1;
    return;
  }

  MoveSpritesOffscreen();

  if (MRetainerOffset == 7) {
    if (((EndControlCntr & 0x1f) == 0)) {
      CurrentFlashMRet += 1;
      if (CurrentFlashMRet >= 0xb) {
        CurrentFlashMRet = 4;
      }
    }
  } else if ((EndControlCntr & 0x1f) == 0) {
    MRetainerOffset += 1;
    Square2SoundQueue = SOUND_SQ2_COIN;
  }

  EndControlCntr += 1;
  const u8 bStack0000 = WorldNumber;

  expect(MRetainerOffset < 8);
  expect(CurrentFlashMRet < 11);

  for (usize i = MRetainerOffset; i > 0; i--) {
    if (CurrentFlashMRet >= 4 && flash_sprite_indices[CurrentFlashMRet - 4] == sprite_indices[i]) {
      continue;
    }

    Actors[0].sprite_index = sprite_indices[i];
    Actors[0].id = A_RETAINER;

    set_16_lo(&Actors[0].y, y_lookup[i]);

    Enemy_Rel_XPos = x_lookup[i];

    WorldNumber = 0;

    EnemyGfxHandler(&Actors[0]);
  }

  WorldNumber = bStack0000;
  Actors[0].sprite_index = 12;
  Actors[0].y &= 0xff00;
  Actors[0].y |= 0xb8;
}


// SM2DATA3:c858
// Signature: [] -> []
void WriteNameToVictoryMsg(void) {
  ScreenRoutineTask = SRT_SMB2J_SCREENPALETTE;
  if (CurrentPlayer == 0) {
    for (usize i = 0; i < 5; i++) {
      set_ThankYouMessageFinal(i + 0xd, get_EndPlayerName_Mario(i));
      set_HurrahMsg(i + 0xe, get_EndPlayerName_Mario(i));
    }
  } else {
    for (usize i = 0; i < 5; i++) {
      set_ThankYouMessageFinal(i + 0xd, get_EndPlayerName_Luigi(i));
      set_HurrahMsg(i + 0xe, get_EndPlayerName_Luigi(i));
    }
  }
}

