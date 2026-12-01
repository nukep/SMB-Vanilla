#include "smbcore/api.h"
#include "smbcore/vars.h"
#include "smbcore/deserialize.h"
#include "movie.h"
#include "strutil.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#define log_error(...) (fprintf(stderr, "ERROR: "), fprintf(stderr, __VA_ARGS__), fprintf(stderr, "\n"))
#define log_info(...) (fprintf(stdout, "INFO: "), fprintf(stdout, __VA_ARGS__), fprintf(stdout, "\n"))

struct testrunner_userdata {
  struct SMB_romdata *romdata;
  struct SMB_state *smb_state;

  bool mode_failframe;
  int failframe_result;
};

u8 smb2j_load_games_beaten(void *userdata) {
  // A decent test value - lets us test Worlds A-D
  return 8;
}
bool smb2j_save_games_beaten(void *userdata, u8 games_beaten) {
  printf("Pretending to save game...");
  printf("Games beaten: %d\n", games_beaten);
  return true;
}

static usize calculate_vram_buffer_length(const u8 *data, usize maxsize) {
  const u8 *cur = data;

  // Guard against invalid reads
#define CHECK if (cur - data >= maxsize) { return maxsize; }

  while (true) {
    // Each draw buffer item has the format: <ppu_hi> <ppu_lo> <count> <data...>

    // If ppu_hi is 0, stop reading

    CHECK;
    if (*cur++ == 0) {
      return cur - data;
    }

    // ppu_lo
    cur++;

    CHECK;
    const u8 header = *cur++;

    const bool rle = header & 0x40;
    if (rle) {
      // data (1 byte for RLE)
      cur++;
    } else {
      const u8 count = header & 0x3f;
      cur += count;
    }
  }

#undef CHECK
}

u32 framecounter = 0;
bool REPORTED_VAR = false;

const int max_errorcount = 100;

int errorcount = 0;
bool printerrors = true;

static void report_var(const char *name, int expected, int actual) {
  if (printerrors) {
    fprintf(stderr, "Caused by frame %05d: Vars not equal: %s: 0x%02X expected vs 0x%02X actual\n",
            framecounter - 1, name, expected, actual);
    errorcount += 1;
    if (errorcount >= max_errorcount) {
      printerrors = false;
      fprintf(stderr, "Too many errors. Not printing any more...\n");
    }
    REPORTED_VAR = true;
  }
}

bool run_movie(struct SMB_movie *movie, struct testrunner_userdata *userdata, u32 upto_frame) {
  u8 ram[0x800];
  struct SMB_movie_buttons movie_buttons;

  struct SMB_vars movie_vars;

  const enum SMB_gamekind which_game = SMB_which_game(userdata->smb_state);

  while (SMB_movie_next(movie, &movie_buttons, ram)) {

    if (framecounter != 0) {
      // Don't compare the first frame, because the movie's ramseq's first frame occurs after Reset and before the first
      // NMI. SMB_tick calls Reset if it hasn't been called before. If we're here, then Reset has never been called.
      // Additionally, we can go without comparing it, as memory before the first NMI is not very interesting.

      struct SMB_vars *compareto = SMB_get_vars(userdata->smb_state);

      if (!SMB_deserialize_vars_from_nes(&movie_vars, &ram[0], sizeof(ram), which_game)) {
        return false;
      }

#define HANDLE_FAILFRAME() \
        if (userdata->mode_failframe) { \
          userdata->failframe_result = framecounter - 1; \
          return false; \
        } \

#define CMPVAR(name) \
      if (movie_vars.name != compareto->name) { \
        HANDLE_FAILFRAME(); \
        report_var(#name, movie_vars.name, compareto->name); \
      }
#define CMPVAR_BBOX(sname, idx, name, fname) \
      if (movie_vars.sname[idx].name.fname != compareto->sname[idx].name.fname) { \
        HANDLE_FAILFRAME(); \
        char namebuf[256]; \
        snprintf(namebuf, sizeof(namebuf), "%s[0x%02x].%s.%s", #sname, i, #name, #fname); \
        report_var(namebuf, movie_vars.sname[idx].name.fname, compareto->sname[idx].name.fname); \
      }
#define CMPVAR_ARRAY(name, len) \
      for (int i = 0; i < (len); i++) { \
        if (movie_vars.name[i] != compareto->name[i]) { \
          HANDLE_FAILFRAME(); \
          char namebuf[256]; \
          snprintf(namebuf, sizeof(namebuf), "%s[0x%02x]", #name, i); \
          report_var(namebuf, movie_vars.name[i], compareto->name[i]); \
        } \
      }

#define CMPVAR_SOAFIELD(name) \
      if (expected_item->name != actual_item->name) { \
        HANDLE_FAILFRAME(); \
        char namebuf[256]; \
        snprintf(namebuf, sizeof(namebuf), "%s[%02X].%s", varname, s_i, #name); \
        report_var(namebuf, expected_item->name, actual_item->name); \
      }

#define V_u8(name) CMPVAR(name);
#define V_i8(name) CMPVAR(name);
#define V_bool(name) CMPVAR(name);
#define V_u16(name) CMPVAR(name);
#define V_i16(name) CMPVAR(name);
#define V_u8_array(len, name) CMPVAR_ARRAY(name, len);
#define V_i8_array(len, name) CMPVAR_ARRAY(name, len);
#define V_u16_array(len, name) CMPVAR_ARRAY(name, len);
#define V_i16_array(len, name) CMPVAR_ARRAY(name, len);
#define V_bool_array(len, name) CMPVAR_ARRAY(name, len);

#define V_soa_u8(name) CMPVAR_SOAFIELD(name);
#define V_soa_i8(name) CMPVAR_SOAFIELD(name);
#define V_soa_bool(name) CMPVAR_SOAFIELD(name);
#define V_soa_u16(name) CMPVAR_SOAFIELD(name);
#define V_soa_i16(name) CMPVAR_SOAFIELD(name);

#define V_struct_begin(len, name, typ) \
  for (int s_i = 0; s_i < (len); s_i++) { \
    const char *varname = #name; \
    typ *expected_item = &movie_vars.name[s_i]; \
    typ *actual_item = &compareto->name[s_i]; \

#define V_struct_end }

      // If it's 5, it's drawing the title screen.
      // The original would use this area of memory, but this port does not.
      // The SMB1 title screen overwrites these in the original,
      // because the memory overlaps them.
      // This port doesn't touch them.
      // The original clears these by the next frame anyway.
      const bool drawing_titlescreen = movie_vars.VRAM_Buffer_AddrCtrl == 5;

      bool AltSoundEngineLoaded = false;
      bool Testrunner_Smb2jMemoryTainted = false;

      if (which_game == GAME_SMB2J) {
        AltSoundEngineLoaded = compareto->AltSoundEngineLoaded;
        Testrunner_Smb2jMemoryTainted = compareto->Testrunner_Smb2jMemoryTainted;
      }

#include "testrunner_cmpvals.inc"

#undef V_u8
#undef V_i8
#undef V_bool
#undef V_u16
#undef V_i16
#undef V_u8_array
#undef V_i8_array
#undef V_u16_array
#undef V_i16_array
#undef V_bool_array

      // Specialized comparisons

      // Check the specific VRAM buffer being used for drawing.
      // We check the lengths from the movies first, because anything beyond the last item is undefined memory
      if (movie_vars.VRAM_Buffer_AddrCtrl == 0) {
        usize vram_size = calculate_vram_buffer_length(&movie_vars.VRAM_Buffer1[0], 0x100);
        CMPVAR_ARRAY(VRAM_Buffer1, vram_size);
      } else if (movie_vars.VRAM_Buffer_AddrCtrl == 6) {
        usize vram_size = calculate_vram_buffer_length(&movie_vars.VRAM_Buffer2[0], 0x100);
        CMPVAR_ARRAY(VRAM_Buffer2, vram_size);
      }

      if (!drawing_titlescreen) {
        CMPVAR(Player.x_frac);
        CMPVAR(Player.y_frac);
        CMPVAR(Player.y_speed_frac)
      }

      CMPVAR(Player.bbox.tl_x);
      CMPVAR(Player.bbox.tl_y);
      CMPVAR(Player.bbox.br_x);
      CMPVAR(Player.bbox.br_y);

      for (int i = 0; i < 6; i++) {
        CMPVAR_BBOX(Actors, i, bbox, tl_x);
        CMPVAR_BBOX(Actors, i, bbox, tl_y);
        CMPVAR_BBOX(Actors, i, bbox, br_x);
        CMPVAR_BBOX(Actors, i, bbox, br_y);
      }

      for (int i = 0; i < 2; i++) {
        CMPVAR_BBOX(Fireballs, i, bbox, tl_x);
        CMPVAR_BBOX(Fireballs, i, bbox, tl_y);
        CMPVAR_BBOX(Fireballs, i, bbox, br_x);
        CMPVAR_BBOX(Fireballs, i, bbox, br_y);
      }

      for (int i = 0; i < 9; i++) {
        CMPVAR_BBOX(Miscs, i, bbox, tl_x);
        CMPVAR_BBOX(Miscs, i, bbox, tl_y);
        CMPVAR_BBOX(Miscs, i, bbox, br_x);
        CMPVAR_BBOX(Miscs, i, bbox, br_y);
      }

      // Sprites.
      // Skip tile/attr/X when Y >= 0xef. These are invisible. Still check for visibility.
      // Skip the X position for floatey numbers (this port changes them).
      for (int i = 0; i < 64; i++) {
        char namebuf[256];

        u8 y_raw = movie_vars.Sprite_Data[i*4 + 0];

        const bool visible = y_raw < 0xef;

        if (!visible) {
          // Make sure the port also makes it invisible

          u8 other_y_raw = compareto->Sprite_Data[i*4 + 0];
          const bool other_visible = other_y_raw < 0xef;
          if (visible != other_visible) {
            HANDLE_FAILFRAME();
            int off = i*4;
            snprintf(namebuf, sizeof(namebuf), "Sprite_Data[0x%02x].y", i);
            report_var(namebuf, movie_vars.Sprite_Data[off], compareto->Sprite_Data[off]);
          }

          continue;
        }

        u8 tile_raw = movie_vars.Sprite_Data[i*4 + 1];
        enum SMB_tilesprite tile;
        if (which_game == GAME_SMB1) {
          tile = SMB_tilesprite_deserialize_smb1(tile_raw);
        } else {
          tile = SMB_tilesprite_deserialize_smb2j(tile_raw);
        }

        bool is_floatey = false;

        switch (tile) {
        case STILE_SCORE_00:
        case STILE_SCORE_10:
        case STILE_SCORE_20:
        case STILE_SCORE_40:
        case STILE_SCORE_50:
        case STILE_SCORE_80:
        case STILE_SCORE_0:
        case STILE_SCORE_1UP_0:
        case STILE_SCORE_1UP_1:
          is_floatey = true;
          break;

        default:
          break;
        }

        int off = i*4;

        if (movie_vars.Sprite_Data[off] != compareto->Sprite_Data[off]) {
          HANDLE_FAILFRAME();
          snprintf(namebuf, sizeof(namebuf), "Sprite_Data[0x%02x].y", i);
          report_var(namebuf, movie_vars.Sprite_Data[off], compareto->Sprite_Data[off]);
        }

        off += 1;

        if (movie_vars.Sprite_Data[off] != compareto->Sprite_Data[off]) {
          HANDLE_FAILFRAME();
          snprintf(namebuf, sizeof(namebuf), "Sprite_Data[0x%02x].tile", i);
          report_var(namebuf, movie_vars.Sprite_Data[off], compareto->Sprite_Data[off]);
        }

        off += 1;

        if (movie_vars.Sprite_Data[off] != compareto->Sprite_Data[off]) {
          HANDLE_FAILFRAME();
          snprintf(namebuf, sizeof(namebuf), "Sprite_Data[0x%02x].attr", i);
          report_var(namebuf, movie_vars.Sprite_Data[off], compareto->Sprite_Data[off]);
        }

        off += 1;

        if (!is_floatey) {
          if (movie_vars.Sprite_Data[off] != compareto->Sprite_Data[off]) {
            HANDLE_FAILFRAME();
            snprintf(namebuf, sizeof(namebuf), "Sprite_Data[0x%02x].x", i);
            report_var(namebuf, movie_vars.Sprite_Data[off], compareto->Sprite_Data[off]);
            fprintf(stderr, "tile_raw = %02x\n", tile_raw);
          }
        }
      }
    }

    if (upto_frame != 0 && framecounter == upto_frame + 1) {
      break;
    }

    struct SMB_buttons buttons;

    buttons.u = movie_buttons.u;
    buttons.d = movie_buttons.d;
    buttons.l = movie_buttons.l;
    buttons.r = movie_buttons.r;
    buttons.a = movie_buttons.a;
    buttons.b = movie_buttons.b;
    buttons.select = movie_buttons.select;
    buttons.start = movie_buttons.start;

    SMB_state_set_buttons(userdata->smb_state, &buttons);

    if (!SMB_tick(userdata->smb_state)) {
      log_error("SMB_tick() failed");
    }
    framecounter += 1;
  }

  printf("Ran %d frames\n", framecounter);

  return !REPORTED_VAR;
}

#ifdef WIN32
#include <Windows.h>
#endif

int main(int argc, char * const argv[]) {
  bool success = false;

  struct SMB_romdata *romdata = nullptr;
  struct SMB_state *smb_state = nullptr;
  struct SMB_movie *movie = nullptr;
  struct testrunner_userdata userdata = {0};

#ifdef WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif

  const char *rom_filename = argv[1];
  const char *movie_prefix = argv[2];
  u32 upto_frame = 0;
  bool mode_failframe = false;

  if (argc > 3) {
    // Support a mode to print the failed frame, if any
    if (strcmp(argv[3], "--print-failframe") == 0) {
      mode_failframe = true;
    } else {
      if (sscanf(argv[3], "%" SCNd32, &upto_frame) != 1) {
        upto_frame = 0;
      }
    }
  }

  printf("Movie: %s\n", movie_prefix);
  if (upto_frame == 0) {
    printf("Up to frame: entire movie\n");
  } else {
    printf("Up to frame: %d\n", upto_frame);
  }

  romdata = SMB_romdata_create_from_file(rom_filename);

  if (!romdata) {
    log_error("Could not open ROM %s", rom_filename);
    goto exit;
  }

  smb_state = SMB_state_create();

  if (!smb_state) {
    log_error("Could not initialize game");
    goto exit;
  }

  userdata.smb_state = smb_state;
  userdata.mode_failframe = mode_failframe;

  struct SMB_state_options *opts = SMB_state_get_opts(smb_state);

  opts->consts = SMB_romdata_get_consts(romdata);
  opts->which_game = SMB_romdata_which_game(romdata);
  opts->userdata = &userdata;
  opts->smb2j_load_games_beaten = smb2j_load_games_beaten;
  opts->smb2j_save_games_beaten = smb2j_save_games_beaten;

  char *buttons_filename = nullptr;
  char *ram_filename = nullptr;

  if (strutil_asprintf(&buttons_filename, "%smovie-buttons.txt", movie_prefix) < 0) {
    buttons_filename = nullptr;
  }
  if (strutil_asprintf(&ram_filename, "%smovie-ram.bin", movie_prefix) < 0) {
    ram_filename = nullptr;
  }

  if (buttons_filename && ram_filename) {
    movie = SMB_movie_create(buttons_filename, ram_filename);
  }

  free(ram_filename);
  free(buttons_filename);

  if (!movie) {
    log_error("Could not load movie");
    goto exit;
  }

  success = run_movie(movie, &userdata, upto_frame);

  if (mode_failframe) {
    printf("failframe result: %d\n", userdata.failframe_result);
    success = true;
  }

  if (!mode_failframe) {
    if (success) {
      printf("✅ Movie passed RAM tests\n");
    } else {
      printf("❌ Movie failed RAM tests\n");
    }
  }

exit:
  SMB_movie_destroy(movie);

  SMB_state_destroy(smb_state);

  SMB_romdata_destroy(romdata);

  return success ? 0 : 1;
}
