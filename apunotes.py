# Adapted from: https://www.nesdev.org/wiki/APU_period_table

import sys
import math

master_clock_ntsc_hz = 21477272
# master_clock_ntsc_hz = 236.25 / 11 * 1e6
master_clock_pal_hz  = 26601712.5


note_letters = '''C_ C# D_ D# E_ F_ F# G_ G# A_ A# B_'''.split()

def period_ntsc_to_freq(p):
    return master_clock_ntsc_hz / (2 * 6 * 16) / (p + 1)

def period_ntsc_to_midinote(p):
    freq = period_ntsc_to_freq(p)
    a4_midinote = 69

    return math.log2(freq / 440)*12 + a4_midinote

def period_pal_to_freq(p):
    return master_clock_pal_hz / (2 * 8 * 16) / (p + 1)

def period_pal_to_midinote(p):
    freq = period_pal_to_freq(p)
    a4_midinote = 69

    return math.log2(freq / 440)*12 + a4_midinote

def midinote_to_notation(n):
    n = n - 12
    octave = n // 12
    letter = note_letters[n % 12]
    return f'{letter}{octave}'

freq_ntsc = [
  0x0088, 0x002f, 0x0000,
  0x02a6, 0x0280, 0x025c, 0x023a,
  0x021a, 0x01df, 0x01c4, 0x01ab,
  0x0193, 0x017c, 0x0167, 0x0153,
  0x0140, 0x012e, 0x011d, 0x010d,
  0x00fe, 0x00ef, 0x00e2, 0x00d5,
  0x00c9, 0x00be, 0x00b3, 0x00a9,
  0x00a0, 0x0097, 0x008e, 0x0086,
  0x0077, 0x007e, 0x0071, 0x0054,
  0x0064, 0x005f, 0x0059, 0x0050,
  0x0047, 0x0043, 0x003b, 0x0035,
  0x002a, 0x0023, 0x0475, 0x0357,
  0x02f9, 0x02cf, 0x01fc, 0x006a,
]

freq_pal = [
  0x0088, 0x002b, 0x0000,
  0x0272, 0x024f, 0x022e, 0x020e,
  0x01f1, 0x01ba, 0x01a1, 0x018a,
  0x0174, 0x015f, 0x014b, 0x0139,
  0x0127, 0x0117, 0x0107, 0x00f8,
  0x00ea, 0x00dd, 0x00d1, 0x00c5,
  0x00ba, 0x00af, 0x00a5, 0x009c,
  0x0094, 0x008b, 0x0083, 0x007c,
  0x006e, 0x0074, 0x0068, 0x004e,
  0x005c, 0x0058, 0x0052, 0x004a,
  0x0042, 0x003e, 0x0036, 0x0031,
  0x0027, 0x0020, 0x041d, 0x0315,
  0x02be, 0x0298, 0x01d5, 0x0062,
]

def main():
    for i,(pntsc, ppal) in enumerate(zip(freq_ntsc, freq_pal)):
        midinote_ntsc = period_ntsc_to_midinote(pntsc)
        midinote_pal = period_pal_to_midinote(ppal)

        offsetby_ntsc = midinote_ntsc - round(midinote_ntsc)
        offsetby_cents_ntsc = round(offsetby_ntsc*100)
        notation_ntsc = midinote_to_notation(round(midinote_ntsc))

        offsetby_pal = midinote_pal - round(midinote_pal)
        offsetby_cents_pal = round(offsetby_pal*100)
        notation_pal = midinote_to_notation(round(midinote_pal))

        if notation_ntsc != notation_pal:
            print(f'different: {notation_ntsc} {offsetby_cents_ntsc:+4} cents NTSC  {notation_pal} {offsetby_cents_pal:+4} cents PAL')
        else:
            symbol = notation_ntsc.upper().replace('#', 's')
            symbol = 'NOTE_' + symbol + ','
            print(f'{symbol:12} // {notation_ntsc}  {offsetby_cents_ntsc:+4} cents NTSC  {offsetby_cents_pal:+4} cents PAL')


if __name__=='__main__':
    main()
