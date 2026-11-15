#include "movie.h"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


struct SMB_movie {
  FILE *buttons_file;
  FILE *ramseq_file;
  usize counter;
};

static void report_stderror(const char *message) { perror(message); }

struct SMB_movie *SMB_movie_create(const char *buttons_filename, const char *ramseq_filename) {
  struct SMB_movie *m = malloc(SMB_movie_sizeof());
  if (!SMB_movie_init(m, buttons_filename, ramseq_filename)) {
    free(m);
    return nullptr;
  }
  return m;
}

void SMB_movie_destroy(struct SMB_movie *m) {
  free(m);
}

usize SMB_movie_sizeof(void) {
  return sizeof(struct SMB_movie);
}

bool SMB_movie_init(struct SMB_movie *m, const char *buttons_filename, const char *ramseq_filename) {
  m->buttons_file = fopen(buttons_filename, "rb");
  if (!m->buttons_file) {
    report_stderror("Could not open buttons moviefile");
    return false;
  }
  if (ramseq_filename) {
    m->ramseq_file = fopen(ramseq_filename, "rb");
    if (!m->ramseq_file) {
      report_stderror("Could not open ramseq moviefile");
      return false;
    }
  } else {
    m->ramseq_file = nullptr;
  }
  m->counter = 0;
  return true;
}

void SMB_movie_deinit(struct SMB_movie *m) {
  if (m->buttons_file) {
    fclose(m->buttons_file);
  }
  if (m->ramseq_file) {
    fclose(m->ramseq_file);
  }
}

bool SMB_movie_readram(struct SMB_movie *m, void *ram) {
  if (m->ramseq_file) {
    // Only write to the ram buffer if it's set and the file's there
    fseek(m->ramseq_file, m->counter * 0x800, SEEK_SET);
    if (fread(ram, 0x800, 1, m->ramseq_file) != 1) {
      // Couldn't read the RAM
      return false;
    }
    return true;
  } else {
    // The caller asked for RAM, which we can't provide, so it's an error.
    return false;
  }
}

bool SMB_movie_next(struct SMB_movie *m, struct SMB_movie_buttons *buttons, void *ram) {
  char buf[16];

  // read the line. Note we always read this, even if buttons is null
  if (!fgets(buf, sizeof(buf), m->buttons_file)) {
    return false;
  }

  if (buttons) {
    // Initialize buttons to 0 (false),
    memset(buttons, 0, sizeof(struct SMB_movie_buttons));
    // ...and read the buttons on the line
    for (int i = 0; i < sizeof(buf); i++) {
      char c = buf[i];
      if (c == 0) {
        break;
      }

      buttons->u |= c == 'U';
      buttons->d |= c == 'D';
      buttons->l |= c == 'L';
      buttons->r |= c == 'R';
      buttons->a |= c == 'A';
      buttons->b |= c == 'B';
      buttons->select |= c == 'S';
      buttons->start |= c == 'T';
    }
  }

  if (ram && !SMB_movie_readram(m, ram)) {
    return false;
  }

  m->counter += 1;
  return true;
}
