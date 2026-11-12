The rom_ptr() calls should be removed.
A few reasons:
- They depend on the exact variant of the ROM: SMB1, SMB2J, SMB1 FDS (to be added later).
- They depend on which files are loaded in SMB2J. Most notably, SM2DATA4 overwrites data used to load the hard worlds.

To actually do this, we have to parse the ROM at runtime.
We could also bake the offsets in the code, but that doesn't bode well for SMB1 FDS. It also goes against the "make sure level-editable data works" goal.

Where rom_ptr() occurs:

```c
    // Sound engine
    const u8 off = get_MusicHeaderData(param_1 - 1);
    const u8 lo  = get_MusicHeaderData(off + 1);
    const u8 hi  = get_MusicHeaderData(off + 2);
    const u16 addr = (hi << 8) | lo;
    MusicData = rom_ptr(addr);


    // Area - metatiles
    const u8 lo = get_MetatileGraphics_Low(mt >> 6);
    const u8 hi = get_MetatileGraphics_High(mt >> 6);
    const u8 *data = rom_ptr((hi << 8) | lo);


    // Area - EnemyData
#ifdef SMB1_MODE
    const u8 off = get_EnemyAddrHOffsets_select(area_type) + loffset;
    const u8 lo = get_EnemyDataAddrLow(off);
    const u8 hi = get_EnemyDataAddrHigh(off);
#endif
#ifdef SMB2J_MODE
    const u8 off = (get_EnemyAddrHOffsets_select(area_type) + loffset) * 2;
    const u8 lo = get_EnemyDataAddrs_select(off);
    const u8 hi = get_EnemyDataAddrs_select(off + 1);
#endif
    const u16 addr = (hi << 8) | lo;
    EnemyData = rom_ptr(addr);


    // Area - AreaData
#ifdef SMB1_MODE
    const u8 off = get_AreaDataHOffsets_select(area_type) + loffset;
    const u8 lo = get_AreaDataAddrLow(off);
    const u8 hi = get_AreaDataAddrHigh(off);
#endif
#ifdef SMB2J_MODE
    const u8 off = (get_AreaDataHOffsets_select(area_type) + loffset) * 2;
    const u8 lo = get_AreaDataAddrs_select(off);
    const u8 hi = get_AreaDataAddrs_select(off + 1);
#endif
    const u16 addr = (hi << 8) | lo;
    AreaData = rom_ptr(addr);


    // Area - EnemyData (SMB2J)
    const u8 off = get_AltHard_EnemyAddrHOffsets(area_type) + loffset;
    const u8 lo = get_AltHard_EnemyDataAddrs((u8)(off * 2));
    const u8 hi = get_AltHard_EnemyDataAddrs((u8)(off * 2) + 1);
    const u16 addr = (hi << 8) | lo;
    EnemyData = rom_ptr(addr);


    // Area - AreaData (SMB2J)
    const u8 off = (get_AltHard_AreaDataHOffsets(area_type) + loffset) * 2;
    const u8 lo = get_AltHard_AreaDataAddrs(off);
    const u8 hi = get_AltHard_AreaDataAddrs(off + 1);
    const u16 addr = (hi << 8) | lo;
    AreaData = rom_ptr(addr);


    // VRAM addr ctrl
    const u8 hi = get_VRAM_AddrTable_High(addr_ctrl);
    const u8 lo = get_VRAM_AddrTable_Low(addr_ctrl);
    const u16 addr = (hi << 8) | lo;
    return rom_ptr(addr);


    // Sound engine (SMB2J)
    const u8 off = get_MusicHeaderData_smb2jalt(y - 1);
    const u8 lo        = get_MusicHeaderData_smb2jalt(off + 1);
    const u8 hi        = get_MusicHeaderData_smb2jalt(off + 2);
    const u16 addr = (hi << 8) | lo;
    MusicData = rom_ptr(addr);


    // Sound engine (SMB2J)
    const u8 data_offset = get_WaveformEntries(header_offset);
    u8 lo = get_WaveformEntries(data_offset);
    u8 hi = get_WaveformEntries(data_offset + 1);
    const u8 *waveform_data = rom_ptr((hi << 8) | lo);
    lo = get_WaveformEntries(data_offset + 3);
    hi = get_WaveformEntries(data_offset + 4);
    FDSSND_VolumeEnvData = rom_ptr((hi << 8) | lo);
    lo = get_WaveformEntries(data_offset + 5);
    hi = get_WaveformEntries(data_offset + 6);
    FDSSND_SweepModData = rom_ptr((hi << 8) | lo);

```
