#ifndef SMBCORE_ASSET_DATA_H
#define SMBCORE_ASSET_DATA_H

#include "base.h"

struct SMB_asset_data_boundedarray {
  const u8 *data;
  usize size;
};

struct SMB_asset_data_boundedarray_mutable {
  u8 *data;
  usize size;
};

struct SMB_asset_data {
  struct SMB_asset_data_boundedarray array_VRAM_AddrTable_Low;
  struct SMB_asset_data_boundedarray array_VRAM_AddrTable_High;
  struct SMB_asset_data_boundedarray array_DemoActionData;
  struct SMB_asset_data_boundedarray array_DemoTimingData;
  struct SMB_asset_data_boundedarray array_WarpZoneNumbers;
  struct SMB_asset_data_boundedarray array_MetatileGraphics_Low;
  struct SMB_asset_data_boundedarray array_MetatileGraphics_High;

  struct SMB_asset_data_boundedarray array_HalfwayPageNybbles;
  struct SMB_asset_data_boundedarray array_StaircaseHeightData;
  struct SMB_asset_data_boundedarray array_StaircaseRowData;
  struct SMB_asset_data_boundedarray array_AreaDataOfsLoopback;
  struct SMB_asset_data_boundedarray array_WorldAddrOffsets;
  struct SMB_asset_data_boundedarray array_AreaAddrOffsets;
  struct SMB_asset_data_boundedarray array_EnemyAddrHOffsets;
  struct SMB_asset_data_boundedarray array_EnemyDataAddrLow;
  struct SMB_asset_data_boundedarray array_EnemyDataAddrHigh;
  struct SMB_asset_data_boundedarray array_AreaDataHOffsets;
  struct SMB_asset_data_boundedarray array_AreaDataAddrLow;
  struct SMB_asset_data_boundedarray array_AreaDataAddrHigh;
  struct SMB_asset_data_boundedarray array_Hidden1UpCoinAmts;

  struct SMB_asset_data_boundedarray array_LoopCmdWorldNumber;
  struct SMB_asset_data_boundedarray array_LoopCmdPageNumber;
  struct SMB_asset_data_boundedarray array_LoopCmdYPosition;
  struct SMB_asset_data_boundedarray array_FlameYPosData;

  struct SMB_asset_data_boundedarray array_BowserIdentities;

  struct SMB_asset_data_boundedarray array_EnemyGraphicsTable;

  struct SMB_asset_data_boundedarray array_MusicHeaderData;
  struct SMB_asset_data_boundedarray array_MusicLengthLookupTbl;

  struct SMB_asset_data_boundedarray array_EndOfCastleMusicEnvData;
  struct SMB_asset_data_boundedarray array_AreaMusicEnvData;
  struct SMB_asset_data_boundedarray array_WaterEventMusEnvData;


  // SMB2J only

  // VRAM addr ctrl memory
  struct SMB_asset_data_boundedarray_mutable array_ThankYouMessage;
  struct SMB_asset_data_boundedarray_mutable array_MenuCursorTemplate;
  struct SMB_asset_data_boundedarray_mutable array_TitleScreenGfxData;
  struct SMB_asset_data_boundedarray_mutable array_ThankYouMessageFinal;
  struct SMB_asset_data_boundedarray_mutable array_HurrahMsg;

  struct SMB_asset_data_boundedarray array_VRAM_AddrTable;

  struct SMB_asset_data_boundedarray array_MultiLoopCount;

  struct SMB_asset_data_boundedarray array_PlayerGraphicsTable;

  struct SMB_asset_data_boundedarray array_EnemyDataAddrs;
  struct SMB_asset_data_boundedarray array_AreaDataAddrs;
  struct SMB_asset_data_boundedarray array_MenuCursorTiles;
  struct SMB_asset_data_boundedarray array_PlayerNameMario;
  struct SMB_asset_data_boundedarray array_PlayerNameLuigi;

  struct SMB_asset_data_boundedarray array_FlashMRSpriteDataOfs;
  struct SMB_asset_data_boundedarray array_MRSpriteDataOfs;
  struct SMB_asset_data_boundedarray array_MRetainerYPos;
  struct SMB_asset_data_boundedarray array_MRetainerXPos;
  struct SMB_asset_data_boundedarray array_EndPlayerName_Mario;
  struct SMB_asset_data_boundedarray array_EndPlayerName_Luigi;
  struct SMB_asset_data_boundedarray array_ModTableData;
  struct SMB_asset_data_boundedarray array_MusicHeaderData_smb2jalt;
  struct SMB_asset_data_boundedarray array_VictoryMusEnvData;
  struct SMB_asset_data_boundedarray array_WaveformEntries;
  struct SMB_asset_data_boundedarray array_AltSound_MusicLengthLookupTbl;
  struct SMB_asset_data_boundedarray array_AltHard_EnemyAddrHOffsets;
  struct SMB_asset_data_boundedarray array_AltHard_EnemyDataAddrs;
  struct SMB_asset_data_boundedarray array_AltHard_AreaDataHOffsets;
  struct SMB_asset_data_boundedarray array_AltHard_AreaDataAddrs;
  struct SMB_asset_data_boundedarray array_AtoDHalfwayPages;
};

#endif
