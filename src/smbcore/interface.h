#ifndef SMBCORE_INTERFACE_H
#define SMBCORE_INTERFACE_H

#include "api.h"
#include "base.h"
#include "vars.h"

struct ppu_state {
  u16 scroll_x;
  u16 scroll_y;
  bool screen_on;
};

struct SMB_assets {
  const struct SMB_istream_class *stream;
  void *stream_userdata;
  int which_game;

  size_t smb1_prg_offset;
  size_t smb1_chr_offset;

  size_t smb2j_char1_offset;
  size_t smb2j_char2_offset;
  size_t smb2j_main_offset;
  size_t smb2j_data2_offset;
  size_t smb2j_data3_offset;
  size_t smb2j_data4_offset;
};

struct SMB_state {
  u8 rammem[0x10000];
  u8 chrrom[0x2000];
  u8 ppuram[0x4000];
  struct SMB_vars vars;
  int which_game;
  bool reset_occurred;
  u8 start_on_world;
  u8 start_on_level;

  struct SMB_state_options opts;
  struct ppu_state ppu;
};

// The singleton SMB_state used during the SMB_tick() invocation. This is considered internal and should not be used by callers of the library.
#ifdef THREAD_LOCAL_SMBSTATE
extern thread_local struct SMB_state *SMB_STATE;
#else
extern struct SMB_state *SMB_STATE;
#endif

#define RAM(offset) (SMB_STATE->rammem[offset])
#define RAM_bool(offset) (((bool*)SMB_STATE->rammem)[offset])
#define RAM_i8(offset) (((i8*)SMB_STATE->rammem)[offset])

#define VAR(name) (SMB_STATE->vars.name)
#define VAR_array(name) VAR(name)

#define PPURAM(offset) (SMB_STATE->ppuram[offset])
#define CHRROM(offset) (SMB_STATE->chrrom[offset])
#define RAM_CONST(offset) ((const u8)SMB_STATE->rammem[offset])

#ifdef SMB1_MODE
#  define SMB1_ONLY (true)
#  define SMB2J_ONLY (false)
#  define SMB1_2J_SWITCH(smb1, smb2j) (smb1)
#endif

#ifdef SMB2J_MODE
#  define SMB1_ONLY (false)
#  define SMB2J_ONLY (true)
#  define SMB1_2J_SWITCH(smb1, smb2j) (smb2j)
#endif

#define ssw SMB1_2J_SWITCH

#define PPU_STATE (SMB_STATE->ppu)

static inline const u8 * rom_ptr(const u16 addr) {
  if (unlikely(addr == 0)) {
    // Null pointer
    // We might get this on startup if RAM is uninitialized
    return 0;
  }

  if (unlikely(addr < 0x6000)) {
    warning("Attempt to resolve a pointer to non-ROM. Address: $%04X\n", addr);
  }

  return &RAM(addr);
}

// Array bounds checking is only available in C++
#ifndef __cplusplus
#  undef CHECK_ARRAY_BOUNDS
#endif

#ifndef CHECK_ARRAY_BOUNDS

// Access the RAM buffer directly, as pointers

#  define RAMARRAY(addr, length) (&RAM(addr))
#  define RAMARRAY_bool(addr, length) (&RAM_bool(addr))
#  define RAMARRAY_i8(addr, length) (&RAM_i8(addr))
#  define RAMARRAY_CONST(addr, length) ((const u8*)(&RAM(addr)))

#else

extern "C++" {

// Represents a byte (or byte-sized) array at a specific address.
template <typename T=u8>
class RamByteArray {
  static_assert(sizeof(T) == 1, "T must be byte-sized");

private:
  u16 addr;
  u16 length;
  int offset;

public:
  RamByteArray(u16 addr) : addr(addr), length(0), offset(0) {}
  RamByteArray(u16 addr, u16 length) : addr(addr), length(length), offset(0) {}
  RamByteArray(u16 addr, u16 length, int offset) : addr(addr), length(length), offset(offset) {}
  T &operator*() const {
    return *(T*)(&RAM(addr + offset));
  }
  T *operator&() const {
    return (T*)(&RAM(addr + offset));
  }
  RamByteArray<T> operator+(int i) const {
    // Adding an array by a constant gives another array.
    return RamByteArray<T>(addr, length, offset + i);
  }
  T &operator[](int i) const {
    const int idx = offset + i;
    // equivalent to LDA addr,X
    u16 eff = addr + idx;

    // TODO: account for zero-page wraparound for some variables.
    // some arrays in zero-page use addressing modes that wraparound, while others do not.
    //
    // e.g.
    //    b930: b9 d7 00  lda $00d7, y
    // and
    //    b9c5: b5 0f     lda $0f, x
    //
    // i haven't observed a wraparound ever happening in practice, but this should be verified

    if (length != 0) {
      if (unlikely(idx < 0 || idx >= length)) {
        warning("Out of bounds for array $%04X length %d. accessed $%04X[%d] (= $%04X)\n", addr, length, addr+offset, i, eff);
      }
    }

    return *(T*)(&RAM(eff));
  }
};

// Represents a byte array at a specific address.
// Read-only, can't write to these
class ConstRamByteArray {
private:
  u16 addr;
  u16 length;

public:
  ConstRamByteArray(u16 addr) : addr(addr), length(0) {}
  ConstRamByteArray(u16 addr, u16 length) : addr(addr), length(length) {}
  const u8 &operator*() const {
    return RAM(addr);
  }
  const u8 *operator&() const {
    return &RAM(addr);
  }
  const u8 &operator[](int i) const {
    // equivalent to LDA addr,X
    u16 eff = addr + i;

    if (length != 0) {
      if (unlikely(i < 0 || i >= length)) {
        warning("Out of bounds for array $%04X length %d. accessed $%04X[%d] (= $%04X)\n", addr, length, addr, i, eff);
      }
    }

    return RAM(eff);
  }
};

}

#define RAMARRAY(addr, length) RamByteArray<u8>(addr, length)
#define RAMARRAY_bool(addr, length) RamByteArray<bool>(addr, length)
#define RAMARRAY_i8(addr, length) RamByteArray<i8>(addr, length)
#define RAMARRAY_CONST(addr, length) ConstRamByteArray(addr, length)

#endif

static inline bool assets_read(struct SMB_assets *assets, size_t offset, u8 *buf, size_t size) {
  return assets->stream->read(assets->stream_userdata, offset, buf, size);
}
static inline bool assets_get_size(struct SMB_assets *assets, size_t *out) {
  return assets->stream->size(assets->stream_userdata, out);
}

static inline u8 smb2j_load_games_beaten() {
  if (SMB_STATE->opts.smb2j_load_games_beaten) {
    return SMB_STATE->opts.smb2j_load_games_beaten(SMB_STATE->opts.userdata);
  } else {
    return 0;
  }
}
static inline bool smb2j_save_games_beaten(u8 games_beaten) {
  if (SMB_STATE->opts.smb2j_save_games_beaten) {
    return SMB_STATE->opts.smb2j_save_games_beaten(SMB_STATE->opts.userdata, games_beaten);
  } else {
    return false;
  }
}

static inline void update_pattern_tables(struct SMB_state *state) {
  if (state->opts.update_pattern_tables) {
    state->opts.update_pattern_tables(state->opts.userdata, state->chrrom);
  }
}

static inline void update_palette(void) {
  if (SMB_STATE->opts.update_palette) {
    SMB_STATE->opts.update_palette(SMB_STATE->opts.userdata, &PPURAM(0x3F00));
  }
}

static inline bool can_draw_tile() {
  return SMB_STATE->opts.draw_tile != 0;
}

static inline void draw_tile(const struct SMB_tile tile) {
  if (SMB_STATE->opts.draw_tile) {
    SMB_STATE->opts.draw_tile(SMB_STATE->opts.userdata, tile);
  }
}

static inline void apu_write_register(u16 addr, u8 data) {
  if (SMB_STATE->opts.apu_write_register) {
    SMB_STATE->opts.apu_write_register(SMB_STATE->opts.userdata, addr, data);
  }
}
static inline void apu_end_frame() {
  if (SMB_STATE->opts.apu_end_frame) {
    SMB_STATE->opts.apu_end_frame(SMB_STATE->opts.userdata);
  }
}
static inline void joy1(struct SMB_buttons *buttons) {
  if (SMB_STATE->opts.joy1) {
    return SMB_STATE->opts.joy1(SMB_STATE->opts.userdata, buttons);
  } else {
    *buttons = (struct SMB_buttons){0};
  }
}
static inline void joy2(struct SMB_buttons *buttons) {
  if (SMB_STATE->opts.joy2) {
    return SMB_STATE->opts.joy2(SMB_STATE->opts.userdata, buttons);
  } else {
    *buttons = (struct SMB_buttons){0};
  }
}

#define APU_REG(name, addr) \
  static inline void name(u8 x) { apu_write_register(addr, x); }

APU_REG(apu_sq1_vol, 0x4000)
APU_REG(apu_sq1_sweep, 0x4001)
APU_REG(apu_sq1_lo, 0x4002)
APU_REG(apu_sq1_hi, 0x4003)
APU_REG(apu_sq2_vol, 0x4004)
APU_REG(apu_sq2_sweep, 0x4005)
APU_REG(apu_sq2_lo, 0x4006)
APU_REG(apu_sq2_hi, 0x4007)
APU_REG(apu_tri_linear, 0x4008)
APU_REG(apu_tri_lo, 0x400a)
APU_REG(apu_tri_hi, 0x400b)
APU_REG(apu_noise_vol, 0x400c)
APU_REG(apu_noise_lo, 0x400e)
APU_REG(apu_noise_hi, 0x400f)
APU_REG(apu_dmc_freq, 0x4010)
APU_REG(apu_dmc_raw, 0x4011)
APU_REG(apu_dmc_start, 0x4012)
APU_REG(apu_dmc_len, 0x4013)
APU_REG(apu_snd_chn, 0x4015)
APU_REG(apu_framecounter_ctrl, 0x4017)

APU_REG(fdssnd_volumectrl,   0x4080)
APU_REG(fdssnd_freqlow,      0x4082)
APU_REG(fdssnd_freqhigh,     0x4083)
APU_REG(fdssnd_sweepctrl,    0x4084)
APU_REG(fdssnd_sweepbias,    0x4085)
APU_REG(fdssnd_modfreqlow,   0x4086)
APU_REG(fdssnd_modfreqhigh,  0x4087)
APU_REG(fdssnd_modtblappend, 0x4088)
APU_REG(fdssnd_waveenablewr, 0x4089)

static inline void fdssnd_waveram(u8 offset, u8 x) {
  apu_write_register(0x4040 + offset, x);
}


#undef APU_REG

// A note about ppu_screen_on() and ppu_screen_off():
// This implements the behavior of writing to $2001 (aka. PPUMASK).
//
// in smb1 and smb2j, it's only ever:
// 0x06     (e.g. background and sprites disabled, leftmost column turned on)
// 0x00     (e.g. everything disabled)
// 0x1E     (e.g. background and sprites enabled, leftmost column turned on)
//
// Effectively, we evaluate this as a boolean "screen is on" or "screen is off" state.
// 0x18 is "enable background and sprites":
//   screen_on = (PPUMASK & 0x18) != 0
//
// The original SMB1 and SMB2J would keep track of the value in
// Mirror_PPU_CTRL_REG2 ($779), so it could modify the previous value
// and write it back to PPUMASK.
// This port optimizes this away entirely.

static inline void ppu_screen_on(void) {
  PPU_STATE.screen_on = true;
}

static inline void ppu_screen_off(void) {
  PPU_STATE.screen_on = false;
}

// A note about ppu_scroll_xy():
// This implements the behavior of
// - writing to $2000 (aka. PPUCTRL) for the nametable
// - writing to $2005 twice (aka. PPUSCROLL) for the 8-bit x/y offset

// Notes about PPUCTRL:
// Effectively, only the lower three bits of PPUCTRL matter.
// The first two bits are the nametable.
// The third bit was used exclusively in the UpdateScreen (update_screen) subroutine.
// Other details are discarded, such as the NMI enable flag.
//
// The original SMB1 and SMB2J would keep track of the value in
// Mirror_PPU_CTRL_REG1 ($778), so it could modify the previous value
// and write it back to PPUCTRL.
// This port optimizes this away entirely.

static inline void ppuscroll_xy(u16 x, u16 y) {
  PPU_STATE.scroll_x = x;
  PPU_STATE.scroll_y = x;
}

#endif

