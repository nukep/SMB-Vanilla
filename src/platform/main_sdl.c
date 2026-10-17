#include "audio.h"
#include "smbcore/api.h"
#include "movie.h"
#include "render_opengl.h"
#include "render_raster.h"
#include "timer.h"

#ifdef USE_SDL2
#  include <SDL.h>
#else
#  include <SDL3/SDL.h>
#endif
#include "palette_builtin.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define log_error(msg, ...) fprintf(stderr, "ERROR: " msg "\n", ##__VA_ARGS__)
#define log_info(msg, ...)  fprintf(stdout, "INFO: " msg "\n", ##__VA_ARGS__)

#include "config.h"

static bool io_readtobuffer(const char *filename, size_t size, void *buf) {
  FILE *f = fopen(filename, "rb");
  if (!f) {
    log_error("%s", strerror(errno));
    return false;
  }
  if (fread(buf, size, 1, f) != 1) {
    log_error("Could not read bytes in file");
    return false;
  }
  if (fclose(f) != 0) {
    log_error("Could not close file");
    return false;
  }
  return true;
}

static bool io_writefrombuffer(const char *filename, size_t size, void *buf) {
  FILE *f = fopen(filename, "wb");
  if (!f) {
    log_error("%s", strerror(errno));
    return false;
  }
  if (fwrite(buf, size, 1, f) != 1) {
    log_error("Could not write bytes in file");
    return false;
  }
  if (fclose(f) != 0) {
    log_error("Could not close file");
    return false;
  }
  return true;
}

struct sdl_key_scancodes {
  SDL_Scancode u,d,l,r,select,start,b,a;
};

struct frontend_userdata {
  struct SMB_assets *assets;
  struct SMB_state *smb_state;
  struct SMB_audio *audio;
  struct Movie *movie;
  struct SMB_buttons player1_buttons;
  struct SMB_buttons player2_buttons;
  bool rendering_enabled;
  struct config *cfg;

  SDL_Window *window;
  int video_scale;
  struct sdl_key_scancodes sdl_key_scancodes;

  u8 smb2j_games_beaten;

  // OpenGL mode
  struct SMBgl *smb_gl;

  // Raster mode
  struct SMBraster *smb_raster;
  SDL_Surface *surf;
  int pixels_stride;
};

void joy1(void *userdata, struct SMB_buttons *buttons) {
  struct frontend_userdata *fe = userdata;
  *buttons = fe->player1_buttons;
}
void joy2(void *userdata, struct SMB_buttons *buttons) {
  struct frontend_userdata *fe = userdata;
  *buttons = fe->player2_buttons;
}


void update_pattern_tables(void *userdata, const u8 *chrrom) {
  struct frontend_userdata *fe = userdata;

  if (fe->smb_gl) {
    SMBgl_update_pattern_tables(fe->smb_gl, chrrom);
    return;
  } else if (fe->smb_raster) {
    SMBraster_update_pattern_tables(fe->smb_raster, chrrom);
  }
}

void update_palette(void *userdata, const u8 *palette_indices) {
  struct frontend_userdata *fe = userdata;

  if (fe->smb_gl) {
    SMBgl_update_palette(fe->smb_gl, palette_indices);
  } else if (fe->smb_raster) {
    SMBraster_update_palette(fe->smb_raster, palette_indices);
  }
}
void draw_tile(void *userdata, const struct SMB_tile tile) {
  struct frontend_userdata *fe = userdata;

  if (!fe->rendering_enabled) {
    return;
  }

  if (fe->smb_gl) {
    SMBgl_draw_tile(fe->smb_gl, tile);
  } else if (fe->smb_raster) {
    SMBraster_draw_tile(fe->smb_raster, tile);
  }
}

bool load_palette(u8 *rgb_palette, const char *filename) {
  return io_readtobuffer(filename, (size_t)0x40*3, rgb_palette);
}

bool load_ppuram(struct SMB_state *state, const char *filename) {
  return io_readtobuffer(filename, 0x4000, SMB_ppuram(state));
}

bool dump_ppuram(struct SMB_state *state, const char *filename) {
  return io_writefrombuffer(filename, 0x4000, SMB_ppuram(state));
}

bool load_ram(struct SMB_state *state, const char *filename) {
  if (!io_readtobuffer(filename, 0x800, SMB_ram(state))) {
    return false;
  }
  SMB_ram_finishwrite(state);
  return true;
}

bool dump_ram(struct SMB_state *state, const char *filename) {
  return io_writefrombuffer(filename, 0x800, SMB_ram(state));
}

void dump_ram_to_stdout(struct SMB_state *state) {
  u8 *ram = SMB_ram(state);
  for (int i = 0; i < 0x80; i++) {
    if ((i % 0x10) == 0) {
      printf("\n");
    }
    printf("%04X |", (i*0x10));
    for (int j = 0; j < 0x10; j++) {
      u8 v = *ram++;

      if (v == 0) {
        printf(" __");
      } else {
        printf(" %02X", v);
      }
    }
    printf("\n");
  }
}

u8 smb2j_load_games_beaten(void *userdata) {
  struct frontend_userdata *fe = userdata;
  return fe->smb2j_games_beaten;
}
bool smb2j_save_games_beaten(void *userdata, u8 games_beaten) {
  struct frontend_userdata *fe = userdata;
  log_info("Pretending to save game...");
  log_info("Games beaten: %d", games_beaten);
  fe->smb2j_games_beaten = games_beaten;
  return true;
}

bool advance_movie(struct frontend_userdata *fe) {
  if (!fe->movie) {
    return false;
  }

  struct MovieButtons movie_buttons;

  bool use_movie_buttons = movie_next(fe->movie, &movie_buttons, 0);
  if (use_movie_buttons) {
    fe->player1_buttons.u = movie_buttons.u;
    fe->player1_buttons.d = movie_buttons.d;
    fe->player1_buttons.l = movie_buttons.l;
    fe->player1_buttons.r = movie_buttons.r;
    fe->player1_buttons.b = movie_buttons.b;
    fe->player1_buttons.a = movie_buttons.a;
    fe->player1_buttons.select = movie_buttons.select;
    fe->player1_buttons.start = movie_buttons.start;
  }
  return use_movie_buttons;
}

// Called whenvere a key is newly pressed, or newly released
// Does not send repeat keys from holding it down
static int on_keypress_change(struct frontend_userdata *fe, SDL_Scancode sc, bool isdown) {
  struct SMB_state *smb_state = fe->smb_state;

  if (isdown) {
    switch (sc) {
    case SDL_SCANCODE_1:
      if (load_ppuram(smb_state, fe->cfg->debug.dump_ppu_filename)) {
        if (!load_ram(smb_state, fe->cfg->debug.dump_ram_filename)) {
          // Couldn't load RAM - exit
          return 1;
        }
      }
      break;

    case SDL_SCANCODE_0:
      // dump the RAM and PPU
      dump_ppuram(smb_state, fe->cfg->debug.dump_ppu_filename);
      dump_ram(smb_state, fe->cfg->debug.dump_ram_filename);
      break;

    case SDL_SCANCODE_GRAVE:
      // hex dump
      dump_ram_to_stdout(smb_state);
      break;

    case SDL_SCANCODE_ESCAPE:
      // Stop the movie and let the player take control
      if (fe->movie) {
        movie_fini(fe->movie);
        free(fe->movie);
        fe->movie = 0;
      }
      break;

    default:
      break;
    }
  }

#define KEY(key)  if (sc == fe->sdl_key_scancodes.key) { fe->player1_buttons.key = isdown; }
  KEY(u);
  KEY(d);
  KEY(l);
  KEY(r);
  KEY(select);
  KEY(start);
  KEY(b);
  KEY(a);
#undef KEY

  return 0;
}

int sdl_tick(void *userdata) {
  struct frontend_userdata *fe = userdata;
  struct SMB_state *smb_state = fe->smb_state;

#ifdef USE_SDL2
  SDL_Event eventData;
  while (SDL_PollEvent(&eventData)) {
    switch (eventData.type) {
    case SDL_KEYDOWN:
    case SDL_KEYUP:
      {
        bool isdown = eventData.key.state == SDL_PRESSED;
        SDL_Scancode sc = eventData.key.keysym.scancode;
        if (!eventData.key.repeat) {
          int res = on_keypress_change(fe, sc, isdown);
          if (res) {
            return res;
          }
        }
      }
    break;

    case SDL_QUIT:
      return 1;
    }
  }
#else
  SDL_Event eventData;
  while (SDL_PollEvent(&eventData)) {
    switch (eventData.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
      {
        bool isdown = eventData.type == SDL_EVENT_KEY_DOWN;
        SDL_Scancode sc = eventData.key.scancode;
        if (!eventData.key.repeat) {
          int res = on_keypress_change(fe, sc, isdown);
          if (res) {
            return res;
          }
        }
      }
    break;

    case SDL_EVENT_QUIT:
      return 1;
    }
  }
#endif

  // Overwrite the player buttons if a movie exists with remaining frames
  advance_movie(fe);

  if (fe->smb_gl) {
    SMB_tick(smb_state);

    if (!SMBgl_render_frame(fe->smb_gl)) {
      log_error("Error rendering GL frame");
    }

    SDL_GL_SwapWindow(fe->window);
    return 0;
  } else {
    // raster framebuffer

    SDL_Surface *surf = fe->surf;
    
    SDL_LockSurface(surf);

    // draw to the buffer!
    // draw_tile is invoked for each tile during SMB_tick, and will update the pixel buffer
    SMBraster_set_buffer(fe->smb_raster, surf->pixels, fe->pixels_stride);
    SMBraster_clear(fe->smb_raster);
    SMB_tick(smb_state);

    SDL_UnlockSurface(surf);

    const SDL_Rect srcrect = {0, 0, 256, 240};
    SDL_Rect dstrect = {0, 0, 256 * fe->video_scale, 240 * fe->video_scale};
#ifdef USE_SDL2
    SDL_BlitScaled(surf, &srcrect, SDL_GetWindowSurface(fe->window), &dstrect);
#else
    SDL_BlitSurfaceScaled(surf, &srcrect, SDL_GetWindowSurface(fe->window), &dstrect, SDL_SCALEMODE_NEAREST);
#endif

    SDL_UpdateWindowSurface(fe->window);
    return 0;
  }
}

void apu_write_register(void *userdata, u16 addr, u8 data) {
  struct frontend_userdata *fe = userdata;
  if (fe->audio) {
    SMB_audio_write_register(fe->audio, addr, data);
  }
}
void apu_end_frame(void *userdata) {
  struct frontend_userdata *fe = userdata;
  if (fe->audio) {
    SMB_audio_end_frame(fe->audio);
  }
}

#ifdef USE_SDL2
// Returns a new string, or null if no file was selected.
// The caller must free the string.
static char* prompt_for_rom_filename(SDL_Window *window) {
  // SDL2 has no open dialog box. Just fail.

  return 0;
}
#else

struct prompt_data {
  Uint32 dialog_finished_event;
  char *chosen_path;
};

static void prompt_dialogfilecallback(void *userdata, const char * const *filelist, int filter) {
  struct prompt_data *p = userdata;

  if (filelist) {
    if (filelist[0]) {
      // Use the first item in the list
      p->chosen_path = strdup(filelist[0]);
    }
  }

  // Signal to the main thread that we picked an option
  SDL_Event eventData;
  eventData.type = p->dialog_finished_event;
  SDL_PushEvent(&eventData);
}

// Returns a new string, or null if no file was selected.
// The caller must free the string.
static char* prompt_for_rom_filename(SDL_Window *window) {
  static const SDL_DialogFileFilter filters[] = {
    { "NES and FDS ROMs", "nes;fds" },
    { "All files", "*" }
  };

  const int num_filters = sizeof(filters)/sizeof(filters[0]);

  const char *default_location = 0;

  // SDL's file dialog is asynchronous
  // We'll use SDL's event queue as a communication channel,
  // and have it wait around until it receives a custom user event

  Uint32 dialog_finished_event = SDL_RegisterEvents(1);

  struct prompt_data p = {
    .dialog_finished_event = dialog_finished_event,
    .chosen_path = 0,
  };

  SDL_PropertiesID props = SDL_CreateProperties();

  SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_FILTERS_POINTER, (void*)&filters[0]);
  SDL_SetNumberProperty (props, SDL_PROP_FILE_DIALOG_NFILTERS_NUMBER, num_filters);
  SDL_SetPointerProperty(props, SDL_PROP_FILE_DIALOG_WINDOW_POINTER,  window);
  SDL_SetStringProperty (props, SDL_PROP_FILE_DIALOG_LOCATION_STRING, default_location);
  SDL_SetBooleanProperty(props, SDL_PROP_FILE_DIALOG_MANY_BOOLEAN,    false);
  SDL_SetStringProperty (props, SDL_PROP_FILE_DIALOG_TITLE_STRING,    "Please pick a ROM file");

  SDL_ShowFileDialogWithProperties(SDL_FILEDIALOG_OPENFILE, prompt_dialogfilecallback, &p, props);

  bool finished = false;

  // Wait around and find out
  while (!finished) {
    SDL_Event eventData;
    while (SDL_WaitEvent(&eventData)) {
      if (eventData.type == dialog_finished_event) {
        finished = true;
        break;
      }
    }
  }

  SDL_DestroyProperties(props);

  return p.chosen_path;
}
#endif


// Go with one unashamedly-long main. (keep it simple!)

int main(int argc, char *argv[]) {
  /******** Declare/allocate some memory ********/

  struct SMB_state *smb_state = malloc(SMB_state_size());
  struct frontend_userdata fe = {0};
  struct config cfg = {0};
  SDL_GLContext glcontext = 0;
  struct SMB_state_options opts = {0};

  if (!smb_state) {
    goto exit;
  }

  if (!config_init(&cfg)) {
    goto exit;
  }

  fe.cfg = &cfg;


  /******** Config defaults ********/

  cfg.audio.enabled = true;
  cfg.audio.samplerate = 44100;
  cfg.audio.maxlatency_ms = 100;
  cfg.smb2j.override_games_beaten = -1;


  /******** Parse config, arguments ********/

  if (!parse_options("smbvanilla.ini", argc, argv, &cfg)) {
    log_error("Could not parse options");
    goto exit;
  }


  /******** Validate arguments ********/

  if (1) {
    SDL_Scancode *key_scancodes = &cfg.bindings.keys[0];
    fe.sdl_key_scancodes.u      = key_scancodes[0];
    fe.sdl_key_scancodes.d      = key_scancodes[1];
    fe.sdl_key_scancodes.l      = key_scancodes[2];
    fe.sdl_key_scancodes.r      = key_scancodes[3];
    fe.sdl_key_scancodes.select = key_scancodes[4];
    fe.sdl_key_scancodes.start  = key_scancodes[5];
    fe.sdl_key_scancodes.b      = key_scancodes[6];
    fe.sdl_key_scancodes.a      = key_scancodes[7];
  }

  if (cfg.smb2j.override_games_beaten >= 0) {
    fe.smb2j_games_beaten = (u8)cfg.smb2j.override_games_beaten;
  }


  /******** Initialize audio ********/

  if (cfg.audio.enabled) {
    fe.audio = malloc(SMB_audio_size());
  }

  if (fe.audio && !SMB_audio_init(fe.audio, cfg.audio.samplerate, cfg.audio.maxlatency_ms)) {
    log_error("Could not initialize audio!");
    free(fe.audio);
    fe.audio = 0;
  }


  /******** Initialize SDL / OpenGL ********/

  u8 palette_rgb[NUM_PALETTE_ENTRIES][3];

  memcpy(&palette_rgb[0][0], &PALETTE_BUILTIN[0][0], sizeof(palette_rgb));

  if (cfg.general.palette_filename) {
    if (!load_palette(&palette_rgb[0][0], cfg.general.palette_filename)) {
      log_info("Could not load palette from file %s. Using built-in palette.", cfg.general.palette_filename);
    }
  }

  fe.video_scale = 3;

  if (cfg.graphics.video_scale != 0) {
    fe.video_scale = cfg.graphics.video_scale;
  }

#ifdef USE_SDL2
  if (SDL_Init(SDL_INIT_VIDEO) < 0) {
    log_error("Could not initialize SDL video: %s", SDL_GetError());
    goto exit;
  }
#else
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    log_error("Could not initialize SDL video: %s", SDL_GetError());
    goto exit;
  }
#endif

#ifdef USE_SDL2
  SDL_WindowFlags window_flags = SDL_WINDOW_SHOWN;
#else
  // No flags set
  SDL_WindowFlags window_flags = 0;
#endif

#ifdef OPENGL_ENABLED
  if (cfg.graphics.opengl) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    window_flags |= SDL_WINDOW_OPENGL;
  }
#endif

#ifdef USE_SDL2
  fe.window = SDL_CreateWindow("SMB Vanilla", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 256 * fe.video_scale, 240 * fe.video_scale, window_flags);
#else
  fe.window = SDL_CreateWindow("SMB Vanilla", 256 * fe.video_scale, 240 * fe.video_scale, window_flags);
#endif
  if (!fe.window) {
    log_error("Could not create SDL window: %s", SDL_GetError());
    goto exit;
  }

#ifdef OPENGL_ENABLED
  if (cfg.graphics.opengl) {
    glcontext = SDL_GL_CreateContext(fe.window);

    if (cfg.general.maxspeed) {
      // We want to play as fast as possible, so disable any vsync
      SDL_GL_SetSwapInterval(0);
    }

    if (glcontext) {
      fe.smb_gl = malloc(SMBgl_size());

      if (!SMBgl_init(fe.smb_gl, SDL_GL_GetProcAddress)) {
        log_error("Could not initialize OpenGL");
        free(fe.smb_gl);
        fe.smb_gl = 0;
#ifdef USE_SDL2
        SDL_GL_DeleteContext(glcontext);
#else
        SDL_GL_DestroyContext(glcontext);
#endif
        glcontext = 0;
      }
    }
  }
#endif

  if (cfg.graphics.software && !fe.smb_gl) {
    // Fallback to raster
    fe.smb_raster = malloc(SMBraster_size());
    if (!SMBraster_init(fe.smb_raster)) {
      log_error("Could not initialize software renderer");
      free(fe.smb_raster);
      fe.smb_raster = 0;
    }
  }

  if (fe.smb_gl) {
    log_info("Using OpenGL renderer");

    SMBgl_provide_palette_lookup(fe.smb_gl, &palette_rgb[0][0]);
  } else if (fe.smb_raster) {
    log_info("Using software renderer");
    SMBraster_provide_palette_lookup(fe.smb_raster, &palette_rgb[0][0]);
  } else {
    log_error("No renderer available");
    goto exit;
  }

  if (fe.smb_raster) {
#ifdef USE_SDL2
    fe.surf = SDL_CreateRGBSurface(0, 256, 240, 24, 0x0000FF, 0x00FF00, 0xFF0000, 0);
#else
    fe.surf = SDL_CreateSurface(256, 240, SDL_PIXELFORMAT_RGB24);
#endif
    if (!fe.surf) {
      log_error("Could not create SDL surface: %s", SDL_GetError());
      goto exit;
    }
    fe.pixels_stride = 256;
  }


  /******** Find and open ROM ********/

  fe.assets = 0;

  if (cfg.general.rom_filename) {
    fe.assets = malloc(SMB_assets_size());
    if (!SMB_assets_init_from_rom_file(fe.assets, cfg.general.rom_filename)) {
      // TODO
      const char *reason = "";
      log_error("Could not open ROM %s: %s", cfg.general.rom_filename, reason);
      free(fe.assets);
      fe.assets = 0;
    }
  }

  if (!fe.assets) {
    // Prompt the user
    char *rom_filename = prompt_for_rom_filename(fe.window);

    if (rom_filename) {
      log_info("User chose ROM file: %s", rom_filename);

      fe.assets = malloc(SMB_assets_size());
      if (!SMB_assets_init_from_rom_file(fe.assets, rom_filename)) {
        // TODO
        const char *reason = "";
        log_error("Could not open ROM %s: %s", cfg.general.rom_filename, reason);
        free(fe.assets);
        fe.assets = 0;
      }

      free(rom_filename);
    }
  }

  if (!fe.assets) {
    log_error("Please provide a SMB1 or SMB2J (Lost Levels) rom!");
    goto exit;
  }


  /******** Load ROM, initialize SMB state ********/

  opts.assets = fe.assets;

  opts.userdata = &fe;

  opts.smb2j_load_games_beaten = smb2j_load_games_beaten;
  opts.smb2j_save_games_beaten = smb2j_save_games_beaten;

  opts.apu_write_register = apu_write_register;
  opts.apu_end_frame = apu_end_frame;

  opts.update_pattern_tables = update_pattern_tables;
  opts.update_palette = update_palette;
  opts.draw_tile = draw_tile;

  opts.joy1 = joy1;
  opts.joy2 = joy2;

  if (!SMB_state_init(smb_state, &opts)) {
    log_error("Could not initialize game");
    goto exit;
  }
  SMB_start_on_level(smb_state, cfg.world, cfg.level);
  fe.smb_state = smb_state;

  log_info("Started!");


  /******** Step through the movie, if one is provided ********/

  if (cfg.movie_prefix) {
    static const size_t filename_size = 1024;
    char *buttons_filename = 0;
    char *ram_filename = 0;

    buttons_filename = malloc(filename_size);
    snprintf(buttons_filename, filename_size, "%smovie-buttons.txt", cfg.movie_prefix);

    if (cfg.movie_readram) {
      ram_filename = malloc(filename_size);
      snprintf(ram_filename, filename_size, "%smovie-ram.bin", cfg.movie_prefix);
    }

    fe.movie = malloc(sizeof(struct Movie));

    if (!movie_init(fe.movie, buttons_filename, ram_filename)) {
      log_error("Could not load movie");
      free(fe.movie);
      fe.movie = 0;
    }
    if (ram_filename) {
      free(ram_filename);
    }
    if (buttons_filename) {
      free(buttons_filename);
    }
  }

  int skipto = cfg.movie_skip_to_before_frame;

  if (skipto > 0) {
    bool movie_is_valid = true;

    if (fe.movie) {
      for (int i = 0; i < skipto; i++) {
        if (advance_movie(&fe)) {
          SMB_tick(smb_state);
        } else {
          movie_is_valid = false;
          break;
        }
      }
      if (movie_is_valid && cfg.movie_readram) {
        movie_readram(fe.movie, SMB_ram(smb_state));
      }
    }
  }


  /******** Start game loop ********/

  fe.rendering_enabled = true;

  // On an NTSC NES: clocks per second, divided by clocks per frame
  // (approx 60.0988 fps)
  const double fps = 1789773.0 / 29780.5;

  if (cfg.general.maxspeed) {
    while (1) {
      if (sdl_tick(&fe) != 0) {
        break;
      }
    }
  } else {
    timer_run_at_frequency(fps, &fe, sdl_tick);
  }


  /******** Cleanup ********/

  // a successful exit, as well as error conditions, jump here and finalize/free anything that needs to be
exit:

  if (smb_state) {
    free(smb_state);
  }

  if (fe.smb_gl) {
    SMBgl_fini(fe.smb_gl);
    free(fe.smb_gl);
  }
  if (fe.smb_raster) {
    SMBraster_fini(fe.smb_raster);
    free(fe.smb_raster);
  }
  if (fe.assets) {
    SMB_assets_fini(fe.assets);
    free(fe.assets);
  }
  if (fe.movie) {
    movie_fini(fe.movie);
    free(fe.movie);
  }
  if (fe.window) {
    SDL_DestroyWindow(fe.window);
  }
  if (fe.audio) {
    SMB_audio_fini(fe.audio);
  }

  if (glcontext) {
#ifdef USE_SDL2
    SDL_GL_DeleteContext(glcontext);
#else
    SDL_GL_DestroyContext(glcontext);
#endif
  }
  SDL_Quit();

  return 0;
}
