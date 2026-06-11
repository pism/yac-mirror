// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_H
#define INTERP_METHOD_H

#include "interpolation/interp_weights.h"
#include "interpolation/interp_grid.h"
#include "yac_types.h"

/**
 * \file interp_method.h
 * @brief Defines the interface of the interpolation method "base class" in YAC.
 *
 * This header provides the public API and type definitions for all
 * interpolation methods in YAC, serving as the base interface for method
 * implementations.
 *
 * Constructors for concrete interpolation method implementations can be found
 * in method-specific include files (e.g., \ref yac_interp_method_avg_new in
 * \ref interp_method_avg.h).
 */

// YAC PUBLIC HEADER START

//! Maximum length for routine names (used as keys for callback registration)
#define YAC_MAX_ROUTINE_NAME_LENGTH (256)

//! Maximum length for file names (used in user file interpolation)
#define YAC_MAX_FILE_NAME_LENGTH (512)

/**
 * Enumeration of supported interpolation methods.
 */
enum yac_interpolation_list {
  YAC_UNDEFINED,                 //!< Undefined interpolation method
  YAC_AVERAGE,                   //!< Simple averaging (or linear) interpolation
  YAC_N_NEAREST_NEIGHBOR,        //!< N-nearest-neighbor interpolation
  YAC_CONSERVATIVE,              //!< Conservative remapping (area/flux conserving)
  YAC_SOURCE_TO_TARGET_MAP,      //!< Source-to-target mapping (inverse N-nearest-neighbor)
  YAC_FIXED_VALUE,               //!< Assigns a fixed value to all targets
  YAC_USER_FILE,                 //!< User-supplied weights from file
  YAC_CHECK,                     //!< Diagnostic check method (for testing)
  YAC_BERNSTEIN_BEZIER,          //!< Bernstein-Bezier interpolation
  YAC_RADIAL_BASIS_FUNCTION,     //!< Radial basis function interpolation
  YAC_CREEP,                     //!< Creep-fill interpolation
  YAC_USER_CALLBACK,             //!< Interpolation using user-defined weight
                                 //!< computation callback routine
  YAC_NEAREST_CORNER_CELLS,      //!< Nearest-corner-cell interpolation
  YAC_DISTANCE_NEAREST_NEIGHBOR, //!< Distance-nearest-neighbor interpolation
  YAC_LAST                       //!< Sentinel value for the end of the list
};

/**
 * @brief Opaque structure representing an interpolation method instance.
 *
 * The details of this structure are hidden from the user. Instances are created
 * and managed internally by the YAC library.
 */
struct interp_method;

/**
 * @brief Perform weight computation using given interpolation stack and grid.
 *
 * This function computes the interpolation weights for the specified
 * interpolation stack and source/target grid configuration (`interp_grid`).
 * The input is an interpolation stack:
 * An array of pointers to interpolation methods, where the last entry must be
 * NULL to mark the end of the list.
 *
 * @param method      Array of pointers to interpolation method instances
 *                    (stack), NULL-terminated (last entry must be NULL)
 * @param interp_grid Pointer to the interpolation grid
 * @return            Pointer to the resulting interpolation weights structure
 */
struct yac_interp_weights * yac_interp_method_do_search(
  struct interp_method ** method, struct yac_interp_grid * interp_grid);

/**
 * @brief Delete an interpolation stack and free its resources
 *        (but not the pointer array).
 *
 * This function deletes all interpolation method instances in the stack
 * pointed to by `method`.
 * The pointer array itself (the stack) is not freed; only the method instances
 * are deleted. The stack must be NULL-terminated.
 *
 * @param method Array of pointers to interpolation method instances (stack),
 *        NULL-terminated
 */
void yac_interp_method_delete(struct interp_method ** method);

/**
 * @brief Free static internal resources of all interpolation methods.
 *
 * Cleans up static internal resources such as lookup tables for callback
 * functions used by the check and user callback interpolation methods. This
 * function should be called to release memory used by these resources after all
 * interpolation operations are complete.
 */
void yac_interp_method_cleanup();

// YAC PUBLIC HEADER STOP

#endif // INTERP_METHOD_H
