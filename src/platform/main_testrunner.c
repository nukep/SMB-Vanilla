#include "smbcore/api.h"
#include "smbcore/vars.h"
#include "movie.h"
#include <inttypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct testrunner_userdata {
  struct SMB_assets *assets;
  struct SMB_state *smb_state;
  struct SMB_buttons joy1_buttons;

  bool mode_failframe;
  int failframe_result;

  bool apu_log_file_write;
  FILE *apu_log_file;
};

static void apu_write_register(void *userdata, u16 addr, u8 data) {
  struct testrunner_userdata *ud = userdata;
  if (ud->apu_log_file) {
    if (ud->apu_log_file_write) {
      fprintf(ud->apu_log_file, "%04X = %02X\n", addr, data);
    }
  }
}

void joy1(void *userdata, struct SMB_buttons *buttons) {
  struct testrunner_userdata *ud = userdata;
  *buttons = ud->joy1_buttons;
}

u8 smb2j_load_games_beaten(void *userdata) {
  // A decent test value - lets us test Worlds A-D
  return 8;
}
bool smb2j_save_games_beaten(void *userdata, u8 games_beaten) {
  printf("Pretending to save game...");
  printf("Games beaten: %d\n", games_beaten);
  return true;
}

uint32_t framecounter = 0;
bool success = true;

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
    success = false;
  }
}

bool run_movie(struct Movie *movie, struct testrunner_userdata *userdata, uint32_t upto_frame) {
  u8 ram[0x800];
  struct MovieButtons movie_buttons;

  struct SMB_vars movie_vars;

  const int which_game = SMB_which_game(userdata->smb_state);

  while (movie_next(movie, &movie_buttons, ram)) {

    if (framecounter != 0) {
      // Don't compare the first frame, because the movie's ramseq's first frame occurs after Reset and before the first
      // NMI. SMB_tick calls Reset if it hasn't been called before. If we're here, then Reset has never been called.
      // Additionally, we can go without comparing it, as memory before the first NMI is not very interesting.

      struct SMB_vars *compareto = SMB_get_vars(userdata->smb_state);

      if (!SMB_deserialize_vars_from_nes(&movie_vars, &ram[0], sizeof(ram), which_game)) {
        return false;
      }

#define CMPVAR(name) \
      if (movie_vars.name != compareto->name) { \
        if (userdata->mode_failframe) { \
          userdata->failframe_result = framecounter - 1; \
          return false; \
        } \
        report_var(#name, movie_vars.name, compareto->name); \
      }
#define CMPVAR_BBOX(sname, idx, name, fname) \
      if (movie_vars.sname[idx].name.fname != compareto->sname[idx].name.fname) { \
        if (userdata->mode_failframe) { \
          userdata->failframe_result = framecounter - 1; \
          return false; \
        } \
        char namebuf[256]; \
        snprintf(namebuf, sizeof(namebuf), "%s[0x%02x].%s.%s", #sname, i, #name, #fname); \
        report_var(namebuf, movie_vars.sname[idx].name.fname, compareto->sname[idx].name.fname); \
      }
#define CMPVAR_ARRAY(name, len) \
      for (int i = 0; i < (len); i++) { \
        if (movie_vars.name[i] != compareto->name[i]) { \
          if (userdata->mode_failframe) { \
            userdata->failframe_result = framecounter - 1; \
            return false; \
          } \
          char namebuf[256]; \
          snprintf(namebuf, sizeof(namebuf), "%s[0x%02x]", #name, i); \
          report_var(namebuf, movie_vars.name[i], compareto->name[i]); \
        } \
      }

#define CMPVAR_SOAFIELD(name) \
      if (expected_item->name != actual_item->name) { \
        if (userdata->mode_failframe) { \
          userdata->failframe_result = framecounter - 1; \
          return false; \
        } \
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

      if (!drawing_titlescreen) {
        CMPVAR_ARRAY(VRAM_Data1, 0x40);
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
    }

    if (upto_frame != 0 && framecounter == upto_frame + 1) {
      break;
    }

    userdata->joy1_buttons.u = movie_buttons.u;
    userdata->joy1_buttons.d = movie_buttons.d;
    userdata->joy1_buttons.l = movie_buttons.l;
    userdata->joy1_buttons.r = movie_buttons.r;
    userdata->joy1_buttons.a = movie_buttons.a;
    userdata->joy1_buttons.b = movie_buttons.b;
    userdata->joy1_buttons.select = movie_buttons.select;
    userdata->joy1_buttons.start = movie_buttons.start;

    SMB_tick(userdata->smb_state);
    framecounter += 1;
  }

  printf("Ran %d frames\n", framecounter);

  return success;
}

#ifdef WIN32
#include <Windows.h>
#endif

int main(int argc, char *argv[]) {
#ifdef WIN32
  SetConsoleOutputCP(CP_UTF8);
#endif

  const char *rom_filename = argv[1];
  const char *movie_prefix = argv[2];
  uint32_t upto_frame = 0;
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

  struct SMB_state *smb_state = malloc(SMB_state_size());
  struct testrunner_userdata userdata = {0};

  if (!smb_state) {
    return 1;
  }

  struct SMB_assets *assets = malloc(SMB_assets_size());

  if (!SMB_assets_init_from_rom_file(assets, rom_filename)) {
    // Could not open file
    return 1;
  }

  userdata.smb_state = smb_state;
  userdata.mode_failframe = mode_failframe;

  char apu_log_filename[256];
  snprintf(apu_log_filename, sizeof(apu_log_filename), "%sapu.txt.2", movie_prefix);

  userdata.apu_log_file_write = true;
  userdata.apu_log_file = fopen(apu_log_filename, "w");

  struct SMB_state_options opts = {0};
  opts.assets = assets;
  opts.userdata = &userdata;
  opts.joy1 = joy1;
  opts.smb2j_load_games_beaten = smb2j_load_games_beaten;
  opts.smb2j_save_games_beaten = smb2j_save_games_beaten;
  opts.apu_write_register = apu_write_register;

  SMB_state_init(smb_state, &opts);

  struct Movie movie;
  char buttons_filename[1024];
  char ram_filename[1024];
  snprintf(buttons_filename, sizeof(buttons_filename), "%smovie-buttons.txt", movie_prefix);
  snprintf(ram_filename, sizeof(ram_filename), "%smovie-ram.bin", movie_prefix);
  if (!movie_init(&movie, buttons_filename, ram_filename)) {
    return 1;
  }
  bool success = run_movie(&movie, &userdata, upto_frame);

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

  movie_fini(&movie);

  if (userdata.apu_log_file) {
    fclose(userdata.apu_log_file);
  }

  return success ? 0 : 1;
}
