#ifndef SMBCORE_CONSTS_REDEFS_H
#define SMBCORE_CONSTS_REDEFS_H

// Common

#define get_DemoActionData(i)                 CONSTDATA(DemoActionData, i)
#define get_DemoTimingData(i)                 CONSTDATA(DemoTimingData, i)
#define get_WarpZoneNumbers(i)                CONSTDATA(WarpZoneNumbers, i)
#define get_MetatileGraphics_Low(i)           CONSTDATA(MetatileGraphics_Low, i)
#define get_MetatileGraphics_High(i)          CONSTDATA(MetatileGraphics_High, i)

#define get_HalfwayPageNybbles(i)             CONSTDATA(HalfwayPageNybbles, i)
#define get_StaircaseHeightData(i)            CONSTDATA(StaircaseHeightData, i)
#define get_StaircaseRowData(i)               CONSTDATA(StaircaseRowData, i)
#define get_AreaDataOfsLoopback(i)            CONSTDATA(AreaDataOfsLoopback, i)

#define get_WorldAddrOffsets(i)               CONSTDATA(WorldAddrOffsets, i)
#define get_AreaAddrOffsets(i)                CONSTDATA(AreaAddrOffsets, i)
#define get_EnemyAddrHOffsets(i)              CONSTDATA(EnemyAddrHOffsets, i)
#define get_AreaDataHOffsets(i)               CONSTDATA(AreaDataHOffsets, i)

#define get_LoopCmdWorldNumber(i)             CONSTDATA(LoopCmdWorldNumber, i)
#define get_LoopCmdPageNumber(i)              CONSTDATA(LoopCmdPageNumber, i)
#define get_LoopCmdYPosition(i)               CONSTDATA(LoopCmdYPosition, i)

#define get_BowserIdentities(i)               CONSTDATA(BowserIdentities, i)

#define get_EnemyGraphicsTable(i)             CONSTDATA(EnemyGraphicsTable, i)

#define get_MusicHeaderData(i)                CONSTDATA(MusicHeaderData, i)
#define get_MusicLengthLookupTbl(i)           CONSTDATA(MusicLengthLookupTbl, i)

#define get_EndOfCastleMusicEnvData(i)        CONSTDATA(EndOfCastleMusicEnvData, i)
#define get_AreaMusicEnvData(i)               CONSTDATA(AreaMusicEnvData, i)
#define get_WaterEventMusEnvData(i)           CONSTDATA(WaterEventMusEnvData, i)


// SMB1 only

#ifdef SMB1_MODE
#define get_VRAM_AddrTable_Low(i)             CONSTDATA(VRAM_AddrTable_Low, i)
#define get_VRAM_AddrTable_High(i)            CONSTDATA(VRAM_AddrTable_High, i)
#define get_AreaDataAddrLow(i)                CONSTDATA(AreaDataAddrLow, i)
#define get_AreaDataAddrHigh(i)               CONSTDATA(AreaDataAddrHigh, i)
#define get_EnemyDataAddrLow(i)               CONSTDATA(EnemyDataAddrLow, i)
#define get_EnemyDataAddrHigh(i)              CONSTDATA(EnemyDataAddrHigh, i)
#define get_Hidden1UpCoinAmts(i)              CONSTDATA(Hidden1UpCoinAmts, i)
#define get_Smb1TitleScreenGfxData            CONSTDATA(Smb1TitleScreenGfxData, i)
#endif


// SMB2J only

#ifdef SMB2J_MODE
#define get_ThankYouMessage(i)                CONSTDATA(ThankYouMessage, i)
#define get_MenuCursorTemplate(i)             CONSTDATA(MenuCursorTemplate, i)
#define get_TitleScreenGfxData(i)             CONSTDATA(TitleScreenGfxData, i)
#define get_ThankYouMessageFinal(i)           CONSTDATA(ThankYouMessageFinal, i)
#define get_HurrahMsg(i)                      CONSTDATA(HurrahMsg, i)

#define set_ThankYouMessage(i, v)             CONSTDATA_SET(ThankYouMessage, i, v)
#define set_MenuCursorTemplate(i, v)          CONSTDATA_SET(MenuCursorTemplate, i, v)
#define set_TitleScreenGfxData(i, v)          CONSTDATA_SET(TitleScreenGfxData, i, v)
#define set_ThankYouMessageFinal(i, v)        CONSTDATA_SET(ThankYouMessageFinal, i, v)
#define set_HurrahMsg(i, v)                   CONSTDATA_SET(HurrahMsg, i, v)

#define get_VRAM_AddrTable(i)                 CONSTDATA(VRAM_AddrTable, i)

#define get_MultiLoopCount(i)                 CONSTDATA(MultiLoopCount, i)

#define get_EnemyDataAddrs(i)                 CONSTDATA(EnemyDataAddrs, i)
#define get_AreaDataAddrs(i)                  CONSTDATA(AreaDataAddrs, i)
#define get_MenuCursorTiles(i)                CONSTDATA(MenuCursorTiles, i)
#define get_PlayerNameMario(i)                CONSTDATA(PlayerNameMario, i)
#define get_PlayerNameLuigi(i)                CONSTDATA(PlayerNameLuigi, i)

#define get_EndPlayerName_Mario(i)            CONSTDATA(EndPlayerName_Mario, i)
#define get_EndPlayerName_Luigi(i)            CONSTDATA(EndPlayerName_Luigi, i)
#define get_ModTableData(i)                   CONSTDATA(ModTableData, i)
#define get_MusicHeaderData_smb2jalt(i)       CONSTDATA(MusicHeaderData_smb2jalt, i)
#define get_VictoryMusEnvData(i)              CONSTDATA(VictoryMusEnvData, i)
#define get_WaveformEntries(i)                CONSTDATA(WaveformEntries, i)
#define get_AltSound_MusicLengthLookupTbl(i)  CONSTDATA(AltSound_MusicLengthLookupTbl, i)
#define get_EnemyAddrHOffsets_wAtoD(i)        CONSTDATA(EnemyAddrHOffsets_wAtoD, i)
#define get_EnemyDataAddrs_wAtoD(i)           CONSTDATA(EnemyDataAddrs_wAtoD, i)
#define get_AreaDataHOffsets_wAtoD(i)         CONSTDATA(AreaDataHOffsets_wAtoD, i)
#define get_AreaDataAddrs_wAtoD(i)            CONSTDATA(AreaDataAddrs_wAtoD, i)
#define get_AtoDHalfwayPages(i)               CONSTDATA(AtoDHalfwayPages, i)

#endif

#endif
