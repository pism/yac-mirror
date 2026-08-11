// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * @file interpolation_exchange.h
 * @brief Interpolation exchange object for temporary buffers and MPI exchanges.
 *
 * This header defines the yac_interpolation_exchange structure, which manages
 * temporary send/receive buffers and asynchronous exchanges for interpolation
 * operators. It supports fractional masking and tracks the exchange status
 * through its lifecycle (idle, active, wait for put/get).
 *
 * \ref yac_interpolation_operators "Interpolation operators" use this object
 * to perform communication and accumulation of source fields to target fields.
 */

#ifndef INTERPOLATION_EXCHANGE_H
#define INTERPOLATION_EXCHANGE_H

typedef struct Xt_redist_ *Xt_redist;

/** @brief Status of an interpolation exchange. */
enum YAC_INTERP_EXCH_STATUS {
  YAC_INTERP_EXCH_IDLE     = 0, //!< No ongoing exchange.
  YAC_INTERP_EXCH_WAIT_PUT = 1, //!< Waiting for put phase completion.
  YAC_INTERP_EXCH_WAIT_GET = 2, //!< Waiting for get phase completion.
  YAC_INTERP_EXCH_ACTIVE   = 3, //!< Exchange is active
};

/** @brief Status returned by test routines. */
enum YAC_INTERP_EXCH_TEST_STATUS {
  YAC_INTERP_EXCH_INCOMPLETE = 0, //!< Operation still in progress.
  YAC_INTERP_EXCH_COMPLETE   = 1, //!< No ongoing operation.
};

struct yac_interpolation_exchange;


/**
 * @brief Create a new interpolation exchange object.
 *
 * @param[in] redists         Array of redistribution handles (yaxt)\n
 *                            dimensions: [num_fields]
 * @param[in] num_fields      Number of fields involved in the exchange.
 * @param[in] collection_size Number of field collections handled.
 * @param[in] with_frac_mask  Nonzero to enable fractional mask support.
 * @param[in] name            Name of the exchange (for logging/debugging).
 *
 * @return Newly allocated interpolation exchange object.
 */
struct yac_interpolation_exchange * yac_interpolation_exchange_new(
  Xt_redist * redists, size_t num_fields, size_t collection_size,
  int with_frac_mask, char const * name);

/**
 * @brief Create a deep copy of an interpolation exchange.
 *
 * @param[in] exchange Exchange object to copy.
 * @return Newly allocated copy of the exchange.
 */
struct yac_interpolation_exchange * yac_interpolation_exchange_copy(
  struct yac_interpolation_exchange * exchange);


/**
 * @brief Increase the reference count of an exchange object.
 *
 * @param[in,out] exchange Exchange object.
 */
void yac_interpolation_exchange_inc_ref_count(
  struct yac_interpolation_exchange * exchange);

/**
 * @brief Query whether the current process participates as source.
 *
 * @param[in] exchange Exchange object.
 * @retval Nonzero if the process holds source data
 * @retval Zero otherwise.
 */
int yac_interpolation_exchange_is_source(
  struct yac_interpolation_exchange * exchange);

/**
 * @brief Query whether the current process participates as target.
 *
 * @param[in] exchange Exchange object.
 * @retval Nonzero if the process holds target data
 * @retval Zero otherwise.
 */
int yac_interpolation_exchange_is_target(
  struct yac_interpolation_exchange * exchange);

/**
 * @brief Execute the full exchange (put + get) synchronously.
 *
 * @param[in,out] exchange   Exchange object.
 * @param[in]     send_data  Array of source field pointers.
 * @param[out]    recv_data  Array of target field pointers.
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_execute(
  struct yac_interpolation_exchange * exchange,
  double const ** send_data, double ** recv_data, char const * routine_name);

/**
 * @brief Execute only the put phase asynchronously.
 *
 * @param[in,out] exchange   Exchange object.
 * @param[in]     send_data  Array of source field pointers.
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_execute_put(
  struct yac_interpolation_exchange * exchange, double const ** send_data,
  char const * routine_name);


/**
 * @brief Wait for completion of pending put/get phases.
 *
 * @param[in,out] exchange   Exchange object.
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_wait(
  struct yac_interpolation_exchange * exchange, char const * routine_name);

/**
 * @brief Test whether the put phase has completed.
 *
 * @param[in] exchange Exchange object.
 * @param[in] routine_name Name of the calling routine (for logging).
 * @return ::YAC_INTERP_EXCH_COMPLETE if no open put operation is in
 *         progress, ::YAC_INTERP_EXCH_INCOMPLETE otherwise.
 */
enum YAC_INTERP_EXCH_TEST_STATUS yac_interpolation_exchange_put_test(
  struct yac_interpolation_exchange * exchange, char const * routine_name);

/**
 * @brief Test whether the get phase has completed.
 *
 * @param[in] exchange Exchange object.
 * @param[in] routine_name Name of the calling routine (for logging).
 * @return ::YAC_INTERP_EXCH_COMPLETE if no open get operation is in
 *         progress, ::YAC_INTERP_EXCH_INCOMPLETE otherwise.
 */
enum YAC_INTERP_EXCH_TEST_STATUS yac_interpolation_exchange_get_test(
  struct yac_interpolation_exchange * exchange, char const * routine_name);

/*
 * @brief Query the current status of the exchange.
 *
 * @param[in] exchange Exchange object.
 * @param[in] routine_name Name of the calling routine (for logging).
 * @return Current status as ::YAC_INTERP_EXCH_STATUS.
 */
enum YAC_INTERP_EXCH_STATUS yac_interpolation_exchange_status(
  struct yac_interpolation_exchange * exchange, char const * routine_name);

/**
 * @brief Execute the get phase and receive target data synchronously.
 *
 * @param[in,out] exchange Exchange object.
 * @param[out]    recv_data Array of target field pointers.
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_execute_get(
  struct yac_interpolation_exchange * exchange, double ** recv_data,
  char const * routine_name);

/**
 * @brief Execute the get phase asynchronously.
 *
 * @param[in,out] exchange Exchange object.
 * @param[out]    recv_data Array of target field pointers.
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_execute_get_async(
  struct yac_interpolation_exchange * exchange, double ** recv_data,
  char const * routine_name);

/**
 * @brief Query whether the exchange has fractional mask support.
 *
 * @param[in] exchange Exchange object.
 * @retval Nonzero if fractional mask support is enabled
 * @retval Zero otherwise.
 */
int yac_interpolation_exchange_with_frac_mask(
  struct yac_interpolation_exchange * exchange);

/**
 * @brief Delete an interpolation exchange and release resources.
 *
 * @param[in,out] exchange Exchange object (NULL is safe).
 * @param[in]     routine_name Name of the calling routine (for logging).
 */
void yac_interpolation_exchange_delete(
  struct yac_interpolation_exchange * exchange, char const * routine_name);

#endif // INTERPOLATION_EXCHANGE_H
