#ifndef SMBCORE_ASSET_DATA_REDEFS_H
#define SMBCORE_ASSET_DATA_REDEFS_H

// Common

#define DemoActionData                        ASSETDATA(DemoActionData)
#define DemoTimingData                        ASSETDATA(DemoTimingData)
#define WarpZoneNumbers                       ASSETDATA(WarpZoneNumbers)
#define MetatileGraphics_Low                  ASSETDATA(MetatileGraphics_Low)
#define MetatileGraphics_High                 ASSETDATA(MetatileGraphics_High)

#define HalfwayPageNybbles                    ASSETDATA(HalfwayPageNybbles)
#define StaircaseHeightData                   ASSETDATA(StaircaseHeightData)
#define StaircaseRowData                      ASSETDATA(StaircaseRowData)
#define AreaDataOfsLoopback                   ASSETDATA(AreaDataOfsLoopback)
#define WorldAddrOffsets                      ASSETDATA(WorldAddrOffsets)
#define AreaAddrOffsets                       ASSETDATA(AreaAddrOffsets)
#define EnemyAddrHOffsets                     ASSETDATA(EnemyAddrHOffsets)
#define AreaDataHOffsets                      ASSETDATA(AreaDataHOffsets)

#define LoopCmdWorldNumber                    ASSETDATA(LoopCmdWorldNumber)
#define LoopCmdPageNumber                     ASSETDATA(LoopCmdPageNumber)
#define LoopCmdYPosition                      ASSETDATA(LoopCmdYPosition)
#define FlameYPosData                         ASSETDATA(FlameYPosData)

#define BowserIdentities                      ASSETDATA(BowserIdentities)

#define EnemyGraphicsTable                    ASSETDATA(EnemyGraphicsTable)

#define MusicHeaderData                       ASSETDATA(MusicHeaderData)
#define MusicLengthLookupTbl                  ASSETDATA(MusicLengthLookupTbl)

#define EndOfCastleMusicEnvData               ASSETDATA(EndOfCastleMusicEnvData)
#define AreaMusicEnvData                      ASSETDATA(AreaMusicEnvData)
#define WaterEventMusEnvData                  ASSETDATA(WaterEventMusEnvData)

#define EndOfCastleMusicEnvData_size          ASSETDATA_SIZE(EndOfCastleMusicEnvData#)
#define AreaMusicEnvData_size                 ASSETDATA_SIZE(AreaMusicEnvData#)
#define WaterEventMusEnvData_size             ASSETDATA_SIZE(WaterEventMusEnvData#)

// SMB1 only

#ifdef SMB1_MODE
#define VRAM_AddrTable_Low                    ASSETDATA(VRAM_AddrTable_Low)
#define VRAM_AddrTable_High                   ASSETDATA(VRAM_AddrTable_High)
#define AreaDataAddrLow                       ASSETDATA(AreaDataAddrLow)
#define AreaDataAddrHigh                      ASSETDATA(AreaDataAddrHigh)
#define EnemyDataAddrLow                      ASSETDATA(EnemyDataAddrLow)
#define EnemyDataAddrHigh                     ASSETDATA(EnemyDataAddrHigh)
#define Hidden1UpCoinAmts                     ASSETDATA(Hidden1UpCoinAmts)
#endif


// SMB2J only

#ifdef SMB2J_MODE
#define ThankYouMessage                       ASSETDATA(ThankYouMessage)
#define MenuCursorTemplate                    ASSETDATA(MenuCursorTemplate)
#define TitleScreenGfxData                    ASSETDATA(TitleScreenGfxData)
#define ThankYouMessageFinal                  ASSETDATA(ThankYouMessageFinal)
#define HurrahMsg                             ASSETDATA(HurrahMsg)

#define VRAM_AddrTable                        ASSETDATA(VRAM_AddrTable)

#define MultiLoopCount                        ASSETDATA(MultiLoopCount)

#define PlayerGraphicsTable                   ASSETDATA(PlayerGraphicsTable)

#define EnemyDataAddrs                        ASSETDATA(EnemyDataAddrs)
#define AreaDataAddrs                         ASSETDATA(AreaDataAddrs)
#define MenuCursorTiles                       ASSETDATA(MenuCursorTiles)
#define PlayerNameMario                       ASSETDATA(PlayerNameMario)
#define PlayerNameLuigi                       ASSETDATA(PlayerNameLuigi)

#define FlashMRSpriteDataOfs                  ASSETDATA(FlashMRSpriteDataOfs)
#define MRSpriteDataOfs                       ASSETDATA(MRSpriteDataOfs)
#define MRetainerYPos                         ASSETDATA(MRetainerYPos)
#define MRetainerXPos                         ASSETDATA(MRetainerXPos)
#define EndPlayerName_Mario                   ASSETDATA(EndPlayerName_Mario)
#define EndPlayerName_Luigi                   ASSETDATA(EndPlayerName_Luigi)
#define ModTableData                          ASSETDATA(ModTableData)
#define MusicHeaderData_smb2jalt              ASSETDATA(MusicHeaderData_smb2jalt)
#define VictoryMusEnvData                     ASSETDATA(VictoryMusEnvData)
#define WaveformEntries                       ASSETDATA(WaveformEntries)
#define AltSound_MusicLengthLookupTbl         ASSETDATA(AltSound_MusicLengthLookupTbl)
#define AltHard_EnemyAddrHOffsets             ASSETDATA(AltHard_EnemyAddrHOffsets)
#define AltHard_EnemyDataAddrs                ASSETDATA(AltHard_EnemyDataAddrs)
#define AltHard_AreaDataHOffsets              ASSETDATA(AltHard_AreaDataHOffsets)
#define AltHard_AreaDataAddrs                 ASSETDATA(AltHard_AreaDataAddrs)
#define AtoDHalfwayPages                      ASSETDATA(AtoDHalfwayPages)
#endif

#endif
