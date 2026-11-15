#ifndef MOVIE_H
#define MOVIE_H

#include "smbcore/base_public.h"

#ifdef __cplusplus
extern "C" {
#endif

struct SMB_movie_buttons {
  bool u, d, l, r, a, b, select, start;
};

struct SMB_movie;

struct SMB_movie * SMB_movie_create(const char *buttons_filename, const char *ramseq_filename);
void SMB_movie_destroy(struct SMB_movie *m);

usize SMB_movie_sizeof(void);

SMB_BOOLFUNC bool SMB_movie_init(struct SMB_movie *m, const char *buttons_filename, const char *ramseq_filename);
void SMB_movie_deinit(struct SMB_movie *m);
SMB_BOOLFUNC bool SMB_movie_next(struct SMB_movie *m, struct SMB_movie_buttons *buttons, void *ram);
SMB_BOOLFUNC bool SMB_movie_readram(struct SMB_movie *m, void *ram);

#ifdef __cplusplus
}
#endif

#endif
