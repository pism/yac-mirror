// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
#define YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H

#include <stddef.h>
#include "couple_config_internal.h"


struct yac_couple_config_config_output {
  char const * name;                   //< name of the file
  enum yac_text_filetype type;         //< type of the file
  char const * ref;                    //< name of the synchronization location
                                       //< at which this file is to be written
                                       //< out
  enum flag_value include_definitions; //< include user definitions (components,
                                       //< grids, and fields)
};

/**
 * Returns the vtable for a config output.
 */
struct yac_dist_merge_vtable yac_couple_config_config_output_vtable();

#endif // YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
