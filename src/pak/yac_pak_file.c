// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "yac_pak_file.h"
#include "yac_assert.h"

FILE * yac_pak_file_open(char const * path, char const * mode) {

  FILE * file = fopen(path, mode);
  int const error_code = file ? 0 : errno;
  YAC_ASSERT_F(
    file, "could not open '%s': %s", path, strerror(error_code));
  return file;
}

void yac_pak_file_write(
  FILE * file, char const * path, void const * data, size_t len) {

  /* an empty buffer has no memory behind it to pass on */
  if (len == 0) return;

  size_t const num_written = fwrite(data, 1, len, file);
  int const error_code = (num_written == len) ? 0 : errno;
  YAC_ASSERT_F(
    num_written == len, "could not write to '%s': %s",
    path, strerror(error_code));
}

void yac_pak_file_read(
  FILE * file, char const * path, void * data, size_t len) {

  if (len == 0) return;

  size_t const num_read = fread(data, 1, len, file);
  int const error_code = (num_read == len) ? 0 : errno;
  YAC_ASSERT_F(
    num_read == len, "could not read back '%s': %s",
    path, strerror(error_code));
}

void yac_pak_file_flush(FILE * file, char const * path) {

  int const error_code = fflush(file) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not flush '%s': %s", path, strerror(error_code));
}

void yac_pak_file_seek(FILE * file, char const * path, long offset) {

  int const error_code = fseek(file, offset, SEEK_SET) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not seek in '%s': %s", path, strerror(error_code));
}

long yac_pak_file_tell(FILE * file, char const * path) {

  long const offset = ftell(file);
  int const error_code = (offset >= 0) ? 0 : errno;
  YAC_ASSERT_F(
    offset >= 0, "could not determine the size of '%s': %s",
    path, strerror(error_code));
  return offset;
}

void yac_pak_file_truncate(FILE * file, char const * path, size_t len) {

  int const error_code =
    ftruncate(fileno(file), (off_t)len) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not truncate '%s': %s", path, strerror(error_code));
}

void yac_pak_file_close(FILE * file, char const * path) {

  /* the stream is gone either way, but a write the buffer was still
     holding fails here and nowhere else */
  int const error_code = fclose(file) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not close '%s': %s", path, strerror(error_code));
}

void yac_pak_file_remove(char const * path, int may_be_gone) {

  int const error_code = remove(path) ? errno : 0;
  YAC_ASSERT_F(
    !error_code || (may_be_gone && (error_code == ENOENT)),
    "could not remove '%s': %s", path, strerror(error_code));
}

void yac_pak_file_rename(char const * old_path, char const * new_path) {

  int const error_code = rename(old_path, new_path) ? errno : 0;
  YAC_ASSERT_F(
    !error_code, "could not rename '%s' to '%s': %s",
    old_path, new_path, strerror(error_code));
}
