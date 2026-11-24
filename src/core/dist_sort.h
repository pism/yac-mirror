// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef DIST_SORT_H
#define DIST_SORT_H

#include <stddef.h>
#include <mpi.h>
#include "yac_types.h"

/** \file dist_sort.h
 *  \brief Distributed sort of keys
 *
 * - Key: fixed-length sequence of `key_len` integer values
 *   (\ref yac_key_type), compared lexicographically. Identical keys may
 *   occur several times, on the same or on different processes.
 * - Sorted keys: after the sort, the keys are sorted over all processes:
 *   the concatenation of the local keys of all processes, in the order of
 *   their ranks, is sorted. The number of keys per process may differ (and
 *   may be zero), but identical keys are always on the same process.
 *
 * Data computed for the sorted keys can be returned to the origins of the
 * keys (\ref yac_dist_sort_return).
 */

/** Keys sorted over the processes of a communicator */
struct yac_dist_sort;

/**
 * \brief Sorts distributed keys.
 *
 * \param[in] keys    `count` keys of `key_len` values each (copied, may be
 *                    freed after the call; may be `NULL`, if `count` is
 *                    `0`)
 * \param[in] key_len Number of values per key (> 0, identical on all
 *                    processes)
 * \param[in] count   Number of local keys
 * \param[in] comm    Communicator
 *
 * \return Sorted keys
 *
 * \remark Collective on `comm`. Recursive bisection of the key range over
 *         the processes (a \ref yac_group_comm instead of sub-communicators,
 *         see there), each key moves O(log(size of `comm`)) times.
 * \remark Aborts if `key_len` is zero.
 */
struct yac_dist_sort * yac_dist_sort_new(
  yac_key_type const * keys, size_t key_len, size_t count, MPI_Comm comm);

/**
 * \param[in] sort Sorted keys
 * \return Number of sorted keys on this process
 */
size_t yac_dist_sort_get_count(struct yac_dist_sort const * sort);

/**
 * \param[in] sort Sorted keys
 * \param[in] i    Index of a sorted key on this process
 * \return Values of sorted key `i`
 */
yac_key_type const * yac_dist_sort_get_key(
  struct yac_dist_sort const * sort, size_t i);

/**
 * \param[in] sort Sorted keys
 * \return Communicator of the sort (duplicate of the one passed to
 *         \ref yac_dist_sort_new)
 */
MPI_Comm yac_dist_sort_get_comm(struct yac_dist_sort const * sort);

/**
 * \brief Returns data of the sorted keys to the origins of the keys.
 *
 * \param[in]  sort    Sorted keys
 * \param[in]  data    One element for each sorted key on this process
 * \param[in]  data_dt MPI datatype of an element; its extent is the size
 *                     of an element in bytes (lower bound zero, see
 *                     \ref yac_create_resized)
 * \param[out] results Element of each key passed to \ref yac_dist_sort_new
 *                     by this process (may be `NULL`, if there are none)
 *
 * \remark Collective on the communicator of `sort`.
 * \remark Aborts if the lower bound of `data_dt` is not zero.
 */
void yac_dist_sort_return(
  struct yac_dist_sort const * sort, void const * data,
  MPI_Datatype data_dt, void * results);

/**
 * \param[in] sort Sorted keys
 */
void yac_dist_sort_delete(struct yac_dist_sort * sort);

#endif // DIST_SORT_H
