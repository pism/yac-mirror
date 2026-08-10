// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

/**
 * \file
 * \brief Macros for testing code paths that are expected to abort.
 *
 * The YAC_TEST_EXPECT_ABORT_* macros install an abort handler that longjmps
 * back to the macro instead of terminating the process. This allows to test
 * several unhappy paths from within a single test program and to continue
 * testing afterwards.
 *
 * Each use states the expected outcome, which is compared to the actual one.
 * The expected outcome also determines whether the statement is executed at
 * all: in code coverage builds the internal asserts are compiled out, and
 * since an assert is the precondition for the code following it, a statement
 * that is expected to abort must not be executed in such builds. Statements
 * that are expected to complete normally (expected outcome
 * YAC_TEST_ABORT_NO_CALL) are always executed.
 *
 * Jumping out of the aborting routine skips all of its remaining code, which
 * puts a couple of restrictions on where these macros can be used. YAC does
 * not support being called again after the abort handler was invoked (see the
 * remark on yac_set_abort_handler), so each use has to be checked against the
 * routine that is expected to abort:
 *
 * - MPI: the aborting process does not execute the MPI calls that follow the
 *   abort in the tested routine. The macros may only be used if this cannot
 *   lead to unmatched communication, either because the abort is raised by all
 *   processes at the same point (YAC_TEST_EXPECT_ABORT_PAR_ALL) or because the
 *   remaining processes stop communicating as well (this has to be checked for
 *   YAC_TEST_EXPECT_ABORT_PAR_ANY). Otherwise the remaining processes will
 *   block in a collective call or, worse, match the reduction of the macro
 *   itself.
 * - MPI: the expected outcome passed to the parallel macros has to be
 *   identical on all processes of the communicator. Otherwise some processes
 *   would skip the statement in a code coverage build while the others reach
 *   the reduction of the macro and block.
 * - Resources: everything the aborting routine had allocated locally is
 *   leaked. Do not use these macros in builds that check for memory leaks.
 * - State: the abort has to be raised before the tested routine modified any
 *   object that the test continues to use afterwards.
 * - Local variables: the macros are based on setjmp/longjmp, so any local
 *   variable of the calling function that is modified by the statement and
 *   read after the macro has to be declared volatile (C11 7.13.2.1).
 *   Otherwise the modification may be rolled back by the longjmp in
 *   optimized builds, because the variable may be kept in a register that is
 *   restored to its setjmp-time value.
 */

#ifndef TEST_EXPECT_ABORT_H
#define TEST_EXPECT_ABORT_H

#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <mpi.h>

#include "ppm/core.h"
#include "yac_assert.h"

/**
 * Possible outcomes of a statement executed under the test abort handler.
 * The parallel macros OR these values together to combine the per-process
 * outcomes, hence each has to be a distinct single bit. The nonzero values
 * are also passed to longjmp; YAC_TEST_ABORT_NO_CALL is never used with
 * longjmp (it corresponds to the direct return from setjmp).
 */
enum yac_test_abort_result {
  YAC_TEST_ABORT_NO_CALL    = 1 << 0, ///< abort handler was never invoked
  YAC_TEST_ABORT_EXPECTED   = 1 << 1, ///< abort was called with expected message
  YAC_TEST_ABORT_UNEXPECTED = 1 << 2, ///< abort was called with unexpected message
};

/**
 * Is 0 if statements that are expected to abort are not executed at all
 * (code coverage builds, see above) and 1 otherwise.
 */
#if defined(YAC_CODE_COVERAGE_TEST)
#  define YAC_TEST_ABORT_UNHAPPY_PATH_ENABLED 0
#else
#  define YAC_TEST_ABORT_UNHAPPY_PATH_ENABLED 1
#endif

// ---- internal state (one copy per translation unit) -------------------------

enum {YAC_TEST_ABORT_MSG_LEN = 1024};

static struct {
  jmp_buf      jmp;
  char const * substr_;
  char         msg_[YAC_TEST_ABORT_MSG_LEN];
  int          active_;
} yac_test_abort_state_ __attribute__((unused));

/** Internal abort handler: longjmps back into the calling macro. */
static inline void yac_test_abort_handler_(
  MPI_Comm comm, char const * msg, char const * source, int line) {

  UNUSED(comm); UNUSED(source); UNUSED(line);

  // the message may be stored in memory that is no longer valid once we
  // jumped out of the aborting routine, hence keep a copy of it
  snprintf(
    yac_test_abort_state_.msg_, sizeof(yac_test_abort_state_.msg_),
    "%s", (msg != NULL)?msg:"(null)");

  int is_expected =
    (yac_test_abort_state_.substr_ == NULL) ||
    (strstr(
       yac_test_abort_state_.msg_, yac_test_abort_state_.substr_) != NULL);

  longjmp(
    yac_test_abort_state_.jmp,
    is_expected?YAC_TEST_ABORT_EXPECTED:YAC_TEST_ABORT_UNEXPECTED);
}

/**
 * Internal check whether the statement has to be skipped, which is the case
 * for statements that are expected to abort in builds in which the internal
 * asserts are compiled out.
 */
static inline int yac_test_abort_skip_(
  enum yac_test_abort_result expected_result) {

#if YAC_TEST_ABORT_UNHAPPY_PATH_ENABLED
  UNUSED(expected_result);
  return 0;
#else
  return expected_result != YAC_TEST_ABORT_NO_CALL;
#endif
}

static inline char const * yac_test_abort_result_name_(
  enum yac_test_abort_result result) {

  switch (result) {
    case (YAC_TEST_ABORT_NO_CALL):    return "no abort";
    case (YAC_TEST_ABORT_EXPECTED):   return "abort with expected message";
    case (YAC_TEST_ABORT_UNEXPECTED): return "abort with unexpected message";
    default:                          return "invalid outcome";
  }
}

/**
 * Internal comparison of the actual and the expected outcome. Reports the
 * details of a mismatch and returns whether the test failed.
 * (counting the error is left to the caller)
 */
static inline int yac_test_abort_failed_(
  enum yac_test_abort_result result,
  enum yac_test_abort_result expected_result, char const * source, int line) {

  if (result == expected_result) return 0;

  fprintf(
    stderr, "ERROR(%s:%d): expected \"%s\" but got \"%s\"\n", source, line,
    yac_test_abort_result_name_(expected_result),
    yac_test_abort_result_name_(result));
  if (yac_test_abort_state_.msg_[0] != '\0')
    fprintf(
      stderr, "  abort message on this process: \"%s\"\n",
      yac_test_abort_state_.msg_);

  return 1;
}

/**
 * Internal combination of the per-process outcomes. If require_all is set,
 * only a unanimous outcome counts, otherwise an abort on any process
 * determines the result.
 */
static inline enum yac_test_abort_result yac_test_abort_reduce_(
  enum yac_test_abort_result result, MPI_Comm comm, int require_all) {

  int mask = (int)result;
  MPI_Allreduce(MPI_IN_PLACE, &mask, 1, MPI_INT, MPI_BOR, comm);

  enum yac_test_abort_result reduced;
  if (require_all) {
    // anything but a unanimous outcome is a failure
    switch (mask) {
      case YAC_TEST_ABORT_NO_CALL:
        reduced = YAC_TEST_ABORT_NO_CALL;
        break;
      case YAC_TEST_ABORT_EXPECTED:
        reduced = YAC_TEST_ABORT_EXPECTED;
        break;
      default:
        reduced = YAC_TEST_ABORT_UNEXPECTED;
        break;
    }

  } else {
    // an unexpected message dominates, an expected abort wins over
    // processes that did not abort at all
    switch (mask) {
      YAC_UNREACHABLE_DEFAULT(
        "unexpected mask value in yac_test_abort_reduce_");
      case YAC_TEST_ABORT_NO_CALL:
        reduced = YAC_TEST_ABORT_NO_CALL;
        break;
      case YAC_TEST_ABORT_EXPECTED:
      case YAC_TEST_ABORT_EXPECTED | YAC_TEST_ABORT_NO_CALL:
        reduced = YAC_TEST_ABORT_EXPECTED;
        break;
      case YAC_TEST_ABORT_UNEXPECTED:
      case YAC_TEST_ABORT_UNEXPECTED | YAC_TEST_ABORT_NO_CALL:
      case YAC_TEST_ABORT_UNEXPECTED | YAC_TEST_ABORT_EXPECTED:
      case YAC_TEST_ABORT_UNEXPECTED | YAC_TEST_ABORT_EXPECTED |
           YAC_TEST_ABORT_NO_CALL:
        reduced = YAC_TEST_ABORT_UNEXPECTED;
        break;
    }
  }

  return reduced;
}

/** Internal execution of the statement under the test abort handler. */
#define YAC_TEST_ABORT_RUN_(result_var, expected_substr, ...)       \
  do {                                                              \
    /* a nested use is not supported because there is only a single \
       jmp_buf per translation unit; the handler of the enclosing   \
       use has to be uninstalled first, otherwise die would longjmp \
       into it instead of terminating */                            \
    if (yac_test_abort_state_.active_) {                            \
      yac_restore_default_abort_handler();                          \
      die("nested use of YAC_TEST_EXPECT_ABORT_* is not supported");\
    }                                                               \
    /* volatile because the value is read after the return from     \
       longjmp */                                                   \
    yac_abort_func volatile yac_test_saved_handler_ =               \
      yac_get_abort_handler();                                      \
    yac_test_abort_state_.substr_ = (expected_substr);              \
    yac_test_abort_state_.msg_[0] = '\0';                           \
    yac_test_abort_state_.active_ = 1;                              \
    yac_set_abort_handler((yac_abort_func)yac_test_abort_handler_); \
    (result_var) = YAC_TEST_ABORT_NO_CALL;                          \
    switch (setjmp(yac_test_abort_state_.jmp)) {                    \
      case 0: /* direct return from setjmp                        */\
        __VA_ARGS__;                                                \
        break;                                                      \
      case YAC_TEST_ABORT_EXPECTED:                                 \
        (result_var) = YAC_TEST_ABORT_EXPECTED;                     \
        break;                                                      \
      default: /* YAC_TEST_ABORT_UNEXPECTED */                      \
        (result_var) = YAC_TEST_ABORT_UNEXPECTED;                   \
        break;                                                      \
    }                                                               \
    yac_set_abort_handler(yac_test_saved_handler_);                 \
    yac_test_abort_state_.active_ = 0;                              \
  } while (0)

// ---- public macros ---------------------------------------------------------

/**
 * YAC_TEST_EXPECT_ABORT_SERIAL(
 *   test_failed, expected_result, expected_substr, call)
 *
 * Execute `call` under a custom abort handler and compare the outcome to
 * `expected_result`:
 * - YAC_TEST_ABORT_NO_CALL    – `call` completes without triggering abort
 * - YAC_TEST_ABORT_EXPECTED   – abort is triggered with a message that
 *                               contains `expected_substr`
 * - YAC_TEST_ABORT_UNEXPECTED – abort is triggered with a message that does
 *                               not contain `expected_substr`
 *
 * `test_failed` is set to 0 if the outcome matches and to 1 otherwise, in
 * which case the details of the mismatch are written to stderr. Counting the
 * error is left to the caller.
 *
 * If `expected_result` is not YAC_TEST_ABORT_NO_CALL and the internal asserts
 * are compiled out, `call` is not executed and `test_failed` is set to 0.
 *
 * The original abort handler is always restored afterwards.
 *
 * @param test_failed      int lvalue receiving the result of the comparison
 * @param expected_result  expected outcome (enum yac_test_abort_result)
 * @param expected_substr  substring expected in the error message,
 *                         or NULL to accept any abort message
 * @param ...              statement to execute (last argument, so that it
 *                         may contain commas at bracket level zero)
 */
#define YAC_TEST_EXPECT_ABORT_SERIAL(                                  \
  test_failed, expected_result, expected_substr, ...)                  \
  do {                                                                 \
    enum yac_test_abort_result yac_test_expected_ = (expected_result); \
    if (yac_test_abort_skip_(yac_test_expected_)) {                    \
      (test_failed) = 0;                                               \
    } else {                                                           \
      /* volatile because the value is set between setjmp and longjmp  \
         and read afterwards */                                        \
      enum yac_test_abort_result volatile yac_test_result_;            \
      YAC_TEST_ABORT_RUN_(                                             \
        yac_test_result_, expected_substr, __VA_ARGS__);               \
      (test_failed) =                                                  \
        yac_test_abort_failed_(                                        \
          yac_test_result_, yac_test_expected_, __FILE__, __LINE__);   \
    }                                                                  \
  } while (0)

/**
 * YAC_TEST_EXPECT_ABORT_PAR_ANY(
 *   test_failed, expected_result, expected_substr, comm, call)
 *
 * Like YAC_TEST_EXPECT_ABORT_SERIAL, but combines the per-process outcomes
 * across all processes in `comm` before comparing them to `expected_result`:
 * - YAC_TEST_ABORT_UNEXPECTED – at least one process got an unexpected message
 * - YAC_TEST_ABORT_EXPECTED   – at least one process called abort with the
 *                               expected message (and none got unexpected)
 * - YAC_TEST_ABORT_NO_CALL    – no process called abort
 *
 * `expected_result` has to be identical on all processes in `comm`.
 *
 * The original abort handler is restored on every process before the reduce.
 *
 * @param test_failed      int lvalue receiving the result of the comparison
 * @param expected_result  expected outcome (enum yac_test_abort_result)
 * @param expected_substr  substring expected in the error message,
 *                         or NULL to accept any abort message
 * @param comm             MPI communicator
 * @param ...              statement to execute (last argument, so that it
 *                         may contain commas at bracket level zero)
 */
#define YAC_TEST_EXPECT_ABORT_PAR_ANY(                                 \
  test_failed, expected_result, expected_substr, comm, ...)            \
  do {                                                                 \
    enum yac_test_abort_result yac_test_expected_ = (expected_result); \
    if (yac_test_abort_skip_(yac_test_expected_)) {                    \
      (test_failed) = 0;                                               \
    } else {                                                           \
      /* volatile because the value is set between setjmp and longjmp  \
         and read afterwards */                                        \
      enum yac_test_abort_result volatile yac_test_result_;            \
      YAC_TEST_ABORT_RUN_(                                             \
        yac_test_result_, expected_substr, __VA_ARGS__);               \
      (test_failed) =                                                  \
        yac_test_abort_failed_(                                        \
          yac_test_abort_reduce_(yac_test_result_, (comm), 0),         \
          yac_test_expected_, __FILE__, __LINE__);                     \
    }                                                                  \
  } while (0)

/**
 * YAC_TEST_EXPECT_ABORT_PAR_ALL(
 *   test_failed, expected_result, expected_substr, comm, call)
 *
 * Like YAC_TEST_EXPECT_ABORT_PAR_ANY, but requires that every process in
 * `comm` calls the abort handler:
 * - YAC_TEST_ABORT_EXPECTED   – every process called abort with the expected
 *                               message
 * - YAC_TEST_ABORT_NO_CALL    – no process called abort
 * - YAC_TEST_ABORT_UNEXPECTED – all other cases (mixed outcomes or unexpected
 *                               message)
 *
 * `expected_result` has to be identical on all processes in `comm`.
 *
 * The original abort handler is restored on every process before the reduce.
 *
 * @param test_failed      int lvalue receiving the result of the comparison
 * @param expected_result  expected outcome (enum yac_test_abort_result)
 * @param expected_substr  substring expected in the error message,
 *                         or NULL to accept any abort message
 * @param comm             MPI communicator
 * @param ...              statement to execute (last argument, so that it
 *                         may contain commas at bracket level zero)
 */
#define YAC_TEST_EXPECT_ABORT_PAR_ALL(                                 \
  test_failed, expected_result, expected_substr, comm, ...)            \
  do {                                                                 \
    enum yac_test_abort_result yac_test_expected_ = (expected_result); \
    if (yac_test_abort_skip_(yac_test_expected_)) {                    \
      (test_failed) = 0;                                               \
    } else {                                                           \
      /* volatile because the value is set between setjmp and longjmp  \
         and read afterwards */                                        \
      enum yac_test_abort_result volatile yac_test_result_;            \
      YAC_TEST_ABORT_RUN_(                                             \
        yac_test_result_, expected_substr, __VA_ARGS__);               \
      (test_failed) =                                                  \
        yac_test_abort_failed_(                                        \
          yac_test_abort_reduce_(yac_test_result_, (comm), 1),         \
          yac_test_expected_, __FILE__, __LINE__);                     \
    }                                                                  \
  } while (0)

#endif // TEST_EXPECT_ABORT_H
