// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_STRBUF_H
#define YAC_PAK_STRBUF_H

#include <stdlib.h>

/* If we're not using GNU C, elide __attribute__ */
#ifndef __GNUC__
#  define  __attribute__(x)  /*NOTHING*/
#endif

/**
 * Growing heap buffer, so that no caller has to size one up front.
 * Zero-initialise it, release it with free(buf).
 */
typedef struct {
  char * buf;      //!< NULL until the first append
  size_t len;      //!< length excluding the terminating null byte
  size_t capacity;
} yac_pak_strbuf_t;

/**
 * Append printf-style output to a growing heap buffer.
 *
 * The buffer starts out empty (zero) and grows as needed, so no caller
 * has to think about buffer sizes. Release it with free(strbuf->buf).
 *
 * \param[in,out] strbuf Growing buffer
 * \param[in]     fmt    printf-style format string
 */
void yac_pak_strbuf_appendf(
  yac_pak_strbuf_t * strbuf, char const * fmt, ...)
  __attribute__((format(printf, 2, 3)));

/**
 * Drop the content of a buffer but keep the memory it holds.
 *
 * A buffer that is built over and over, such as one row per event, thereby
 * grows to the size it needs once and costs no allocation afterwards. It
 * still has to be released with free(strbuf->buf).
 *
 * \param[in,out] strbuf Growing buffer
 */
static inline void yac_pak_strbuf_reset(yac_pak_strbuf_t * strbuf) {
  strbuf->len = 0;
}

#endif // YAC_PAK_STRBUF_H
