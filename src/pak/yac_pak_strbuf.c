// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <stdarg.h>
#include <stdio.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_strbuf.h"
#include "yac_assert.h"
#include "ensure_array_size.h"

void yac_pak_strbuf_appendf(
  yac_pak_strbuf_t * strbuf, char const * fmt, ...) {

  va_list args, args_size;
  va_start(args, fmt);
  va_copy(args_size, args);

  int const n = vsnprintf(NULL, 0, fmt, args_size);
  va_end(args_size);
  YAC_ASSERT(n >= 0, "vsnprintf failed while building a trace string");

  ENSURE_ARRAY_SIZE(
    strbuf->buf, strbuf->capacity, strbuf->len + (size_t)n + 1);
  vsnprintf(strbuf->buf + strbuf->len, (size_t)n + 1, fmt, args);
  strbuf->len += (size_t)n;

  va_end(args);
}
