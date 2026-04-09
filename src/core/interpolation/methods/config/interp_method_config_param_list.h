// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef INTERP_METHOD_CONFIG_PARAM_LIST_H
#define INTERP_METHOD_CONFIG_PARAM_LIST_H

#include "interp_method_config_param_internal.h"
#include <stddef.h>

/**
 * @brief Function pointer type for creating a default element and associated
 *        parameter for a list parameter.
 *
 * The function must allocate and return both a new element (void*) and its
 * associated yac_interp_method_config_param pointer. The element is the user
 * data, the parameter is the config param object for that element.
 *
 * @param[out] element_ptr Pointer to the new element (void*)
 * @param[out] param_ptr   Pointer to the new yac_interp_method_config_param*
 * @return 0 on success, nonzero on error
 */
typedef int (*yac_interp_method_config_param_factory_ptr)(
  void **element_ptr,
  struct yac_interp_method_config_param **param_ptr);

/**
 * @brief Function pointer type for creating a param for an existing element.
 *
 * Called during list param initialisation for each element that already
 * exists in the backing array.  If NULL, existing elements have no param.
 *
 * @param[in]  element   Existing element (void *)
 * @param[out] param_ptr Output: param object for this element
 * @return 0 on success, nonzero on error
 */
typedef int (*yac_interp_method_config_param_element_get_param_ptr)(
  void *element,
  struct yac_interp_method_config_param **param_ptr);

/**
 * @brief Create a new list parameter.
 *
 * Ownership of the backing list and list elements always stays with the
 * caller. The constructor only wraps configuration params around the
 * elements.
 *
 * If element_get_param is NULL, *list must be NULL (no pre-existing
 * elements).
 *
 * @param name              Name of the list parameter
 * @param list              Pointer to the backing NULL-terminated array
 * @param default_factory   Factory for new (appended) elements and params
 * @param element_get_param Factory to get the param for an already-existing
 *                          element; may be NULL only when *list is NULL
 * @return Pointer to new list parameter object
 */
struct yac_interp_method_config_param *
yac_interp_method_config_param_list_new(
  const char *name,
  void ***list,
  yac_interp_method_config_param_factory_ptr default_factory,
  yac_interp_method_config_param_element_get_param_ptr element_get_param);

#endif // INTERP_METHOD_CONFIG_PARAM_LIST_H
