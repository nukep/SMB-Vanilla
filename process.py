from collections import defaultdict

def init_lookups():
    info = {}

    def LOAD(name, addr, size):
        info[name] = (addr, size)

    EndOfCastleMusicEnvData_IntendedLength = 4
    AreaMusicEnvData_IntendedLength = 8
    WaterEventMusicEnvData_IntendedLength = 40

    LOAD('ThankYouMessage',                  0x6C3D, 20)
    LOAD('MenuCursorTemplate',               0xC511, 7)
    LOAD('TitleScreenGfxData',               0xC62B, 357)
    LOAD('ThankYouMessageFinal',             0xC893, 24)
    LOAD('HurrahMsg',                        0xC8D7, 20)

    LOAD('VRAM_AddrTable',                   0x6060, 62)

    LOAD('WarpZoneNumbers',                  0x670C, 11)

    LOAD('MetatileGraphics_Low',             0x69E5, 4)
    LOAD('MetatileGraphics_High',            0x69E9, 4)

    LOAD('HalfwayPageNybbles',               0x6FFD, 18)
    LOAD('StaircaseHeightData',              0x78EC, 9)
    LOAD('StaircaseRowData',                 0x78F5, 9)

    LOAD('LoopCmdWorldNumber',               0x8C47, 12)
    LOAD('LoopCmdPageNumber',                0x8C53, 12)
    LOAD('LoopCmdYPosition',                 0x8C5F, 12)
    LOAD('MultiLoopCount',                   0x8C6B, 12)

    LOAD('BowserIdentities',                 0xA376, 9)

    LOAD('EnemyGraphicsTable',               0xB3ED, 258)

    LOAD('WorldAddrOffsets',                 0xC357, 9)
    LOAD('AreaAddrOffsets',                  0xC360, 0x28)
    LOAD('AreaDataOfsLoopback',              0xC388, 12)
    LOAD('EnemyAddrHOffsets',                0xC394, 4)
    LOAD('EnemyDataAddrs',                   0xC398, 104)
    LOAD('AreaDataHOffsets',                 0xC400, 4)
    LOAD('AreaDataAddrs',                    0xC404, 106)
    LOAD('MenuCursorTiles',                  0xC518, 3)
    LOAD('DemoActionData',                   0xC530, 17)
    LOAD('DemoTimingData',                   0xC541, 18)
    LOAD('PlayerNameMario',                  0xC5EB, 5)
    LOAD('PlayerNameLuigi',                  0xC5F0, 5)

    LOAD('MusicHeaderData',                  0xD949, 0xD9EF - 0xD949)

    LOAD('MusicLengthLookupTbl',             0xDF66, 48)

    LOAD('EndOfCastleMusicEnvData',          0xDF96, EndOfCastleMusicEnvData_IntendedLength+1)
    LOAD('AreaMusicEnvData',                 0xDF9A, AreaMusicEnvData_IntendedLength+1)
    LOAD('WaterEventMusEnvData',             0xDFA2, WaterEventMusicEnvData_IntendedLength+1)

    LOAD('EndPlayerName_Mario',              0xC84E, 5)
    LOAD('EndPlayerName_Luigi',              0xC853, 5)
    LOAD('ModTableData',                     0xCF86, 32)
    LOAD('MusicHeaderData_smb2jalt',         0xCFFA, 59)
    LOAD('VictoryMusEnvData',                0xD23C, 17)
    LOAD('WaveformEntries',                  0xD24C, 18)
    LOAD('AltSound_MusicLengthLookupTbl',    0xD28F, 16)
    LOAD('AltHard_EnemyAddrHOffsets',        0xC372, 4)
    LOAD('AltHard_EnemyDataAddrs',           0xC376, 42)
    LOAD('AltHard_AreaDataHOffsets',         0xC3A0, 4)
    LOAD('AltHard_AreaDataAddrs',            0xC3A4, 42)
    LOAD('AtoDHalfwayPages',                 0xC3CE, 8)

    return info

with open('smb2j_lookup_file_use.txt', 'r') as f:
    contents = f.read()

lines = contents.split('\n')

name_to_files = defaultdict(lambda: set())

for line in lines:
    if not line: continue
    name, filenum = line.split()
    filenum = int(filenum)

    name_to_files[name].add(filenum)


info = init_lookups()

for name,fs in name_to_files.items():
    if len(fs) <= 1: continue

    l = ['_']*4
    for n in fs:
        l[n] = str(n)

    macroname = 'X' + ''.join(l)

    addr, size = info[name]

    print(f'{macroname}({name+",":32}0x{addr:04X}, {size})')
