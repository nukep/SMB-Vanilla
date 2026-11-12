#ifndef SMBCORE_CONSTS_REDEFS_H
#define SMBCORE_CONSTS_REDEFS_H

// Common

#define get_DemoActionData(i)                 ASSETDATA(DemoActionData, i)
#define get_DemoTimingData(i)                 ASSETDATA(DemoTimingData, i)
#define get_WarpZoneNumbers(i)                ASSETDATA(WarpZoneNumbers, i)
#define get_MetatileGraphics_Low(i)           ASSETDATA(MetatileGraphics_Low, i)
#define get_MetatileGraphics_High(i)          ASSETDATA(MetatileGraphics_High, i)

#define get_HalfwayPageNybbles(i)             ASSETDATA(HalfwayPageNybbles, i)
#define get_StaircaseHeightData(i)            ASSETDATA(StaircaseHeightData, i)
#define get_StaircaseRowData(i)               ASSETDATA(StaircaseRowData, i)
#define get_AreaDataOfsLoopback(i)            ASSETDATA(AreaDataOfsLoopback, i)

#define get_WorldAddrOffsets(i)               ASSETDATA(WorldAddrOffsets, i)
#define get_AreaAddrOffsets(i)                ASSETDATA(AreaAddrOffsets, i)
#define get_EnemyAddrHOffsets(i)              ASSETDATA(EnemyAddrHOffsets, i)
#define get_AreaDataHOffsets(i)               ASSETDATA(AreaDataHOffsets, i)

#define get_LoopCmdWorldNumber(i)             ASSETDATA(LoopCmdWorldNumber, i)
#define get_LoopCmdPageNumber(i)              ASSETDATA(LoopCmdPageNumber, i)
#define get_LoopCmdYPosition(i)               ASSETDATA(LoopCmdYPosition, i)

#define get_BowserIdentities(i)               ASSETDATA(BowserIdentities, i)

#define get_EnemyGraphicsTable(i)             ASSETDATA(EnemyGraphicsTable, i)

#define get_MusicHeaderData(i)                ASSETDATA(MusicHeaderData, i)
#define get_MusicLengthLookupTbl(i)           ASSETDATA(MusicLengthLookupTbl, i)

#define get_EndOfCastleMusicEnvData(i)        ASSETDATA(EndOfCastleMusicEnvData, i)
#define get_AreaMusicEnvData(i)               ASSETDATA(AreaMusicEnvData, i)
#define get_WaterEventMusEnvData(i)           ASSETDATA(WaterEventMusEnvData, i)


// SMB1 only

#ifdef SMB1_MODE
#define get_VRAM_AddrTable_Low(i)             ASSETDATA(VRAM_AddrTable_Low, i)
#define get_VRAM_AddrTable_High(i)            ASSETDATA(VRAM_AddrTable_High, i)
#define get_AreaDataAddrLow(i)                ASSETDATA(AreaDataAddrLow, i)
#define get_AreaDataAddrHigh(i)               ASSETDATA(AreaDataAddrHigh, i)
#define get_EnemyDataAddrLow(i)               ASSETDATA(EnemyDataAddrLow, i)
#define get_EnemyDataAddrHigh(i)              ASSETDATA(EnemyDataAddrHigh, i)
#define get_Hidden1UpCoinAmts(i)              ASSETDATA(Hidden1UpCoinAmts, i)
#endif


// SMB2J only

#ifdef SMB2J_MODE
#define get_ThankYouMessage(i)                ASSETDATA(ThankYouMessage, i)
#define get_MenuCursorTemplate(i)             ASSETDATA(MenuCursorTemplate, i)
#define get_TitleScreenGfxData(i)             ASSETDATA(TitleScreenGfxData, i)
#define get_ThankYouMessageFinal(i)           ASSETDATA(ThankYouMessageFinal, i)
#define get_HurrahMsg(i)                      ASSETDATA(HurrahMsg, i)

#define set_ThankYouMessage(i, v)             ASSETDATA_SET(ThankYouMessage, i, v)
#define set_MenuCursorTemplate(i, v)          ASSETDATA_SET(MenuCursorTemplate, i, v)
#define set_TitleScreenGfxData(i, v)          ASSETDATA_SET(TitleScreenGfxData, i, v)
#define set_ThankYouMessageFinal(i, v)        ASSETDATA_SET(ThankYouMessageFinal, i, v)
#define set_HurrahMsg(i, v)                   ASSETDATA_SET(HurrahMsg, i, v)

#define get_VRAM_AddrTable(i)                 ASSETDATA(VRAM_AddrTable, i)

#define get_MultiLoopCount(i)                 ASSETDATA(MultiLoopCount, i)

#define get_EnemyDataAddrs(i)                 ASSETDATA(EnemyDataAddrs, i)
#define get_AreaDataAddrs(i)                  ASSETDATA(AreaDataAddrs, i)
#define get_MenuCursorTiles(i)                ASSETDATA(MenuCursorTiles, i)
#define get_PlayerNameMario(i)                ASSETDATA(PlayerNameMario, i)
#define get_PlayerNameLuigi(i)                ASSETDATA(PlayerNameLuigi, i)

#define get_EndPlayerName_Mario(i)            ASSETDATA(EndPlayerName_Mario, i)
#define get_EndPlayerName_Luigi(i)            ASSETDATA(EndPlayerName_Luigi, i)
#define get_ModTableData(i)                   ASSETDATA(ModTableData, i)
#define get_MusicHeaderData_smb2jalt(i)       ASSETDATA(MusicHeaderData_smb2jalt, i)
#define get_VictoryMusEnvData(i)              ASSETDATA(VictoryMusEnvData, i)
#define get_WaveformEntries(i)                ASSETDATA(WaveformEntries, i)
#define get_AltSound_MusicLengthLookupTbl(i)  ASSETDATA(AltSound_MusicLengthLookupTbl, i)
#define get_AltHard_EnemyAddrHOffsets(i)      ASSETDATA(AltHard_EnemyAddrHOffsets, i)
#define get_AltHard_EnemyDataAddrs(i)         ASSETDATA(AltHard_EnemyDataAddrs, i)
#define get_AltHard_AreaDataHOffsets(i)       ASSETDATA(AltHard_AreaDataHOffsets, i)
#define get_AltHard_AreaDataAddrs(i)          ASSETDATA(AltHard_AreaDataAddrs, i)
#define get_AtoDHalfwayPages(i)               ASSETDATA(AtoDHalfwayPages, i)

#define get_WorldAddrOffsets_wAtoD(i)         ASSETDATA(WorldAddrOffsets_wAtoD, i)
#define get_AreaAddrOffsets_wAtoD(i)          ASSETDATA(AreaAddrOffsets_wAtoD, i)
#define get_EnemyAddrHOffsets_wAtoD(i)        ASSETDATA(EnemyAddrHOffsets_wAtoD, i)
#define get_EnemyDataAddrs_wAtoD(i)           ASSETDATA(EnemyDataAddrs_wAtoD, i)
#define get_AreaDataHOffsets_wAtoD(i)         ASSETDATA(AreaDataHOffsets_wAtoD, i)
#define get_AreaDataAddrs_wAtoD(i)            ASSETDATA(AreaDataAddrs_wAtoD, i)

#endif

#endif
