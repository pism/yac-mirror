// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
#define YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H

#include "couple_config.h"
#include "couple_config_internal.h"

struct yac_couple_config_config_output {
  char const * name;                   //!< name of the file
  enum yac_text_filetype type;         //!< type of the file
  char const * ref;                    //!< name of the synchronization location
                                       //!< at which this file is to be written
                                       //!< out
  enum yac_couple_config_flag_value
                  include_definitions; //!< include debug definitions
                                       //!< (components, grids, and fields)
};

/**
 * Free all config outputs and their dynamic data from a coupling
 * configuration.
 *
 * @param[in,out] couple_config Coupling configuration.
 */
void yac_couple_config_config_outputs_free_all(
  struct yac_couple_config * couple_config);

/**
 * Get the include_definitions flag from a config output entry,
 * returning YAC_COUPLE_CONFIG_FLAG_FALSE as the default when the flag is unset.
 *
 * @param[in] config_output Config output entry.
 * @return include_definitions flag value.
 */
enum yac_couple_config_flag_value
  yac_couple_config_config_output_get_include_definitions(
    struct yac_couple_config_config_output const * config_output);

/**
 * Synchronize and merge all config output entries across ranks.
 *
 * @param[in,out] couple_config Coupling configuration.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_merge_config_output(
  struct yac_couple_config * couple_config, MPI_Comm comm);

#endif // YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
