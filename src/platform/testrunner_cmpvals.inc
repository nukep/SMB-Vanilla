// A list of values to compare in main_testrunner.c

// FDS may modify $00-$0F with BIOS subroutines, so they're unreliable
// V_u8        (FrameCounter)
// V_u8        (A_B_Buttons)
// V_u8        (Up_Down_Buttons)
V_u8        (Left_Right_Buttons)
// V_u8        (PreviousA_B_Buttons)
// V_u8        (GameEngineSubroutine)

V_struct_begin(6, Actors, struct SMB_actor)
  // Note: partially in $00-$0F range, which overlaps with FDS bios.
  // V_soa_u8        (flag)

  V_soa_u8    (id)
  V_soa_u8    (state)
  V_soa_u8    (moving_dir)
  V_soa_u16   (x)
  V_soa_u16   (y)
  V_soa_i8    (x_speed)
  V_soa_i8    (y_speed)

  // Checked conditionally
  if (!drawing_titlescreen) {
    V_soa_u8    (x_frac)
    V_soa_u8    (y_frac)
    V_soa_i8    (y_speed_frac)
  }

  // Note: $3C5-$3CA is this field. It's only used for power-ups, and a glitch set by cheep-cheeps that are best not compared
  // V_soa_bool  (sprite_powerup_draw_behind)

  V_soa_u8    (floateynum_control)
  V_soa_u8    (floateynum_x)
  V_soa_u8    (floateynum_y)
  V_soa_u8    (shell_chain_counter)
  V_soa_u8    (floateynum_timer)

  V_soa_u8    (collision_bits)
  V_soa_u8    (bbox_ctrl)
  V_soa_u8    (frame_timer)
  V_soa_u8    (hammerbro_jump_timer)

  // Don't compare this value for now.
  // It overlaps with powerup_type, which is split in this port.
  // V_soa_u8    (firebar_spin_direction)

  // V_soa_u8    (sprdata_offset)

  V_soa_u8    (interval_timer)

  // Note: in $0300 page, hence commented out
  // V_soa_u8    (offscr_bits_masked)
  // V_soa_i8    (firebar_spin_speed)
  // V_soa_u8    (platform_collision_flag)
V_struct_end

V_struct_begin(2, Fireballs, struct SMB_fireball)
  V_soa_u8    (state)
  V_soa_u16   (x)
  V_soa_u16   (y)
  V_soa_i8    (x_speed)
  V_soa_i8    (y_speed)
  V_soa_u8    (bbox_ctrl)
  // V_soa_u8    (sprdata_offset)
  V_soa_bool  (is_bounced)

  // Checked conditionally
  if (!drawing_titlescreen) {
    V_soa_u8    (x_frac)
    V_soa_u8    (y_frac)
    V_soa_i8    (y_speed_frac)
  }
V_struct_end

V_struct_begin(2, Blocks, struct SMB_block)
  V_soa_u8    (state)
  V_soa_u16   (x)
  V_soa_u16   (y)
  V_soa_i8    (x_speed)
  V_soa_i8    (y_speed)

  V_soa_u16   (x_2)
  V_soa_u16   (y_2)
  V_soa_i8    (x_speed_2)
  V_soa_i8    (y_speed_2)

  // Checked conditionally
  if (!drawing_titlescreen) {
    V_soa_u8    (x_frac)
    V_soa_u8    (y_frac)
    V_soa_i8    (y_speed_frac)

    V_soa_u8    (x_frac_2)
    V_soa_u8    (y_frac_2)
    V_soa_i8    (y_speed_frac_2)
  }

  // V_soa_u8    (sprdata_offset)

  // Note: in $0300 page, hence commented out
  // V_soa_u8  (metatile)
  // V_soa_u8  (rep_flag)
  // V_soa_bool(is_metatile_replacement_queued)
V_struct_end

if (!Testrunner_Smb2jMemoryTainted) {
  // The SMB2J ending reuses the memory for the Misc entities

  V_struct_begin(9, Miscs, struct SMB_misc)
    V_soa_u8    (state)
    V_soa_u16   (x)
    V_soa_u16   (y)
    V_soa_i8    (x_speed)
    V_soa_i8    (y_speed)
    V_soa_u8    (bbox_ctrl)
    V_soa_u8    (hammerenemy_offset)
    V_soa_bool  (collision_flag)
    // V_soa_u8    (sprdata_offset)

    // Checked conditionally
    if (!drawing_titlescreen) {
      V_soa_u8    (x_frac)
      V_soa_u8    (y_frac)
      V_soa_i8    (y_speed_frac)
    }
  V_struct_end
}


V_struct_begin(3, Bubbles, struct SMB_bubble)
  V_soa_u16   (x)
  V_soa_u16   (y)
  // V_soa_u8    (sprdata_offset)

  // Checked conditionally
  if (!drawing_titlescreen) {
    V_soa_u8    (y_frac)
  }
V_struct_end

V_struct_begin(6, Cannons, struct SMB_cannon)
  V_soa_u16   (x)
  V_soa_u8    (y)
  V_soa_u8    (timer)
V_struct_end


V_u8        (Player.state)
V_u8        (Player.facing_dir)

V_u8        (Player.moving_dir)

if (!Testrunner_Smb2jMemoryTainted) {
  // The SMB2J ending reuses memory that overlaps with the hi byte of Player.x. (FDSSND_SweepModData)

  V_u16       (Player.x)
}

V_u16       (Player.y)

V_i8       (Player.x_speed)

V_i8       (Player.y_speed)

// $3C5 is these two fields. It's commented out for similar reasons to Actors.sprattr.
// V_bool  (sprite_draw_behind)
// V_u8    (sprite_palette)

// Note: AreaData, EnemyData are pointers, so they're not compared

// V_u8        (rEF)

V_u8        (NoteLenLookupTblOfs)
V_u8        (Square1SoundBuffer)
V_u8        (Square2SoundBuffer)
V_u8        (NoiseSoundBuffer)
V_u8        (AreaMusicBuffer)

// Note: MusicData is a pointer, so it's not compared

// FDS may modify $F5-$FF with BIOS subroutines, so they're unreliable
// V_u8        (MusicOffset_Square2)
// V_u8        (MusicOffset_Square1)
// V_u8        (MusicOffset_Triangle)
// V_u8        (PauseSoundQueue)
// V_u8        (AreaMusicQueue)
// V_u8        (EventMusicQueue)
// V_u8        (NoiseSoundQueue)
// V_u8        (Square2SoundQueue)
// V_u8        (Square1SoundQueue)

// Temporary variable
// V_u8        (VerticalFlipFlag)
V_u16       (FlagpoleFNum_Y_f)
V_u8        (FlagpoleScore)


V_u8_array  (0x100, Sprite_Data)

// V_u8_array  (0x63, VRAM_Data1)
// V_u8_array  (0xC0, VRAM_Data2)

// TODO: enable most of the page $0300 vars
// They're not checked for now, due to needing to conditionally check the vars depending if VRAM_Data2 overflows

// V_u8        (BowserBodyControls)
// V_u8        (BowserFeetCounter)
// V_i8        (BowserMovementSpeed)
// V_u8        (BowserOrigXPos)
// V_u8        (BowserFlameTimerCtrl)
// V_u8        (BowserFront_Offset)
// V_u8        (BridgeCollapseOffset)
// V_u8        (BowserGfxFlag)
// V_u8        (VineFlagOffset)
// V_u8        (VineHeight)
// V_u8_array  (2, VineObjOffset)
// V_u8        (VineStart_Y_Position)
// V_i8        (BalPlatformAlignment)
// V_i8        (Platform_X_Scroll)

//
//
// V_u8        (Player_Rel_XPos)
// V_u8        (Enemy_Rel_XPos)
// V_u8        (Fireball_Rel_XPos)
// V_u8        (Bubble_Rel_XPos)
// V_u8        (Block_Rel_XPos)
// V_u8        (Block_Rel_XPos_2)
// V_u8        (Misc_Rel_XPos)

// V_u8        (Player_Rel_YPos)
// V_u8        (Enemy_Rel_YPos)
// V_u8        (Fireball_Rel_YPos)
// V_u8        (Bubble_Rel_YPos)
// V_u8        (Block_Rel_YPos)
// V_u8        (Block_Rel_YPos_2)
// V_u8        (Misc_Rel_YPos)

// V_u8        (Player_OffscreenBits)
// V_u8        (Enemy_OffscreenBits)
// V_u8        (FBall_OffscreenBits)
// V_u8        (Bubble_OffscreenBits)
// V_u8        (Block_OffscreenBits)
// //
// V_u8        (Misc_OffscreenBits)
//
// V_bool      (BlockOffsetToggle)
// V_u8        (Block_ResidualCounter)
// V_u8_array  (7, AttributeBuffer)

V_i8        (MaximumLeftSpeed)
V_i8        (MaximumRightSpeed)

V_u8        (Cannon_Or_Whirlpool_Offset)

V_u8        (BowserHitPoints)
V_u8        (StompChainCounter)
V_u8        (Player.collision_bits)


V_u8        (Player.bbox_ctrl)

if (!Testrunner_Smb2jMemoryTainted) {
  V_u8_array  (0x1A0, Block_Buffers)
} else {
  // The SMB2J ending reuses the memory for the second page of the block buffer
  // Just test the first page
  V_u8_array  (0x0D0, Block_Buffers)
}

V_u8        (BlockBufferColumnPos)
V_u8_array  (13, MetatileBuffer)
V_u8        (JumpCoinMiscOffset)
V_bool      (BrickCoinTimerFlag)
V_u8_array  (4, Unused_0x6C7)
V_u8        (EnemyFrenzyBuffer)
V_bool      (SecondaryHardMode)
V_u8        (EnemyFrenzyQueue)
V_u8        (FireballCounter)
V_u8        (DuplicateObj_Offset)
V_u8        (LakituReappearTimer)
V_u8        (NumberofGroupEnemies)
V_u8        (ColorRotateOffset)
V_u8        (WarpZoneControl)
V_u8        (FireworksCounter)
V_u8        (MultiLoopCorrectCntr)
V_u8        (MultiLoopPassCntr)
V_i8        (JumpspringForce)
V_u8        (MaxRangeFromOrigin)
V_u8        (BitMFilter)
V_u8        (ChangeAreaTimer)
V_u8        (SprShuffleAmtOffset)
// V_u8_array  (3, SprShuffleAmt)

// V_u8        (Player.sprdata_offset)
// V_u8        (Actor_sprdata_offset_extra)

// V_u8        (SavedJoypadBits1)
// V_u8        (SavedJoypadBits2)
V_i8        (Player_X_Scroll)
V_u8        (Player.x_speed_absolute)
V_u8        (FrictionAdderHigh)
V_u8        (FrictionAdderLow)
V_i8        (RunningSpeed)
V_bool      (SwimmingFlag)
V_i8        (Player.x_speed_frac)
V_u8        (DiffToHaltJump)
V_u16       (JumpOrigin_Y)
V_u8        (VerticalForce)
V_u8        (VerticalForceDown)
V_bool      (Player.is_changing_size)
V_u8        (Player.anim_timer_set)
V_u8        (Player.anim_ctrl)
V_u8        (JumpspringAnimCtrl)
V_u8        (FlagpoleCollisionYPos)
V_u8        (PlayerEntranceCtrl)
V_u8        (FireballThrowingTimer)
V_bool      (DeathMusicLoaded)
V_u8        (FlagpoleSoundQueue)
V_bool      (Player.is_crouching)
V_u8        (GameTimerSetting)
V_bool      (DisableCollisionDet)
V_u8        (DemoAction)
V_u8        (DemoActionTimer)
V_u16       (MsgCounter)

V_u16       (ScreenLeft)
V_u16       (ScreenRight)

V_i8        (ColumnSets)
V_u8        (AreaParserTaskNum)
V_u16       (CurrentNTAddr)
V_u8        (ScrollLock)
V_u8        (CurrentPageLoc)
V_u8        (CurrentColumnPos)
V_u8        (TerrainControl)
V_bool      (BackloadingFlag)
V_u8        (AreaObjectPageLoc)
V_bool      (AreaObjectPageSel)
V_u8        (AreaDataOffset)
V_u8_array  (3, AreaObjOffsetBuffer)
V_u8_array  (3, AreaObjectLength)
V_u8        (AreaStyle)
V_u8        (StaircaseControl)
V_u8_array  (3, MushroomLedgeHalfLen)
V_u8        (EnemyDataOffset)
V_u8        (EnemyObjectPageLoc)
V_bool      (EnemyObjectPageSel)
V_u8        (ScreenRoutineTask)
V_u8        (ScrollThirtyTwo)
V_u8        (HorizontalScroll)
V_u8        (VerticalScroll)
V_u8        (ForegroundScenery)
V_u8        (BackgroundScenery)
V_bool      (CloudTypeOverride)
V_u8        (BackgroundColorCtrl)
V_u8        (LoopCommand)
V_u8        (StarFlagTaskControl)
V_u8        (TimerControl)
V_u8        (CoinTallyFor1Ups)
// V_u8        (JoypadBitMask1)
// V_u8        (JoypadBitMask2)
V_u8        (AreaType)
V_u8        (AreaAddrsLOffset)
V_u8        (AreaPointer)
V_u8        (EntrancePage)
V_u8        (AltEntranceControl)
V_u8        (CurrentPlayer)
V_u8        (Player.is_small)
V_u8        (Player_Pos_ForScroll)
V_u8        (Player.status)
V_bool      (FetchNewGameTimerFlag)
V_u8        (JoypadOverride)
V_bool      (GameTimerExpiredFlag)
V_u8        (NumberofLives)
V_u8        (HalfwayPage)
V_u8        (LevelNumber)
V_bool      (Hidden1UpFlag)
V_u8        (CoinTally)
V_u8        (WorldNumber)
V_u8        (AreaNumber)
V_u8        (ScrollFractional)
V_bool      (DisableIntermediate)
V_bool      (PrimaryHardMode)
V_u8        (WorldSelectNumber)
V_u8        (OperMode)
V_u8        (OperMode_Task)
V_u8        (VRAM_Buffer_AddrCtrl)
V_bool      (DisableScreenFlag)
V_u8        (ScrollAmount)
V_u8        (GamePauseStatus)
V_u8        (GamePauseTimer)
V_u8        (IntervalTimerControl)

V_u8        (SelectTimer)
V_u8        (Player.anim_timer)
V_u8        (JumpSwimTimer)
V_u8        (RunningTimer)
V_u8        (BlockBounceTimer)
V_u8        (SideCollisionTimer)
V_u8        (JumpspringTimer)
V_u8        (GameTimerCtrlTimer)
V_u8        (ClimbSideTimer)
V_u8        (BowserFireBreathTimer)
V_u8        (StompTimer)
V_u8        (AirBubbleTimer)
V_u8        (UnusedTimer1)
V_u8        (UnusedTimer2)
V_u8        (ScrollIntervalTimer)
V_u8        (BrickCoinTimer)
V_u8        (InjuryTimer)
V_u8        (StarInvincibleTimer)
V_u8        (ScreenTimer)
V_u8        (WorldEndTimer)
V_u8        (DemoTimer)
V_u8        (UnusedTimer3)

V_u8_array  (7, PseudoRandomBitReg)

V_u8        (MusicOffset_Noise)
V_u8        (EventMusicBuffer)
V_u8        (PauseSoundBuffer)
V_u8        (Squ2_NoteLenBuffer)
V_u8        (Squ2_NoteLenCounter)
V_u8        (Squ2_EnvelopeDataCtrl)
V_u8        (Squ1_NoteLenCounter)
V_u8        (Squ1_EnvelopeDataCtrl)
V_u8        (Tri_NoteLenBuffer)
V_u8        (Tri_NoteLenCounter)
V_u8        (Noise_BeatLenCounter)
V_u8        (Squ1_SfxLenCounter)
V_u8        (Squ2_SfxLenCounter)
V_u8        (Sfx_SecondaryCounter)
V_u8        (Noise_SfxLenCounter)
V_u8        (DAC_Counter)
V_u8        (NoiseDataLoopbackOfs)
V_u8        (NoteLengthTblAdder)
V_u8        (AreaMusicBuffer_Alt)
V_bool      (PauseModeFlag)
V_u8        (GroundMusicHeaderOfs)
V_bool      (AltRegContentFlag)

V_u8_array  (6, ScoreDigits_Top)
V_u8_array  (6, ScoreDigits_Player1)
V_u8_array  (6, CoinDigits_Player1)
V_u8_array  (6, TimerDigits)

V_u8        (WarmBootValidation)

/* smb1 ----------------------- */
if (which_game == GAME_SMB1)
{
  V_u8_array  (6, ScoreDigits_Player2)
  V_u8_array  (6, CoinDigits_Player2)

  V_bool      (Sprite0HitDetectFlag)
  V_u8        (OffScr_NumberofLives)
  V_u8        (OffScr_HalfwayPage)
  V_u8        (OffScr_LevelNumber)
  V_bool      (OffScr_Hidden1UpFlag)
  V_u8        (OffScr_CoinTally)
  V_u8        (OffScr_WorldNumber)
  V_u8        (OffScr_AreaNumber)
  V_u8        (NumberOfPlayers)
  V_bool      (WorldSelectEnableFlag)
  V_u8        (ContinueWorld)
}
/* smb2j ----------------------- */
if (which_game == GAME_SMB2J) {
  V_u8        (FDSBIOS_IRQFlag)
  V_u8        (IRQUpdateFlag)
  V_u8        (EndControlCntr)
  V_u8        (BlueColorOfs)
  V_u8        (BlueDelayFlag)
  V_u8        (MushroomRetDelay)
  V_u8        (NameTableSelect)
  V_u8        (IRQAckFlag)
  V_u8        (FantasyW9MsgFlag)
  V_u8        (FlagpoleMusicFlag)
  V_u8        (FileListNumber)
  V_u8        (ContinueMenuSelect)
  V_bool      (WindFlag)
  V_u8        (CompletedWorlds)
  V_bool      (HardWorldFlag)
  V_u8        (DiskIOTask)
  V_u8        (NotColdFlag)

  if (AltSoundEngineLoaded) {
    // Test the ending

    V_u8(MusicOffset_Noise_smb2jalt)
    V_u8(MusicOffset_Square1_smb2jalt)
    V_u8(MusicOffset_Square2_smb2jalt)
    V_u8(MusicOffset_Triangle_smb2jalt)
    V_u8(NoiseDataLoopbackOfs_smb2jalt)
    V_u8(Noise_BeatLenCounter_smb2jalt)
    V_u8(NoteLengthTblAdder_smb2jalt)
    V_u8(Squ1_EnvelopeDataCtrl_smb2jalt)
    V_u8(Squ1_NoteLenCounter_smb2jalt)
    V_u8(Squ2_EnvelopeDataCtrl_smb2jalt)
    V_u8(Squ2_NoteLenBuffer_smb2jalt)
    V_u8(Squ2_NoteLenCounter_smb2jalt)
    V_u8(Tri_NoteLenBuffer_smb2jalt)
    V_u8(Tri_NoteLenCounter_smb2jalt)

    // Note: FDSSND_VolumeEnvData, FDSSND_SweepModData are pointers, so they're not compared

    V_u8(FDSSND_LenCounter)
    V_u8(FDSSND_LenBuffer)
    V_u8(FDSSND_MasterEnvTimer)
    V_u8(FDSSND_ModTableNumber)
    V_u8(FDSSND_MasterEnvSet)
    V_u8(FDSSND_VolumeEnvTimer)
    V_u8(FDSSND_VolumeEnvOffset)
    V_u8(FDSSND_SweepModTimer)
    V_u8(FDSSND_SweepModOffset)
    V_u8(AltMusicBuffer)
    V_u8(WaveformID)
    V_u8(PatternNumber)
    V_u8(MusicOffset_FDSSND)
  }
}
