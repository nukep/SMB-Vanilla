The rom_ptr() calls should be removed.
A few reasons:
- They depend on the exact variant of the ROM: SMB1, SMB2J, SMB1 FDS (to be added later).
- They depend on which files are loaded in SMB2J. Most notably, SM2DATA4 overwrites data used to load the hard worlds.
- It helps us move towards different ways to deploy the game, with data pre-extracted.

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

get_MetatileGraphics_Low/High can just be brought in as data in the code.
Tile numbers themselves are referenced in the code, anyway.

So can get_VRAM_AddrTable_High/Low. We'd eventually want to convert these to higher-level draw calls, anyway.

Everything else is "level-editable" data.

I might have to bite the bullet now and properly parse all of these up-front.

The challenging ones are the area data, and the music data.


Area/Enemy Data (SMB1):
```c

    const u8 AreaPointer = get_AreaAddrOffsets_select((u8)(get_WorldAddrOffsets_select(WorldNumber) + AreaNumber));
    const u8 area_type = (AreaPointer & 0x60) >> 5;
    const u8 loffset = AreaPointer & 0x1f;

    const u8 off = get_EnemyAddrHOffsets_select(area_type) + loffset;
    const u8 lo = get_EnemyDataAddrLow(off);
    const u8 hi = get_EnemyDataAddrHigh(off);
    const u16 addr = (hi << 8) | lo;
    EnemyData = rom_ptr(addr);

    const u8 off = get_AreaDataHOffsets_select(area_type) + loffset;
    const u8 lo = get_AreaDataAddrLow(off);
    const u8 hi = get_AreaDataAddrHigh(off);
    const u16 addr = (hi << 8) | lo;
    AreaData = rom_ptr(addr);
```

If we have to extract the data from the ROM, it can be obtained by sweeping through Worlds 1-1 thru 8-4 for SMB1, and 36-1 for the Minus world.

I think for now, it's better/easier to lazy-load the data.
The implementation will just seek and read the ROM file.

Something like:

```c

// None of these are super structured.
// But they at least point to the right places.

struct SMB_music_pattern {
    u8 *note_length_lookups;
    u8 *note_length_lookups_faster;
    u8 *triangle;
    u8 *square1;
    u8 *square2;
    u8 *noise;
};

struct SMB_area {
    u8 *area_data;
    u8 *enemy_data;
};

bool load_area(struct SMB_area *area, u8 world, u8 area);

bool load_music_pattern(struct SMB_music_pattern *music_pattern, u8 pattern_number);

```


The above data has to be managed by something like SMB_state.
Because it ties in with the straegy for loading the ROM.

I might just have to put it *wherever*, and consider it technical debt.
Everything's everywhere right now. A future task can organize it all.

It should also write the results to a caller-owned struct, rather than returning a managed pointer.
This is mostly because I don't want the library to manage even more state when it doesn't actually need to.

I want to change `AreaPointer` to `struct SMB_area LoadedArea`.
But there's an occurrence in ProcLoopCommand that makes this annoying.

```c
AreaPointer = EnemyData[(u8)(EnemyDataOffset + 1)];
```

The area pointer is set from the EnemyData in the level, and not through the usual lookups that depend on WorldNumber and AreaNumber.

Workaround is to make another function (for now):

```c
SMB_BOOLFUNC bool SMB_state_load_area_from_areapointer(struct SMB_state *state, struct SMB_area *dest, u8 area_pointer);
```

Tech debt is-a-pilin'.

There's now a sequencing error with loading World 5-1 in SMB2J.
The `load_area()` call happens before SM2DATA2 is loaded.
When the player dies and the level restarts, it loads the correct data.
It's caused by `rom_ptr()` resolving to SM2MAIN, which is called earlier in this rewrite.

Files for worlds:
SM2MAIN: Worlds 1-4
SM2DATA2: Worlds 5-8
SM2DATA3: World 9
SM2DATA4: Worlds A-D

I don't believe there's a way to exploit out-of-bounds areas in SMB2J right now, or loading certain worlds before loading their respective files.
If there were, it'd make this harder.
It might be possible, but supporting such glitches can be a future "enhancement".

GameModeDiskRoutines will load SM2DATA2 if playing World 5-1 or greater.
This is always run at the start of new levels.

A philosophy of this port is to make assumptions in the code based on the original ROM data. It allows opportunities to simplify logic for the benefit of readability and understanding the original intent. The tradeoff is that modified ROM data won't always behave as it would in the originals.

There are remnants of the area loading logic I want to eliminate.
I want to get rid of `AreaAddrsLOffset`, which is derived from which area is loaded. But it's used for warp zones, and my SMB2J movies actually don't cover every warp zone.
I'll need to defer this until I have full coverage.


LoadAreaPointer() is often followed by InitializeArea().

InitializeArea() is always followed by LoadAreaPointer(), with one exception:
- GameMode(), OperMode == OM_UNK_1, OperMode_Task == OMT_1_UNK_0


LoadAreaPointer() is just a way to queue up loading the actual area at a later time.
It also sets AreaType, which is unread between that and the next write.

AreaAddrOffsets[WorldAddrOffsets[world] + area]

Remaining TODO:
- Set button inputs with SMB_state_set_buttons()
- Remove joy1 and joy2 callbacks
- Support SMB2J extra tile patterns for ending in new API
- Remove update_pattern_tables callback
- Fix SMB1 title screen. Broken because game logic doesn't write title screen data to PPU anymore.
- Look at music and rom_ptr
- Fully parse area and music data (will probably be done at a later date)

