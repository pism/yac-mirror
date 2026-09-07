// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_PAK_FILE_H
#define YAC_PAK_FILE_H

#include <stdio.h>

/* Checked wrappers around the file access routines the write modes use.
 *
 * A trace is written while the run it describes is going, so a failure here
 * is silent by nature: nobody is watching the files, and what a short write
 * or a failed truncate leaves behind is a trace that reads as if the run had
 * done something else. Every routine below therefore aborts with the path
 * and the errno string instead of returning a status a caller could drop.
 *
 * They also spare the writers the boilerplate of doing that by hand, which
 * is what let the checks go missing in the first place. */

/**
 * Open a file.
 *
 * \param[in] path Path of the file
 * \param[in] mode Mode string, as for `fopen`
 * \return The open stream; aborts if it cannot be opened
 */
FILE * yac_pak_file_open(char const * path, char const * mode);

/**
 * Write a block of bytes.
 *
 * \param[in,out] file Open stream
 * \param[in]     path Path of the file, for the error message
 * \param[in]     data Bytes to write; ignored if `len` is 0
 * \param[in]     len  Number of bytes to write
 */
void yac_pak_file_write(
  FILE * file, char const * path, void const * data, size_t len);

/**
 * Read a block of bytes.
 *
 * \param[in,out] file Open stream
 * \param[in]     path Path of the file, for the error message
 * \param[out]    data Buffer of at least `len` bytes; ignored if `len` is 0
 * \param[in]     len  Number of bytes to read
 */
void yac_pak_file_read(
  FILE * file, char const * path, void * data, size_t len);

/**
 * Hand the buffered output to the operating system.
 *
 * \param[in,out] file Open stream
 * \param[in]     path Path of the file, for the error message
 */
void yac_pak_file_flush(FILE * file, char const * path);

/**
 * Move the file position.
 *
 * \param[in,out] file   Open stream
 * \param[in]     path   Path of the file, for the error message
 * \param[in]     offset Position to move to, from the start of the file
 */
void yac_pak_file_seek(FILE * file, char const * path, long offset);

/**
 * Current file position.
 *
 * \param[in,out] file Open stream
 * \param[in]     path Path of the file, for the error message
 * \return Position, from the start of the file
 */
long yac_pak_file_tell(FILE * file, char const * path);

/**
 * Cut a file down to its first `len` bytes.
 *
 * \param[in,out] file Open stream, flushed by the caller
 * \param[in]     path Path of the file, for the error message
 * \param[in]     len  Size the file is to have
 */
void yac_pak_file_truncate(FILE * file, char const * path, size_t len);

/**
 * Close a file.
 *
 * \param[in,out] file Open stream
 * \param[in]     path Path of the file, for the error message
 */
void yac_pak_file_close(FILE * file, char const * path);

/**
 * Delete a file.
 *
 * \param[in] path        Path of the file
 * \param[in] may_be_gone A file that is not there is no error: the caller
 *                        does not know whether an earlier flush wrote one
 */
void yac_pak_file_remove(char const * path, int may_be_gone);

/**
 * Rename a file.
 *
 * \param[in] old_path Current path of the file
 * \param[in] new_path Path it is to have
 */
void yac_pak_file_rename(char const * old_path, char const * new_path);

#endif // YAC_PAK_FILE_H
