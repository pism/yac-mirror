// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_ONEOF_H
#define INTERP_METHOD_CONFIG_PARAM_ONEOF_H

#include "interpolation/methods/config/interp_method_config_param.h"


/**
 * @brief Function pointer type for creating a default subparameter and
 *        associated object for a oneof parameter.
 *
 * The function must allocate and return both a new object (void*) and its
 * associated yac_interp_method_config_param pointer. The object is the user data,
 * the parameter is the config param object for that subparameter.
 *
 * @param name        Name of the subparameter to create. If NULL, the
 *                    factory must create the default selection.
 * @param[out] obj    Pointer to the new object (void*)
 * @param[out] param  Pointer to the new yac_interp_method_config_param*
 * @param[out] is_default  Flag (int) indicating if this is the default
 *                         subparameter
 * @return 0 on success, nonzero on error
 */
typedef int (*yac_interp_method_config_param_oneof_factory_ptr)(
  const char *name,
  void **obj,
  struct yac_interp_method_config_param **param,
  int *is_default);

/**
 * @brief Create a new one-of struct parameter with a given name and a
 *        default_factory.
 *
 * TODO: fix description
 * The factory is used to create the initial (default) subparameter and its
 * associated object. The pointer to the created object is returned via the
 * obj argument. The caller may pre-set *obj to provide context to the
 * factory.
 *
 * @param name            Name of the struct parameter (must not be NULL or
 *                        empty)
 * @param default_factory Function pointer to create the default subparameter
 *                        and object (must not be NULL)
 * @param obj             Pointer to the oneof object pointer. If *obj is
 *                        NULL, the active subparameter is created lazily via
 *                        default_factory. If *obj is non-NULL, the oneof is
 *                        considered already defined.
 * @param subparam        Optional already-created active subparameter. Must
 *                        be NULL if *obj is NULL. Ownership is transferred
 *                        to the returned oneof parameter.
 * @param subparam_is_default  Non-zero if the predefined subparam represents
 *                        the default choice of the oneof. Only evaluated when
 *                        *obj is non-NULL (i.e. a predefined subparam is
 *                        provided); ignored otherwise.
 * @return Pointer to new one-of struct parameter object, or NULL on error
 */
struct yac_interp_method_config_param * yac_interp_method_config_param_oneof_new(
  const char *name,
  yac_interp_method_config_param_oneof_factory_ptr default_factory,
  void **obj,
  struct yac_interp_method_config_param *subparam,
  int subparam_is_default);

#endif // INTERP_METHOD_CONFIG_PARAM_ONEOF_H
