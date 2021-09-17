/**
 * @file couple_config.c
 * @brief Structs and interfaces to defined coupling configuration
 *
 * Stores reads in coupling configuration and sets up data structures
 * to do the coupling.
 *
 * @copyright Copyright  (C)  2021 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
 * URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
 *
 * This file is part of YAC.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are  permitted provided that the following conditions are
 * met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright
 * notice, this list of conditions and the following disclaimer in the
 * documentation and/or other materials provided with the distribution.
 *
 * Neither the name of the DKRZ GmbH nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 * OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef COUPLE_CONFIG_H
#define COUPLE_CONFIG_H

#include "grid.h"
#include "component.h"
#include "yac_mpi.h"
#include "interp_method_nnn.h"
#include "mtime_calendar.h"
#include "xml/interpolation_enum.h"
#include "interp_method_avg.h"
#include "interp_method_conserv.h"
#include "interp_method_spmap.h"

#define MAX_ROUTINE_NAME_LENGTH (256)
#define MAX_FILE_NAME_LENGTH (512)

/** \example test_couple_config_parallel1.c
 * This example show how to set up a couple configuration. It uses three
 * processes.
 */

/** \example test_couple_config_parallel2.c
 * This example show how to set up a couple configuration. It uses nine
 * processes.
 */

/** \example test_couple_config_parallel3.c
 * This example show how to set up a couple configuration. It uses nine
 * processes.
 */

/** \example test_couple_config_parallel4.c
 * This example show how to set up a couple configuration. It uses nine
 * processes.
 */

enum yac_time_unit_type {
   C_MILLISECOND = 0,
   C_SECOND      = 1,
   C_MINUTE      = 2,
   C_HOUR        = 3,
   C_DAY         = 4,
   C_MONTH       = 5,
   C_YEAR        = 6,
   C_ISO_FORMAT  = 7,
};

enum yac_reduction_type {
  INSTANT      = 0,
  ACCUMULATE   = 1,
  TIME_AVERAGE = 2,
};

union yac_interp_stack_config_entry {
  // - every interpolation type needs to have the entry type as first
  //   entry in order to be able to compare them using memcmp
  // - no pointers are allowed here in order to be comparable
  struct {
    enum yac_interpolation_list type;
  } general;
  struct {
    enum yac_interpolation_list type;
    enum yac_interp_avg_weight_type reduction_type;
    int partial_coverage;
  } average;
  struct {
    enum yac_interpolation_list type;
    struct yac_nnn_config config;
  } n_nearest_neighbor,
    radial_basis_function;
  struct {
    enum yac_interpolation_list type;
    int order;
    int enforced_conserv;
    int partial_coverage;
    enum yac_interp_method_conserv_normalisation normalisation;
  } conservative;
  struct {
    enum yac_interpolation_list type;
    double spread_distance;
    enum yac_interp_spmap_weight_type weight_type;
  } spmap;
  struct {
    enum yac_interpolation_list type;
  } hcsbb;
  struct {
    enum yac_interpolation_list type;
    char filename[MAX_FILE_NAME_LENGTH];
    char src_grid_name[MAX_FILE_NAME_LENGTH];
    char tgt_grid_name[MAX_FILE_NAME_LENGTH];
    int io_proc_step;
  } user_file;
  struct {
    enum yac_interpolation_list type;
    double value;
  } fixed;
  struct {
    enum yac_interpolation_list type;
    char constructor_key[MAX_ROUTINE_NAME_LENGTH];
    char do_search_key[MAX_ROUTINE_NAME_LENGTH];
  } check;
  struct {
    enum yac_interpolation_list type;
    int creep_distance;
  } creep;
};

struct yac_interp_stack_config {
  union yac_interp_stack_config_entry * config;
  size_t size;
};

struct yac_couple_config;
struct yac_couple_config_vtable {
  void (*delete)(struct yac_couple_config * couple_config);
  size_t (*get_num_couples)(struct yac_couple_config * couple_config);
  size_t (*get_num_couple_transients)(
    struct yac_couple_config * couple_config, size_t couple_idx);
  void (*get_couple_component_ids)(
    struct yac_couple_config * couple_config, size_t couple_idx,
    int couple_component_ids[2]);
  int (*component_name_is_valid)(
    struct yac_couple_config * couple_config, char const * component_name);
  size_t (*get_num_components)(struct yac_couple_config * couple_config);
  int (*get_component_id)(
    struct yac_couple_config * couple_config, size_t component_index);
  char const * (*get_component_name)(
    struct yac_couple_config * couple_config, size_t component_index);
  char const * (*get_component_name_by_id)(
    struct yac_couple_config * couple_config, int component_id);
  int (*get_component_id_by_name)(
    struct yac_couple_config * couple_config, char const * component_name);
  struct yac_interp_stack_config (*get_interp_stack)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  void (*get_transient_grid_names)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx,
    char const ** src_grid_name, char const ** tgt_grid_name);
  size_t (*get_transient_collection_size)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  void (*get_transient_component_ids)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx,
    int * src_component_id, int * tgt_component_id);
  char const * (*get_transient_name)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  int (*mapping_on_source)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  enum yac_time_unit_type (*get_timestep_unit)(
    struct yac_couple_config * couple_config);
  char const * (*get_coupling_period)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  void (*get_source_timestep)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
  void (*get_target_timestep)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
  enum yac_reduction_type (*get_coupling_period_operation)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  void (*set_datetime)(
    struct yac_couple_config * couple_config,
    char const * start, char const * end);
  char const * (*get_start_datetime)(struct yac_couple_config * couple_config);
  char const * (*get_end_datetime)(struct yac_couple_config * couple_config);
  int (*get_grid_id_by_name)(
    struct yac_couple_config * couple_config, char const * grid_name);
  int (*enforce_write_weight_file)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  char const * (*get_weight_file_name)(
    struct yac_couple_config * couple_config,
    size_t couple_idx, size_t transient_idx);
  int (*redirect_stdout)(struct yac_couple_config * couple_config);
  int (*contains_grid_name)(
    struct yac_couple_config * couple_config, char const * grid_name);
  int (*get_transient_id_by_transient_name)(
    struct yac_couple_config * couple_config, char const * transient_name);
  int (*transient_config_is_valid)(
    struct yac_couple_config * couple_config,
    int component_id, int grid_id, int transient_id);
  calendarType (*get_calendar)(struct yac_couple_config * couple_config);
};

struct yac_couple_config {

   struct yac_couple_config_vtable *vtable;
};

void yac_couple_config_delete(struct yac_couple_config * couple_config);
size_t yac_couple_config_get_num_couples(
  struct yac_couple_config * couple_config);
size_t yac_couple_config_get_num_couple_transients(
  struct yac_couple_config * couple_config, size_t couple_idx);
void yac_couple_config_get_couple_component_ids(
  struct yac_couple_config * couple_config, size_t couple_idx,
  int couple_component_ids[2]);
int yac_couple_config_component_name_is_valid(
  struct yac_couple_config * couple_config, char const * component_name);
size_t yac_couple_config_get_num_components(
  struct yac_couple_config * couple_config);
int yac_couple_config_get_component_id(
  struct yac_couple_config * couple_config, size_t component_index);
char const * yac_couple_config_get_component_name(
  struct yac_couple_config * couple_config, size_t component_index);
char const * yac_couple_config_get_component_name_by_id(
  struct yac_couple_config * couple_config, int component_id);
int yac_couple_config_get_component_id_by_name(
  struct yac_couple_config * couple_config, char const * component_name);
struct yac_interp_stack_config yac_couple_config_get_interp_stack(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
void yac_couple_config_get_transient_grid_names(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  char const ** src_grid_name, char const ** tgt_grid_name);
void yac_couple_config_get_transient_component_ids(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx,
  int * src_component_id, int * tgt_component_id);
size_t yac_couple_config_get_transient_collection_size(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
char const * yac_couple_config_get_transient_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
int yac_couple_config_mapping_on_source(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
enum yac_time_unit_type yac_couple_config_get_timestep_unit(
  struct yac_couple_config * couple_config);
char const * yac_couple_config_get_coupling_period(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
void yac_couple_config_get_source_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
void yac_couple_config_get_target_timestep(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx, char const ** timestep, int * lag);
enum yac_reduction_type yac_couple_config_get_coupling_period_operation(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
void yac_couple_config_set_datetime(
  struct yac_couple_config * couple_config,
  char const * start, char const * end);
char const * yac_couple_config_get_start_datetime(
  struct yac_couple_config * couple_config);
char const * yac_couple_config_get_end_datetime(
  struct yac_couple_config * couple_config);
int yac_couple_config_get_grid_id_by_name(
  struct yac_couple_config * couple_config, char const * grid_name);
int yac_couple_config_enforce_write_weight_file(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
char const * yac_couple_config_get_weight_file_name(
  struct yac_couple_config * couple_config,
  size_t couple_idx, size_t transient_idx);
int yac_couple_config_redirect_stdout(
  struct yac_couple_config * couple_config);
int yac_couple_config_contains_grid_name(
  struct yac_couple_config * couple_config, char const * grid_name);
int yac_couple_config_get_transient_id_by_transient_name(
  struct yac_couple_config * couple_config, char const * transient_name);
int yac_couple_config_transient_config_is_valid(
  struct yac_couple_config * couple_config,
  int component_id, int grid_id, int transient_id);
calendarType yac_couple_config_get_calendar(
  struct yac_couple_config * couple_config);

struct yac_instance;
/**
 * Constructor for a yac instance
 * @param[in] xml_filename    coupling xml configuration
 * @param[in] schema_filename corresponding ml schema file
 * @param[in] comm            MPI communicator that contains the processes of
 *                            all components that will be registered with this
 *                            yac instance
 * @return yac instance
 */
struct yac_instance * yac_instance_new(
  const char * xml_filename, const char * schema_filename, MPI_Comm comm);

/**
 * Destructor for a yac instance
 * @param[in] instance yac instance to be deleted
 */
void yac_instance_delete(struct yac_instance * instance);

/**
 * Definition of job start and end datetime
 * @param[in] instance       yac instance
 * @param[in] start_datetime calendar job start datetime
 * @param[in] end_datetime   calendar job end datetime
 */
void yac_instance_def_datetime(
  struct yac_instance * instance, const char * start_datetime,
  const char * end_datetime );

/**
 * query routine for the start datetime of the job
 * @param[in] instance yac instance
 * @return start datetime
 */
char * yac_instance_get_start_datetime(struct yac_instance * instance);

/**
 * query routine for the end datetime of the job
 * @param[in] instance yac instance
 * @return end datetime
 */
char * yac_instance_get_end_datetime(struct yac_instance * instance);

/**
 * Get the coupling configuration data from a yac instance
 * @param[in] instance yac instance
 * @return coupling configuration data
 */
struct yac_couple_config * yac_instance_get_couple_config(
  struct yac_instance * instance);

/**
 * Defines the components for a yac instance
 * @param[in] instance   yac instance
 * @param[in] comp_names names of components
 * @param[in] num_comps  number of entries in comp_names
 */
void yac_instance_def_components(
  struct yac_instance * instance, char const ** comp_names, size_t num_comps);

/**
 * Adds a coupling field to a yac instance
 * @param[in] instance          yac instance
 * @param[in] field_name        name of the coupling field
 * @param[in] component_index   component index
 * @param[in] grid              grid
 * @param[in] interp_fields     interpolation fields
 * @param[in] num_interp_fields number of entries in interp_fields
 * @return pointer to coupling field
 */
struct coupling_field * yac_instance_add_field(
  struct yac_instance * instance, char const * field_name,
  size_t component_index, struct yac_basic_grid * grid,
  struct interp_field * interp_fields, size_t num_interp_fields);

/**
 * Gets a component defined in a yac instance
 * @param[in] instance          yac instance
 * @param[in] component_index   component index
 * @return component
 */
struct component * yac_instance_get_component(
  struct yac_instance * instance, size_t component_index);

/**
 * Get the coupling fields defined in a yac instance
 * @param[in]  instance   yac instance
 * @param[out] fields     array containing pointers to coupling fields
 * @param[out] num_fields number of entries in fields
 */
void yac_instance_get_fields(
  struct yac_instance * instance,
  struct coupling_field *** fields, size_t * num_fields);

/**
 * reads initiates the generation of all data structures required for
 * interpolation
 * @param[in] instance yac instance
 */
void yac_setup_instance(struct yac_instance * instance);

/**
 * returns a communicator for communicating between pairs of components
 *
 * @param[in]  instance   yac instance
 * @param[in]  comp_name1 name of first component
 * @param[in]  comp_name2 name of second component
 */
MPI_Comm yac_instance_get_pair_rootcomm(
  struct yac_instance * instance,
  char const * comp_name1, char const * comp_name2 );

#endif // COUPLE_CONFIG_H

