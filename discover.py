with open('smb.nes', 'rb') as f:
    rom = f.read()[16:]

with open('smb1.fds', 'rb') as f:
    fdsrom = f.read()

name_to_data = {}

def LOAD(name, addr, size):
    addr -= 0x8000
    name_to_data[name] = rom[addr:addr+size]

EndOfCastleMusicEnvData_IntendedLength = 4
AreaMusicEnvData_IntendedLength = 8
WaterEventMusicEnvData_IntendedLength = 40

LOAD('VRAM_AddrTable_Low',               0x805A, 19)
LOAD('VRAM_AddrTable_High',              0x806D, 19)
LOAD('DemoActionData',                   0x8340, 21)
LOAD('DemoTimingData',                   0x8355, 22)
LOAD('WarpZoneNumbers',                  0x87F2, 12)

LOAD('HalfwayPageNybbles',               0x91BD, 16)
LOAD('StaircaseHeightData',              0x9AA5, 9)
LOAD('StaircaseRowData',                 0x9AAE, 9)
LOAD('AreaDataOfsLoopback',              0x9BF8, 11)
LOAD('WorldAddrOffsets',                 0x9CB4, 8)
LOAD('AreaAddrOffsets',                  0x9CBC, 0x24)
LOAD('EnemyAddrHOffsets',                0x9CE0, 4)
LOAD('EnemyDataAddrLow',                 0x9CE4, 34)
LOAD('EnemyDataAddrHigh',                0x9D06, 34)
LOAD('AreaDataHOffsets',                 0x9D28, 4)
LOAD('AreaDataAddrLow',                  0x9D2C, 34)
LOAD('AreaDataAddrHigh',                 0x9D4E, 34)
LOAD('Hidden1UpCoinAmts',                0xB2C2, 8)

LOAD('LoopCmdWorldNumber',               0xC06B, 11)
LOAD('LoopCmdPageNumber',                0xC076, 11)
LOAD('LoopCmdYPosition',                 0xC081, 11)

LOAD('BowserIdentities',                 0xD736, 8)

LOAD('EnemyGraphicsTable',               0xE73E, 258)

LOAD('MusicHeaderData',                  0xF90D, 20)    # make it small enough to not overlap addresses
LOAD('MusicLengthLookupTbl',             0xFF66, 48)

LOAD('EndOfCastleMusicEnvData',          0xFF96, EndOfCastleMusicEnvData_IntendedLength+1)
LOAD('AreaMusicEnvData',                 0xFF9A, AreaMusicEnvData_IntendedLength+1)
LOAD('WaterEventMusEnvData',             0xFFA2, WaterEventMusicEnvData_IntendedLength+1)

# for name,data in name_to_data.items():
#     print(f'{name}')
#     print('    ' + ''.join([f'{x:02X}' for x in data]))

for name,data in name_to_data.items():
    try:
        idx = fdsrom.index(data)
    except ValueError:
        print(f'Not found: {name}')
        continue

    if idx >= 0x616e:
        idx = idx - 0x616e + 0xa000
    elif idx >= 0x215d:
        idx = idx - 0x215d + 0x6000

    print(f'  {name}: {idx:04X}')

    try:
        idx = fdsrom.index(data, idx+1)
    except ValueError:
        continue

    print(f'Ambiguity for {name}!')
