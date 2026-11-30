#ifndef STRUTIL_H
#define STRUTIL_H

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <stdlib.h>

static inline char *strutil_strdup(const char *s) {
  // strdup() implementation for pre-C23 compilers

  size_t n = strlen(s) + 1;

  char *res = malloc(n);
  if (res) {
    memcpy(res, s, n);
    return res;
  } else {
    return nullptr;
  }
}


/* The below asprintf() implementation is adapted from:
 * https://github.com/rra/rra-c-util/blob/main/portable/asprintf.c
 */
/*
 * Replacement for a missing asprintf and vasprintf.
 *
 * Provides the same functionality as the standard GNU library routines
 * asprintf and vasprintf for those platforms that don't have them.
 *
 * The canonical version of this file is maintained in the rra-c-util package,
 * which can be found at <https://www.eyrie.org/~eagle/software/rra-c-util/>.
 *
 * Written by Russ Allbery <eagle@eyrie.org>
 * Copyright 2006, 2015 Russ Allbery <eagle@eyrie.org>
 * Copyright 2008-2009, 2011, 2013
 *     The Board of Trustees of the Leland Stanford Junior University
 *
 * Copying and distribution of this file, with or without modification, are
 * permitted in any medium without royalty provided the copyright notice and
 * this notice are preserved.  This file is offered as-is, without any
 * warranty.
 *
 * SPDX-License-Identifier: FSFAP
 */

static int strutil_vasprintf(char **strp, const char *fmt, va_list args) {
  va_list args_copy;
  int status, needed, oerrno;

  va_copy(args_copy, args);
  needed = vsnprintf(NULL, 0, fmt, args_copy);
  va_end(args_copy);
  if (needed < 0) {
    *strp = NULL;
    return needed;
  }
  *strp = malloc(needed + 1);
  if (*strp == NULL)
    return -1;
  status = vsnprintf(*strp, needed + 1, fmt, args);
  if (status >= 0)
    return status;
  else {
    oerrno = errno;
    free(*strp);
    *strp = NULL;
    errno = oerrno;
    return status;
  }
}

static int strutil_asprintf(char **strp, const char *fmt, ...) {
  va_list args;
  int status;

  va_start(args, fmt);
  status = strutil_vasprintf(strp, fmt, args);
  va_end(args);
  return status;
}

#endif
