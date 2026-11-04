#ifndef SMBCORE_SMB2J_ROMARRAYS_H
#define SMBCORE_SMB2J_ROMARRAYS_H

#define EndOfCastleMusicEnvData_IntendedLength 4
#define AreaMusicEnvData_IntendedLength 8
#define WaterEventMusicEnvData_IntendedLength 40

// The original game modifies an instruction opcode
#define PhysicsInstructionOpcode         RAM(0x80f1)

// The original game modifies an instruction operand
#define PiranhaPlantCompareOperand       RAM(0x9ffe)

// If in World 4+, or the hard worlds
#define PiranhaPlantHardMode (PiranhaPlantCompareOperand != 0x21)

// If using Mario's physics
#define MarioPhysics (PhysicsInstructionOpcode != 0x60)

#define GamesBeatenCount                 RAM(0xD29F)

#define VRAM_AddrTable                   RAMARRAY_CONST(0x6060, 62)

// GameText aliases some other labels, referenced in by GameTextOffsets
// GameTextOffsets contains 4 entries. WarpZone(Numbers) are referenced explicitly.
#define GameText                         RAMARRAY_CONST(0x6672, 39+31+11+36)
// TopStatusBarLine is mutable because the names are patched in PatchPlayerNamePal
#define TopStatusBarLine                 RAMARRAY(0x6672, 39)

#define WarpZone                         RAMARRAY_CONST(0x66E7, 37)
#define WarpZoneNumbers                  RAMARRAY_CONST(0x670C, 11)
#define GameTextOffsets                  RAMARRAY_CONST(0x6717, 4)

#define MetatileGraphics_Low             RAMARRAY_CONST(0x69E5, 4)
#define MetatileGraphics_High            RAMARRAY_CONST(0x69E9, 4)
#define ThankYouMessage                  RAMARRAY(0x6C3D, 20)

#define HalfwayPageNybbles               RAMARRAY(0x6FFD, 18)
#define StaircaseHeightData              RAMARRAY_CONST(0x78EC, 9)
#define StaircaseRowData                 RAMARRAY_CONST(0x78F5, 9)

#define LoopCmdWorldNumber               RAMARRAY_CONST(0x8C47, 12)
#define LoopCmdPageNumber                RAMARRAY_CONST(0x8C53, 12)
#define LoopCmdYPosition                 RAMARRAY_CONST(0x8C5F, 12)
#define MultiLoopCount                   RAMARRAY_CONST(0x8C6B, 12)
#define FlameYPosData                    RAMARRAY_CONST(0x91AE, 4)

#define BowserIdentities                 RAMARRAY_CONST(0xA376, 9)

#define EnemyGraphicsTable               RAMARRAY_CONST(0xB3ED, 258)
#define PlayerGraphicsTable              RAMARRAY_CONST(0xBAF2, 208)
#define FileCount                        RAMARRAY_CONST(0xC0F0, 4)
#define DiskErrorMainMsg                 RAMARRAY(0xC149, 21)
#define DiskErrorMsgOffsets              RAMARRAY_CONST(0xC15E, 4)
#define DiskErrorMsgs                    RAMARRAY_CONST(0xC162, 32)

#define WorldAddrOffsets                 RAMARRAY_CONST(0xC357, 9)
#define AreaAddrOffsets                  RAMARRAY_CONST(0xC360, 0x28)
#define AreaDataOfsLoopback              RAMARRAY_CONST(0xC388, 12)
#define EnemyAddrHOffsets                RAMARRAY_CONST(0xC394, 4)
#define EnemyDataAddrs                   RAMARRAY_CONST(0xC398, 104)
#define AreaDataHOffsets                 RAMARRAY_CONST(0xC400, 4)
#define AreaDataAddrs                    RAMARRAY_CONST(0xC404, 106)
#define MenuCursorTemplate               RAMARRAY(0xC511, 7)
#define MenuCursorTiles                  RAMARRAY_CONST(0xC518, 3)
#define DemoActionData                   RAMARRAY_CONST(0xC530, 17)
#define DemoTimingData                   RAMARRAY_CONST(0xC541, 18)
#define PlayerNameMario                  RAMARRAY_CONST(0xC5EB, 5)
#define PlayerNameLuigi                  RAMARRAY_CONST(0xC5F0, 5)
#define TitleScreenGfxData               RAMARRAY(0xC62B, 357)

#define MusicHeaderData                  RAMARRAY_CONST(0xD949, 0xD9EF - 0xD949)

#define MusicLengthLookupTbl             RAMARRAY_CONST(0xDF66, 48)

#define EndOfCastleMusicEnvData          RAMARRAY_CONST(0xDF96, EndOfCastleMusicEnvData_IntendedLength+1)
#define AreaMusicEnvData                 RAMARRAY_CONST(0xDF9A, AreaMusicEnvData_IntendedLength+1)
#define WaterEventMusEnvData             RAMARRAY_CONST(0xDFA2, WaterEventMusicEnvData_IntendedLength+1)

#define LeavesYPos                       RAMARRAY(0xC52C, 12)
#define LeavesXPos                       RAMARRAY(0xC538, 12)
#define FlashMRSpriteDataOfs             RAMARRAY_CONST(0xC7A1, 7)
#define MRSpriteDataOfs                  RAMARRAY_CONST(0xC7A7, 8)
#define MRetainerYPos                    RAMARRAY_CONST(0xC7AE, 8)
#define MRetainerXPos                    RAMARRAY_CONST(0xC7B5, 8)
#define EndPlayerName_Mario              RAMARRAY_CONST(0xC84E, 5)
#define EndPlayerName_Luigi              RAMARRAY_CONST(0xC853, 5)
#define ThankYouMessageFinal             RAMARRAY(0xC893, 24)
#define HurrahMsg                        RAMARRAY(0xC8D7, 20)
#define ModTableData                     RAMARRAY_CONST(0xCF86, 32)
#define AltSound_MusicHeaderOffsetData   RAMARRAY_CONST(0xCFFA, 11)
#define AltSound_MusicHeaderData         RAMARRAY_CONST(0xD005, 48)
#define FDSFreqLookupTbl                 RAMARRAY_CONST(0xD200, 60)
#define VictoryMusEnvData                RAMARRAY_CONST(0xD23C, 17)
#define WaveformHeaderOffsets            RAMARRAY_CONST(0xD24C, 2)
#define WaveformHeaderData               RAMARRAY_CONST(0xD24E, 16)
#define AltSound_MusicLengthLookupTbl    RAMARRAY_CONST(0xD28F, 16)
#define AltHard_EnemyAddrHOffsets        RAMARRAY_CONST(0xC372, 4)
#define AltHard_EnemyDataAddrs           RAMARRAY_CONST(0xC376, 42)
#define AltHard_AreaDataHOffsets         RAMARRAY_CONST(0xC3A0, 4)
#define AltHard_AreaDataAddrs            RAMARRAY_CONST(0xC3A4, 42)
#define AtoDHalfwayPages                 RAMARRAY_CONST(0xC3CE, 8)


#endif

