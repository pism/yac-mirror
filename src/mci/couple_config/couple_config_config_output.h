// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
#define YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H

#include "yac_mpi_common.h"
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
 * Append a config output entry to the list of config outputs, checking for
 * consistency with existing entries.
 *
 * @param[in,out] config_outputs      Config output entries.
 * @param[in,out] num_config_outputs  Current number of config output entries.
 * @param[in]     filename            Name of the output file
 *                                    (must not be NULL or empty).
 * @param[in]     filetype            Type of the output file.
 * @param[in]     ref                 Reference name for synchronization
 *                                    (must not be NULL or empty).
 * @param[in]     include_definitions Flag indicating whether to include
 *                                    definitions
 */
void yac_couple_config_config_output_append(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs, char const * filename,
  enum yac_text_filetype filetype, char const * ref, int include_definitions);

/**
 * Free a config output entry and all its dynamic data.
 *
 * @param[in,out] config_output Config output entry.
 */
void yac_couple_config_config_output_free(
  struct yac_couple_config_config_output * config_output);

/**
 * Free all config outputs and their dynamic data from a coupling
 * configuration.
 *
 * @param[in,out] config_outputs Config output entries.
 * @param[in,out] num_config_outputs Number of config output entries.
 */
void yac_couple_config_config_outputs_free(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs);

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
 * @param[in,out] config_outputs Config output entries.
 * @param[in,out] num_config_outputs Number of config output entries.
 * @param[in]     comm          MPI communicator.
 */
void yac_couple_config_config_outputs_merge(
  struct yac_couple_config_config_output ** config_outputs,
  size_t * num_config_outputs, MPI_Comm comm);

#endif // YAC_COUPLE_CONFIG_CONFIG_OUTPUT_H
