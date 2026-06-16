// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <mpi.h>

#include "yac_mpi_common.h"
#include "ensure_array_size.h"
#include "event.h"
#include "yac.h"
#include "yac_pak.h"
#include "mpi_handshake.h"
#include "utils_mci.h"
#include "version.h"
#include "instance.h"
#include "fields.h"
#include "couple_config/couple_config.h"
#include "config_yaml.h"
#include "geometry.h"
#include "yac_mpi.h"
#include "yac_assert.h"
#include "utils_common.h"
#include "interpolation/interpolation_exchange.h"
#include "interpolation/interp_weights.h"
#include "interpolation/interp_stack_config.h"
#include "collection_selection_internal.h"

int const YAC_LOCATION_CELL   = YAC_LOC_CELL;
int const YAC_LOCATION_CORNER = YAC_LOC_CORNER;
int const YAC_LOCATION_EDGE   = YAC_LOC_EDGE;

int const YAC_EXCHANGE_TYPE_INVALID = INVALID;
int const YAC_EXCHANGE_TYPE_NONE    = NOTHING;
int const YAC_EXCHANGE_TYPE_SOURCE  = SOURCE;
int const YAC_EXCHANGE_TYPE_TARGET  = TARGET;

int const YAC_ACTION_NONE               = NONE;
int const YAC_ACTION_REDUCTION          = REDUCTION;
int const YAC_ACTION_COUPLING           = COUPLING;
int const YAC_ACTION_RESTART            = RESTART;
int const YAC_ACTION_GET_FOR_RESTART    = GET_FOR_RESTART;
int const YAC_ACTION_PUT_FOR_RESTART    = PUT_FOR_RESTART;
int const YAC_ACTION_GET_FOR_CHECKPOINT = GET_FOR_CHECKPOINT;
int const YAC_ACTION_PUT_FOR_CHECKPOINT = PUT_FOR_CHECKPOINT;
int const YAC_ACTION_OUT_OF_BOUND       = OUT_OF_BOUND;

int const YAC_REDUCTION_TIME_NONE       = TIME_NONE;
int const YAC_REDUCTION_TIME_ACCUMULATE = TIME_ACCUMULATE;
int const YAC_REDUCTION_TIME_AVERAGE    = TIME_AVERAGE;
int const YAC_REDUCTION_TIME_MINIMUM    = TIME_MINIMUM;
int const YAC_REDUCTION_TIME_MAXIMUM    = TIME_MAXIMUM;

int const YAC_TIME_UNIT_MILLISECOND = C_MILLISECOND;
int const YAC_TIME_UNIT_SECOND = C_SECOND;
int const YAC_TIME_UNIT_MINUTE = C_MINUTE;
int const YAC_TIME_UNIT_HOUR = C_HOUR;
int const YAC_TIME_UNIT_DAY = C_DAY;
int const YAC_TIME_UNIT_MONTH = C_MONTH;
int const YAC_TIME_UNIT_YEAR = C_YEAR;
int const YAC_TIME_UNIT_ISO_FORMAT = C_ISO_FORMAT;

int const YAC_CALENDAR_NOT_SET = CALENDAR_NOT_SET;
int const YAC_PROLEPTIC_GREGORIAN = PROLEPTIC_GREGORIAN;
int const YAC_YEAR_OF_365_DAYS = YEAR_OF_365_DAYS;
int const YAC_YEAR_OF_360_DAYS = YEAR_OF_360_DAYS;

int const YAC_AVG_ARITHMETIC = YAC_INTERP_AVG_ARITHMETIC;
int const YAC_AVG_DIST = YAC_INTERP_AVG_DIST;
int const YAC_AVG_BARY = YAC_INTERP_AVG_BARY;

int const YAC_NCC_AVG = YAC_INTERP_NCC_AVG;
int const YAC_NCC_DIST = YAC_INTERP_NCC_DIST;

int const YAC_NNN_AVG = YAC_INTERP_NNN_AVG;
int const YAC_NNN_DIST = YAC_INTERP_NNN_DIST;
int const YAC_NNN_GAUSS = YAC_INTERP_NNN_GAUSS;
int const YAC_NNN_RBF = YAC_INTERP_NNN_RBF;
int const YAC_NNN_ZERO = YAC_INTERP_NNN_ZERO;

int const YAC_DNN_AVG = YAC_INTERP_DNN_WEIGHT_AVG;
int const YAC_DNN_DIST = YAC_INTERP_DNN_WEIGHT_DIST;
int const YAC_DNN_GAUSS = YAC_INTERP_DNN_WEIGHT_GAUSS;
int const YAC_DNN_RBF = YAC_INTERP_DNN_WEIGHT_RBF;

int const YAC_DNN_SEARCH_DISTANCE_FIXED = YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED;
int const YAC_DNN_SEARCH_DISTANCE_CELL_AREA = YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA;

int const YAC_CONSERV_DESTAREA = YAC_INTERP_CONSERV_DESTAREA;
int const YAC_CONSERV_FRACAREA = YAC_INTERP_CONSERV_FRACAREA;

int const YAC_SPMAP_AVG = YAC_INTERP_SPMAP_AVG;
int const YAC_SPMAP_DIST = YAC_INTERP_SPMAP_DIST;

int const YAC_SPMAP_NONE = YAC_INTERP_SPMAP_NONE;
int const YAC_SPMAP_SRCAREA = YAC_INTERP_SPMAP_SRCAREA;
int const YAC_SPMAP_INVTGTAREA = YAC_INTERP_SPMAP_INVTGTAREA;
int const YAC_SPMAP_FRACAREA = YAC_INTERP_SPMAP_FRACAREA;

int const YAC_FILE_MISSING_ERROR = YAC_INTERP_FILE_MISSING_ERROR; //!< abort on missing file
int const YAC_FILE_MISSING_CONT  = YAC_INTERP_FILE_MISSING_CONT; //!< continue on missing file

int const YAC_FILE_SUCCESS_STOP = YAC_INTERP_FILE_SUCCESS_STOP; //!< prevents following interpolation method
                                                                //!< from computating further weights
int const YAC_FILE_SUCCESS_CONT = YAC_INTERP_FILE_SUCCESS_CONT; //!< continue weight computation with
                                                                //!< following interpolation methods

int const YAC_CONFIG_OUTPUT_FORMAT_YAML = YAC_TEXT_FILETYPE_YAML;
int const YAC_CONFIG_OUTPUT_FORMAT_JSON = YAC_TEXT_FILETYPE_JSON;

int const YAC_WGT_ON_EXISTING_ERROR     = YAC_WEIGHT_FILE_ERROR;
int const YAC_WGT_ON_EXISTING_KEEP      = YAC_WEIGHT_FILE_KEEP;
int const YAC_WGT_ON_EXISTING_OVERWRITE = YAC_WEIGHT_FILE_OVERWRITE;

enum {
  YAC_CONFIG_OUTPUT_SYNC_LOC_DEF_COMP_ = 0,
  YAC_CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF_ = 1,
  YAC_CONFIG_OUTPUT_SYNC_LOC_ENDDEF_   = 2,
};

int const YAC_CONFIG_OUTPUT_SYNC_LOC_DEF_COMP =
  YAC_CONFIG_OUTPUT_SYNC_LOC_DEF_COMP_;
int const YAC_CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF =
  YAC_CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF_;
int const YAC_CONFIG_OUTPUT_SYNC_LOC_ENDDEF =
  YAC_CONFIG_OUTPUT_SYNC_LOC_ENDDEF_;

struct user_input_data_grid {
  struct yac_basic_grid * grid;
  char * name;
  int is_preliminary;
};

struct user_input_data_component {
  struct yac_instance * instance;
  char * name;
  int is_preliminary;
};

struct user_input_data_points {
  int default_mask_id;
  struct user_input_data_grid * grid;
  enum yac_location location;
  size_t coordinates_idx;
  char * name;
  int is_preliminary;
};

struct user_input_data_masks {
  struct user_input_data_grid * grid;
  enum yac_location location;
  size_t masks_idx;
  char * name;
  int is_preliminary;
};

/**
 * @brief Name of the MPI group used by YAC in
 *        \ref init_yac_detail_handshake "MPI handshake".
 */
static const char* mpi_handshake_group_name = "yac";

static int default_instance_id = INT_MAX;

static int yac_instance_count = 0;

static void ** pointer_lookup_table = NULL;
static int pointer_lookup_table_size = 0;

static struct user_input_data_grid ** global_grids = NULL;
static size_t num_global_grids = 0;

static struct user_input_data_component ** global_components = NULL;
static size_t num_global_components = 0;

static struct user_input_data_points ** global_points = NULL;
static size_t num_global_points = 0;

static struct user_input_data_masks ** global_masks = NULL;
static size_t num_global_masks = 0;

static struct yac_interp_stack_config ** global_interp_stack_configs = NULL;
static size_t num_global_interp_stack_configs = 0;

struct yac_ext_couple_config {
  char * weight_file;
  int weight_file_on_existing;
  int mapping_side;
  double scale_factor;
  double scale_summand;
  size_t num_src_mask_names;
  char ** src_mask_names;
  char * tgt_mask_name;
  char * yaxt_exchanger_name;
  int use_raw_exchange;
  struct yac_collection_selection * collection_selection;
};

typedef struct yac_cell_area_config {

  enum yac_interp_spmap_cell_area_provider type;
  union {
    struct {
      double sphere_radius;
    } yac;
    struct {
      char * filename;
      char * varname;
      int min_global_id;
    } file;
  } data;
} CellAreaConfig;

typedef struct yac_ext_spmap_config {

  double spread_distance;
  double max_search_distance;
  enum yac_interp_spmap_weight_type weight_type;
  enum yac_interp_spmap_scale_type scale_type;

  CellAreaConfig src_cell_area_config, tgt_cell_area_config;
} ExtSpmapConfig;

typedef struct yac_ext_spmap_config_overwrite_config {

  struct {
    enum yac_point_selection_type type;
    union {
      struct {
        double center_lon, center_lat, inc_angle;
      } bnd_circle;
    } data;
  } src_point_selection;

  double spread_distance;
  double max_search_distance;
  enum yac_interp_spmap_weight_type weight_type;
} ExtSpmapConfigOverwriteConfig;

/**
 * sentinel value used by \ref yac_invalidate_unique_id to mark an id as
 * invalid; its address can never be returned by malloc, so it will never
 * be confused with a live registered pointer
 */
static int yac_invalid_pointer_sentinel;

/**
 * gives a unique index for a given pointer
 * @param[in] pointer
 * @return unique value associated to pointer
 * @see unique_id_to_pointer
 */
static int yac_pointer_to_unique_id(void * pointer) {

  pointer_lookup_table =
    xrealloc (pointer_lookup_table,
      (pointer_lookup_table_size + 1) * sizeof(*pointer_lookup_table));

  pointer_lookup_table[pointer_lookup_table_size] = pointer;

  pointer_lookup_table_size++;

  return pointer_lookup_table_size - 1;
}

/**
 * gives the pointer that is associated to the given id
 * @param[in] id      unique index previously returned by pointer_to_unique_id
 * @param[in] id_name name of the id
 * @return pointer the is associated to the given id \n NULL if the id is invalid
 */
static void * yac_unique_id_to_pointer(int id, char const * id_name) {

  YAC_ASSERT_F(
    id < pointer_lookup_table_size &&
    id >= 0,
    "ERROR(yac_unique_id_to_pointer): invalid %s", id_name)
  YAC_ASSERT_F(
    pointer_lookup_table[id] != &yac_invalid_pointer_sentinel,
    "ERROR(yac_unique_id_to_pointer): %s has already been freed", id_name)
  return pointer_lookup_table[id];
}

/**
 * gives the unique index associated with pointer
 * @param[in] pointer
 * @return unique value associated to pointer
 * @remark the pointer has to have been registers using
 *         \ref yac_pointer_to_unique_id, otherwise this routine returns
 *         INT_MAX
 */
static int yac_lookup_pointer(void const * pointer) {

  int ret = INT_MAX;
  for (int i = 0; (ret == INT_MAX) && (i < pointer_lookup_table_size); ++i)
    if (pointer_lookup_table[i] == pointer) ret = i;
  return ret;
}

/**
 * frees all memory used for the pointer/unique_id conversion
 * \remarks this should only be called after the last call to
 * \ref yac_pointer_to_unique_id and \ref yac_unique_id_to_pointer, because
 * afterwards \ref yac_unique_id_to_pointer will not be able to return the
 * respective pointers for previously valid unique ids
 */
static void yac_free_pointer_unique_lookup() {

  free(pointer_lookup_table);
  pointer_lookup_table = NULL;
  pointer_lookup_table_size = 0;
}

/**
 * marks the given id as invalid by pointing its table entry to a sentinel,
 * so that a future allocation at the same address is not confused with
 * the already freed object
 * @param[in] id  id previously returned by \ref yac_pointer_to_unique_id
 */
static void yac_invalidate_unique_id(int id) {

  YAC_ASSERT_F(
    id >= 0 && id < pointer_lookup_table_size,
    "ERROR(yac_invalidate_unique_id): invalid id %d", id)
  pointer_lookup_table[id] = &yac_invalid_pointer_sentinel;
}

/* ----------- Tracing helper for coupling operations ----------- */
/* -- YAC PAK tracing helpers, wrappers around yac_pak_trace_* -- */

static int trace_coupling_start(int field_id,
                             yac_pak_event_type_t type, int put_idx, int level) {
  struct coupling_field *cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  struct yac_pak *pak = yac_coupling_field_get_pak(cpl_field);
  if (!pak) return -1;
  if (!yac_pak_trace_is_enabled(pak)) return -1;

  char const *name = yac_get_coupling_field_name(cpl_field);
  char const *comp = yac_get_coupling_field_comp_name(cpl_field);
  char const *grid = yac_basic_grid_get_name(
    yac_coupling_field_get_basic_grid(cpl_field));

  enum yac_field_exchange_type exchange_type =
    yac_get_coupling_field_exchange_type(cpl_field);

  char const *datetime_str = NULL;
  int action = -1;
  char datetime_buf[MAX_DATETIME_STR_LEN];

  /* Only access event if field has proper exchange type.
   * TODO: For PUT with multiple targets (num_puts > 1), currently
   *       put_idx=0 is used. Each put_idx has its own event, which may
   *       need per-put tracing in the future.
   */
  if (exchange_type == TARGET) {
    struct event *event = yac_get_coupling_field_get_op_event(cpl_field);
    yac_get_event_current_datetime(event, datetime_buf);
    datetime_str = datetime_buf;
    action = (int)yac_event_check(event);
  } else if (exchange_type == SOURCE) {
    struct event *event =
      yac_get_coupling_field_put_op_event(cpl_field, 0);
    yac_get_event_current_datetime(event, datetime_buf);
    datetime_str = datetime_buf;
    action = (int)yac_event_check(event);
  }

  return yac_pak_trace_start_ex(pak, name, comp, grid, type, put_idx,
                                datetime_str, action, level);
}

/** Stop a trace event started by trace_coupling_start. */
static void trace_coupling_stop(int field_id, int h_pak_trace) {
  if (h_pak_trace < 0) return;
  struct coupling_field *cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");
  struct yac_pak *pak = yac_coupling_field_get_pak(cpl_field);
  yac_pak_trace_stop(pak, h_pak_trace);
}

/** Start a setup-phase trace event for the given instance. */
static int trace_setup_start(
  int yac_instance_id, char const *caller, yac_pak_event_type_t type) {
  struct yac_instance *instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_pak *pak = yac_instance_get_pak(instance);
  return yac_pak_setup_trace_is_enabled(pak)
    ? yac_pak_trace_start_setup(pak, caller, type) : -1;
}

/** Stop a setup-phase trace event started by trace_setup_start. */
static void trace_setup_stop(int yac_instance_id, int h_pak_trace) {
  if (h_pak_trace < 0) return;
  struct yac_instance *instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_pak *pak = yac_instance_get_pak(instance);
  yac_pak_trace_stop(pak, h_pak_trace);
}

/* ---------------------------------------------------------------------- */

/**
 * checks that the given grid name is valid, i.e. not NULL, not empty,
 * and not too long
 */
static void check_name_string(
  char const * caller, char const * name, char const * name_type) {

  YAC_ASSERT_F(
    (name != NULL) && (name[0] != '\0'),
    "ERROR(%s): missing %s", caller, name_type)
  YAC_ASSERT_F(
    strlen(name) <= YAC_MAX_CHARLEN,
    "ERROR(%s): %s \"%s\" is too long (maximum is %d)",
    caller, name_type, name, YAC_MAX_CHARLEN)
}

/* ---------------------------------------------------------------------- */

/**
 * returns the user input data grid with the given name, or NULL if no such
 * grid exists
 */
static struct user_input_data_grid * get_grid_info(
  int grid_id, char const * caller, int allow_preliminary) {

  struct user_input_data_grid * grid_info =
    yac_unique_id_to_pointer(grid_id, "grid_id");

  YAC_ASSERT_F(
    allow_preliminary || !grid_info->is_preliminary,
    "ERROR(%s): grid \"%s\" is only preliminarily defined",
    caller, grid_info->name)

  YAC_ASSERT_F(
    grid_info->is_preliminary || grid_info->grid != NULL,
    "ERROR(%s): internal error while accessing grid \"%s\"",
    caller, grid_info->name)

  return grid_info;
}

/* ---------------------------------------------------------------------- */

/**
 * finds an existing grid entry with the given name, or creates a new
 * preliminary entry if no match is found.
 * The unique id for the returned entry is stored in *grid_id.
 */
static struct user_input_data_grid * user_input_data_get_or_create_grid(
  char const * grid_name, char const * caller, int * grid_id) {

  struct user_input_data_grid * grid_info = NULL;

  // try to find an existing entry with the given name
  for (size_t i = 0; (i < num_global_grids) && (grid_info == NULL); ++i) {
    if (!strcmp(global_grids[i]->name, grid_name)) {
      grid_info = global_grids[i];
    }
  }

  // if no such entry exists, create a new preliminary one
  if (grid_info != NULL) {

    *grid_id = yac_lookup_pointer(grid_info);
    YAC_ASSERT_F(
      *grid_id != INT_MAX,
      "ERROR(%s): internal error while accessing grid \"%s\"",
      caller, grid_name)

  } else {

    // create new preliminary entry
    global_grids =
      xrealloc(global_grids, (num_global_grids + 1) * sizeof(*global_grids));
    global_grids[num_global_grids] = xmalloc(1 * sizeof(**global_grids));
    grid_info = global_grids[num_global_grids];
    grid_info->name = xstrdup(grid_name);
    grid_info->grid = NULL;
    grid_info->is_preliminary = 1;
    num_global_grids++;
    *grid_id = yac_pointer_to_unique_id(grid_info);
  }

  return grid_info;
}

/* ---------------------------------------------------------------------- */

/**
 * Adds a grid with the given name and data, and returns its unique id. An
 * existing preliminary definition with the same name will be overwritten,
 * while keeping the same unique id.
 */
static int yac_add_grid(
  const char * grid_name, struct yac_basic_grid_data grid_data) {

  check_name_string("yac_add_grid", grid_name, "grid name");

  int grid_id;
  struct user_input_data_grid * grid_info =
    user_input_data_get_or_create_grid(grid_name, "yac_add_grid", &grid_id);

  // ensure that the grid is only preliminarily defined
  YAC_ASSERT_F(
    grid_info->is_preliminary,
    "ERROR(yac_add_grid): multiple definitions of grid with name \"%s\"",
    grid_name)

  // set grid and mark as non-preliminary
  grid_info->grid = yac_basic_grid_new(grid_name, grid_data);
  grid_info->is_preliminary = 0;

  return grid_id;
}

static void yac_free_global_grids() {

  for (size_t i = 0; i < num_global_grids; ++i) {
    if (global_grids[i]->grid != NULL)
      yac_basic_grid_delete(global_grids[i]->grid);
    free(global_grids[i]->name);
    free(global_grids[i]);
  }
  free(global_grids);
  global_grids = NULL;
  num_global_grids = 0;
}

/* ---------------------------------------------------------------------- */

static void yac_free_global_points() {

  for (size_t i = 0; i < num_global_points; ++i) {
    free(global_points[i]->name);
    free(global_points[i]);
  }
  free(global_points);
  global_points = NULL;
  num_global_points = 0;
}

/* ---------------------------------------------------------------------- */

static void yac_free_global_masks() {

  for (size_t i = 0; i < num_global_masks; ++i) {
    free(global_masks[i]->name);
    free(global_masks[i]);
  }
  free(global_masks);
  global_masks = NULL;
  num_global_masks = 0;
}

/* ---------------------------------------------------------------------- */

static void yac_free_global_components() {

  for (size_t i = 0; i < num_global_components; ++i){
    free(global_components[i]->name);
    free(global_components[i]);
  }
  free(global_components);
  global_components = NULL;
  num_global_components = 0;
}

/* ---------------------------------------------------------------------- */

static void yac_free_global_interp_stack_configs() {

  for (size_t i = 0; i < num_global_interp_stack_configs; ++i)
    if (global_interp_stack_configs[i] != NULL)
      yac_interp_stack_config_delete(global_interp_stack_configs[i]);
  free(global_interp_stack_configs);
  global_interp_stack_configs = NULL;
  num_global_interp_stack_configs = 0;
}

/* ---------------------------------------------------------------------- */

static int default_instance_id_defined() {
  return (default_instance_id != INT_MAX);
}

static void check_default_instance_id(char const * routine_name) {
  YAC_ASSERT_F(
    default_instance_id_defined(),
    "ERROR(%s): no default YAC instance is defined yet", routine_name)
}

/* ---------------------------------------------------------------------- */

static void yac_check_version(MPI_Comm comm) {

  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);

  char recv_version[64];

  size_t yac_version_len = strlen(yac_version) + 1;
  size_t recv_version_len = 0;
  unsigned long recv_version_len_ul = ULONG_MAX;

  // 1) broadcast version string length from root to all processes and check for
  //    consistency
  YAC_ASSERT_F(
    yac_version_len <= (size_t)ULONG_MAX,
    "ERROR(yac_check_version): "
    "version string \"%s\" length %zu exceeds ULONG_MAX %lu",
    yac_version, yac_version_len, ULONG_MAX)

  if (comm_rank == 0) recv_version_len_ul = (unsigned long)yac_version_len;

  yac_mpi_call(
    MPI_Bcast(&recv_version_len_ul, 1, MPI_UNSIGNED_LONG, 0, comm), comm);

  recv_version_len = (size_t)recv_version_len_ul;

  YAC_ASSERT_F(
    yac_version_len == recv_version_len,
    "ERROR(yac_check_version): "
    "inconsistent YAC length for version string between processes. "
    "(on local process \"%zu\"; on root \"%zu\")",
    yac_version_len, recv_version_len)

  // 2) broadcast version string from root to all processes and check for
  //    consistency

  YAC_ASSERT_F(
    yac_version_len <= sizeof(recv_version),
    "ERROR(yac_check_version): "
    "version string \"%s\" is too long (has to be shorter than %zu)",
    yac_version, sizeof(recv_version))

  if (comm_rank == 0) strcpy(recv_version, yac_version);

  yac_mpi_call(
    MPI_Bcast(recv_version, (int)yac_version_len, MPI_CHAR, 0, comm), comm);

  YAC_ASSERT_F(
    !strcmp(recv_version, yac_version),
    "ERROR(yac_check_version): inconsistent YAC versions between processes "
    "(on local process \"%s\"; on root \"%s\")", yac_version, recv_version)
}

static void yac_check_yac_int(MPI_Comm comm) {

  int comm_rank;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);

  int yac_int_size_local = (int)(sizeof(yac_int));
  int yac_int_size_root = (int)(sizeof(yac_int));

  yac_mpi_call(
    MPI_Bcast(&yac_int_size_root, 1, MPI_INT, 0, comm), comm);

  YAC_ASSERT_F(
    yac_int_size_local == yac_int_size_root,
    "ERROR(yac_check_yac_int): inconsistent size of yac_int datatype between "
    "processes (on local process \"%d\"; on root \"%d\")",
    yac_int_size_local, yac_int_size_root)
}

static void check_mpi_initialised(char const * routine_name) {

  YAC_ASSERT_F(
    yac_mpi_is_initialised(),
    "ERROR(%s): "
    "MPI has not yet been initialised, but this call got a "
    "communicator which is not allowed by the MPI standard "
    "(MPI_COMM_WORLD is not to be used before the call to "
    "MPI_Init or MPI_Init_thread)", routine_name);
}

void yac_cmpi_handshake(MPI_Comm comm, size_t n, char const** group_names,
  MPI_Comm * group_comms) {
  check_mpi_initialised("yac_cmpi_handshake");
  yac_mpi_handshake(comm, n, group_names, group_comms);
}

void yac_cmpi_handshake_f2c(MPI_Fint comm, int n, char const** group_names,
  MPI_Fint * group_comms) {
  MPI_Comm comm_c = MPI_Comm_f2c(comm);
  MPI_Comm * group_comms_c = xmalloc(n*sizeof(*group_comms_c));
  yac_mpi_handshake(comm_c, n, group_names, group_comms_c);
  for(int i = 0; i<n; ++i)
    group_comms[i] = MPI_Comm_c2f(group_comms_c[i]);
  free(group_comms_c);
}

static int yac_init(MPI_Comm comm) {

  check_mpi_initialised("yac_init");
  yac_yaxt_init(comm);
  yac_check_version(comm);
  yac_check_yac_int(comm);

  int comm_rank, comm_size;
  yac_mpi_call(MPI_Comm_rank(comm, &comm_rank), comm);
  yac_mpi_call(MPI_Comm_size(comm, &comm_size), comm);

  yac_instance_count++;

  struct yac_instance * instance = yac_instance_new(comm);

  /* Auto-initialise tracing if YAC_PAK_TRACE=1 */
  {
    char const *env_trace = getenv("YAC_PAK_TRACE");
    if (env_trace && atoi(env_trace) != 0) {
      struct yac_pak *pak = yac_pak_new(comm);
      yac_pak_enable_trace(pak, 0);
      yac_instance_set_pak(instance, pak);
    }
  }

  return yac_pointer_to_unique_id(instance);
}

int yac_cget_default_instance_id(){
  check_default_instance_id("yac_cget_default_instance_id");
  return default_instance_id;
}

int yac_cdefault_instance_defined(void) {
  return default_instance_id_defined();
}

void yac_cinit_comm_instance (
  MPI_Comm comm, int * yac_instance_id) {

  double tstart = MPI_Wtime();
  *yac_instance_id = yac_init(comm);

  struct yac_instance *instance =
    yac_unique_id_to_pointer(*yac_instance_id, "yac_instance_id");
  struct yac_pak *pak = yac_instance_get_pak(instance);
  if (yac_pak_setup_trace_is_enabled(pak))
    yac_pak_trace_record(
      pak, "yac_init", NULL, NULL, YAC_PAK_EVENT_TYPE_INIT, tstart, MPI_Wtime());
}

void yac_cinit_comm_instance_f2c (
  MPI_Fint comm, int * yac_instance_id) {

  yac_cinit_comm_instance(MPI_Comm_f2c(comm), yac_instance_id);
}

void yac_cinit_comm ( MPI_Comm comm ) {

  YAC_ASSERT(
    default_instance_id == INT_MAX,
    "ERROR(yac_cinit_comm): default YAC instance already defined")

  yac_cinit_comm_instance(comm, &default_instance_id);
}

void yac_cinit_comm_f2c ( MPI_Fint comm_f ) {

  yac_cinit_comm(MPI_Comm_f2c(comm_f));
}

void yac_cinit_instance(
  int * yac_instance_id) {

  // we have to initalise MPI here in order to be able to use MPI_COMM_WORLD
  yac_mpi_init();
  MPI_Comm yac_comm;
  const char* group_name = yac_cget_mpi_handshake_group_name();
  yac_cmpi_handshake(MPI_COMM_WORLD, 1, &group_name, &yac_comm);
  yac_cinit_comm_instance(yac_comm, yac_instance_id);
  yac_mpi_call(MPI_Comm_free(&yac_comm), MPI_COMM_WORLD);
}

void yac_cinit ( void ) {
  YAC_ASSERT(
    default_instance_id == INT_MAX,
    "ERROR(yac_cinit_comm): default YAC instance already defined")

  yac_cinit_instance(&default_instance_id);
}

/* ---------------------------------------------------------------------- */

void yac_cinit_comm_dummy ( MPI_Comm comm ) {

  check_mpi_initialised("yac_cinit_comm_dummy");

  yac_yaxt_init(comm);
  yac_check_version(comm);
  yac_check_yac_int(comm);

  yac_instance_dummy_new(comm);
}

void yac_cinit_comm_dummy_f2c ( MPI_Fint comm_f ) {

  check_mpi_initialised("yac_cinit_comm_dummy_f2c");
  yac_cinit_comm_dummy(MPI_Comm_f2c(comm_f));
}

void yac_cinit_dummy( void ) {

  // we have to initalise MPI here in order to be able to use MPI_COMM_WORLD
  yac_mpi_init();
  yac_cmpi_handshake(MPI_COMM_WORLD, 0, NULL, NULL);
}

/* ---------------------------------------------------------------------- */

/* internal routine to serve the Python interface
 * (helps to avoid issue with "from mpi4py import MPI")
 */

void yac_cget_instance_rank_c2py ( int yac_instance_id, int * rank ) {

  MPI_Comm instance_comm =
    yac_instance_get_comm(
      yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"));

  yac_mpi_call(MPI_Comm_rank(instance_comm, rank), instance_comm);

}

void yac_cget_instance_size_c2py ( int yac_instance_id, int * size ) {

  MPI_Comm instance_comm =
    yac_instance_get_comm(
      yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"));

  yac_mpi_call(MPI_Comm_size(instance_comm, size), instance_comm);
}

/* ---------------------------------------------------------------------- */

int yac_cyaml_get_emitter_flag_default_c2f() {
  return YAC_YAML_EMITTER_DEFAULT;
}

int yac_cyaml_get_emitter_flag_json_c2f() {
  return YAC_YAML_EMITTER_JSON;
}

/* ---------------------------------------------------------------------- */


void yac_cread_config_yaml_instance( int yac_instance_id,
  const char * yaml_filename) {
  struct yac_instance * instance
    = yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  yac_yaml_read_coupling(
    yac_instance_get_couple_config(instance), yaml_filename,
    YAC_YAML_PARSER_DEFAULT);
}

void yac_cread_config_yaml( const char * yaml_filename) {
  check_default_instance_id("read_config_yaml");
  yac_cread_config_yaml_instance(default_instance_id, yaml_filename);
}

void yac_cread_config_json_instance( int yac_instance_id,
  const char * yaml_filename) {
  struct yac_instance * instance
    = yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  yac_yaml_read_coupling(
    yac_instance_get_couple_config(instance), yaml_filename,
    YAC_YAML_PARSER_JSON_FORCE);
}

void yac_cread_config_json( const char * yaml_filename) {
  check_default_instance_id("read_config_yaml");
  yac_cread_config_json_instance(default_instance_id, yaml_filename);
}

/* ---------------------------------------------------------------------- */

void yac_cset_config_output_file_instance(
  int yac_instance_id, const char * filename, int fileformat,
  int sync_location, int include_definitions) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  YAC_ASSERT(
    filename != NULL,
    "ERROR(yac_cset_config_output_file_instance): filename is NULL")
  YAC_ASSERT(
    (fileformat == YAC_TEXT_FILETYPE_YAML) ||
    (fileformat == YAC_TEXT_FILETYPE_JSON),
    "ERROR(yac_cset_config_output_file_instance): invalid file format")
  YAC_ASSERT(
    (sync_location == YAC_CONFIG_OUTPUT_SYNC_LOC_DEF_COMP) ||
    (sync_location == YAC_CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF) ||
    (sync_location == YAC_CONFIG_OUTPUT_SYNC_LOC_ENDDEF),
    "ERROR(yac_cset_config_output_file_instance): invalid file format")

  char const * output_refs[] =
    {YAC_INSTANCE_CONFIG_OUTPUT_REF_COMP,
     YAC_INSTANCE_CONFIG_OUTPUT_REF_SYNC,
     YAC_INSTANCE_CONFIG_OUTPUT_REF_ENDDEF};

  yac_couple_config_set_config_output_filename(
    yac_instance_get_couple_config(instance), filename,
    (enum yac_text_filetype)fileformat,
    output_refs[sync_location], include_definitions);
}

void yac_cset_config_output_file(
  const char * filename, int filetype, int sync_location,
  int include_definitions) {

  check_default_instance_id("yac_cset_config_output_file");
  yac_cset_config_output_file_instance(
    default_instance_id, filename, filetype, sync_location,
    include_definitions);
}

/* ---------------------------------------------------------------------- */

void yac_cset_grid_output_file_instance(
  int yac_instance_id, const char * gridname, const char * filename) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  YAC_ASSERT(
    gridname != NULL,
    "ERROR(yac_cset_grid_output_file_instance): gridname is NULL")
  YAC_ASSERT(
    filename != NULL,
    "ERROR(yac_cset_grid_output_file_instance): filename is NULL")

  yac_couple_config_set_grid_output_filename(
    yac_instance_get_couple_config(instance), gridname, filename);
}

void yac_cset_grid_output_file(const char * gridname, const char * filename) {

  check_default_instance_id("yac_cset_grid_output_file");
  yac_cset_grid_output_file_instance(default_instance_id, gridname, filename);
}

void yac_cset_coordinates_check_instance(
  int yac_instance_id, int apply_check) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  yac_couple_config_set_apply_coordinate_check(
    yac_instance_get_couple_config(instance), apply_check);
}

void yac_cset_coordinates_check(int apply_check) {

  check_default_instance_id("yac_cset_coordinates_check");
  yac_cset_coordinates_check_instance(default_instance_id, apply_check);
}

void yac_cset_coordinates_mismatch_is_fatal_instance(
  int yac_instance_id, int is_fatal) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  yac_couple_config_set_coordinates_mismatch_is_fatal(
    yac_instance_get_couple_config(instance), is_fatal);
}

void yac_cset_coordinates_mismatch_is_fatal(int is_fatal) {

  check_default_instance_id("yac_cset_coordinates_mismatch_is_fatal");
  yac_cset_coordinates_mismatch_is_fatal_instance(
    default_instance_id, is_fatal);
}

/* ---------------------------------------------------------------------- */

static void yac_ccleanup_instance_(int yac_instance_id) {

  struct yac_instance * instance
    = yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  /* free memory */
  yac_instance_delete(instance);
  yac_invalidate_unique_id(yac_instance_id);
  --yac_instance_count;
  if(yac_instance_id == default_instance_id)
    default_instance_id = INT_MAX;

  // remove dangeling pointers from components
  for(size_t i = 0; i<num_global_components;++i){
    if(global_components[i]->instance == instance){
      global_components[i]->instance = NULL;
    }
  }
}

void yac_ccleanup_instance (int yac_instance_id) {

  yac_ccleanup_instance_(yac_instance_id);

  /* cleanup mpi */
  yac_mpi_cleanup();
}

void yac_ccleanup () {

  check_default_instance_id("yac_ccleanup");

  yac_ccleanup_instance(default_instance_id);
}

/* ---------------------------------------------------------------------- */

static void cleanup() {

  yac_mpi_finalize();
  yac_free_pointer_unique_lookup();
  yac_free_global_grids();
  yac_free_global_points();
  yac_free_global_masks();
  yac_free_global_components();
  yac_free_global_interp_stack_configs();
  yac_interp_method_cleanup();
}

void yac_cfinalize_instance(int yac_instance_id) {

  /* Trace will be closed automatically inside yac_ccleanup_instance */
trace_setup_start(yac_instance_id, "yac_finalize", YAC_PAK_EVENT_TYPE_FINALIZE);

  yac_ccleanup_instance_(yac_instance_id);

  /* cleanup close MPI */

  if (yac_instance_count == 0) cleanup();
}

void yac_cfinalize () {

  /* Trace will be closed automatically inside yac_ccleanup_instance */
  if (default_instance_id_defined())
    trace_setup_start(default_instance_id, "yac_finalize", YAC_PAK_EVENT_TYPE_FINALIZE);

  if (default_instance_id_defined())
    yac_ccleanup_instance_(default_instance_id);

  /* cleanup close MPI */

  if (yac_instance_count == 0) cleanup();
}

/* ---------------------------------------------------------------------- */

void yac_cdef_datetime_instance (
  int yac_instance_id, const char * start_datetime,
  const char * end_datetime) {

  yac_instance_def_datetime(
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"),
    start_datetime, end_datetime);
}

void yac_cdef_datetime ( const char * start_datetime,
                         const char * end_datetime ) {

  check_default_instance_id("yac_cdef_datetime");
  yac_cdef_datetime_instance(
    default_instance_id, start_datetime, end_datetime);
}

void yac_cdef_calendar ( int calendar ) {

  YAC_ASSERT(
    (calendar == YAC_PROLEPTIC_GREGORIAN) ||
    (calendar == YAC_YEAR_OF_360_DAYS) ||
    (calendar == YAC_YEAR_OF_365_DAYS),
    "ERROR(yac_cdef_calendar): invalid calendar type")

  calendarType curr_calendar = getCalendarType();
  YAC_ASSERT(
    (curr_calendar == CALENDAR_NOT_SET) ||
    (curr_calendar == (calendarType)calendar),
    "ERROR(yac_cdef_calendar): inconsistent calendar definition")

  initCalendar((calendarType)calendar);
}

int yac_cget_calendar ( ) {

  return (int)getCalendarType();
}

/* ---------------------------------------------------------------------- */

char * yac_cget_start_datetime_instance(int yac_instance_id) {

  return
    yac_instance_get_start_datetime(
      yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"));
}

char * yac_cget_start_datetime ( void ) {

  check_default_instance_id("yac_cget_start_datetime");
  return yac_cget_start_datetime_instance(default_instance_id);
}

/* ---------------------------------------------------------------------- */

char * yac_cget_end_datetime_instance(int yac_instance_id) {

  return
    yac_instance_get_end_datetime(
      yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"));
}

char * yac_cget_end_datetime ( void ) {

  check_default_instance_id("yac_cget_end_datetime");
  return yac_cget_end_datetime_instance(default_instance_id);
}

/* ---------------------------------------------------------------------- */

/* The YAC version number is provided in version.h
 */

char * yac_cget_version ( void ) {
  return yac_version;
}

/* ---------------------------------------------------------------------- */

const char * yac_cget_mpi_handshake_group_name( void ) {
  return mpi_handshake_group_name;
}

/* ---------------------------------------------------------------------- */

static struct user_input_data_component * get_comp_info(
  int comp_id, char const * routine) {

  struct user_input_data_component * comp_info =
    yac_unique_id_to_pointer(comp_id, "comp_id");

  YAC_ASSERT_F(
    !comp_info->is_preliminary,
    "ERROR(%s): component \"%s\" is only preliminarily defined",
    routine, comp_info->name);

  YAC_ASSERT_F(
    comp_info->instance != NULL,
    "ERROR(%s): instance of component \"%s\" is already finalized",
    routine, comp_info->name);

  return comp_info;
}

/* ---------------------------------------------------------------------- */

static struct user_input_data_points * get_points_info(
  int points_id, char const * routine) {

  struct user_input_data_points * points_info =
    yac_unique_id_to_pointer(points_id, "points_id");

  YAC_ASSERT_F(
    !points_info->is_preliminary,
    "ERROR(%s): points \"%s\" are only preliminarily defined",
    routine, points_info->name?points_info->name:"(unnamed)");

  return points_info;
}

/* ---------------------------------------------------------------------- */

/* c interface routine */

void yac_cget_comp_comm ( int comp_id, MPI_Comm *comp_comm ) {

  struct user_input_data_component * comp_info =
    get_comp_info(comp_id, "yac_cget_comp_comm");

  *comp_comm =
    yac_instance_get_comps_comm(
      comp_info->instance, (char const **)&(comp_info->name), 1);
}

/* internal routine to serve the Fortran interface */

void yac_get_comp_comm_f2c ( int comp_id, MPI_Fint *comp_comm_f ) {

  MPI_Comm comp_comm;
  yac_cget_comp_comm(comp_id, &comp_comm);

  *comp_comm_f = MPI_Comm_c2f(comp_comm);
}

/* internal routine to serve the Python interface */

void yac_cget_comp_size_c2py(int comp_id, int* size){
  struct user_input_data_component * comp_info =
    get_comp_info(comp_id, "yac_cget_comp_size_c2py");

  *size = yac_instance_get_comp_size(comp_info->instance, comp_info->name);
}

void yac_cget_comp_rank_c2py(int comp_id, int* rank){
  struct user_input_data_component * comp_info =
    get_comp_info(comp_id, "yac_cget_comp_rank_c2py");

  *rank = yac_instance_get_comp_rank(comp_info->instance, comp_info->name);
}

/* ---------------------------------------------------------------------- */

/* c interface routine */

void yac_cget_comps_comm_instance(
  int yac_instance_id,
  char const ** comp_names, int num_comps, MPI_Comm * comps_comm) {

  *comps_comm =
    yac_instance_get_comps_comm(
      yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"),
      comp_names, (size_t)num_comps);
}

void yac_cget_comps_comm(
  const char ** comp_names, int num_comps, MPI_Comm * comps_comm) {

  check_default_instance_id("yac_cget_comps_comm");
  yac_cget_comps_comm_instance(
    default_instance_id, comp_names, num_comps, comps_comm);
}

/* internal routine to serve the Fortran interface */

void yac_cget_comps_comm_instance_f2c(
  int yac_instance_id,
  char const ** comp_names, int num_comps, MPI_Fint * comps_comm_f) {

  MPI_Comm comps_comm;
  yac_cget_comps_comm_instance(
    yac_instance_id, comp_names, num_comps, &comps_comm);
  *comps_comm_f = MPI_Comm_c2f(comps_comm);
}

void yac_cget_comps_comm_f2c(
  char const ** comp_names, int num_comps, MPI_Fint *comps_comm_f) {

  MPI_Comm comps_comm;
  yac_cget_comps_comm(comp_names, num_comps, &comps_comm);
  *comps_comm_f = MPI_Comm_c2f(comps_comm);
}

/* ---------------------------------------------------------------------- */

/**
 * finds an existing component entry matching the given instance and name,
 * or creates a new preliminary entry if no match is found.
 * The unique id for the returned entry is stored in *comp_id.
 */
static struct user_input_data_component * user_input_data_get_or_create_comp(
  struct yac_instance * instance, char const * name, char const * caller,
  int * comp_id) {

  struct user_input_data_component * comp_info = NULL;
  *comp_id = INT_MAX;

  // search for an existing entry with matching instance and name
  for (size_t i = 0;
       (i < num_global_components) && (comp_info == NULL); ++i) {

    if ((global_components[i]->instance == instance) &&
        !strcmp(global_components[i]->name, name)) {

      comp_info = global_components[i];
      *comp_id = yac_lookup_pointer(comp_info);

      YAC_ASSERT_F(
        *comp_id != INT_MAX,
        "ERROR(%s): internal error while accessing component \"%s\"",
        caller, name)
    }
  }

  // if no matching definition exists, add a new preliminary one
  if (comp_info == NULL) {

    // creating a new component definition is only allowed if the components
    // for the respective instance have not yet been defined
    YAC_ASSERT_F(
      !yac_instance_components_are_defined(instance),
      "ERROR(%s): components have already been defined", caller)

    global_components =
      xrealloc(
        global_components,
        (num_global_components + 1) * sizeof(*global_components));
    global_components[num_global_components] =
      xmalloc(1 * sizeof(**global_components));
    global_components[num_global_components]->instance = instance;
    global_components[num_global_components]->name = xstrdup(name);
    global_components[num_global_components]->is_preliminary = 1;
    comp_info = global_components[num_global_components];
    *comp_id = yac_pointer_to_unique_id(comp_info);
    num_global_components++;
  }

  return comp_info;
}

void yac_cpredef_comp_instance(
  int yac_instance_id, char const * name, int * comp_id) {

  char const * routine = "yac_cpredef_comp_instance";

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  YAC_ASSERT_F(
    !yac_instance_components_are_defined(instance),
    "ERROR(%s): components have already been defined", routine);

  check_name_string(routine, name, "component name");

  struct user_input_data_component * comp_info =
    user_input_data_get_or_create_comp(
      instance, name, routine, comp_id);

  // ensure that the component is only preliminarily defined
  YAC_ASSERT_F(
    comp_info->is_preliminary,
    "ERROR(%s): component \"%s\" is already defined", routine,name);

  // completing a preliminary forward declaration (or new non-preliminary entry)
  comp_info->is_preliminary = 0;
}

void yac_cpredef_comp(char const * name, int * comp_id){
  check_default_instance_id("yac_cpredef_comp");
  yac_cpredef_comp_instance(default_instance_id, name, comp_id);
}

void yac_cdef_comps_instance(
  int yac_instance_id, char const ** comp_names, int num_comps,
  int * comp_ids) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  // Registers all provided components as preliminary forward declarations.
  // Will cause an error if a component with the same name and instance has
  // already been defined (except for preliminary definitions).
  char const *const label =
    (num_comps > 0 && comp_names[0]) ? comp_names[0] : "yac_def_comp";
  int const h_pak_trace =
    trace_setup_start(yac_instance_id, label, YAC_PAK_EVENT_TYPE_DEF_COMP);
  for(int i = 0; i < num_comps; ++i) {
    yac_cpredef_comp_instance(yac_instance_id, comp_names[i], comp_ids + i);
  }

  // ensure all preliminary forward-declared components have been resolved
  for (size_t i = 0; i < num_global_components; ++i)
    YAC_ASSERT_F(
      global_components[i]->instance != instance ||
      !global_components[i]->is_preliminary,
      "ERROR(yac_cdef_comps_instance): "
      "unresolved preliminary component \"%s\"", global_components[i]->name)

  // count predefined components and set their index
  size_t comp_counter = 0;
  char const ** all_comp_names =
    xmalloc(num_global_components * sizeof(*all_comp_names));
  for(size_t i = 0; i<num_global_components; ++i){
    if(global_components[i]->instance == instance){
      all_comp_names[comp_counter] = global_components[i]->name;
      comp_counter++;
    }
  }

  yac_instance_def_components(instance, all_comp_names, comp_counter);

  free(all_comp_names);
  trace_setup_stop(yac_instance_id, h_pak_trace);
}

void yac_cdef_comps (
  char const ** comp_names, int num_comps, int * comp_ids ) {

  check_default_instance_id("yac_cdef_comps");
  yac_cdef_comps_instance(
    default_instance_id, comp_names, num_comps, comp_ids);
}

void yac_cdef_comp_instance(
  int yac_instance_id, char const * comp_name, int * comp_id ) {

  yac_cdef_comps_instance(yac_instance_id, &comp_name, 1, comp_id);
}

void yac_cdef_comp ( char const * comp_name, int * comp_id ) {

  yac_cdef_comps(&comp_name, 1, comp_id);
}

/* ---------------------------------------------------------------------- */

/**
 * finds an existing point entry matching the given grid, location, and name,
 * or creates a new preliminary entry if no match is found.
 * The unique id for the returned entry is stored in *point_id.
 */
static struct user_input_data_points * user_input_data_get_or_create_points(
  struct user_input_data_grid * grid_info, enum yac_location location,
  char const * name, char const * caller, int * point_id) {

  struct user_input_data_points * curr_points = NULL;
  *point_id = INT_MAX;

  // if a name was provided, we check that it is valid and search for an
  // existing entry
  if (name != NULL) {

    check_name_string(caller, name, "point name");

    // for all existing points
    for (size_t i = 0; (i < num_global_points) && (curr_points == NULL); ++i) {

      // if the grid, location and name match
      if ((global_points[i]->grid == grid_info) &&
          (global_points[i]->location == location) &&
          (global_points[i]->name != NULL) &&
          !strcmp(global_points[i]->name, name)) {

        curr_points = global_points[i];
        *point_id = yac_lookup_pointer(curr_points);

        YAC_ASSERT_F(
          *point_id != INT_MAX,
          "ERROR(%s): internal error while accessing point \"%s\" "
          "for grid \"%s\" and location \"%s\"", caller, name,
          grid_info->name, yac_loc2str(location))
      }
    }
  }

  // if no matching definition exists, add a new preliminary one
  if (curr_points == NULL) {
    curr_points = xmalloc(1 * sizeof(*curr_points));
    curr_points->default_mask_id = INT_MAX;
    curr_points->grid = grid_info;
    curr_points->location = location;
    curr_points->coordinates_idx = SIZE_MAX;
    curr_points->name = yac_string_dup(name);
    curr_points->is_preliminary = 1;

    global_points =
      xrealloc(global_points, (num_global_points + 1) * sizeof(*global_points));
    global_points[num_global_points] = curr_points;
    num_global_points++;

    *point_id = yac_pointer_to_unique_id(curr_points);
  }

  return curr_points;
}

static int user_input_data_add_points(
  struct user_input_data_grid * grid_info, enum yac_location location,
  yac_coordinate_pointer coordinates, char const * name,
  char const * caller) {

  struct yac_basic_grid * grid = grid_info->grid;
  int point_id;
  struct user_input_data_points * curr_points =
    user_input_data_get_or_create_points(
      grid_info, location, name, caller, &point_id);

  // ensure that the point is only preliminarily defined
  YAC_ASSERT_F(
    curr_points->is_preliminary,
    "ERROR(%s): duplicate point name \"%s\" for grid \"%s\" and "
    "location \"%s\"", caller, name,
    yac_basic_grid_get_name(grid), yac_loc2str(location))

  // set the coordinates and mark the point as non-preliminary
  curr_points->coordinates_idx =
    yac_basic_grid_add_coordinates_nocpy(grid, location, coordinates);
  curr_points->is_preliminary = 0;

  return point_id;
}

/* ---------------------------------------------------------------------- */

static void check_x_vertices(
  double const * x_vertices, size_t count, char const * routine_name) {

  for (size_t i = 0; i < count; ++i)
    YAC_ASSERT_F(
      (x_vertices[i] >= -4.0 * M_PI) && (x_vertices[i] <= 4.0 * M_PI),
      "ERROR(%s): x_vertices[%zu] = %lf outside of valid range [-4*PI;4*PI]",
      routine_name, i, x_vertices[i]);
}

static void check_y_vertices(
  double const * y_vertices, size_t count, char const * routine_name) {

  for (size_t i = 0; i < count; ++i)
    YAC_ASSERT_F(
      (y_vertices[i] >= - (M_PI_2 + 1e-5)) &&
      (y_vertices[i] <=   (M_PI_2 + 1e-5)),
      "ERROR(%s): y_vertices[%zu] = %.10lf outside of valid range [-PI/2;PI/2]",
      routine_name, i, y_vertices[i]);
}

static void check_cell_to_vertex(
  int *cell_to_vertex, int *num_vertices_per_cell, int nbr_cells,
  int nbr_vertices, char const * routine_name) {

  size_t count = 0;
  for (int i = 0; i < nbr_cells; ++i) {
    YAC_ASSERT_F(
      num_vertices_per_cell[i] >= 0,
      "ERROR(%s): num_vertices_per_cell[%d] = %d ",
      routine_name, i, num_vertices_per_cell[i]);
    count += num_vertices_per_cell[i];
  }
  for (size_t i = 0; i < count; ++i)
    YAC_ASSERT_F(
      (cell_to_vertex[i] >= 0) && (cell_to_vertex[i] < nbr_vertices),
      "ERROR(%s): cell_to_vertex[%zu] = %d "
      "invalid value (nbr_vertices = %d)",
      routine_name, i, cell_to_vertex[i], nbr_vertices);
}

static void check_cell_to_edge(
  int *cell_to_edge, int *num_edges_per_cell, int nbr_cells,
  int nbr_edges, char const * routine_name) {

  size_t count = 0;
  for (int i = 0; i < nbr_cells; ++i) {
    YAC_ASSERT_F(
      num_edges_per_cell[i] >= 0,
      "ERROR(%s): num_edges_per_cell[%d] = %d ",
      routine_name, i, num_edges_per_cell[i]);
    count += num_edges_per_cell[i];
  }
  for (size_t i = 0; i < count; ++i)
    YAC_ASSERT_F(
      (cell_to_edge[i] >= 0) && (cell_to_edge[i] < nbr_edges),
      "ERROR(%s): cell_to_edge[%zu] = %d "
      "invalid value (nbr_edges = %d)",
      routine_name, i, cell_to_edge[i], nbr_edges);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_points_reg2d_named ( int const grid_id,
                                   int const *nbr_points,
                                   int const located,
                                   double const *x_points,
                                   double const *y_points,
                                   char const * name,
                                   int *point_id ) {

  enum yac_location location = yac_get_location(located);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cdef_points_reg2d_named", 0);
  struct yac_basic_grid * grid = grid_info->grid;

  YAC_ASSERT(
    location != YAC_LOC_EDGE,
    "ERROR(yac_cdef_points_reg2d): "
    "edge-location is not supported, use yac_cdef_points_unstruct instead.");

  size_t data_size = yac_basic_grid_get_data_size(grid, location);

  YAC_ASSERT_F(
    ((size_t)nbr_points[0] * (size_t)nbr_points[1]) == data_size,
    "ERROR(yac_cdef_points_reg2d): nbr_points does not match with grid. "
    "Given nbr_points[0] * nbr_points[1] != Expected (%zu*%zu != %zu)",
    (size_t)nbr_points[0], (size_t)nbr_points[1], data_size);

  check_x_vertices(
    x_points, (size_t)(nbr_points[0]), "yac_cdef_points_reg2d");
  check_y_vertices(
    y_points, (size_t)(nbr_points[1]), "yac_cdef_points_reg2d");

  yac_coordinate_pointer coordinates =
    xmalloc(data_size * sizeof(*coordinates));
  for (int i = 0, k = 0; i < nbr_points[1]; ++i)
    for (int j = 0; j < nbr_points[0]; ++j, ++k)
      LLtoXYZ(x_points[j], y_points[i], coordinates[k]);

  *point_id =
    user_input_data_add_points(
      grid_info, location, coordinates, name, "yac_cdef_points_reg2d_named");
}

void yac_cdef_points_reg2d ( int const grid_id,
                             int const *nbr_points,
                             int const located,
                             double const *x_points,
                             double const *y_points,
                             int *point_id ) {

  yac_cdef_points_reg2d_named(
    grid_id, nbr_points, located, x_points, y_points, NULL, point_id);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_points_curve2d_named ( int const grid_id,
                                     int const *nbr_points,
                                     int const located,
                                     double const *x_points,
                                     double const *y_points,
                                     char const * name,
                                     int *point_id ) {

  enum yac_location location = yac_get_location(located);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cdef_points_curve2d_named", 0);
  struct yac_basic_grid * grid = grid_info->grid;

  YAC_ASSERT(
    location != YAC_LOC_EDGE,
    "ERROR(yac_cdef_points_curve2d): "
    "edge-location is not supported, use yac_cdef_points_unstruct instead.");

  size_t data_size = yac_basic_grid_get_data_size(grid, location);

  YAC_ASSERT_F(
    ((size_t)nbr_points[0] * (size_t)nbr_points[1]) == data_size,
    "ERROR(yac_cdef_points_curve2d): nbr_points does not match with grid. "
    "Given nbr_points[0] * nbr_points[1] != Expected (%zu*%zu != %zu)",
    (size_t)nbr_points[0], (size_t)nbr_points[1], data_size);

  check_x_vertices(
    x_points, (size_t)(nbr_points[0]), "yac_cdef_points_curve2d");
  check_y_vertices(
    y_points, (size_t)(nbr_points[1]), "yac_cdef_points_curve2d");

  yac_coordinate_pointer coordinates =
    xmalloc(data_size * sizeof(*coordinates));
  for (int i = 0, k = 0; i < nbr_points[1]; ++i)
    for (int j = 0; j < nbr_points[0]; ++j, ++k)
      LLtoXYZ(x_points[k], y_points[k], coordinates[k]);

  *point_id =
    user_input_data_add_points(
      grid_info, location, coordinates, name, "yac_cdef_points_curve2d_named");
}

void yac_cdef_points_curve2d ( int const grid_id,
                               int const *nbr_points,
                               int const located,
                               double const *x_points,
                               double const *y_points,
                               int *point_id ) {

  yac_cdef_points_curve2d_named(
    grid_id, nbr_points, located, x_points, y_points, NULL, point_id);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_points_unstruct_named ( int const grid_id,
                                      int const nbr_points,
                                      int const located,
                                      double const *x_points,
                                      double const *y_points,
                                      char const * name,
                                      int *point_id ) {

  enum yac_location location = yac_get_location(located);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cdef_points_unstruct_named", 0);
  struct yac_basic_grid * grid = grid_info->grid;

  YAC_ASSERT_F(
    (size_t)nbr_points == yac_basic_grid_get_data_size(grid, location),
    "ERROR(yac_cdef_points_unstruct): nbr_points does not match with grid. "
    "Given nbr_points != Expected (%zu != %zu)",
    (size_t)nbr_points, yac_basic_grid_get_data_size(grid, location));

  check_x_vertices(x_points, (size_t)nbr_points, "yac_cdef_points_unstruct");
  check_y_vertices(y_points, (size_t)nbr_points, "yac_cdef_points_unstruct");

  yac_coordinate_pointer coordinates =
    xmalloc((size_t)nbr_points * sizeof(*coordinates));
  for (int i = 0; i < nbr_points; ++i)
    LLtoXYZ(x_points[i], y_points[i], coordinates[i]);

  *point_id =
    user_input_data_add_points(
      grid_info, location, coordinates, name, "yac_cdef_points_unstruct_named");
}

void yac_cdef_points_unstruct ( int const grid_id,
                                int const nbr_points,
                                int const located,
                                double const *x_points,
                                double const *y_points,
                                int *point_id ) {

  yac_cdef_points_unstruct_named(
    grid_id, nbr_points, located, x_points, y_points, NULL, point_id);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_points_reg2d_rot_named ( int const grid_id,
                                       int const *nbr_points,
                                       int const located,
                                       double const *x_points,
                                       double const *y_points,
                                       double x_north_pole,
                                       double y_north_pole,
                                       char const * name,
                                       int *point_id ) {

  enum yac_location location = yac_get_location(located);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cdef_points_reg2d_rot_named", 0);
  struct yac_basic_grid * grid = grid_info->grid;

  YAC_ASSERT(
    location != YAC_LOC_EDGE,
    "ERROR(yac_cdef_points_reg2d_rot): "
    "edge-location is not supported, use yac_cdef_points_unstruct instead.");

  size_t data_size = yac_basic_grid_get_data_size(grid, location);

  YAC_ASSERT_F(
    ((size_t)nbr_points[0] * (size_t)nbr_points[1]) == data_size,
    "ERROR(yac_cdef_points_reg2d_rot): nbr_points does not match with grid. "
    "Given nbr_points[0] * nbr_points[1] != Expected (%zu*%zu != %zu)",
    (size_t)nbr_points[0], (size_t)nbr_points[1], data_size);

  check_x_vertices(
    x_points, (size_t)(nbr_points[0]), "yac_cdef_points_reg2d_rot");
  check_y_vertices(
    y_points, (size_t)(nbr_points[1]), "yac_cdef_points_reg2d_rot");

  yac_coordinate_pointer coordinates =
    xmalloc(data_size * sizeof(*coordinates));
  for (int i = 0, k = 0; i < nbr_points[1]; ++i)
    for (int j = 0; j < nbr_points[0]; ++j, ++k)
      LLtoXYZ(x_points[j], y_points[i], coordinates[k]);

  double north_pole[3];
  LLtoXYZ(x_north_pole, y_north_pole, north_pole);
  yac_rotate_coordinates(coordinates, data_size, north_pole);

  *point_id =
    user_input_data_add_points(
      grid_info, location, coordinates, name,
      "yac_cdef_points_reg2d_rot_named");
}

void yac_cdef_points_reg2d_rot ( int const grid_id,
                                 int const *nbr_points,
                                 int const located,
                                 double const *x_points,
                                 double const *y_points,
                                 double x_north_pole,
                                 double y_north_pole,
                                 int *point_id ) {

  yac_cdef_points_reg2d_rot_named(
    grid_id, nbr_points, located, x_points, y_points,
    x_north_pole, y_north_pole, NULL, point_id);
}

/* ---------------------------------------------------------------------- */

/**
 * finds an existing mask entry matching the given grid, location, and name,
 * or creates a new preliminary entry if no match is found.
 * The unique id for the returned entry is stored in *mask_id.
 */
static struct user_input_data_masks * user_input_data_get_or_create_masks(
  struct user_input_data_grid * grid_info, enum yac_location location,
  char const * name, char const * caller, int * mask_id) {

  struct user_input_data_masks * curr_mask = NULL;
  *mask_id = INT_MAX;

  // if a name was provided, we check that it is valid and search for an
  // existing entry
  if (name != NULL) {

    check_name_string(caller, name, "mask name");

    // for all existing masks
    for (size_t i = 0; (i < num_global_masks) && (curr_mask == NULL); ++i) {

      // if the grid, location and name match
      if ((global_masks[i]->grid == grid_info) &&
          (global_masks[i]->location == location) &&
          (global_masks[i]->name != NULL) &&
          !strcmp(global_masks[i]->name, name)) {

        curr_mask = global_masks[i];
        *mask_id = yac_lookup_pointer(curr_mask);

        YAC_ASSERT_F(
          *mask_id != INT_MAX,
          "ERROR(%s): internal error while accessing mask \"%s\" "
          "for grid \"%s\" and location \"%s\"", caller, name,
          grid_info->name, yac_loc2str(location))
      }
    }
  }

  // if no matching definition exists, add a new preliminary one
  if (curr_mask == NULL) {
    curr_mask = xmalloc(1 * sizeof(*curr_mask));
    curr_mask->grid = grid_info;
    curr_mask->location = location;
    curr_mask->masks_idx = SIZE_MAX;
    curr_mask->name = yac_string_dup(name);
    curr_mask->is_preliminary = 1;

    global_masks =
      xrealloc(global_masks, (num_global_masks + 1) * sizeof(*global_masks));
    global_masks[num_global_masks] = curr_mask;
    num_global_masks++;

    *mask_id = yac_pointer_to_unique_id(curr_mask);
  }

  return curr_mask;
}

static int user_input_data_add_mask(
  struct user_input_data_grid * grid_info, enum yac_location location,
  int const * is_valid, size_t nbr_points, char const * name) {

  struct yac_basic_grid * grid = grid_info->grid;
  int mask_id;
  struct user_input_data_masks * curr_mask =
    user_input_data_get_or_create_masks(
      grid_info, location, name, "user_input_data_add_mask", &mask_id);

  // ensure that the mask is only preliminarily defined
  YAC_ASSERT_F(
    curr_mask->is_preliminary,
    "ERROR(user_input_data_add_mask): "
    "duplicate mask name \"%s\" for grid \"%s\" and location \"%s\"",
    name, grid_info->name, yac_loc2str(location))

  // set the mask and mark it as non-preliminary
  curr_mask->masks_idx =
    yac_basic_grid_add_mask(grid, location, is_valid, nbr_points, name);
  curr_mask->is_preliminary = 0;

  return mask_id;
}

/* ---------------------------------------------------------------------- */

void yac_cdef_mask_named ( int const grid_id,
                           int const nbr_points,
                           int const located,
                           int const * is_valid,
                           char const * name,
                           int *mask_id ) {

  enum yac_location location = yac_get_location(located);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cdef_mask_named", 0);
  struct yac_basic_grid * grid = grid_info->grid;

  YAC_ASSERT_F(
    (size_t)nbr_points == yac_basic_grid_get_data_size(grid, location),
    "ERROR(yac_cdef_mask_named): nbr_points does not match with grid. "
    "Given nbr_points != Expected (%zu != %zu)",
    (size_t)nbr_points, yac_basic_grid_get_data_size(grid, location));

  *mask_id =
    user_input_data_add_mask(
      grid_info, location, is_valid, (size_t)nbr_points, name);
}

void yac_cdef_mask ( int const grid_id,
                     int const nbr_points,
                     int const located,
                     int const * is_valid,
                     int *mask_id ) {

  yac_cdef_mask_named(grid_id, nbr_points, located, is_valid, NULL, mask_id);
}

void yac_cset_mask ( int const * is_valid, int points_id ) {

  struct user_input_data_points * curr_points =
    get_points_info(points_id, "yac_cset_mask");

  YAC_ASSERT_F(
    curr_points->default_mask_id == INT_MAX,
    "ERROR(yac_cset_mask): "
    "default mask for points \"%s\" has already been set before",
    curr_points->name?curr_points->name:"(unnamed)");

  struct user_input_data_grid * grid_info = curr_points->grid;
  struct yac_basic_grid * grid = grid_info->grid;
  enum yac_location location = curr_points->location;
  size_t nbr_points = yac_basic_grid_get_data_size(grid, location);

  curr_points->default_mask_id =
    user_input_data_add_mask(grid_info, location, is_valid, nbr_points, NULL);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_field_mask ( char const * name,
                           int const comp_id,
                           int const * point_ids,
                           int const * mask_ids,
                           int const num_pointsets,
                           int collection_size,
                           const char* timestep,
                           int time_unit,
                           int * field_id ) {

  YAC_ASSERT(
    num_pointsets >= 1,
    "ERROR(yac_cdef_field_mask): invalid number of pointsets")

  YAC_ASSERT(
    point_ids != NULL,"ERROR(yac_cdef_field_mask): no point_ids provided")

  struct user_input_data_grid * grid_info =
    ((struct user_input_data_points *)
      yac_unique_id_to_pointer(point_ids[0], "point_ids[0]"))->grid;
  struct yac_basic_grid * curr_grid = grid_info->grid;

  struct yac_interp_field interp_fields_buf;
  struct yac_interp_field * interp_fields =
    (num_pointsets == 1)?
      &interp_fields_buf:
      xmalloc((size_t)num_pointsets * sizeof(*interp_fields));

  for (int i = 0; i < num_pointsets; ++i) {

    struct user_input_data_points * curr_points =
      get_points_info(point_ids[i], "yac_cdef_field_mask");

    YAC_ASSERT(
      grid_info == curr_points->grid,
      "ERROR(yac_cdef_field_mask): grid of point_ids do not match")

    size_t masks_idx;
    if (mask_ids[i] != INT_MAX) {

      struct user_input_data_masks * curr_mask =
        yac_unique_id_to_pointer(mask_ids[i], "mask_ids[i]");

      YAC_ASSERT_F(
        !curr_mask->is_preliminary,
        "ERROR(yac_cdef_field_mask): "
        "mask \"%s\" is only preliminarily defined",
        curr_mask->name?curr_mask->name:"(unnamed)");

      YAC_ASSERT_F(
        curr_mask->grid == curr_points->grid,
        "ERROR(yac_cdef_field_mask): "
        "grids of mask \"%s\" and points \"%s\" do not match",
        curr_mask->name?curr_mask->name:"(unnamed)",
        curr_points->name?curr_points->name:"(unnamed)");
      YAC_ASSERT_F(
        curr_mask->location == curr_points->location,
        "ERROR(yac_cdef_field_mask): "
        "location of mask \"%s\" and points \"%s\" do not match",
        curr_mask->name?curr_mask->name:"(unnamed)",
        curr_points->name?curr_points->name:"(unnamed)");
      masks_idx = curr_mask->masks_idx;
    } else {
      masks_idx = SIZE_MAX;
    }

    interp_fields[i].location = curr_points->location;
    interp_fields[i].coordinates_idx = curr_points->coordinates_idx;
    interp_fields[i].masks_idx = masks_idx;
  }

  struct user_input_data_component * comp_info =
    get_comp_info(comp_id, "yac_cdef_field_mask");

  *field_id =
    yac_pointer_to_unique_id(
      yac_instance_add_field(
        comp_info->instance, name, comp_info->name,
        curr_grid, interp_fields, num_pointsets, collection_size,
        yac_time_to_ISO(timestep, (enum yac_time_unit_type)time_unit)));

  if (num_pointsets > 1) free(interp_fields);
}

void yac_cdef_field ( char const * name,
                      int const comp_id,
                      int const * point_ids,
                      int const num_pointsets,
                      int collection_size,
                      const char* timestep,
                      int time_unit,
                      int * field_id ) {

  YAC_ASSERT(
    num_pointsets >= 1,
    "ERROR(yac_cdef_field): invalid number of pointsets")

  YAC_ASSERT(
    point_ids != NULL, "ERROR(yac_cdef_field): no point_ids provided")

  int * mask_ids = xmalloc((size_t)num_pointsets * sizeof(*mask_ids));

  for (int i = 0; i < num_pointsets; ++i)
    mask_ids[i] =
      ((struct user_input_data_points *)
         yac_unique_id_to_pointer(point_ids[i], "point_ids[i]"))->
           default_mask_id;

  yac_cdef_field_mask (
    name, comp_id, point_ids, mask_ids, num_pointsets,
    collection_size, timestep, time_unit, field_id);

  free(mask_ids);
}

void yac_cenable_field_frac_mask_instance(
  int yac_instance_id, const char* comp_name, const char* grid_name,
  const char* field_name, double frac_mask_fallback_value) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  yac_couple_config_field_enable_frac_mask(
    couple_config, comp_name, grid_name, field_name,
    frac_mask_fallback_value);
}

void yac_cenable_field_frac_mask(
  const char* comp_name, const char* grid_name, const char* field_name,
  double frac_mask_fallback_value) {
  check_default_instance_id("yac_cenable_field_frac_mask");
  yac_cenable_field_frac_mask_instance(
    default_instance_id, comp_name, grid_name, field_name,
    frac_mask_fallback_value);
}

void yac_cdef_component_metadata_instance(int yac_instance_id,
  const char* comp_name, const char* metadata) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config = yac_instance_get_couple_config(instance);
  yac_couple_config_set_component_metadata(couple_config, comp_name, metadata);
}

void yac_cdef_component_metadata(const char* comp_name, const char* metadata) {
  check_default_instance_id("yac_cdef_component_metadata");
  yac_cdef_component_metadata_instance(default_instance_id, comp_name, metadata);
}

void yac_cdef_grid_metadata_instance(int yac_instance_id, const char* grid_name,
  const char* metadata) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config
    = yac_instance_get_couple_config(instance);
  yac_couple_config_set_grid_metadata(couple_config, grid_name, metadata);
}

void yac_cdef_grid_metadata(const char* grid_name, const char* metadata) {
  check_default_instance_id("yac_cdef_grid_metadata");
  yac_cdef_grid_metadata_instance(default_instance_id, grid_name, metadata);
}

void yac_cdef_field_metadata_instance(int yac_instance_id, const char* comp_name,
  const char* grid_name, const char* field_name, const char* metadata) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config
    = yac_instance_get_couple_config(instance);
  yac_couple_config_set_field_metadata(couple_config, comp_name, grid_name, field_name, metadata);
}

void yac_cdef_field_metadata(const char* comp_name, const char* grid_name,
  const char* field_name, const char* metadata) {
  check_default_instance_id("yac_cdef_field_metadata");
  yac_cdef_field_metadata_instance(default_instance_id, comp_name, grid_name,
    field_name, metadata);
}

const char* yac_cget_component_metadata_instance(int yac_instance_id,
  const char* comp_name) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config = yac_instance_get_couple_config(instance);
  return yac_couple_config_get_component_metadata(couple_config, comp_name);
}

const char* yac_cget_component_metadata(const char* comp_name) {
  check_default_instance_id("yac_cget_component_metadata");
  return yac_cget_component_metadata_instance(default_instance_id, comp_name);
}

const char* yac_cget_grid_metadata_instance(int yac_instance_id,
  const char* grid_name) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config = yac_instance_get_couple_config(instance);
  return yac_couple_config_get_grid_metadata(couple_config, grid_name);
}

const char* yac_cget_grid_metadata(const char* grid_name) {
  check_default_instance_id("yac_cget_grid_metadata");
  return yac_cget_grid_metadata_instance(default_instance_id, grid_name);
}

const char* yac_cget_field_metadata_instance(int yac_instance_id,
  const char* comp_name, const char* grid_name, const char* field_name) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config = yac_instance_get_couple_config(instance);
  return yac_couple_config_get_field_metadata(couple_config, comp_name, grid_name,
    field_name);
}

const char* yac_cget_field_metadata(const char* comp_name, const char* grid_name,
  const char* field_name) {
  check_default_instance_id("yac_cget_field_metadata");
  return yac_cget_field_metadata_instance(default_instance_id, comp_name,
    grid_name, field_name);
}

static void init_ext_couple_config(
  struct yac_ext_couple_config * ext_couple_config) {
  ext_couple_config->weight_file = NULL;
  ext_couple_config->weight_file_on_existing =
    YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE;
  ext_couple_config->mapping_side = 1;
  ext_couple_config->scale_factor = 1.0;
  ext_couple_config->scale_summand = 0.0;
  ext_couple_config->num_src_mask_names = 0;
  ext_couple_config->src_mask_names = NULL;
  ext_couple_config->tgt_mask_name = NULL;
  ext_couple_config->yaxt_exchanger_name = NULL;
  ext_couple_config->collection_selection = NULL;
  ext_couple_config->use_raw_exchange = 0;
}

void yac_cget_ext_couple_config(int * ext_couple_config_id) {

  struct yac_ext_couple_config * ext_couple_config =
    xmalloc(1 * sizeof(*ext_couple_config));
  init_ext_couple_config(ext_couple_config);
  *ext_couple_config_id = yac_pointer_to_unique_id(ext_couple_config);
}

static void yac_cfree_ext_couple_config_(
  struct yac_ext_couple_config ext_couple_config) {

  free(ext_couple_config.weight_file);
  for (size_t i = 0; i < ext_couple_config.num_src_mask_names; ++i)
    free(ext_couple_config.src_mask_names[i]);
  free(ext_couple_config.src_mask_names);
  free(ext_couple_config.tgt_mask_name);
  yac_collection_selection_delete(
    ext_couple_config.collection_selection);
  free(ext_couple_config.yaxt_exchanger_name);
}

void yac_cfree_ext_couple_config(int ext_couple_config_id) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  yac_cfree_ext_couple_config_(*ext_couple_config);
  free(ext_couple_config);
  yac_invalidate_unique_id(ext_couple_config_id);
}

void yac_cset_ext_couple_config_weight_file_(
  struct yac_ext_couple_config * ext_couple_config,
  char const * weight_file) {
  free(ext_couple_config->weight_file);
  ext_couple_config->weight_file =
    (weight_file != NULL)?xstrdup(weight_file):NULL;
}

void yac_cset_ext_couple_config_weight_file(int ext_couple_config_id,
                                            char const * weight_file) {
  yac_cset_ext_couple_config_weight_file_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    weight_file);
}

void yac_cget_ext_couple_config_weight_file(int ext_couple_config_id,
                                            char const ** weight_file) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *weight_file = ext_couple_config->weight_file;
}

void yac_cset_ext_couple_config_weight_file_on_existing_(
  struct yac_ext_couple_config * ext_couple_config,
  int weight_file_on_existing) {
  YAC_ASSERT_F(
    (weight_file_on_existing == YAC_WGT_ON_EXISTING_ERROR) ||
    (weight_file_on_existing == YAC_WGT_ON_EXISTING_KEEP) ||
    (weight_file_on_existing == YAC_WGT_ON_EXISTING_OVERWRITE),
    "ERROR(yac_cset_ext_couple_config_weight_file_on_existing_): "
    "\"%d\" is not a valid weight file on existing value "
    "(has to be YAC_WGT_ON_EXISTING_ERROR (%d), "
    "YAC_WGT_ON_EXISTING_KEEP(%d), or "
    "YAC_WGT_ON_EXISTING_OVERWRITE(%d))",
    weight_file_on_existing, YAC_WGT_ON_EXISTING_ERROR,
    YAC_WGT_ON_EXISTING_KEEP, YAC_WGT_ON_EXISTING_OVERWRITE);
  ext_couple_config->weight_file_on_existing = weight_file_on_existing;
}

void yac_cset_ext_couple_config_weight_file_on_existing(
  int ext_couple_config_id, int weight_file_on_existing) {
  yac_cset_ext_couple_config_weight_file_on_existing_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    weight_file_on_existing);
}

void yac_cget_ext_couple_config_weight_file_on_existing(
  int ext_couple_config_id, int * weight_file_on_existing) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *weight_file_on_existing = ext_couple_config->weight_file_on_existing;
}

void yac_cset_ext_couple_config_mapping_side_(
  struct yac_ext_couple_config * ext_couple_config,
  int mapping_side) {
  YAC_ASSERT_F(
    (mapping_side == 0) ||
    (mapping_side == 1),
    "ERROR(yac_cset_ext_couple_config_mapping_side_): "
    "\"%d\" is not a valid mapping side (has to be 0 or 1)",
    mapping_side);
  ext_couple_config->mapping_side = mapping_side;
}

void yac_cset_ext_couple_config_mapping_side(int ext_couple_config_id,
                                             int mapping_side) {
  yac_cset_ext_couple_config_mapping_side_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    mapping_side);
}

void yac_cget_ext_couple_config_mapping_side(int ext_couple_config_id,
                                             int * mapping_side) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *mapping_side = ext_couple_config->mapping_side;
}

void yac_cset_ext_couple_config_scale_factor_(
  struct yac_ext_couple_config * ext_couple_config,
  double scale_factor) {
  YAC_ASSERT_F(isnormal(scale_factor),
    "ERROR(yac_cset_ext_couple_config_scale_factor_): "
    "\"%lf\" is not a valid scale factor", scale_factor);
  ext_couple_config->scale_factor = scale_factor;
}

void yac_cset_ext_couple_config_scale_factor(int ext_couple_config_id,
                                             double scale_factor) {
  yac_cset_ext_couple_config_scale_factor_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    scale_factor);
}

void yac_cget_ext_couple_config_scale_factor(int ext_couple_config_id,
                                             double * scale_factor) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *scale_factor = ext_couple_config->scale_factor;
}

void yac_cset_ext_couple_config_scale_summand_(
  struct yac_ext_couple_config * ext_couple_config,
  double scale_summand) {
  YAC_ASSERT_F((scale_summand == 0.0) || isnormal(scale_summand),
    "ERROR(yac_cset_ext_couple_config_scale_summand_): "
    "\"%lf\" is not a valid scale summand", scale_summand);
  ext_couple_config->scale_summand = scale_summand;
}

void yac_cset_ext_couple_config_scale_summand(int ext_couple_config_id,
                                             double scale_summand) {
  yac_cset_ext_couple_config_scale_summand_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    scale_summand);
}

void yac_cget_ext_couple_config_scale_summand(int ext_couple_config_id,
                                             double * scale_summand) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *scale_summand = ext_couple_config->scale_summand;
}

void yac_cset_ext_couple_config_src_mask_names_(
  struct yac_ext_couple_config * ext_couple_config,
  size_t num_src_mask_names, char const * const * src_mask_names) {
  if (ext_couple_config->num_src_mask_names > 0)
    for (size_t i = 0; i < ext_couple_config->num_src_mask_names; ++i)
      free(ext_couple_config->src_mask_names[i]);
  free(ext_couple_config->src_mask_names);
  ext_couple_config->num_src_mask_names = num_src_mask_names;
  if (num_src_mask_names > 0) {
    ext_couple_config->src_mask_names =
      xmalloc(num_src_mask_names * sizeof(*src_mask_names));
    for (size_t i = 0; i < num_src_mask_names; ++i)
      ext_couple_config->src_mask_names[i] = xstrdup(src_mask_names[i]);
  } else ext_couple_config->src_mask_names = NULL;
}

void yac_cset_ext_couple_config_src_mask_names(
  int ext_couple_config_id, size_t num_src_mask_names,
  char const * const * src_mask_names) {
  yac_cset_ext_couple_config_src_mask_names_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    num_src_mask_names, src_mask_names);
}

void yac_cget_ext_couple_config_src_mask_names(
  int ext_couple_config_id, size_t * num_src_mask_names,
  char const * const ** src_mask_names) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *num_src_mask_names = ext_couple_config->num_src_mask_names;
  *src_mask_names = (char const * const *)ext_couple_config->src_mask_names;
}

void yac_cset_ext_couple_config_tgt_mask_name_(
  struct yac_ext_couple_config * ext_couple_config,
  char const * tgt_mask_name) {
  free(ext_couple_config->tgt_mask_name);
  ext_couple_config->tgt_mask_name =
    (tgt_mask_name != NULL)?xstrdup(tgt_mask_name):NULL;
}

void yac_cset_ext_couple_config_tgt_mask_name(
  int ext_couple_config_id, char const * tgt_mask_name) {
  yac_cset_ext_couple_config_tgt_mask_name_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    tgt_mask_name);
}

void yac_cget_ext_couple_config_tgt_mask_name(
  int ext_couple_config_id, char const ** tgt_mask_name) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *tgt_mask_name = ext_couple_config->tgt_mask_name;
}

void yac_cset_ext_couple_config_yaxt_exchanger_name_(
  struct yac_ext_couple_config * ext_couple_config,
  char const * yaxt_exchanger_name) {
  free(ext_couple_config->yaxt_exchanger_name);
  ext_couple_config->yaxt_exchanger_name =
    (yaxt_exchanger_name != NULL)?xstrdup(yaxt_exchanger_name):NULL;
}

void yac_cset_ext_couple_config_yaxt_exchanger_name(
  int ext_couple_config_id, char const * yaxt_exchanger_name) {
  yac_cset_ext_couple_config_yaxt_exchanger_name_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    yaxt_exchanger_name);
}

void yac_cget_ext_couple_config_yaxt_exchanger_name(
  int ext_couple_config_id, char const ** yaxt_exchanger_name) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *yaxt_exchanger_name = ext_couple_config->yaxt_exchanger_name;
}

void yac_cset_ext_couple_config_use_raw_exchange_(
  struct yac_ext_couple_config * ext_couple_config,
  int use_raw_exchange) {
  ext_couple_config->use_raw_exchange = use_raw_exchange;
}

void yac_cset_ext_couple_config_use_raw_exchange(
  int ext_couple_config_id, int use_raw_exchange) {
  yac_cset_ext_couple_config_use_raw_exchange_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    use_raw_exchange);
}

void yac_cget_ext_couple_config_use_raw_exchange(
  int ext_couple_config_id, int * use_raw_exchange) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  *use_raw_exchange = ext_couple_config->use_raw_exchange;
}

void yac_cset_ext_couple_config_collection_selection_(
  struct yac_ext_couple_config * ext_couple_config, int collection_size,
  int const * collection_indices) {
  YAC_ASSERT_F(
    (collection_size >= 0),
    "ERROR(yac_cset_ext_couple_config_collection_selection): "
    "collection_size has to be non-negative (%d given)",
    collection_size);
  if (ext_couple_config->collection_selection != NULL) {
    yac_collection_selection_delete(ext_couple_config->collection_selection);
    ext_couple_config->collection_selection = NULL;
  }
  // convert collection_indices from int to size_t
  size_t * size_t_collection_indices = NULL;
  if (collection_size > 0 && collection_indices != NULL) {
    size_t_collection_indices =
      xmalloc((size_t)collection_size * sizeof(*size_t_collection_indices));
    for (int i = 0; i < collection_size; ++i) {
      YAC_ASSERT_F(
        collection_indices[i] >= 0,
        "ERROR(yac_cset_ext_couple_config_collection_selection): "
        "collection_indices[%d] has to be non-negative (%d given)",
        i, collection_indices[i]);
      size_t_collection_indices[i] = (size_t)collection_indices[i];
    }
  }
  ext_couple_config->collection_selection =
    yac_collection_selection_new(
      (size_t)collection_size, size_t_collection_indices);
  free(size_t_collection_indices);
}

void yac_cset_ext_couple_config_collection_selection(
  int ext_couple_config_id, int collection_size,
  int const * collection_indices) {
  yac_cset_ext_couple_config_collection_selection_(
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"),
    collection_size, collection_indices);
}

void yac_cget_ext_couple_config_collection_selection(
  int ext_couple_config_id,
  int * collection_size,
  int ** collection_indices) {
  struct yac_ext_couple_config * ext_couple_config =
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id");
  if (ext_couple_config->collection_selection != NULL) {
    *collection_size =
      (int)yac_collection_selection_get_collection_size(
        ext_couple_config->collection_selection);
    size_t const * indices =
      yac_collection_selection_get_indices(
        ext_couple_config->collection_selection);
    if ((*collection_size > 0) && (indices != NULL)) {
      int * int_indices =
        xmalloc((size_t)(*collection_size) * sizeof(*int_indices));
      for (int i = 0; i < *collection_size; ++i) {
        YAC_ASSERT_F(
          indices[i] <= (size_t)INT_MAX,
          "ERROR(yac_cget_ext_couple_config_collection_selection): "
          "collection_indices[%d] value %zu exceeds INT_MAX",
          i, indices[i]);
        int_indices[i] = (int)indices[i];
      }
      *collection_indices = int_indices;
    } else {
      *collection_indices = NULL;
    }
  } else {
    *collection_size = 0;
    *collection_indices = NULL;
  }
}

void yac_cdef_couple_custom_instance_(
  int yac_instance_id,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_timestep, int time_unit, int time_reduction,
  int interp_stack_config_id, int src_lag, int tgt_lag,
  struct yac_ext_couple_config * ext_couple_config) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");
  char const * coupling_timestep_iso8601 =
    yac_time_to_ISO(coupling_timestep, (enum yac_time_unit_type)time_unit);
  yac_instance_def_couple(instance,
    src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    coupling_timestep_iso8601, time_reduction,
    interp_stack_config, src_lag, tgt_lag,
    ext_couple_config->weight_file, YAC_WEIGHT_FILE_ON_EXISTING_DEFAULT_VALUE,
    ext_couple_config->mapping_side,
    ext_couple_config->scale_factor,
    ext_couple_config->scale_summand,
    ext_couple_config->num_src_mask_names,
    (char const * const *)ext_couple_config->src_mask_names,
    ext_couple_config->tgt_mask_name,
    ext_couple_config->yaxt_exchanger_name,
    ext_couple_config->collection_selection,
    ext_couple_config->use_raw_exchange);
}

void yac_cdef_couple_custom_instance(
  int yac_instance_id,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_timestep, int time_unit, int time_reduction,
  int interp_stack_config_id, int src_lag, int tgt_lag,
  int ext_couple_config_id) {

  yac_cdef_couple_custom_instance_(
    yac_instance_id, src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name, coupling_timestep,
    time_unit, time_reduction, interp_stack_config_id, src_lag, tgt_lag,
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"));
}

void yac_cdef_couple_custom(
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_timestep, int time_unit, int time_reduction,
  int interp_stack_config_id, int src_lag, int tgt_lag,
  int ext_couple_config_id) {

  check_default_instance_id("yac_cdef_couple_custom");
  yac_cdef_couple_custom_instance_(default_instance_id,
    src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name, coupling_timestep,
    time_unit, time_reduction, interp_stack_config_id, src_lag, tgt_lag,
    yac_unique_id_to_pointer(ext_couple_config_id, "ext_couple_config_id"));
}

void yac_cdef_couple_instance(
  int yac_instance_id,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_timestep, int time_unit, int time_reduction,
  int interp_stack_config_id, int src_lag, int tgt_lag) {

  struct yac_ext_couple_config ext_couple_config;
  init_ext_couple_config(&ext_couple_config);

  yac_cdef_couple_custom_instance_(
    yac_instance_id, src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name, coupling_timestep,
    time_unit, time_reduction, interp_stack_config_id, src_lag, tgt_lag,
    &ext_couple_config);
}

void yac_cdef_couple(
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
    char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
    char const * coupling_timestep, int time_unit, int time_reduction,
    int interp_stack_config_id, int src_lag, int tgt_lag){

  check_default_instance_id("yac_cdef_couple");
  yac_cdef_couple_instance(default_instance_id,
    src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    coupling_timestep, time_unit, time_reduction,  interp_stack_config_id,
    src_lag, tgt_lag);
}

void yac_cdef_couple_instance_(
  int yac_instance_id,
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
  char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
  char const * coupling_timestep, int time_unit, int time_reduction,
  int interp_stack_config_id, int src_lag, int tgt_lag,
  char const * weight_file, int weight_file_on_existing, int mapping_side,
  double scale_factor, double scale_summand,
  int num_src_mask_names, char const * const * src_mask_names,
  char const * tgt_mask_name, char const * yaxt_exchanger_name,
  int collection_size, int const * collection_indices,
  int use_raw_exchange) {

  YAC_ASSERT_F(
    num_src_mask_names >= 0,
    "ERROR(yac_cdef_couple_instance_): "
    "\"%d\" is not a valid number of source mask names", num_src_mask_names)
  YAC_ASSERT_F(
    collection_size >= 0,
    "ERROR(yac_cdef_couple_instance_): "
    "\"%d\" is not a valid collection size", collection_size);

  struct yac_ext_couple_config ext_couple_config;
  init_ext_couple_config(&ext_couple_config);
  yac_cset_ext_couple_config_weight_file_(
    &ext_couple_config, weight_file);
  yac_cset_ext_couple_config_weight_file_on_existing_(
    &ext_couple_config, weight_file_on_existing);
  yac_cset_ext_couple_config_mapping_side_(
    &ext_couple_config, mapping_side);
  yac_cset_ext_couple_config_scale_factor_(
    &ext_couple_config, scale_factor);
  yac_cset_ext_couple_config_scale_summand_(
    &ext_couple_config, scale_summand);
  yac_cset_ext_couple_config_src_mask_names_(
    &ext_couple_config, (size_t)num_src_mask_names, src_mask_names);
  yac_cset_ext_couple_config_tgt_mask_name_(
    &ext_couple_config, tgt_mask_name);
  yac_cset_ext_couple_config_yaxt_exchanger_name_(
    &ext_couple_config, yaxt_exchanger_name);
  if (collection_size > 0) {
    yac_cset_ext_couple_config_collection_selection_(
      &ext_couple_config, collection_size, collection_indices);
  }
  yac_cset_ext_couple_config_use_raw_exchange_(
    &ext_couple_config, use_raw_exchange);

  yac_cdef_couple_custom_instance_(
    yac_instance_id, src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name, coupling_timestep,
    time_unit, time_reduction, interp_stack_config_id, src_lag, tgt_lag,
    &ext_couple_config);

  yac_cfree_ext_couple_config_(ext_couple_config);
}

void yac_cdef_couple_(
  char const * src_comp_name, char const * src_grid_name, char const * src_field_name,
    char const * tgt_comp_name, char const * tgt_grid_name, char const * tgt_field_name,
    char const * coupling_timestep, int time_unit, int time_reduction,
    int interp_stack_config_id, int src_lag, int tgt_lag,
    char const * weight_file, int weight_file_on_existing, int mapping_side,
    double scale_factor, double scale_summand,
    int num_src_mask_names, char const * const * src_mask_names,
    char const * tgt_mask_name, char const * yaxt_exchanger_name,
    int collection_size, int const * collection_indices, int use_raw_exchange) {

  check_default_instance_id("yac_cdef_couple_");
  yac_cdef_couple_instance_(default_instance_id,
    src_comp_name, src_grid_name, src_field_name,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    coupling_timestep, time_unit, time_reduction,  interp_stack_config_id,
    src_lag, tgt_lag, weight_file, weight_file_on_existing, mapping_side,
    scale_factor, scale_summand,
    num_src_mask_names, src_mask_names, tgt_mask_name,
    yaxt_exchanger_name, collection_size, collection_indices, use_raw_exchange);
}

/* ---------------------------------------------------------------------- */

void yac_ccheck_field_dimensions ( int field_id,
                                   int collection_size,
                                   int num_interp_fields,
                                   int const * interp_field_sizes ) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT_F(
    collection_size ==
    (int)yac_get_coupling_field_collection_size(cpl_field),
    "ERROR(yac_ccheck_field_dimensions): mismatching collection sizes "
    "for component %s grid %s field %s (%d != %d)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field),
    collection_size, (int)yac_get_coupling_field_collection_size(cpl_field));

  if (num_interp_fields != -1) {

    YAC_ASSERT_F(
      (size_t)num_interp_fields ==
      yac_coupling_field_get_num_interp_fields(cpl_field),
    "ERROR(yac_ccheck_field_dimensions): mismatching number of interp fields "
    "for component %s grid %s field %s (%d != %zu)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field),
    num_interp_fields, yac_coupling_field_get_num_interp_fields(cpl_field));

    if (interp_field_sizes) {
      for (int interp_field_idx = 0; interp_field_idx < num_interp_fields;
          ++interp_field_idx) {

        YAC_ASSERT_F(
          (size_t)interp_field_sizes[interp_field_idx] ==
          yac_coupling_field_get_data_size(
            cpl_field,
            yac_get_coupling_field_get_interp_field_location(
              cpl_field, (size_t)interp_field_idx)),
          "ERROR(yac_ccheck_field_dimensions): mismatching interp field size "
          "for component %s grid %s field %s interp_field_idx %d (%d != %zu)",
          yac_get_coupling_field_comp_name(cpl_field),
          yac_basic_grid_get_name(
            yac_coupling_field_get_basic_grid(cpl_field)),
          yac_get_coupling_field_name(cpl_field),
          interp_field_idx,
          interp_field_sizes[interp_field_idx],
          yac_coupling_field_get_data_size(
            cpl_field,
            yac_get_coupling_field_get_interp_field_location(
              cpl_field, (size_t)interp_field_idx)));
      }
    }
  }
}

/* ---------------------------------------------------------------------- */

void yac_ccheck_src_field_buffer_size ( int field_id,
                                        int collection_size,
                                        int src_field_buffer_size_ ) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT_F(
    collection_size ==
    (int)yac_get_coupling_field_collection_size(cpl_field),
    "ERROR(yac_ccheck_src_field_buffer_size): mismatching collection sizes "
    "for component %s grid %s field %s (%d != %d)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field),
    collection_size, (int)yac_get_coupling_field_collection_size(cpl_field));

  size_t num_src_fields;
  size_t const * src_field_buffer_sizes;
  size_t src_field_buffer_size = 0;
  yac_coupling_field_get_src_field_buffer_sizes(
    cpl_field, &num_src_fields, &src_field_buffer_sizes);
  for (size_t i = 0; i < num_src_fields; ++i)
    src_field_buffer_size += src_field_buffer_sizes[i];

  YAC_ASSERT_F(
    (size_t)src_field_buffer_size_ == src_field_buffer_size,
  "ERROR(yac_ccheck_src_field_buffer_size): "
  "mismatching source buffer size "
  "for component %s grid %s field %s (%d != %zu)",
  yac_get_coupling_field_comp_name(cpl_field),
  yac_basic_grid_get_name(
    yac_coupling_field_get_basic_grid(cpl_field)),
  yac_get_coupling_field_name(cpl_field),
  src_field_buffer_size_, src_field_buffer_size);
}

void yac_ccheck_src_field_buffer_sizes ( int field_id,
                                         int num_src_fields_,
                                         int collection_size,
                                         int * src_field_buffer_sizes_ ) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT_F(
    collection_size ==
    (int)yac_get_coupling_field_collection_size(cpl_field),
    "ERROR(yac_ccheck_src_field_buffer_sizes): mismatching collection sizes "
    "for component %s grid %s field %s (%d != %d)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field),
    collection_size, (int)yac_get_coupling_field_collection_size(cpl_field));

  size_t num_src_fields;
  size_t const * src_field_buffer_sizes;
  yac_coupling_field_get_src_field_buffer_sizes(
    cpl_field, &num_src_fields, &src_field_buffer_sizes);

  YAC_ASSERT_F(
    (size_t)num_src_fields_ == num_src_fields,
    "ERROR(yac_ccheck_src_field_buffer_sizes): "
    "mismatching number of source fields "
    "for component %s grid %s field %s (%d != %zu)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field), num_src_fields_, num_src_fields);

  for (size_t i = 0; i < num_src_fields; ++i)
    YAC_ASSERT_F(
      (size_t)src_field_buffer_sizes_[i] == src_field_buffer_sizes[i],
    "ERROR(yac_ccheck_src_field_buffer_sizes): "
    "mismatching source buffer size "
    "for component %s grid %s field %s field_idx %zu (%d != %zu)",
    yac_get_coupling_field_comp_name(cpl_field),
    yac_basic_grid_get_name(
      yac_coupling_field_get_basic_grid(cpl_field)),
    yac_get_coupling_field_name(cpl_field),
    i, src_field_buffer_sizes_[i], src_field_buffer_sizes[i]);
}

/* ---------------------------------------------------------------------- */

void yac_cget_raw_interp_weights_data ( int const field_id,
                                        double * frac_mask_fallback_value,
                                        double * scaling_factor,
                                        double * scaling_summand,
                                        size_t * num_fixed_values,
                                        double ** fixed_values,
                                        size_t ** num_tgt_per_fixed_value,
                                        size_t ** tgt_idx_fixed,
                                        size_t * num_wgt_tgt,
                                        size_t ** wgt_tgt_idx,
                                        size_t ** num_src_per_tgt,
                                        double ** weights,
                                        size_t ** src_field_idx,
                                        size_t ** src_idx,
                                        size_t * num_src_fields,
                                        size_t ** src_field_buffer_size ) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  struct yac_interp_weights_data interp_weights_data =
    yac_get_coupling_field_get_op_interp_weights_data(cpl_field);

  *frac_mask_fallback_value = interp_weights_data.frac_mask_fallback_value;
  *scaling_factor           = interp_weights_data.scaling_factor;
  *scaling_summand          = interp_weights_data.scaling_summand;
  *num_fixed_values         = interp_weights_data.num_fixed_values;
  *fixed_values             = interp_weights_data.fixed_values;
  *num_tgt_per_fixed_value  = interp_weights_data.num_tgt_per_fixed_value;
  *tgt_idx_fixed            = interp_weights_data.tgt_idx_fixed;
  *num_wgt_tgt              = interp_weights_data.num_wgt_tgt;
  *wgt_tgt_idx              = interp_weights_data.wgt_tgt_idx;
  *num_src_per_tgt          = interp_weights_data.num_src_per_tgt;
  *weights                  = interp_weights_data.weights;
  *src_field_idx            = interp_weights_data.src_field_idx;
  *src_idx                  = interp_weights_data.src_idx;
  *num_src_fields           = interp_weights_data.num_src_fields;
  *src_field_buffer_size    = interp_weights_data.src_field_buffer_size;
}

void yac_cget_raw_interp_weights_data_csr ( int const field_id,
                                            double * frac_mask_fallback_value,
                                            double * scaling_factor,
                                            double * scaling_summand,
                                            size_t * num_fixed_values,
                                            double ** fixed_values,
                                            size_t ** num_tgt_per_fixed_value,
                                            size_t ** tgt_idx_fixed,
                                            size_t ** src_indptr_,
                                            double ** weights,
                                            size_t ** src_field_idx,
                                            size_t ** src_idx,
                                            size_t * num_src_fields,
                                            size_t ** src_field_buffer_sizes ) {

  size_t num_wgt_tgt;
  size_t * num_src_per_tgt;
  size_t * wgt_tgt_idx;
  yac_cget_raw_interp_weights_data(
    field_id, frac_mask_fallback_value, scaling_factor, scaling_summand,
    num_fixed_values, fixed_values, num_tgt_per_fixed_value, tgt_idx_fixed,
    &num_wgt_tgt, &wgt_tgt_idx, &num_src_per_tgt, weights,
    src_field_idx, src_idx, num_src_fields, src_field_buffer_sizes);

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT_F(
    yac_coupling_field_get_num_interp_fields(cpl_field) == 1,
    "ERROR(yac_cget_raw_interp_weights_data_csr): "
    "target field \"%s\" has more than one interpolation field",
    yac_get_coupling_field_name(cpl_field));

  size_t field_data_size =
    yac_coupling_field_get_data_size(
      cpl_field,
      yac_get_coupling_field_get_interp_field_location(cpl_field, 0));

  size_t * src_indptr =
    xcalloc((field_data_size + 1), sizeof(*src_indptr));
  for (size_t i = 0; i < num_wgt_tgt; ++i)
    src_indptr[wgt_tgt_idx[i]] = num_src_per_tgt[i];
  size_t total_num_weights = 0;
  for (size_t i = 0; i < field_data_size; ++i) {
    size_t curr_count = src_indptr[i];
    src_indptr[i] = total_num_weights;
    total_num_weights += curr_count;
  }
  src_indptr[field_data_size] = total_num_weights;

  // check whether weighted target indices are already in sorted order
  int tgt_sorted = 1;
  for (size_t i = 1; (i < num_wgt_tgt) && tgt_sorted; ++i)
    tgt_sorted = wgt_tgt_idx[i] > wgt_tgt_idx[i-1];

  YAC_ASSERT_F(
    tgt_sorted,
    "ERROR(yac_cget_raw_interp_weights_data_csr): "
    "target indices for field \"%s\" are unsorted, which is unexpected, "
    "please contact the author!", yac_get_coupling_field_name(cpl_field));

  // The following could should be able to handle the case of unsorted
  // target indices. However since I currently not able to write an
  // appropriate test, it is commented out.

  /*
  // sort weight information based on target indices
  if (!tgt_sorted) {

    double * weights_ = xmalloc(total_num_weights * sizeof(*weights_));
    size_t * src_idx_ = xmalloc(total_num_weights * sizeof(*src_idx_));
    size_t * src_field_idx_ =
      xmalloc(total_num_weights * sizeof(*src_field_idx_));

    double * from_weights = *weights;
    size_t * from_src_idx = *src_idx;
    size_t * from_src_field_idx = *src_field_idx;

    for (size_t i = 0; i < num_wgt_tgt; ++i) {

      size_t tgt_idx = wgt_tgt_idx[i];
      size_t num_src = num_src_per_tgt[i];
      size_t offset = src_indptr[tgt_idx];
      memcpy(weights_ + offset, from_weights, num_src * sizeof(*weights_));
      memcpy(src_idx_ + offset, from_src_idx, num_src * sizeof(*src_idx_));
      memcpy(
        src_field_idx_ + offset, from_src_field_idx,
        num_src * sizeof(*src_field_idx_));
      from_weights += num_src;
      from_src_idx += num_src;
      from_src_field_idx += num_src;
    }
    free(*weights);
    free(*src_idx);
    free(*src_field_idx);
    *weights = weights_;
    *src_idx = src_idx_;
    *src_field_idx = src_field_idx_;
  }
  */

  free(num_src_per_tgt);
  free(wgt_tgt_idx);

  *src_indptr_ = src_indptr;
}

void yac_cget_raw_interp_weights_data_csr_c2f (
  int const field_id,
  double * frac_mask_fallback_value,
  double * scaling_factor,
  double * scaling_summand,
  size_t * num_fixed_values,
  double ** fixed_values,
  size_t ** num_tgt_per_fixed_value,
  size_t ** tgt_idx_fixed,
  size_t ** src_indptr,
  double ** weights,
  size_t ** src_field_idx,
  size_t ** src_idx,
  size_t * num_src_fields,
  size_t ** src_field_buffer_sizes,
  size_t * tgt_field_data_size) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT_F(
    yac_coupling_field_get_num_interp_fields(cpl_field) == 1,
    "ERROR(yac_cget_raw_interp_weights_data_csr_c2f): "
    "target field \"%s\" has more than one interpolation field",
    yac_get_coupling_field_name(cpl_field));

  *tgt_field_data_size =
    yac_coupling_field_get_data_size(
      cpl_field,
      yac_get_coupling_field_get_interp_field_location(cpl_field, 0));

  yac_cget_raw_interp_weights_data_csr(
    field_id, frac_mask_fallback_value, scaling_factor, scaling_summand,
    num_fixed_values, fixed_values, num_tgt_per_fixed_value, tgt_idx_fixed,
    src_indptr, weights, src_field_idx, src_idx, num_src_fields,
    src_field_buffer_sizes);
}

/* ---------------------------------------------------------------------- */

void yac_cget_action(int field_id, int * action) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");
  enum yac_field_exchange_type exchange_type =
    yac_get_coupling_field_exchange_type(cpl_field);

  YAC_ASSERT(
    (exchange_type == NOTHING) ||
    (exchange_type == SOURCE) ||
    (exchange_type == TARGET),
    "ERROR(yac_cget_action): invalid field exchange type")

  switch(exchange_type) {
    default:
    case(NOTHING): {

      *action =  YAC_ACTION_NONE;
      break;
    }
    case(TARGET): {

      const enum yac_action_type event_action =
        yac_event_check(yac_get_coupling_field_get_op_event(cpl_field));
      *action = (int)((event_action == RESTART)?GET_FOR_RESTART:event_action);
      break;
    }
    case(SOURCE): {

      enum yac_action_type event_action = NONE;
      unsigned num_puts = yac_get_coupling_field_num_puts(cpl_field);
      for (unsigned put_idx = 0; put_idx < num_puts; ++put_idx)
        event_action =
          MAX(
            event_action,
            yac_event_check(
              yac_get_coupling_field_put_op_event(cpl_field, put_idx)));
      *action = (int)((event_action == RESTART)?PUT_FOR_RESTART:event_action);
      break;
    }
  }
}

const char* yac_cget_field_datetime(int field_id){
  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");
  return yac_coupling_field_get_datetime(cpl_field);
}

/* ---------------------------------------------------------------------- */

static inline void yac_cupdate_(
  struct coupling_field * cpl_field, struct event * event, int is_source) {

  const enum yac_action_type action = yac_event_check(event);

  YAC_ASSERT_F(
    (action == NONE) || (action == OUT_OF_BOUND),
    "ERROR(yac_cupdate): current action of %s field \"%s\" of "
    "componente \"%s\" is not YAC_ACTION_NONE or YAC_ACTION_OUT_OF_BOUND",
    ((is_source)?"source":"target"), yac_get_coupling_field_name(cpl_field),
    yac_get_coupling_field_comp_name(cpl_field))
  yac_event_update(event);

  if ( action == OUT_OF_BOUND ) {
      fputs("WARNING: YAC update action is beyond end of run date!\n", stderr);
      fputs("WARNING: YAC update action is beyond end of run date!\n", stdout);
  }
}

void yac_cupdate(int field_id) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");
  enum yac_field_exchange_type exchange_type =
    yac_get_coupling_field_exchange_type(cpl_field);

  YAC_ASSERT(
    (exchange_type == NOTHING) ||
    (exchange_type == SOURCE) ||
    (exchange_type == TARGET),
    "ERROR(yac_cupdate): invalid field exchange type")

  switch(exchange_type) {
    default:
    case(NOTHING): {
      break;
    }
    case(TARGET): {

      yac_cupdate_(
        cpl_field, yac_get_coupling_field_get_op_event(cpl_field), 0);
      break;
    }
    case(SOURCE): {

      unsigned num_puts = yac_get_coupling_field_num_puts(cpl_field);
      for (unsigned put_idx = 0; put_idx < num_puts; ++put_idx)
        yac_cupdate_(
          cpl_field,
          yac_get_coupling_field_put_op_event(cpl_field, put_idx), 1);
      break;
    }
  }
}

/* ---------------------------------------------------------------------- */

static double ** get_recv_field_pointers(
  int const field_id,
  int const collection_size,
  double *recv_field) { // recv_field[collection_size][Points]

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  YAC_ASSERT(
    yac_coupling_field_get_num_interp_fields(cpl_field) == 1,
    "ERROR(get_recv_field_pointers): invalid number of interpolation fields "
    "(should be one)")

  enum yac_location location =
    yac_coupling_field_get_interp_fields(cpl_field)->location;
  size_t data_size =
    yac_coupling_field_get_data_size(cpl_field, location);

  double ** recv_field_ = xmalloc(collection_size * sizeof(*recv_field_));

  for (int i = 0; i < collection_size; ++i) {
    recv_field_[i] = recv_field;
    recv_field += data_size;
  }

  return recv_field_;
}

static double *** get_src_field_buffer_pointers(
  int field_id, size_t collection_size, double *src_field_buffer) {
  // src_field_buffer
  //   [collection_size *
  //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  size_t num_src_fields;
  size_t const * src_field_buffer_sizes;
  yac_coupling_field_get_src_field_buffer_sizes(
    cpl_field, &num_src_fields, &src_field_buffer_sizes);

  double *** src_field_buffer_ =
    xmalloc(collection_size * sizeof(*src_field_buffer_));
  double ** src_field_buffer__ =
    xmalloc(collection_size * num_src_fields * sizeof(*src_field_buffer__));

  for (size_t i = 0; i < collection_size; ++i) {
    src_field_buffer_[i] =
      src_field_buffer__ + i * num_src_fields;
    for (size_t j = 0; j < num_src_fields; ++j) {
      src_field_buffer_[i][j] = src_field_buffer;
      src_field_buffer += src_field_buffer_sizes[j];
    }
  }

  return src_field_buffer_;
}

static double *** get_src_field_buffer_pointers_ptr(
  int field_id,
  size_t collection_size,
  double **src_field_buffer) { // src_field_buffer
                               //   [collection_size*num_src_points]
                               //   [src_field_buffer_sizes[src_field_idx]]

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  size_t num_src_fields;
  size_t const * src_field_buffer_sizes;
  yac_coupling_field_get_src_field_buffer_sizes(
    cpl_field, &num_src_fields, &src_field_buffer_sizes);

  double *** src_field_buffer_ =
    xmalloc(collection_size * sizeof(*src_field_buffer_));
  double ** src_field_buffer__ =
    xmalloc(collection_size * num_src_fields * sizeof(*src_field_buffer__));

  for (size_t i = 0, k = 0; i < collection_size; ++i) {
    src_field_buffer_[i] =
      src_field_buffer__ + i * num_src_fields;
    for (size_t j = 0; j < num_src_fields; ++j, ++k)
      src_field_buffer_[i][j] = src_field_buffer[k];
  }

  return src_field_buffer_;
}

static void * yac_cget_pre_processing(
  int const field_id, int collection_size, int *info, int *ierr) {

  *info = (int)NONE;
  *ierr = 0;

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  enum yac_field_exchange_type exchange_type =
    yac_get_coupling_field_exchange_type(cpl_field);

  YAC_ASSERT_F(
    exchange_type != SOURCE,
    "ERROR(yac_cget_pre_processing): get was called for field \"%s\" which "
    "is configured as source", yac_get_coupling_field_name(cpl_field));

  if (exchange_type != TARGET) return NULL;

  /* --------------------------------------------------------------------
     Check for restart and coupling events
     -------------------------------------------------------------------- */

  struct event * event = yac_get_coupling_field_get_op_event(cpl_field);
  const enum yac_action_type action = yac_event_check(event);
  *info = (int)((action == RESTART)?GET_FOR_RESTART:action);

  /* --------------------------------------------------------------------
     add one model time step (as provided in coupling configuration) to
     the current event date
     -------------------------------------------------------------------- */

  yac_event_update ( event );

  /* ------------------------------------------------------------------
     return in case we are already beyond the end of the run
     ------------------------------------------------------------------ */

  if ( action == OUT_OF_BOUND ) {

      fputs("WARNING: YAC get action is beyond end of run date!\n", stderr);
      fputs("WARNING: YAC get action is beyond end of run date!\n", stdout);

      return  NULL;
  }

  /* --------------------------------------------------------------------
     start actions
     -------------------------------------------------------------------- */

  if ( action == NONE ) return NULL;

  YAC_ASSERT(
    (size_t)collection_size ==
    yac_get_coupling_field_collection_size(cpl_field),
    "ERROR: collection size does not match with coupling configuration.")

  return
    (yac_get_coupling_field_get_op_use_raw_exchange(cpl_field))?
      (void*)yac_get_coupling_field_get_op_interpolation_exchange(cpl_field):
      (void*)yac_get_coupling_field_get_op_interpolation(cpl_field);
}

// basic internal routine for get operation
static void yac_get ( int const field_id,
                      int collection_size,
                      double ** recv_field,
                      int is_async,
                      int *info,
                      int *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, 1, NULL);

  struct yac_interpolation * interpolation =
    yac_cget_pre_processing(field_id, collection_size, info, ierr);

  if ((*ierr == 0) && (interpolation != NULL)) {
    if (is_async)
      yac_interpolation_execute_get_async(interpolation, recv_field);
    else
      yac_interpolation_execute_get(interpolation, recv_field);
  }
}

// basic internal routine for get operation with raw data exchange
void yac_get_raw_frac ( int const field_id,
                        int const collection_size,
                        double ***src_field_buffer,
                        double ***src_frac_mask_buffer,
                        int is_async,
                        int *info,
                        int *ierror ) {


  yac_ccheck_field_dimensions(field_id, collection_size, 1, NULL);

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");
  enum yac_field_exchange_type field_role =
    yac_get_coupling_field_exchange_type(cpl_field);

  YAC_ASSERT_F(
    field_role != INVALID,
    "ERROR(yac_get_raw_frac): invalid field exchange type for field \"%s\"",
    yac_get_coupling_field_name(cpl_field)
  )

  if (field_role == NOTHING) return;

  YAC_ASSERT_F(
    field_role != SOURCE,
    "ERROR(yac_cget_raw_frac): field \"%s\" is source",
    yac_get_coupling_field_name(cpl_field));

  struct yac_interpolation_exchange * interpolation_exchange =
    yac_cget_pre_processing(field_id, collection_size, info, ierror);

  int with_frac_mask = yac_get_coupling_field_get_op_with_frac_mask(cpl_field);
  size_t num_src_fields;
  yac_coupling_field_get_src_field_buffer_sizes(
    cpl_field, &num_src_fields, NULL);

  YAC_ASSERT_F(
    with_frac_mask == (src_frac_mask_buffer != NULL),
    "ERROR(yac_get_raw_frac): target field \"%s\" was configured %s "
    "support for fractional masking, but %s source fractional mask buffer "
    "was provided to this call",
    yac_get_coupling_field_name(cpl_field), with_frac_mask?"with":"without",
    with_frac_mask?"no":"a")

  double ** src_field_buffer_ =
    xmalloc(
      (size_t)(1 + with_frac_mask) * (size_t)collection_size * num_src_fields *
      sizeof(*src_field_buffer_));

  size_t k = 0;
  for (int i = 0; i < collection_size; ++i)
    for (size_t j = 0; j < num_src_fields; ++j, ++k)
      src_field_buffer_[k] = src_field_buffer[i][j];
  if (with_frac_mask)
    for (int i = 0; i < collection_size; ++i)
      for (size_t j = 0; j < num_src_fields; ++j, ++k)
        src_field_buffer_[k] = src_frac_mask_buffer[i][j];

  if ((*ierror == 0) && (interpolation_exchange != NULL)) {
    if (is_async)
      yac_interpolation_exchange_execute_get_async(
        interpolation_exchange, src_field_buffer_, "yac_get_raw_frac");
    else
      yac_interpolation_exchange_execute_get(
        interpolation_exchange, src_field_buffer_, "yac_get_raw_frac");
  }
  free(src_field_buffer_);
}

/* --------------- user interface routines for get operation --------------- */

void yac_get_ ( int const field_id,
                int const collection_size,
                double *recv_field,
                int is_async,
                int *info,
                int *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, 1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double ** recv_field_ =
    get_recv_field_pointers(field_id, collection_size, recv_field);

  yac_get(field_id, collection_size, recv_field_, is_async, info, ierr);

  free(recv_field_);
}

void yac_cget_ ( int const field_id,
                 int const collection_size,
                 double *recv_field,   // recv_field[collection_size*Points]
                 int    *info,
                 int    *ierr ) {

  yac_get_(field_id, collection_size, recv_field, 0, info, ierr);
}

void yac_cget_async_ ( int const field_id,
                       int const collection_size,
                       double *recv_field,   // recv_field[collection_size*Points]
                       int    *info,
                       int    *ierr ) {

  yac_get_(field_id, collection_size, recv_field, 1, info, ierr);
}

void yac_cget ( int const field_id,
                int collection_size,
                double ** recv_field, // recv_field[collection_size][Points]
                int    *info,
                int    *ierr ) {

  int h_pak_trace = trace_coupling_start(field_id, YAC_PAK_EVENT_TYPE_GET, -1, 1);
  yac_get(field_id, collection_size, recv_field, 0, info, ierr);
  trace_coupling_stop(field_id, h_pak_trace);
}

void yac_cget_async ( int const field_id,
                      int collection_size,
                      double ** recv_field, // recv_field[collection_size][Points]
                      int    *info,
                      int    *ierr ) {

  int h_pak_trace = trace_coupling_start(field_id, YAC_PAK_EVENT_TYPE_AGET, -1, 1);
  yac_get(field_id, collection_size, recv_field, 1, info, ierr);
  trace_coupling_stop(field_id, h_pak_trace);
}

/* ------- user interface routines for get operation with raw exchange ----- */

void yac_get_raw_frac_ ( int const field_id,
                         int const collection_size,
                         double *src_field_buffer,  // src_field_buffer
                                                    //   [collection_size *
                                                    //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                         double *src_frac_mask_buffer, // src_frac_mask_buffer
                                                       //   [collection_size *
                                                       //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                         int is_async,
                         int *info,
                         int *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, 1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** src_field_buffer_ =
    get_src_field_buffer_pointers(
      field_id, collection_size, src_field_buffer);
  double *** src_frac_mask_buffer_ =
    src_frac_mask_buffer?
      get_src_field_buffer_pointers(
        field_id, collection_size, src_frac_mask_buffer):NULL;

  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer_, src_frac_mask_buffer_,
    is_async, info, ierr);

  if (src_frac_mask_buffer) {
    free(src_frac_mask_buffer_[0]);
    free(src_frac_mask_buffer_);
  }
  free(src_field_buffer_[0]);
  free(src_field_buffer_);
}

static void yac_get_raw_frac_ptr_ ( int const field_id,
                                    int const collection_size,
                                    double **src_field_buffer, // src_field_buffer
                                                               //   [collection_size*num_src_fields]
                                                               //   [src_field_buffer_size[src_field_idx]]
                                    double **src_frac_mask_buffer, // src_frac_mask_buffer
                                                                   //   [collection_size*num_src_fields]
                                                                   //   [src_field_buffer_size[src_field_idx]]
                                    int is_async,
                                    int *info,
                                    int *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, 1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** src_field_buffer_ =
    get_src_field_buffer_pointers_ptr(
      field_id, (size_t)collection_size, src_field_buffer);
  double *** src_frac_mask_buffer_ =
    src_frac_mask_buffer?
      get_src_field_buffer_pointers_ptr(
        field_id, (size_t)collection_size, src_frac_mask_buffer):NULL;

  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer_, src_frac_mask_buffer_,
    is_async, info, ierr);

  if (src_frac_mask_buffer) {
    free(src_frac_mask_buffer_[0]);
    free(src_frac_mask_buffer_);
  }
  free(src_field_buffer_[0]);
  free(src_field_buffer_);
}

void yac_cget_raw_ ( int const field_id,
                     int const collection_size,
                     double *src_field_buffer,  // src_field_buffer
                                                //   [collection_size *
                                                //    SUM(src_field_buffer_size[src_field_idx]]
                     int    *info,
                     int    *ierr ) {

  yac_get_raw_frac_(
    field_id, collection_size, src_field_buffer, NULL, 0, info, ierr);
}

void yac_cget_raw_frac_ ( int const field_id,
                          int const collection_size,
                          double *src_field_buffer,  // src_field_buffer
                                                     //   [collection_size *
                                                     //    SUM(src_field_buffer_size[src_field_idx]]
                         double *src_frac_mask_buffer, // src_frac_mask_buffer
                                                       //   [collection_size *
                                                       //    SUM(src_field_buffer_size[src_field_idx]]
                          int    *info,
                          int    *ierr ) {

  yac_get_raw_frac_(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    0, info, ierr);
}

void yac_cget_raw_ptr_ ( int const field_id,
                         int const collection_size,
                         double **src_field_buffer, // src_field_buffer
                                                    //   [collection_size*num_src_fields]
                                                    //   [src_field_buffer_size[src_field_idx]]
                         int    *info,
                         int    *ierr ) {

  yac_get_raw_frac_ptr_(
    field_id, collection_size, src_field_buffer, NULL, 0, info, ierr);
}

void yac_cget_raw_frac_ptr_ ( int const field_id,
                              int const collection_size,
                              double **src_field_buffer, // src_field_buffer
                                                         //   [collection_size*num_src_fields]
                                                         //   [src_field_buffer_size[src_field_idx]]
                              double **src_frac_mask_buffer, // src_frac_mask_buffer
                                                             //   [collection_size]
                                                             //   [num_src_fields]
                                                             //   [src_field_buffer_size[src_field_idx]]
                              int    *info,
                              int    *ierr ) {

  yac_get_raw_frac_ptr_(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    0, info, ierr);
}

void yac_cget_raw_async_ ( int const field_id,
                           int const collection_size,
                           double *src_field_buffer,  // src_field_buffer
                                                      //   [collection_size *
                                                      //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                           int    *info,
                           int    *ierr ) {

  yac_get_raw_frac_(
    field_id, collection_size, src_field_buffer, NULL, 1, info, ierr);
}

void yac_cget_raw_frac_async_ ( int const field_id,
                                int const collection_size,
                                double *src_field_buffer,  // src_field_buffer
                                                           //   [collection_size *
                                                           //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                                double *src_frac_mask_buffer, // src_frac_mask_buffer
                                                              //   [collection_size *
                                                              //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                                int    *info,
                                int    *ierr ) {

  yac_get_raw_frac_(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    1, info, ierr);
}

void yac_cget_raw_async_ptr_ ( int const field_id,
                           int const collection_size,
                           double **src_field_buffer,  // src_field_buffer
                                                       //   [collection_size*num_src_fields]
                                                       //   [src_field_buffer_size[src_field_idx]]
                           int    *info,
                           int    *ierr ) {

  yac_get_raw_frac_ptr_(
    field_id, collection_size, src_field_buffer, NULL, 1, info, ierr);
}

void yac_cget_raw_frac_async_ptr_ ( int const field_id,
                                    int const collection_size,
                                    double **src_field_buffer,  // src_field_buffer
                                                                //   [collection_size*num_src_fields]
                                                                //   [src_field_buffer_size[src_field_idx]]
                                    double **src_frac_mask_buffer, // src_frac_mask_buffer
                                                                   //   [collection_size*num_src_fields]
                                                                   //   [src_field_buffer_size[src_field_idx]]
                                    int    *info,
                                    int    *ierr ) {

  yac_get_raw_frac_ptr_(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    1, info, ierr);
}

void yac_cget_raw ( int const field_id,
                    int collection_size,
                    double ***src_field_buffer,  // src_field_buffer
                                                 //   [collection_size]
                                                 //   [num_src_fields]
                                                 //   [src_field_buffer_size[src_field_idx]]
                    int    *info,
                    int    *ierr ) {

  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer, NULL, 0, info, ierr);
}

void yac_cget_raw_async ( int const field_id,
                          int collection_size,
                          double ***src_field_buffer,  // src_field_buffer
                                                       //   [collection_size]
                                                       //   [num_src_fields]
                                                       //   [src_field_buffer_size[src_field_idx]]
                          int    *info,
                          int    *ierr ) {


  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer, NULL, 1, info, ierr);
}

void yac_cget_raw_frac ( int const field_id,
                         int collection_size,
                         double ***src_field_buffer,  // src_field_buffer
                                                      //   [collection_size]
                                                      //   [num_src_fields]
                                                      //   [src_field_buffer_size[src_field_idx]]
                         double ***src_frac_mask_buffer, // src_frac_mask_buffer
                                                         //   [collection_size]
                                                         //   [num_src_fields]
                                                         //   [src_field_buffer_size[src_field_idx]]
                         int    *info,
                         int    *ierr ) {

  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    0, info, ierr);
}

void yac_cget_raw_frac_async ( int const field_id,
                               int collection_size,
                               double ***src_field_buffer,  // src_field_buffer
                                                            //   [collection_size]
                                                            //   [num_src_fields]
                                                            //   [src_field_buffer_size[src_field_idx]]
                               double ***src_frac_mask_buffer, // src_frac_mask_buffer
                                                               //   [collection_size]
                                                               //   [num_src_fields]
                                                               //   [src_field_buffer_size[src_field_idx]]
                               int    *info,
                               int    *ierr ) {

  yac_get_raw_frac(
    field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
    1, info, ierr);
}

/* ---------------------------------------------------------------------- */

static double *** get_send_field_pointers(
  int field_id, size_t collection_size, double * send_field) {
  // send_field[collection_size][nPointSets][Points]

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  size_t num_interp_fields =
    yac_coupling_field_get_num_interp_fields(cpl_field);

  size_t * data_sizes = xmalloc(num_interp_fields * sizeof(*data_sizes));

  for (size_t i = 0; i < num_interp_fields; i++) {

    enum yac_location location =
      yac_coupling_field_get_interp_fields(cpl_field)[i].location;
    data_sizes[i] = yac_coupling_field_get_data_size(cpl_field, location);
  }

  double ***send_field_ =
    xmalloc(collection_size * sizeof(*send_field_));
  double **send_field__ =
    xmalloc(collection_size * num_interp_fields * sizeof(*send_field__));

  for (size_t i = 0; i < collection_size; ++i) {
    send_field_[i] = send_field__ + i * num_interp_fields;
    for (size_t j = 0; j < num_interp_fields; ++j) {
      send_field_[i][j] = send_field;
      send_field += data_sizes[j];
    }
  }
  free(data_sizes);
  return send_field_;
}

void yac_cput_ ( int const field_id,
                 int const collection_size,
                 double *send_field,   // send_field[collection_size *
                                       //            nPointSets *
                                       //            Points]
                 int    *info,
                 int    *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_ =
    get_send_field_pointers(field_id, collection_size, send_field);

  yac_cput ( field_id, collection_size, send_field_, info, ierr );

  free(send_field_[0]);
  free(send_field_);
}

void yac_cput_frac_ ( int const field_id,
                      int const collection_size,
                      double *send_field,   // send_field[collection_size *
                                            //            nPointSets *
                                            //            Points]
                      double *send_frac_mask,   // send_frac_mask[collection_size *
                                                //                nPointSets *
                                                //                Points]
                      int    *info,
                      int    *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_ =
    get_send_field_pointers(field_id, collection_size, send_field);
  double *** send_frac_mask_ =
    get_send_field_pointers(field_id, collection_size, send_frac_mask);

  yac_cput_frac(
    field_id, collection_size, send_field_, send_frac_mask_, info, ierr);

  free(send_field_[0]);
  free(send_field_);
  free(send_frac_mask_[0]);
  free(send_frac_mask_);
}

/* ---------------------------------------------------------------------- */

static void get_send_field_pointers_ptr_(
  int const field_id,
  int const collection_size,
  double **send_field, // send_field[collection_size*nPointSets][Points]
  double **send_frac_mask,
  double ****send_field_,
  double ****send_frac_mask_) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  size_t num_interp_fields =
    yac_coupling_field_get_num_interp_fields(cpl_field);

  size_t * data_sizes = xmalloc(num_interp_fields * sizeof(*data_sizes));

  for (size_t i = 0; i < num_interp_fields; i++) {

    enum yac_location location =
      yac_coupling_field_get_interp_fields(cpl_field)[i].location;
    data_sizes[i] = yac_coupling_field_get_data_size(cpl_field, location);
  }

  *send_field_ = xmalloc(collection_size * sizeof(**send_field_));
  for (int i = 0, k = 0; i < collection_size; ++i) {

    (*send_field_)[i] = xmalloc(num_interp_fields * sizeof(***send_field_));
    for (size_t j = 0; j < num_interp_fields; ++j, ++k)
      (*send_field_)[i][j] = send_field[k];
  }
  if (send_frac_mask != NULL) {
    *send_frac_mask_ = xmalloc(collection_size * sizeof(**send_frac_mask_));
    for (int i = 0, k = 0; i < collection_size; ++i) {

      (*send_frac_mask_)[i] =
        xmalloc(num_interp_fields * sizeof(***send_frac_mask_));
      for (size_t j = 0; j < num_interp_fields; ++j, ++k)
        (*send_frac_mask_)[i][j] = send_frac_mask[k];
    }
  }

  free(data_sizes);
}

void yac_cput_ptr_ ( int const field_id,
                     int const collection_size,
                     double ** send_field,   // send_field
                                             //   [collection_size * nPointSets]
                                             //   [Points]
                     int    *info,
                     int    *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  get_send_field_pointers_ptr_(
    field_id, collection_size, send_field, NULL, &send_field_, NULL);

  yac_cput ( field_id, collection_size, send_field_, info, ierr );

  for (int i = 0; i < collection_size; ++i) free(send_field_[i]);
  free(send_field_);
}

void yac_cput_frac_ptr_ ( int const field_id,
                          int const collection_size,
                          double ** send_field,   // send_field
                                                  //   [collection_size * nPointSets]
                                                  //   [Points]
                          double ** send_frac_mask, // send_frac_mask
                                                    //   [collection_size * nPointSets]
                                                    //   [Points]
                          int    *info,
                          int    *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  double *** send_frac_mask_;
  get_send_field_pointers_ptr_(
    field_id, collection_size, send_field, send_frac_mask,
    &send_field_, &send_frac_mask_);

  yac_cput_frac(
    field_id, collection_size, send_field_, send_frac_mask_, info, ierr);

  for (int i = 0; i < collection_size; ++i) {
    free(send_field_[i]);
    free(send_frac_mask_[i]);
  }
  free(send_field_);
  free(send_frac_mask_);
}

/* ---------------------------------------------------------------------- */

void yac_ctest(int field_id, int * flag) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  *flag = 1;
  if (yac_get_coupling_field_exchange_type(cpl_field) == SOURCE) {
    for (
      unsigned put_idx = 0;
      (put_idx < yac_get_coupling_field_num_puts(cpl_field)) && *flag;
      ++put_idx)
      *flag &=
        yac_interpolation_execute_put_test(
          yac_get_coupling_field_put_op_interpolation(cpl_field, put_idx));
  }

  if (*flag && yac_get_coupling_field_exchange_type(cpl_field) == TARGET)
    *flag =
      yac_interpolation_execute_get_test(
        yac_get_coupling_field_get_op_interpolation(cpl_field));
}

/* ---------------------------------------------------------------------- */

void yac_cwait(int field_id) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  if (yac_get_coupling_field_exchange_type(cpl_field) == SOURCE) {
    for (
      unsigned put_idx = 0;
      (put_idx < yac_get_coupling_field_num_puts(cpl_field)); ++put_idx) {
        if (yac_get_coupling_field_put_op_use_raw_exchange(cpl_field, put_idx))
          yac_interpolation_exchange_wait(
            yac_get_coupling_field_put_op_interpolation_exchange(
              cpl_field, put_idx), "yac_cwait");
        else
          yac_interpolation_execute_wait(
            yac_get_coupling_field_put_op_interpolation(cpl_field, put_idx));
    }
  }

  if (yac_get_coupling_field_exchange_type(cpl_field) == TARGET) {
    if (yac_get_coupling_field_get_op_use_raw_exchange(cpl_field))
      yac_interpolation_exchange_wait(
        yac_get_coupling_field_get_op_interpolation_exchange(cpl_field),
        "yac_cwait");
    else
      yac_interpolation_execute_wait(
        yac_get_coupling_field_get_op_interpolation(cpl_field));
  }
}

/* ---------------------------------------------------------------------- */

void * yac_get_field_put_mask_c2f(int field_id) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  return (void*)yac_get_coupling_field_put_mask(cpl_field);
}

void * yac_get_field_get_mask_c2f(int field_id) {

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  return (void*)yac_get_coupling_field_get_mask(cpl_field);
}

/* ---------------------------------------------------------------------- */

static void * yac_cput_pre_processing(
  struct coupling_field * cpl_field, unsigned put_idx,
  int const collection_size, double *** send_field,
  double **** send_field_acc_, double *** send_frac_mask,
  double **** send_frac_mask_acc_, int * with_frac_mask_,
  int * use_raw_exchange_, int *info, int *ierr) {

  *ierr = 0;
  void * interpolation =
    (yac_get_coupling_field_put_op_use_raw_exchange(cpl_field, put_idx))?
      (void*)yac_get_coupling_field_put_op_interpolation_exchange(
        cpl_field, put_idx):
      (void*)yac_get_coupling_field_put_op_interpolation(
        cpl_field, put_idx);

  int use_raw_exchange =
    yac_get_coupling_field_put_op_use_raw_exchange(cpl_field, put_idx);
  int with_frac_mask =
    use_raw_exchange?
      yac_interpolation_exchange_with_frac_mask(interpolation):
      yac_interpolation_with_frac_mask(interpolation);

  *with_frac_mask_ = with_frac_mask;
  *use_raw_exchange_ = use_raw_exchange;

  /* ------------------------------------------------------------------
     Check for restart and coupling events
     ------------------------------------------------------------------ */

  struct event * event =
    yac_get_coupling_field_put_op_event(cpl_field, put_idx);
  const enum yac_action_type action = yac_event_check(event);
  *info = (int)((action == RESTART)?PUT_FOR_RESTART:action);

  /* ------------------------------------------------------------------
     add one model time step (as provided in coupling configuration) to
     the current event date
     ------------------------------------------------------------------ */

  yac_event_update(event);

  /* ------------------------------------------------------------------
     return in case we are already beyond the end of the run
     ------------------------------------------------------------------ */

  if (action == OUT_OF_BOUND) {

    fputs("WARNING: YAC put action is beyond end of run date!\n", stderr);
    fputs("WARNING: YAC put action is beyond end of run date!\n", stdout);

    *send_field_acc_ = NULL;
    *send_frac_mask_acc_ = NULL;
    return NULL;
  }

  /* ------------------------------------------------------------------
     start actions
     ------------------------------------------------------------------ */

  if ( action == NONE ) return NULL;

  /* ------------------------------------------------------------------
     If it is time for restart, set appropriate flags and continue
     ------------------------------------------------------------------ */

  /* ------------------------------------------------------------------
     First deal with instant sends
     ------------------------------------------------------------------ */

  int ** put_mask = yac_get_coupling_field_put_mask(cpl_field);
  size_t num_interp_fields =
    yac_coupling_field_get_num_interp_fields(cpl_field);

  int time_operation = yac_get_event_time_operation(event);
  if ( time_operation == TIME_NONE ) {

    *info = MAX((int)COUPLING, *info);

    if (with_frac_mask) {

      // apply fractional mask to send field
      double *** send_field_acc =
        yac_get_coupling_field_put_op_send_field_acc(cpl_field, put_idx);
      *send_field_acc_ = send_field_acc;
      *send_frac_mask_acc_ = send_frac_mask;

      for (int h = 0; h < collection_size; h++) {
        for (size_t i = 0; i < num_interp_fields; i++) {
          size_t data_size =
            yac_coupling_field_get_data_size(
              cpl_field,
              yac_coupling_field_get_interp_fields(cpl_field)[i].location);
          if (put_mask) {
            for (size_t j = 0; j < data_size; ++j) {
              if (put_mask[i][j]) {
                double frac_mask = send_frac_mask[h][i][j];
                send_field_acc[h][i][j] =
                  (frac_mask != 0.0)?(send_field[h][i][j] * frac_mask):0.0;
              }
            }
          } else {
            for (size_t j = 0; j < data_size; ++j) {
              double frac_mask = send_frac_mask[h][i][j];
              send_field_acc[h][i][j] =
                (frac_mask != 0.0)?(send_field[h][i][j] * frac_mask):0.0;
            }
          }
        }
      }
    } else {
      *send_field_acc_ = send_field;
      *send_frac_mask_acc_ = send_frac_mask;
    }
    return interpolation;
  }

  /* ------------------------------------------------------------------
     Accumulation & Averaging
     ------------------------------------------------------------------ */

  YAC_ASSERT(
    (time_operation == TIME_ACCUMULATE) ||
    (time_operation == TIME_AVERAGE) ||
    (time_operation == TIME_MINIMUM) ||
    (time_operation == TIME_MAXIMUM),
    "ERROR(yac_cput_pre_processing): invalid time operation type")

  int time_accumulation_count =
    yac_get_coupling_field_put_op_time_accumulation_count(cpl_field, put_idx);

  time_accumulation_count++;

  // if this is the first accumulation step
  if (time_accumulation_count == 1) {

    double send_field_acc_init_value;
    switch (time_operation) {
      default:
      case(TIME_ACCUMULATE):
      case(TIME_AVERAGE):
        send_field_acc_init_value = 0.0;
        break;
      case(TIME_MINIMUM):
        send_field_acc_init_value = DBL_MAX;
        break;
      case(TIME_MAXIMUM):
        send_field_acc_init_value = -DBL_MAX;
        break;
    }

    /* initalise memory */

    yac_init_coupling_field_put_op_send_field_acc(
      cpl_field, put_idx, send_field_acc_init_value);
    if (with_frac_mask)
      yac_init_coupling_field_put_op_send_frac_mask_acc(
        cpl_field, put_idx, 0.0);
  }

  /* accumulate data */

  double *** send_field_acc =
    yac_get_coupling_field_put_op_send_field_acc(cpl_field, put_idx);
  *send_field_acc_ = send_field_acc;
  double *** send_frac_mask_acc;
  if (with_frac_mask) {
    send_frac_mask_acc =
      yac_get_coupling_field_put_op_send_frac_mask_acc(cpl_field, put_idx);
    *send_frac_mask_acc_ = send_frac_mask_acc;
  } else {
    send_frac_mask_acc = NULL;
    *send_frac_mask_acc_ = NULL;
  }

#define NO_CHECK (1)
#define PUT_CHECK (put_mask[i][j])
#define SUM +=
#define ASSIGN =
#define AGGREGATE_FRAC(CHECK, EXTRA_CHECK, ACCU_OP) \
  { \
    YAC_OMP_PARALLEL \
    { \
      YAC_OMP_FOR \
      for (size_t j = 0; j < data_size; ++j) { \
        double frac_mask = send_frac_mask[h][i][j]; \
        double send_field_value = send_field[h][i][j] * frac_mask; \
        if (CHECK && (EXTRA_CHECK)) { \
          if (frac_mask != 0.0) { \
            send_field_acc[h][i][j] ACCU_OP send_field_value; \
            send_frac_mask_acc[h][i][j] ACCU_OP frac_mask; \
          } \
        } \
      } \
    } \
  }
#define AGGREATE_NOFRAC(CHECK, EXTRA_CHECK, ACCU_OP) \
  { \
    YAC_OMP_PARALLEL \
    { \
      YAC_OMP_FOR \
      for (size_t j = 0; j < data_size; ++j) {\
        double send_field_value = send_field[h][i][j]; \
        if (CHECK && (EXTRA_CHECK)) \
          send_field_acc[h][i][j] ACCU_OP send_field_value; \
      } \
    } \
  }
#define AGGREGATE(EXTRA_CHECK, ACCU_OP) \
  { \
    for (int h = 0; h < collection_size; h++) { \
      for (size_t i = 0; i < num_interp_fields; i++) { \
        size_t data_size = \
          yac_coupling_field_get_data_size( \
            cpl_field, \
            yac_coupling_field_get_interp_fields(cpl_field)[i].location); \
        if (with_frac_mask) { \
          if (put_mask) AGGREGATE_FRAC(PUT_CHECK, EXTRA_CHECK, ACCU_OP) \
          else          AGGREGATE_FRAC(NO_CHECK,  EXTRA_CHECK, ACCU_OP) \
        } else { \
          if (put_mask) AGGREATE_NOFRAC(PUT_CHECK, EXTRA_CHECK, ACCU_OP) \
          else          AGGREATE_NOFRAC(NO_CHECK,  EXTRA_CHECK, ACCU_OP) \
        } \
      } \
    } \
    break; \
  }

  switch (time_operation) {
    default:
    case(TIME_ACCUMULATE):
    case(TIME_AVERAGE):
      AGGREGATE(NO_CHECK, SUM)
    case(TIME_MINIMUM):
      AGGREGATE(send_field_acc[h][i][j] > send_field_value, ASSIGN)
    case(TIME_MAXIMUM):
      AGGREGATE(send_field_acc[h][i][j] < send_field_value, ASSIGN)
  }

#undef AGGREGATE
#undef AGGREATE_NOFRAC
#undef AGGREGATE_FRAC
#undef ASSIGN
#undef SUM
#undef PUT_CHECK
#undef NO_CHECK

/* --------------------------------------------------------------------
   Check whether we have to perform the coupling in this call
   -------------------------------------------------------------------- */

  if (action == REDUCTION) {
    yac_set_coupling_field_put_op_time_accumulation_count(
      cpl_field, put_idx, time_accumulation_count);
    return NULL;
  }

/* --------------------------------------------------------------------
   Average data if required
   -------------------------------------------------------------------- */

  if (( time_operation == TIME_AVERAGE ) ||
      ( time_operation == TIME_ACCUMULATE )) {

    double weight = 1.0 / (double)time_accumulation_count;

#define NO_CHECK (1)
#define PUT_CHECK (put_mask[i][j])
#define WEIGHT_ACC_(ACC, CHECK, EXTRA_CHECK) \
  { \
    for (size_t j = 0; j < data_size; j++) \
      if (CHECK && (EXTRA_CHECK)) ACC[h][i][j] *= weight; \
  }
#define WEIGHT_ACC(ACC, EXTRA_CHECK) \
  { \
    if (put_mask) WEIGHT_ACC_(ACC, PUT_CHECK, EXTRA_CHECK) \
    else          WEIGHT_ACC_(ACC, NO_CHECK,  EXTRA_CHECK) \
  }

    for (int h = 0; h < collection_size; ++h) {
      for (size_t i = 0; i < num_interp_fields; i++) {
        size_t data_size =
          yac_coupling_field_get_data_size(
            cpl_field,
            yac_coupling_field_get_interp_fields(cpl_field)[i].location);
        if (with_frac_mask)
          WEIGHT_ACC(send_frac_mask_acc, NO_CHECK)
        if (time_operation == TIME_AVERAGE) {
          if (with_frac_mask)
            WEIGHT_ACC(send_field_acc, send_frac_mask_acc[h][i][j] != 0.0)
          else
            WEIGHT_ACC(send_field_acc, NO_CHECK)
        }
      }
    }
  }

#undef NO_CHECK
#undef PUT_CHECK
#undef WEIGHT_ACC_
#undef WEIGHT_ACC

  // reset time_accumulation_count
  yac_set_coupling_field_put_op_time_accumulation_count(
    cpl_field, put_idx, 0);

/* --------------------------------------------------------------------
   return interpolation
   -------------------------------------------------------------------- */

  *info = MAX((int)COUPLING, *info);
  return interpolation;
}

void yac_cput_frac ( int const field_id,
                     int const collection_size,
                     double *** const send_field,     // send_field[collection_size]
                                                      //           [nPointSets][Points]
                     double *** const send_frac_mask, // send_frac_mask[collection_size]
                                                      //               [nPointSets][Points]
                     int    *info,
                     int    *ierr ) {

  yac_ccheck_field_dimensions(field_id, collection_size, -1, NULL);

  *info = NONE;
  *ierr = 0;

  struct coupling_field * cpl_field =
    yac_unique_id_to_pointer(field_id, "field_id");

  enum yac_field_exchange_type exchange_type =
    yac_get_coupling_field_exchange_type(cpl_field);

  YAC_ASSERT_F(
    exchange_type != TARGET,
    "ERROR(yac_cput_frac): put was called for field \"%s\" which is "
    "configured as target", yac_get_coupling_field_name(cpl_field));

  if (exchange_type != SOURCE) return;

  YAC_ASSERT_F(
    (size_t)collection_size ==
    yac_get_coupling_field_collection_size(cpl_field),
    "ERROR(yac_cput_frac): collection size of field \"%s\" does not match with "
    "coupling configuration.", yac_get_coupling_field_name(cpl_field));

  for (unsigned put_idx = 0;
       put_idx < yac_get_coupling_field_num_puts(cpl_field); ++put_idx) {

    int curr_action;
    int curr_ierr;
    double *** send_field_acc;
    double *** send_frac_mask_acc;

    int with_frac_mask;
    int use_raw_exchange;
    void * interpolation =
      yac_cput_pre_processing(
        cpl_field, put_idx, collection_size,
        send_field, &send_field_acc,
        send_frac_mask, &send_frac_mask_acc,
        &with_frac_mask, &use_raw_exchange,
        &curr_action, &curr_ierr);

    *info = MAX(*info, curr_action);
    *ierr = MAX(*ierr, curr_ierr);

    /* ------------------------------------------------------------------
       return in case we are already beyond the end of the run
       ------------------------------------------------------------------ */
    if (curr_action == OUT_OF_BOUND) {
      *info = OUT_OF_BOUND;
      return;
    }

    /* ------------------------------------------------------------------
       in case there is nothing to be done for the current put
       ------------------------------------------------------------------ */
    if ((curr_action == NONE) || (curr_action == REDUCTION)) continue;

    /* ------------------------------------------------------------------
       in case we are supposed to couple
       ------------------------------------------------------------------ */
    if ((*ierr == 0) && (interpolation != NULL)) {

      YAC_ASSERT_F(
        (with_frac_mask && (send_frac_mask != NULL)) ||
        !with_frac_mask,
        "ERROR(yac_cput_frac): interpolation for field \"%s\" was built for "
        "dynamic fractional masking, but no mask was provided",
        yac_get_coupling_field_name(cpl_field));
      YAC_ASSERT_F(
        (!with_frac_mask && (send_frac_mask == NULL)) ||
        with_frac_mask,
        "ERROR(yac_cput_frac): interpolation for field \"%s\" was not built "
        "for dynamic fractional masking, but a mask was provided",
        yac_get_coupling_field_name(cpl_field));

      double *** send_field_ptr =
        (send_field_acc == NULL)?send_field:send_field_acc;
      double *** send_frac_mask_ptr =
        (send_frac_mask_acc == NULL)?send_frac_mask:send_frac_mask_acc;

      if (use_raw_exchange) {

        size_t num_src_fields =
          yac_coupling_field_get_num_interp_fields(cpl_field);
        double const ** send_field_ptr_ =
          xmalloc(
            (size_t)(1 + with_frac_mask) * (size_t)collection_size *
            num_src_fields * sizeof(*send_field_ptr_));

        size_t k = 0;
        for (int i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < num_src_fields; ++j, ++k)
            send_field_ptr_[k] = send_field_ptr[i][j];
        if (with_frac_mask)
          for (int i = 0; i < collection_size; ++i)
            for (size_t j = 0; j < num_src_fields; ++j, ++k)
              send_field_ptr_[k] = send_frac_mask_ptr[i][j];
        yac_interpolation_exchange_execute_put(
          interpolation, send_field_ptr_, "yac_cput_frac");

        free(send_field_ptr_);

      } else {
        if (with_frac_mask)
          yac_interpolation_execute_put_frac(
            interpolation, send_field_ptr, send_frac_mask_ptr);
        else
          yac_interpolation_execute_put(interpolation, send_field_ptr);
      }
    }
  }
}

void yac_cput ( int const field_id,
                int const collection_size,
                double *** const send_field,   // send_field[collection_size]
                                               //           [nPointSets][Points]
                int    *info,
                int    *ierr ) {
  int h_pak_trace = trace_coupling_start(field_id, YAC_PAK_EVENT_TYPE_PUT, -1, 1);
  yac_cput_frac(
    field_id, collection_size, send_field, NULL, info, ierr);
  trace_coupling_stop(field_id, h_pak_trace);
}

/* ---------------------------------------------------------------------- */


void yac_cexchange_ ( int const send_field_id,
                      int const recv_field_id,
                      int const collection_size,
                      double *send_field, // send_field[collection_size *
                                          //            nPointSets *
                                          //            Points]
                      double *recv_field, // recv_field[collection_size * Points]
                      int    *send_info,
                      int    *recv_info,
                      int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_ =
    get_send_field_pointers(send_field_id, collection_size, send_field);
  double ** recv_field_ =
    get_recv_field_pointers(recv_field_id, collection_size, recv_field);

  yac_cexchange(
    send_field_id, recv_field_id, collection_size, send_field_, recv_field_,
    send_info, recv_info, ierr);

  free(recv_field_);
  free(send_field_[0]);
  free(send_field_);
}

/* ---------------------------------------------------------------------- */


void yac_cexchange_raw_frac_ ( int const send_field_id,
                               int const recv_field_id,
                               int const collection_size,
                               double *send_field, // send_field[collection_size *
                                                   //            nPointSets *
                                                   //            Points]
                               double *send_frac_mask, // send_frac_mask[collection_size *
                                                       //                nPointSets *
                                                       //                Points]
                               double *src_field_buffer, // src_field_buffer
                                                         //   [collection_size *
                                                         //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                               double *src_frac_mask_buffer, // src_frac_mask_buffer
                                                             //   [collection_size *
                                                             //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                               int    *send_info,
                               int    *recv_info,
                               int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_ =
    get_send_field_pointers(send_field_id, collection_size, send_field);
  double  *** send_frac_mask_ =
    send_frac_mask?
      get_send_field_pointers(
        send_field_id, collection_size, send_frac_mask):NULL;
  double *** src_field_buffer_ =
    get_src_field_buffer_pointers(
      recv_field_id, collection_size, src_field_buffer);
  double *** src_frac_mask_buffer_ =
    src_frac_mask_buffer?
      get_src_field_buffer_pointers(
        recv_field_id, collection_size, src_frac_mask_buffer):NULL;

  yac_cexchange_raw_frac(
    send_field_id, recv_field_id, collection_size,
    send_field_, send_frac_mask_,
    src_field_buffer_, src_frac_mask_buffer_,
    send_info, recv_info, ierr);

  if (src_frac_mask_buffer) {
    free(src_frac_mask_buffer_[0]);
    free(src_frac_mask_buffer_);
  }
  free(src_field_buffer_[0]);
  free(src_field_buffer_);
  if (send_frac_mask_) {
    free(send_frac_mask_[0]);
    free(send_frac_mask_);
  }
  free(send_field_[0]);
  free(send_field_);
}


void yac_cexchange_raw_ ( int const send_field_id,
                          int const recv_field_id,
                          int const collection_size,
                          double *send_field, // send_field[collection_size *
                                              //            nPointSets *
                                              //            Points]
                          double *src_field_buffer,  // src_field_buffer
                                                     //   [collection_size *
                                                     //    SUM(src_field_buffer_sizes[0:num_src_fields-1])]
                          int    *send_info,
                          int    *recv_info,
                          int    *ierr ) {

  yac_cexchange_raw_frac_(
    send_field_id, recv_field_id, collection_size,
    send_field, NULL, src_field_buffer, NULL, send_info, recv_info, ierr);
}

/* ---------------------------------------------------------------------- */


void yac_cexchange_frac_ ( int const send_field_id,
                           int const recv_field_id,
                           int const collection_size,
                           double *send_field, // send_field[collection_size *
                                               //            nPointSets *
                                               //            Points]
                           double *send_frac_mask, // send_frac_mask[collection_size *
                                                   //                nPointSets *
                                                   //                Points]
                           double *recv_field, // recv_field[collection_size * Points]
                           int    *send_info,
                           int    *recv_info,
                           int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_ =
    get_send_field_pointers(send_field_id, collection_size, send_field);
  double *** send_frac_mask_ =
    get_send_field_pointers(send_field_id, collection_size, send_frac_mask);
  double ** recv_field_ =
    get_recv_field_pointers(recv_field_id, collection_size, recv_field);

  yac_cexchange_frac(
    send_field_id, recv_field_id, collection_size, send_field_, send_frac_mask_,
    recv_field_, send_info, recv_info, ierr);

  free(recv_field_);
  free(send_field_[0]);
  free(send_field_);
  free(send_frac_mask_[0]);
  free(send_frac_mask_);
}

/* ---------------------------------------------------------------------- */


void yac_cexchange_ptr_ ( int const send_field_id,
                          int const recv_field_id,
                          int const collection_size,
                          double ** send_field, // send_field[collection_size *
                                                //            nPointSets][Points]
                          double ** recv_field, // recv_field[collection_size][Points]
                          int    *send_info,
                          int    *recv_info,
                          int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);


  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  get_send_field_pointers_ptr_(
    send_field_id, collection_size, send_field, NULL, &send_field_, NULL);

  yac_cexchange(
    send_field_id, recv_field_id, collection_size, send_field_, recv_field,
    send_info, recv_info, ierr);

  free(send_field_[0]);
  free(send_field_);
}


void yac_cexchange_raw_ptr_ ( int const send_field_id,
                              int const recv_field_id,
                              int const collection_size,
                              double ** send_field, // send_field[collection_size *
                                                    //            nPointSets][Points]
                              double **src_field_buffer, // src_field_buffer
                                                         //   [collection_size*num_src_fields]
                                                         //   [src_field_buffer_size[src_field_idx]]
                              int    *send_info,
                              int    *recv_info,
                              int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);


  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  get_send_field_pointers_ptr_(
    send_field_id, collection_size, send_field, NULL, &send_field_, NULL);
  double *** src_field_buffer_ =
    get_src_field_buffer_pointers_ptr(
      recv_field_id, (size_t)collection_size, src_field_buffer);

  yac_cexchange_raw(
    send_field_id, recv_field_id, collection_size, send_field_,
    src_field_buffer_, send_info, recv_info, ierr);

  free(src_field_buffer_[0]);
  free(src_field_buffer_);
  free(send_field_[0]);
  free(send_field_);
}

/* ---------------------------------------------------------------------- */


void yac_cexchange_frac_ptr_ ( int const send_field_id,
                               int const recv_field_id,
                               int const collection_size,
                               double ** send_field, // send_field[collection_size *
                                                     //            nPointSets][Points]
                               double ** send_frac_mask, // send_frac_mask[collection_size *
                                                         //                nPointSets][Points]
                               double ** recv_field, // recv_field[collection_size][Points]
                               int    *send_info,
                               int    *recv_info,
                               int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  double *** send_frac_mask_;
  get_send_field_pointers_ptr_(
    send_field_id, collection_size, send_field, send_frac_mask,
    &send_field_, &send_frac_mask_);

  yac_cexchange_frac(
    send_field_id, recv_field_id, collection_size, send_field_, send_frac_mask_,
    recv_field, send_info, recv_info, ierr);

  free(send_field_[0]);
  free(send_field_);
  free(send_frac_mask_[0]);
  free(send_frac_mask_);
}


void yac_cexchange_raw_frac_ptr_ ( int const send_field_id,
                                   int const recv_field_id,
                                   int const collection_size,
                                   double ** send_field, // send_field[collection_size *
                                                         //            nPointSets][Points]
                                   double ** send_frac_mask, // send_frac_mask[collection_size *
                                                             //                nPointSets][Points]
                                   double ** src_field_buffer, // src_field_buffer
                                                               //   [collection_size*num_src_fields]
                                                               //   [src_field_buffer_size[src_field_idx]]
                                   double ** src_frac_mask_buffer, // src_frac_mask_buffer
                                                                   //   [collection_size*num_src_fields]
                                                                   //   [src_field_buffer_size[src_field_idx]]
                                   int    *send_info,
                                   int    *recv_info,
                                   int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  /* Needed to transfer from Fortran data structure to C */
  double *** send_field_;
  double *** send_frac_mask_;
  get_send_field_pointers_ptr_(
    send_field_id, collection_size, send_field, send_frac_mask,
    &send_field_, &send_frac_mask_);
  double *** src_field_buffer_ =
    get_src_field_buffer_pointers_ptr(
      recv_field_id, (size_t)collection_size, src_field_buffer);
  double *** src_frac_mask_buffer_ =
    src_frac_mask_buffer?
      get_src_field_buffer_pointers_ptr(
        recv_field_id, (size_t)collection_size, src_frac_mask_buffer):NULL;

  yac_cexchange_raw_frac(
    send_field_id, recv_field_id, collection_size, send_field_, send_frac_mask_,
    src_field_buffer_, src_frac_mask_buffer_, send_info, recv_info, ierr);

  free(src_frac_mask_buffer_[0]);
  free(src_frac_mask_buffer_);
  free(src_field_buffer_[0]);
  free(src_field_buffer_);
  free(send_field_[0]);
  free(send_field_);
  free(send_frac_mask_[0]);
  free(send_frac_mask_);
}

/* ---------------------------------------------------------------------- */

void yac_cexchange_frac ( int const send_field_id,
                          int const recv_field_id,
                          int const collection_size,
                          double *** const send_field, // send_field[collection_size]
                                                       //           [nPointSets][Points]
                          double *** const send_frac_mask, // send_frac_mask[collection_size]
                                                           //               [nPointSets][Points]
                          double ** recv_field, // recv_field[collection_size][Points]
                          int    *send_info,
                          int    *recv_info,
                          int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, 1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, -1, NULL);

  *send_info = NONE;
  *ierr = -1;

  struct coupling_field * send_cpl_field =
    yac_unique_id_to_pointer(send_field_id, "send_field_id");

  if (yac_get_coupling_field_exchange_type(send_cpl_field) != SOURCE) {
    yac_cget(recv_field_id, collection_size, recv_field, recv_info, ierr);
    return;
  }

  YAC_ASSERT(
    (size_t)collection_size ==
    yac_get_coupling_field_collection_size(send_cpl_field),
    "ERROR(yac_cexchange_frac): "
    "collection size does not match with coupling configuration.")

  YAC_ASSERT(
    yac_get_coupling_field_num_puts(send_cpl_field) == 1,
    "ERROR(yac_cexchange_frac): more than one put per field is not supported "
    "for yac_cexchange_frac.")

  int send_action;
  int send_ierr;
  double *** send_field_acc;
  double *** send_frac_mask_acc;
  int send_with_frac_mask;
  int use_raw_exchange;
  struct yac_interpolation * put_interpolation =
    yac_cput_pre_processing(
      send_cpl_field, 0, collection_size, send_field,
      &send_field_acc, send_frac_mask, &send_frac_mask_acc,
      &send_with_frac_mask, &use_raw_exchange,
      &send_action, &send_ierr);

  YAC_ASSERT_F(
    send_with_frac_mask == (send_frac_mask != NULL),
    "ERROR(yac_cexchange_frac): source field \"%s\" was configured %s "
    "support for fractional masking, but %s fractional mask "
    "was provided to this call",
    yac_get_coupling_field_name(send_cpl_field),
    (send_with_frac_mask?"with":"without"), (send_with_frac_mask?"no":"a"))

  *send_info = MAX(*send_info, send_action);
  *ierr = MAX(*ierr, send_ierr);

  /* ------------------------------------------------------------------
     return in case we are already beyond the end of the run for the puts
     or there is nothing to be done for the current put
     ------------------------------------------------------------------ */
  if ((send_action == OUT_OF_BOUND) ||
      (send_action == NONE) ||
      (send_action == REDUCTION)) {
    yac_cget(recv_field_id, collection_size, recv_field, recv_info, ierr);
    return;
  }

  /* ------------------------------------------------------------------
     check the get
     ------------------------------------------------------------------ */

  struct yac_interpolation * get_interpolation =
    yac_cget_pre_processing(recv_field_id, collection_size, recv_info, ierr);

  /* ------------------------------------------------------------------
     do the required exchanges
     ------------------------------------------------------------------ */

  if (*ierr == 0) {

    double *** send_field_ptr =
      (send_field_acc == NULL)?send_field:send_field_acc;
    double *** send_frac_mask_ptr =
      (send_frac_mask_acc == NULL)?send_frac_mask:send_frac_mask_acc;

    // if the get is active
    if (get_interpolation != NULL) {

      YAC_ASSERT(
        get_interpolation == put_interpolation,
        "ERROR(yac_cexchange): send_field_id and recv_field_id do not match")

      if (send_with_frac_mask)
        yac_interpolation_execute_frac(
          put_interpolation, send_field_ptr, send_frac_mask_ptr, recv_field);
      else
        yac_interpolation_execute(
          put_interpolation, send_field_ptr, recv_field);

    } else {

      // just execute the put
      if (send_with_frac_mask)
        yac_interpolation_execute_put_frac(
          put_interpolation, send_field_ptr, send_frac_mask_ptr);
      else
        yac_interpolation_execute_put(put_interpolation, send_field_ptr);
    }
  }
}

void yac_cexchange_raw_frac ( int const send_field_id,
                              int const recv_field_id,
                              int const collection_size,
                              double *** const send_field, // send_field[collection_size]
                                                           //           [nPointSets][Points]
                              double *** const send_frac_mask, // send_frac_mask[collection_size]
                                                               //               [nPointSets][Points]
                              double ***src_field_buffer,  // source field buffer
                                                            //   [collection_size]
                                                            //   [num_src_fields]
                                                            //   [src_field_buffer_size[src_field_idx]]
                              double ***src_frac_mask_buffer,  // source fractional mask buffer
                                                               //   [collection_size]
                                                               //   [num_src_fields]
                                                               //   [src_field_buffer_size[src_field_idx]]
                              int    *send_info,
                              int    *recv_info,
                              int    *ierr ) {

  yac_ccheck_field_dimensions(send_field_id, collection_size, -1, NULL);
  yac_ccheck_field_dimensions(recv_field_id, collection_size, 1, NULL);

  *send_info = NONE;
  *ierr = -1;

  struct coupling_field * send_cpl_field =
    yac_unique_id_to_pointer(send_field_id, "send_field_id");
  struct coupling_field * recv_cpl_field =
    yac_unique_id_to_pointer(recv_field_id, "recv_field_id");

  if (yac_get_coupling_field_exchange_type(recv_cpl_field) != TARGET) {
    yac_cput_frac(
      send_field_id, collection_size, send_field, send_frac_mask,
      send_info, ierr);
    *recv_info = NONE;
    return;
  }

  int recv_with_frac_mask =
    yac_get_coupling_field_get_op_with_frac_mask(recv_cpl_field);

  if (yac_get_coupling_field_exchange_type(send_cpl_field) != SOURCE) {
    if (recv_with_frac_mask)
      yac_cget_raw_frac(
        recv_field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
        recv_info, ierr);
    else
      yac_cget_raw(
        recv_field_id, collection_size, src_field_buffer, recv_info, ierr);
    *send_info = NONE;
    return;
  }

  YAC_ASSERT_F(
    recv_with_frac_mask == (src_frac_mask_buffer != NULL),
    "ERROR(yac_cexchange_raw_frac): target field \"%s\" was configured %s "
    "support for fractional masking, but %s source fractional mask buffer "
    "was provided to this call",
    yac_get_coupling_field_name(recv_cpl_field),
    (recv_with_frac_mask?"with":"without"), (recv_with_frac_mask?"no":"a"))

  YAC_ASSERT(
    (size_t)collection_size ==
    yac_get_coupling_field_collection_size(send_cpl_field),
    "ERROR(yac_cexchange_raw_frac): "
    "collection size does not match with coupling configuration.")

  YAC_ASSERT(
    yac_get_coupling_field_num_puts(send_cpl_field) == 1,
    "ERROR(yac_cexchange_raw_frac): "
    "more than one put per field is not supported for yac_cexchange_frac.")

  YAC_ASSERT_F(
    yac_get_coupling_field_put_op_use_raw_exchange(send_cpl_field, 0),
    "ERROR(yac_cexchange_raw_frac): "
    "source field \"%s\" is not configured for raw data exchange",
    yac_get_coupling_field_name(send_cpl_field))

  int send_action;
  int send_ierr;
  double *** send_field_acc;
  double *** send_frac_mask_acc;
  int send_with_frac_mask;
  int use_raw_exchange;
  struct yac_interpolation_exchange * put_interpolation_exchange =
    yac_cput_pre_processing(
      send_cpl_field, 0, collection_size, send_field,
      &send_field_acc, send_frac_mask, &send_frac_mask_acc,
      &send_with_frac_mask, &use_raw_exchange,
      &send_action, &send_ierr);

  YAC_ASSERT_F(
    (put_interpolation_exchange == NULL) ||
    (send_with_frac_mask == recv_with_frac_mask),
    "ERROR(yac_cexchange_raw_frac): fractional mask configuration for "
    "source field \"%s\" and target field \"%s\" does not match",
    yac_get_coupling_field_name(send_cpl_field),
    yac_get_coupling_field_name(recv_cpl_field));

  YAC_ASSERT_F(
    send_with_frac_mask == (send_frac_mask != NULL),
    "ERROR(yac_cexchange_raw_frac): source field \"%s\" was configured %s "
    "support for fractional masking, but %s fractional mask "
    "was provided to this call",
    yac_get_coupling_field_name(send_cpl_field),
    (send_with_frac_mask?"with":"without"), (send_with_frac_mask?"no":"a"))

  *send_info = MAX(*send_info, send_action);
  *ierr = MAX(*ierr, send_ierr);

  /* ------------------------------------------------------------------
     return in case we are already beyond the end of the run for the puts
     or there is nothing to be done for the current put
     ------------------------------------------------------------------ */
  if ((send_action == OUT_OF_BOUND) ||
      (send_action == NONE) ||
      (send_action == REDUCTION)) {
    if (recv_with_frac_mask)
      yac_cget_raw_frac(
        recv_field_id, collection_size, src_field_buffer, src_frac_mask_buffer,
        recv_info, ierr);
    else
      yac_cget_raw(
        recv_field_id, collection_size, src_field_buffer, recv_info, ierr);
    return;
  }

  /* ------------------------------------------------------------------
     check the get
     ------------------------------------------------------------------ */

  struct yac_interpolation_exchange * get_interpolation_exchange =
    yac_cget_pre_processing(recv_field_id, collection_size, recv_info, ierr);

  /* ------------------------------------------------------------------
     do the required exchanges
     ------------------------------------------------------------------ */

  if (*ierr == 0) {

    size_t num_src_fields;
    yac_coupling_field_get_src_field_buffer_sizes(
      recv_cpl_field, &num_src_fields, NULL);

    double const ** send_field_ptr_ =
      xmalloc(
        (size_t)(1 + send_with_frac_mask) * (size_t)collection_size *
        num_src_fields * sizeof(*send_field_ptr_));
    {
      size_t k = 0;
      for (int i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j, ++k)
          send_field_ptr_[k] = send_field_acc[i][j];
      if (send_with_frac_mask)
        for (int i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < num_src_fields; ++j, ++k)
            send_field_ptr_[k] = send_frac_mask_acc[i][j];
    }

    YAC_ASSERT(
      get_interpolation_exchange == put_interpolation_exchange,
      "ERROR(yac_cexchange_raw_frac): "
      "send_field_id and recv_field_id do not match")

    YAC_ASSERT_F(
      recv_with_frac_mask == (src_frac_mask_buffer != NULL),
      "ERROR(yac_cexchange_raw_frac): target field \"%s\" was configured %s "
      "support for fractional masking, but %s fractional mask buffer"
      "was provided to this call",
      yac_get_coupling_field_name(recv_cpl_field),
      (recv_with_frac_mask?"with":"without"), (recv_with_frac_mask?"no":"a"))

    double ** src_field_buffer_ =
      xmalloc(
        (size_t)(1 + send_with_frac_mask) * (size_t)collection_size *
        num_src_fields * sizeof(*src_field_buffer_));
    {
      size_t k = 0;
      for (int i = 0; i < collection_size; ++i)
        for (size_t j = 0; j < num_src_fields; ++j, ++k)
          src_field_buffer_[k] = src_field_buffer[i][j];
      if (recv_with_frac_mask)
        for (int i = 0; i < collection_size; ++i)
          for (size_t j = 0; j < num_src_fields; ++j, ++k)
            src_field_buffer_[k] = src_frac_mask_buffer[i][j];
    }

    yac_interpolation_exchange_execute(
      put_interpolation_exchange, send_field_ptr_, src_field_buffer_,
      "yac_cexchange_raw_frac");

    free(src_field_buffer_);
    free(send_field_ptr_);
  }
}

void yac_cexchange ( int const send_field_id,
                     int const recv_field_id,
                     int const collection_size,
                     double *** const send_field, // send_field[collection_size]
                                                  //           [nPointSets][Points]
                     double ** recv_field, // recv_field[collection_size][Points]
                     int    *send_info,
                     int    *recv_info,
                     int    *ierr ) {

  yac_cexchange_frac(
    send_field_id, recv_field_id, collection_size,
    send_field, NULL, recv_field, send_info, recv_info, ierr);
}

void yac_cexchange_raw ( int const send_field_id,
                         int const recv_field_id,
                         int const collection_size,
                         double *** const send_field, // send_field[collection_size]
                                                      //           [nPointSets][Points]
                         double ***src_field_buffer,  // src_field_buffer
                                                      //   [collection_size]
                                                      //   [num_src_fields]
                                                      //   [src_field_buffer_size[src_field_idx]]
                         int    *send_info,
                         int    *recv_info,
                         int    *ierr ) {

  yac_cexchange_raw_frac(
    send_field_id, recv_field_id, collection_size,
    send_field, NULL, src_field_buffer, NULL, send_info, recv_info, ierr);
}

/* ---------------------------------------------------------------------- */

void yac_csync_def_instance ( int yac_instance_id ){
  int const h_pak_trace =
    trace_setup_start(yac_instance_id, "yac_sync_def", YAC_PAK_EVENT_TYPE_SYNC_DEF);
  yac_instance_sync_def(
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"));
  trace_setup_stop(yac_instance_id, h_pak_trace);
}

void yac_csync_def ( void ){
  check_default_instance_id("yac_csync");
  yac_csync_def_instance(default_instance_id);
}

void yac_csync_def_comps_instance (
  int yac_instance_id, char const ** comp_names, int num_comp_names ){
  yac_instance_sync_def_comps(
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id"),
    comp_names, (size_t)num_comp_names);
}

void yac_csync_def_comps (
  char const ** comp_names, int num_comp_names ){
  check_default_instance_id("yac_csync_def_comps");
  yac_csync_def_comps_instance(
    default_instance_id, comp_names, (size_t)num_comp_names);
}


/* ---------------------------------------------------------------------- */

/**
 * Checks that there are no preliminary entries for the given instance, and
 * raises an error if there are any. This is used to check that all forward
 * declarations have been resolved before finalizing the instance definition.
 */
static void check_preliminary_entries(
  struct yac_instance * instance, char const * caller) {

  for (size_t i = 0; i < num_global_components; ++i)
    YAC_ASSERT_F(
      (global_components[i]->instance != instance) ||
      !global_components[i]->is_preliminary,
      "ERROR(%s): unresolved preliminary component \"%s\"",
      caller, global_components[i]->name)

  // Actually only grids, points, and masks used in a field definition in the
  // current instance need to be checked. However, currently there is no easy
  // way to track which grids, points, and masks are used in the field
  // definitions of the instance, so we check all of them.

  for (size_t i = 0; i < num_global_grids; ++i)
    YAC_ASSERT_F(
      !global_grids[i]->is_preliminary,
      "ERROR(%s): unresolved preliminary grid \"%s\"",
      caller, global_grids[i]->name)

  for (size_t i = 0; i < num_global_points; ++i)
    YAC_ASSERT_F(
      !global_points[i]->is_preliminary,
      "ERROR(%s): unresolved preliminary points \"%s\"",
      caller,
      (global_points[i]->name != NULL)?global_points[i]->name:"<unnamed>")

  for (size_t i = 0; i < num_global_masks; ++i)
    YAC_ASSERT_F(
      !global_masks[i]->is_preliminary,
      "ERROR(%s): unresolved preliminary mask \"%s\"",
      caller,
      (global_masks[i]->name != NULL)?global_masks[i]->name:"<unnamed>")
}

/* ---------------------------------------------------------------------- */

void yac_cenddef_instance(int yac_instance_id) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  // ensure that there are no unresolved preliminary entries
  check_preliminary_entries(instance, "yac_cenddef_instance");

  size_t num_basic_grids = 0;
  struct yac_basic_grid ** basic_grids =
    xmalloc(num_global_grids * sizeof(*basic_grids));
  for (size_t i = 0; i < num_global_grids; ++i) {
    if (global_grids[i]->grid != NULL) {
      basic_grids[num_basic_grids++] = global_grids[i]->grid;
    }
  }


  int const h_pak_trace =
    trace_setup_start(yac_instance_id, "yac_enddef", YAC_PAK_EVENT_TYPE_ENDDEF);
  yac_instance_setup(instance, basic_grids, num_basic_grids);
  trace_setup_stop(yac_instance_id, h_pak_trace);

  free(basic_grids);
}

void yac_cenddef (void) {

  check_default_instance_id("yac_cenddef");
  yac_cenddef_instance(default_instance_id);
}

void yac_cenddef_and_emit_config_instance(
  int yac_instance_id, int emit_flags, char ** config) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  // ensure that there are no unresolved preliminary entries
  check_preliminary_entries(instance, "yac_cenddef_and_emit_config_instance");

  size_t num_basic_grids = 0;
  struct yac_basic_grid ** basic_grids =
    xmalloc(num_global_grids * sizeof(*basic_grids));
  for (size_t i = 0; i < num_global_grids; ++i) {
    if (global_grids[i]->grid != NULL) {
      basic_grids[num_basic_grids++] = global_grids[i]->grid;
    }
  }
  *config =
    yac_instance_setup_and_emit_config(
      instance, basic_grids, num_basic_grids, emit_flags);

  free(basic_grids);
}

void yac_cenddef_and_emit_config ( int emit_flags, char ** config ) {

  check_default_instance_id("yac_cenddef");
  yac_cenddef_and_emit_config_instance(
    default_instance_id, emit_flags, config);
}

/* ----------------------------------------------------------------------
                   query functions
   ----------------------------------------------------------------------*/

int yac_cget_comp_id_instance(int yac_instance_id, const char* comp_name) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  check_name_string(comp_name, "comp_name", "yac_cget_comp_id_instance");

  int comp_id;
  user_input_data_get_or_create_comp(
    instance, comp_name, "yac_cget_comp_id_instance", &comp_id);
  return comp_id;
}

int yac_cget_comp_id(const char* comp_name) {

  check_default_instance_id("yac_cget_comp_id");
  return yac_cget_comp_id_instance(default_instance_id, comp_name);
}

int yac_cget_grid_id(const char* grid_name) {

  check_name_string(grid_name, "grid_name", "yac_cget_grid_id");

  int grid_id;
  user_input_data_get_or_create_grid(
    grid_name, "yac_cget_grid_id", &grid_id);

  return grid_id;
}

int yac_cget_points_id(int grid_id, int location, const char* point_name) {

  check_name_string(point_name, "point_name", "yac_cget_points_id");

  enum yac_location loc = yac_get_location(location);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cget_points_id", 1);

  int points_id;
  user_input_data_get_or_create_points(
    grid_info, loc, point_name, "yac_cget_points_id", &points_id);
  return points_id;
}

int yac_cget_mask_id(int grid_id, int location, const char* mask_name) {

  check_name_string(mask_name, "mask_name", "yac_cget_mask_id");

  enum yac_location loc = yac_get_location(location);
  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cget_mask_id", 1);

  int mask_id;
  user_input_data_get_or_create_masks(
    grid_info, loc, mask_name, "yac_cget_mask_id", &mask_id);
  return mask_id;
}

int yac_cget_field_is_defined_instance(int yac_instance_id, const char* comp_name,
  const char* grid_name, const char* field_name){
  struct yac_instance* instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct coupling_field* cpl_field =
    yac_instance_get_field(instance, comp_name, grid_name, field_name);
  return cpl_field != NULL;
}

int yac_cget_field_is_defined(
  const char* comp_name, const char* grid_name, const char* field_name){
  check_default_instance_id("yac_cget_field_is_defined");
  return
    yac_cget_field_is_defined_instance(
      default_instance_id, comp_name, grid_name, field_name);
}

int yac_cget_field_id_instance(int yac_instance_id, const char* comp_name,
  const char* grid_name, const char* field_name){
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct coupling_field* cpl_field =
    yac_instance_get_field(instance, comp_name, grid_name, field_name);
  YAC_ASSERT_F(cpl_field != NULL,
    "ERROR(yac_cget_field_id_instance): "
    "no field '%s' defined on the local process for "
    "component '%s' and grid '%s'", field_name, comp_name, grid_name);
  return yac_lookup_pointer(cpl_field);
}

int yac_cget_field_id(const char* comp_name, const char* grid_name, const char* field_name){
  check_default_instance_id("yac_cget_field_id");
  return yac_cget_field_id_instance(default_instance_id, comp_name,
      grid_name, field_name);
}

/* ---------------------------------------------------------------------- */

int yac_cget_nbr_comps_instance ( int yac_instance_id ) {
  struct yac_instance * instance =
  yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  return yac_instance_get_nbr_comps(instance);
}

int yac_cget_nbr_comps ( void ) {
  check_default_instance_id("yac_cget_nbr_comps");
  return yac_cget_nbr_comps_instance(default_instance_id);
}

int yac_cget_nbr_grids_instance ( int yac_instance_id ) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  return yac_couple_config_get_num_grids(couple_config);
}

int yac_cget_nbr_grids ( ){
  check_default_instance_id("yac_cget_nbr_grids");
  return yac_cget_nbr_grids_instance( default_instance_id );
}

int yac_cget_comp_nbr_grids_instance(
  int yac_instance_id, const char* comp_name ) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t nbr_couple_config_grids =
    yac_couple_config_get_num_grids(couple_config);

  YAC_ASSERT(comp_name != NULL,
    "ERROR(yac_cget_comp_grid_names_instance):"
    "Invalid comp_name. (NULL is not allowed)");

  int nbr_comp_grids = 0;
  for(size_t i = 0; i < nbr_couple_config_grids; ++i)
    if (yac_cget_nbr_fields_instance(
          yac_instance_id, comp_name,
          yac_couple_config_get_grid_name(couple_config, i)) > 0)
      nbr_comp_grids++;
  return nbr_comp_grids;
}

int yac_cget_comp_nbr_grids ( const char* comp_name ){
  check_default_instance_id("yac_cget_comp_nbr_grids");
  return yac_cget_comp_nbr_grids_instance( default_instance_id, comp_name );
}

int yac_cget_nbr_fields_instance ( int yac_instance_id, const char* comp_name,
  const char* grid_name) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  int nbr_fields = 0;
  size_t nbr_comp_fields =
    yac_couple_config_get_num_fields(couple_config, comp_idx);
  for(size_t field_idx=0; field_idx<nbr_comp_fields; ++field_idx)
    if(yac_couple_config_is_valid_field(couple_config, comp_idx, field_idx) &&
       !strcmp(
          grid_name,
          yac_couple_config_get_field_grid_name(
            couple_config, comp_idx, field_idx)))
      nbr_fields++;
  return nbr_fields;
}

int yac_cget_nbr_fields ( const char* comp_name, const char* grid_name ) {
  check_default_instance_id("yac_cget_nbr_fields");
  return yac_cget_nbr_fields_instance(default_instance_id, comp_name, grid_name);
}

void yac_cget_comp_names_instance (
  int yac_instance_id, int nbr_comps, const char ** comp_names) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t nbr_couple_config_comps =
    yac_couple_config_get_num_components(couple_config);

  YAC_ASSERT_F(
    (size_t)nbr_comps == nbr_couple_config_comps,
    "ERROR(yac_cget_comp_names_instance): "
    "invalid array size (nbr_comps = %d; nbr_couple_config_comps = %zu)",
    nbr_comps, nbr_couple_config_comps);

  for(size_t i = 0; i < nbr_couple_config_comps; ++i)
    comp_names[i] = yac_couple_config_get_component_name(couple_config, i);
}

void yac_cget_comp_names ( int nbr_comps, const char ** comp_names ) {
  check_default_instance_id("yac_cget_comp_names");
  yac_cget_comp_names_instance (default_instance_id, nbr_comps,
    comp_names );
}

void yac_cget_grid_names_instance (
  int yac_instance_id, int nbr_grids, const char ** grid_names ) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t nbr_couple_config_grids =
    yac_couple_config_get_num_grids(couple_config);

  YAC_ASSERT_F(
    (size_t)nbr_grids == nbr_couple_config_grids,
    "ERROR(yac_cget_grid_names_instance): "
    "invalid array size (nbr_grids = %d, nbr_couple_config_grids = %zu)",
    nbr_grids, nbr_couple_config_grids);

  for(size_t i = 0; i < nbr_couple_config_grids; ++i)
    grid_names[i] = yac_couple_config_get_grid_name(couple_config, i);
}

void yac_cget_grid_names ( int nbr_grids, const char ** grid_names ) {
  check_default_instance_id("yac_cget_grid_names");
  yac_cget_grid_names_instance(default_instance_id, nbr_grids, grid_names);
}

void yac_cget_comp_grid_names_instance (
  int yac_instance_id, const char* comp_name,
  int nbr_grids, const char ** grid_names ) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t nbr_couple_config_grids =
    yac_couple_config_get_num_grids(couple_config);

  YAC_ASSERT(comp_name != NULL,
    "ERROR(yac_cget_comp_grid_names_instance): "
    "Invalid comp_name. (NULL is not allowed)");

  size_t nbr_comp_grid = 0;
  for(size_t i = 0; i < nbr_couple_config_grids; ++i) {

    const char* curr_grid_name =
      yac_couple_config_get_grid_name(couple_config, i);

    if (yac_cget_nbr_fields_instance(
          yac_instance_id, comp_name, curr_grid_name) > 0) {

      YAC_ASSERT_F(
        nbr_comp_grid < (size_t)nbr_grids,
        "ERROR(yac_cget_comp_grid_names_instance): "
        "invalid array size (nbr_grids = %d; nbr_comp_grid > %zu)",
        nbr_grids, nbr_comp_grid);

      grid_names[nbr_comp_grid] = curr_grid_name;
      nbr_comp_grid++;
    }
  }

  YAC_ASSERT_F(
    nbr_comp_grid == (size_t)nbr_grids,
    "ERROR(yac_cget_comp_grid_names_instance): "
    "invalid array size (nbr_grids = %d; nbr_comp_grid = %zu)",
    nbr_grids, nbr_comp_grid);
}

void yac_cget_comp_grid_names ( const char* comp_name, int nbr_grids,
                                const char ** grid_names ) {
  check_default_instance_id("yac_cget_grid_names");
  yac_cget_comp_grid_names_instance(
    default_instance_id, comp_name, nbr_grids, grid_names);
}

void yac_cget_field_names_instance ( int yac_instance_id,
  const char * comp_name, const char* grid_name,
  int nbr_fields, const char ** field_names ) {

  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  size_t comp_idx = yac_couple_config_get_component_idx(couple_config, comp_name);
  size_t nbr_comp_fields =
    yac_couple_config_get_num_fields(couple_config, comp_idx);

  size_t nbr_comp_grid_fields = 0;
  for(size_t field_idx = 0; field_idx < nbr_comp_fields; ++field_idx) {
    if(yac_couple_config_is_valid_field(couple_config, comp_idx, field_idx) &&
       !strcmp(
          grid_name,
          yac_couple_config_get_field_grid_name(
            couple_config, comp_idx, field_idx))) {

      YAC_ASSERT_F(
        (size_t)nbr_fields > nbr_comp_grid_fields,
        "ERROR(yac_cget_field_names_instance): "
        "invalid array size (nbr_fields = %d; nbr_comp_grid_fields > %zu",
        nbr_fields, nbr_comp_fields);

      field_names[nbr_comp_grid_fields] =
        yac_couple_config_get_field_name(couple_config, comp_idx, field_idx);
      nbr_comp_grid_fields++;
    }
  }

  YAC_ASSERT_F(
    (size_t)nbr_fields == nbr_comp_grid_fields,
    "ERROR(yac_cget_field_names_instance): "
    "invalid array size (nbr_fields = %d; nbr_comp_grid_fields = %zu",
    nbr_fields, nbr_comp_fields);
}

void yac_cget_field_names ( const char* comp_name, const char* grid_name,
  int nbr_fields, const char ** field_names ) {
  check_default_instance_id("yac_cget_field_names");
  yac_cget_field_names_instance ( default_instance_id,
    comp_name, grid_name, nbr_fields, field_names );
}

const char* yac_cget_component_name_from_field_id ( int field_id ) {
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  return yac_get_coupling_field_comp_name(field);
}

const char* yac_cget_grid_name_from_field_id ( int field_id ) {
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  struct yac_basic_grid * grid = yac_coupling_field_get_basic_grid(field);
  return yac_basic_grid_get_name(grid);
}

const char* yac_cget_field_name_from_field_id ( int field_id ) {
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  return yac_get_coupling_field_name(field);
}

const char* yac_cget_timestep_from_field_id ( int field_id ){
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  return yac_get_coupling_field_timestep(field);
}

int yac_cget_collection_size_from_field_id ( int field_id ) {
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  return yac_get_coupling_field_collection_size(field);
}

int yac_cget_role_from_field_id ( int field_id ){
  struct coupling_field * field =
    yac_unique_id_to_pointer(field_id, "field_id");
  YAC_ASSERT(field != NULL, "ERROR: field ID not defined!");
  return yac_get_coupling_field_exchange_type(field);
}

/* ---------------------------------------------------------------------- */

const char* yac_cget_field_timestep_instance(
  int yac_instance_id, const char* comp_name, const char* grid_name,
  const char* field_name ) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  return
    yac_couple_config_get_field_timestep(
      couple_config, comp_name, grid_name, field_name);
}

const char* yac_cget_field_timestep ( const char* comp_name, const char* grid_name,
  const char* field_name ) {
  check_default_instance_id("yac_cget_field_timestep");
  return yac_cget_field_timestep_instance(default_instance_id, comp_name,
      grid_name, field_name);
}

double yac_cget_field_frac_mask_fallback_value_instance(
  int yac_instance_id, const char* comp_name, const char* grid_name,
  const char* field_name) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  return
    yac_couple_config_get_frac_mask_fallback_value(
      yac_instance_get_couple_config(instance),
      comp_name, grid_name, field_name);
}

int yac_cget_field_collection_size_instance ( int yac_instance_id,
  const char* comp_name, const char* grid_name, const char* field_name ) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");

  size_t collection_size =
     yac_couple_config_get_field_collection_size(
      yac_instance_get_couple_config(instance),
      comp_name, grid_name, field_name);

  YAC_ASSERT_F(
    (collection_size == SIZE_MAX) ||
    (collection_size <= (size_t)INT_MAX),
    "ERROR(yac_cget_field_collection_size_instance): "
    "collection size for field \"%s\" on component \"%s\" and grid \"%s\" is "
    "too large to be represented as an int (collection_size = %zu)",
    field_name, comp_name, grid_name, collection_size);

  return (collection_size == SIZE_MAX)?-1:(int)collection_size;
}

double yac_cget_field_frac_mask_fallback_value(
  const char* comp_name, const char* grid_name, const char* field_name) {
  check_default_instance_id("yac_cget_field_frac_mask_fallback_value");
  return
    yac_cget_field_frac_mask_fallback_value_instance(
      default_instance_id, comp_name, grid_name, field_name);
}

int yac_cget_field_collection_size ( const char* comp_name,
  const char* grid_name, const char* field_name ) {
  check_default_instance_id("yac_cget_field_collection_size");
  return
    yac_cget_field_collection_size_instance(
      default_instance_id, comp_name, grid_name, field_name);
}

int yac_cget_field_role_instance ( int yac_instance_id, const char* comp_name,
  const char* grid_name, const char* field_name ) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  return
    yac_couple_config_get_field_role(
      couple_config, comp_name, grid_name, field_name);
}

int yac_cget_field_role ( const char* comp_name, const char* grid_name,
  const char* field_name ) {
  check_default_instance_id("yac_cget_field_role");
  return yac_cget_field_role_instance(default_instance_id, comp_name,
    grid_name, field_name);
}

void yac_cget_field_source_instance ( int yac_instance_id,
  const char* tgt_comp_name, const char* tgt_grid_name,
  const char* tgt_field_name, const char** src_comp_name,
  const char** src_grid_name, const char** src_field_name ) {
  struct yac_instance * instance =
    yac_unique_id_to_pointer(yac_instance_id, "yac_instance_id");
  struct yac_couple_config * couple_config =
    yac_instance_get_couple_config(instance);
  yac_couple_config_get_field_source(
    couple_config,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    src_comp_name, src_grid_name, src_field_name);
}

void yac_cget_field_source (
  const char* tgt_comp_name, const char* tgt_grid_name,
  const char* tgt_field_name, const char** src_comp_name,
  const char** src_grid_name, const char** src_field_name ) {
  check_default_instance_id("yac_cget_field_source");
  yac_cget_field_source_instance(
    default_instance_id,
    tgt_comp_name, tgt_grid_name, tgt_field_name,
    src_comp_name, src_grid_name, src_field_name);
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_reg2d(
  const char * grid_name, int nbr_vertices[2], int cyclic[2],
  double *x_vertices, double *y_vertices, int *grid_id) {

  size_t nbr_vertices_size_t[2] =
    {(size_t)nbr_vertices[0], (size_t)nbr_vertices[1]};

  check_x_vertices(x_vertices, nbr_vertices[0], "yac_cdef_grid_reg2d");
  check_y_vertices(y_vertices, nbr_vertices[1], "yac_cdef_grid_reg2d");

  *grid_id =
    yac_add_grid(
      grid_name, yac_generate_basic_grid_data_reg_2d(
                   nbr_vertices_size_t, cyclic, x_vertices, y_vertices));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_curve2d(
  const char * grid_name, int nbr_vertices[2], int cyclic[2],
  double *x_vertices, double *y_vertices, int *grid_id) {

  size_t nbr_vertices_size_t[2] =
    {(size_t)nbr_vertices[0], (size_t)nbr_vertices[1]};

  check_x_vertices(x_vertices, nbr_vertices[0], "yac_cdef_grid_curve2d");
  check_y_vertices(y_vertices, nbr_vertices[1], "yac_cdef_grid_curve2d");

  *grid_id =
    yac_add_grid(
      grid_name, yac_generate_basic_grid_data_curve_2d(
                   nbr_vertices_size_t, cyclic, x_vertices, y_vertices));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_unstruct(
  const char * grid_name, int nbr_vertices,
  int nbr_cells, int *num_vertices_per_cell, double *x_vertices,
  double *y_vertices, int *cell_to_vertex, int *grid_id) {

  check_x_vertices(x_vertices, nbr_vertices, "yac_cdef_grid_unstruct");
  check_y_vertices(y_vertices, nbr_vertices, "yac_cdef_grid_unstruct");
  check_cell_to_vertex(
    cell_to_vertex, num_vertices_per_cell, nbr_cells, nbr_vertices,
    "yac_cdef_grid_unstruct");

  *grid_id =
    yac_add_grid(
      grid_name,
      yac_generate_basic_grid_data_unstruct(
        (size_t)nbr_vertices, (size_t)nbr_cells, num_vertices_per_cell,
        x_vertices, y_vertices, cell_to_vertex));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_unstruct_ll(
  const char * grid_name, int nbr_vertices,
  int nbr_cells, int *num_vertices_per_cell, double *x_vertices,
  double *y_vertices, int *cell_to_vertex, int *grid_id) {

  check_x_vertices(x_vertices, nbr_vertices, "yac_cdef_grid_unstruct_ll");
  check_y_vertices(y_vertices, nbr_vertices, "yac_cdef_grid_unstruct_ll");
  check_cell_to_vertex(
    cell_to_vertex, num_vertices_per_cell, nbr_cells, nbr_vertices,
    "yac_cdef_grid_unstruct_ll");

  *grid_id =
    yac_add_grid(
      grid_name,
      yac_generate_basic_grid_data_unstruct_ll(
        (size_t)nbr_vertices, (size_t)nbr_cells, num_vertices_per_cell,
        x_vertices, y_vertices, cell_to_vertex));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_unstruct_edge(
  const char * grid_name, int nbr_vertices, int nbr_cells, int nbr_edges,
  int *num_edges_per_cell, double *x_vertices, double *y_vertices,
  int *cell_to_edge, int *edge_to_vertex, int *grid_id) {

  check_x_vertices(x_vertices, nbr_vertices, "yac_cdef_grid_unstruct_edge");
  check_y_vertices(y_vertices, nbr_vertices, "yac_cdef_grid_unstruct_edge");
  check_cell_to_edge(
    cell_to_edge, num_edges_per_cell, nbr_cells, nbr_edges,
    "yac_cdef_grid_unstruct_edge");

  *grid_id =
    yac_add_grid(
      grid_name,
      yac_generate_basic_grid_data_unstruct_edge(
        (size_t)nbr_vertices, (size_t)nbr_cells, (size_t)nbr_edges,
        num_edges_per_cell, x_vertices, y_vertices,
        cell_to_edge, edge_to_vertex));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_unstruct_edge_ll(
  const char * grid_name, int nbr_vertices, int nbr_cells, int nbr_edges,
  int *num_edges_per_cell, double *x_vertices, double *y_vertices,
  int *cell_to_edge, int *edge_to_vertex, int *grid_id) {

  check_x_vertices(x_vertices, nbr_vertices, "yac_cdef_grid_unstruct_edge_ll");
  check_y_vertices(y_vertices, nbr_vertices, "yac_cdef_grid_unstruct_edge_ll");
  check_cell_to_edge(
    cell_to_edge, num_edges_per_cell, nbr_cells, nbr_edges,
    "yac_cdef_grid_unstruct_edge_ll");

  *grid_id =
    yac_add_grid(
      grid_name,
      yac_generate_basic_grid_data_unstruct_edge_ll(
        (size_t)nbr_vertices, (size_t)nbr_cells, (size_t)nbr_edges,
        num_edges_per_cell, x_vertices, y_vertices,
        cell_to_edge, edge_to_vertex));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_cloud(
  const char * grid_name, int nbr_points,
  double *x_points, double *y_points, int *grid_id) {

  check_x_vertices(x_points, nbr_points, "yac_cdef_grid_cloud");
  check_y_vertices(y_points, nbr_points, "yac_cdef_grid_cloud");

  *grid_id =
    yac_add_grid(
      grid_name,
      yac_generate_basic_grid_data_cloud(
        (size_t)nbr_points, x_points, y_points));
}

/* ---------------------------------------------------------------------- */

void yac_cdef_grid_reg2d_rot(
  const char * grid_name, int nbr_vertices[2], int cyclic[2],
  double *x_vertices, double *y_vertices,
  double x_north_pole, double y_north_pole, int *grid_id) {

  size_t nbr_vertices_size_t[2] =
    {(size_t)nbr_vertices[0], (size_t)nbr_vertices[1]};

  check_x_vertices(x_vertices, nbr_vertices[0], "yac_cdef_grid_reg2d_rot");
  check_y_vertices(y_vertices, nbr_vertices[1], "yac_cdef_grid_reg2d_rot");

  *grid_id =
    yac_add_grid(
      grid_name, yac_generate_basic_grid_data_reg_2d_rot(
                   nbr_vertices_size_t, cyclic, x_vertices, y_vertices,
                   x_north_pole, y_north_pole));
}

/* ---------------------------------------------------------------------- */

/**
 * Retrieves reference to global IDs for a specified grid and location.
 *
 * @param[in] caller           Name of the calling function or context for
 *                             debugging.
 * @param[in] location         Location (cell, corner, or edge).
 * @param[in] grid_id          Grid id for which the global id reference
 *                             is to be retrieved.
 * @param[out] grid_global_ids Reference to an allocated global IDs array
 * @param[out] count           Size of the global IDs array.
 */
static void get_global_ids_reference(
  char const * caller, int location, int grid_id,
  yac_int ** grid_global_ids, size_t * count) {

  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, caller, 0);

  struct yac_basic_grid_data * grid_data =
    yac_basic_grid_get_data(grid_info->grid);

  yac_int ** temp_grid_global_ids;

  switch (location) {
    YAC_UNREACHABLE_DEFAULT_F(
      "ERROR(%s): invalid location (%d)", caller, location);
    case (YAC_LOC_CELL): {
      temp_grid_global_ids = &(grid_data->cell_ids);
      *count = grid_data->num_cells;
      break;
    }
    case (YAC_LOC_CORNER): {
      temp_grid_global_ids = &(grid_data->vertex_ids);
      *count = grid_data->num_vertices;
      break;
    }
    case (YAC_LOC_EDGE): {
      temp_grid_global_ids = &(grid_data->edge_ids);
      *count = grid_data->num_edges;
      break;
    }
  }

  if (*temp_grid_global_ids == NULL) {
    *temp_grid_global_ids = xmalloc(*count * sizeof(**temp_grid_global_ids));
  }

  *grid_global_ids = *temp_grid_global_ids;
}

void yac_cset_global_index_yac_int(
  yac_int const * global_index, int location, int grid_id) {

  yac_int * grid_global_ids;
  size_t count;

  get_global_ids_reference(
    "yac_cset_global_index_yac_int", location, grid_id,
    &grid_global_ids, &count);

  memcpy(grid_global_ids, global_index, count * sizeof(*global_index));
}

void yac_cset_global_index(
  int const * global_index, int location, int grid_id) {

  yac_int * grid_global_ids;
  size_t count;

  get_global_ids_reference(
    "yac_cset_global_index", location, grid_id, &grid_global_ids, &count);

  for (size_t i = 0; i < count; ++i) {
    grid_global_ids[i] = (yac_int)(global_index[i]);
  }
}

/* ---------------------------------------------------------------------- */

void yac_cset_core_mask(
  int const * is_core, int location, int grid_id) {

  struct user_input_data_grid * grid_info =
    get_grid_info(grid_id, "yac_cset_core_mask", 0);

  struct yac_basic_grid_data * grid_data =
    yac_basic_grid_get_data(grid_info->grid);

  int ** grid_core_mask;
  size_t count;

  YAC_ASSERT(
    (location == YAC_LOC_CELL) ||
    (location == YAC_LOC_CORNER) ||
    (location == YAC_LOC_EDGE),
    "ERROR(yac_cset_core_mask): invalid location")
  switch (location) {
    case (YAC_LOC_CELL): {
      grid_core_mask = &(grid_data->core_cell_mask);
      count = grid_data->num_cells;
      break;
    }
    case (YAC_LOC_CORNER): {
      grid_core_mask = &(grid_data->core_vertex_mask);
      count = grid_data->num_vertices;
      break;
    }
    default:
    case (YAC_LOC_EDGE): {
      grid_core_mask = &(grid_data->core_edge_mask);
      count = grid_data->num_edges;
      break;
    }
  }

  size_t core_mask_size = count * sizeof(**grid_core_mask);
  if (*grid_core_mask == NULL) *grid_core_mask = xmalloc(core_mask_size);
  memcpy(*grid_core_mask, is_core, core_mask_size);
}

/* ---------------------------------------------------------------------- */

size_t yac_cget_grid_size ( int located, int grid_id ) {

  struct yac_basic_grid * grid =
    get_grid_info(grid_id, "yac_cget_grid_size", 0)->grid;
  enum yac_location location = yac_get_location(located);

  return yac_basic_grid_get_data_size(grid, location);
}

/* ---------------------------------------------------------------------- */

void yac_ccompute_grid_cell_areas ( int grid_id, double * cell_areas) {

  struct yac_basic_grid * grid =
    get_grid_info(grid_id, "yac_ccompute_grid_cell_areas", 0)->grid;

  yac_basic_grid_compute_cell_areas(grid, cell_areas);
}

/* ---------------------------------------------------------------------- */

size_t yac_cget_points_size ( int points_id  ) {

  struct user_input_data_points * curr_points =
    get_points_info(points_id, "yac_cget_points_size");

  struct yac_basic_grid * grid = curr_points->grid->grid;
  enum yac_location location = curr_points->location;

  return yac_basic_grid_get_data_size(grid, location);
}

/* ---------------------------------------------------------------------- */

void yac_cget_interp_stack_config(int * interp_stack_config_id) {

  global_interp_stack_configs =
    xrealloc(
      global_interp_stack_configs,
      (num_global_interp_stack_configs + 1) *
      sizeof(*global_interp_stack_configs));

  global_interp_stack_configs[num_global_interp_stack_configs] =
    yac_interp_stack_config_new();
  *interp_stack_config_id =
    yac_pointer_to_unique_id(
      global_interp_stack_configs[num_global_interp_stack_configs]);
  num_global_interp_stack_configs++;
}

void yac_cfree_interp_stack_config(int interp_stack_config_id) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");
  yac_interp_stack_config_delete(interp_stack_config);
  yac_invalidate_unique_id(interp_stack_config_id);

  int flag = 0;
  for (size_t i = 0; i < num_global_interp_stack_configs; ++i) {
    if (global_interp_stack_configs[i] == interp_stack_config)
      global_interp_stack_configs[i] = NULL;
    flag |= (global_interp_stack_configs[i] != NULL);
  }
  if (!flag) {
    free(global_interp_stack_configs);
    global_interp_stack_configs = NULL;
    num_global_interp_stack_configs = 0;
  }
}

void yac_cadd_interp_stack_config_average(
  int interp_stack_config_id,
  int reduction_type, int partial_coverage) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (reduction_type == YAC_INTERP_AVG_ARITHMETIC) ||
    (reduction_type == YAC_INTERP_AVG_DIST) ||
    (reduction_type == YAC_INTERP_AVG_BARY),
    "ERROR(yac_add_interp_stack_config_average): invalid reduction type")

  yac_interp_stack_config_add_average(
    interp_stack_config, (enum yac_interp_avg_weight_type)reduction_type,
    partial_coverage);
}

void yac_cadd_interp_stack_config_ncc(
  int interp_stack_config_id,
  int weight_type, int partial_coverage) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (weight_type == YAC_INTERP_NCC_AVG) ||
    (weight_type == YAC_INTERP_NCC_DIST),
    "ERROR(yac_add_interp_stack_config_ncc): invalid reduction type")

  yac_interp_stack_config_add_ncc(
    interp_stack_config, (enum yac_interp_ncc_weight_type)weight_type,
    partial_coverage);
}

void yac_cadd_interp_stack_config_nnn(
  int interp_stack_config_id,
  int type, size_t n, double max_search_distance, double scale) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (type == YAC_INTERP_NNN_AVG) ||
    (type == YAC_INTERP_NNN_DIST) ||
    (type == YAC_INTERP_NNN_GAUSS) ||
    (type == YAC_INTERP_NNN_RBF) ||
    (type == YAC_INTERP_NNN_ZERO),
    "ERROR(yac_add_interp_stack_config_nnn): invalid weightening type")

  yac_interp_stack_config_add_nnn(
    interp_stack_config, (enum yac_interp_nnn_weight_type)type, n,
    max_search_distance, scale);
}

void yac_cadd_interp_stack_config_dnn(
  int interp_stack_config_id,
  int weight_type, int search_distance_type, double search_distance, double scale) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (weight_type == YAC_INTERP_DNN_WEIGHT_AVG) ||
    (weight_type == YAC_INTERP_DNN_WEIGHT_DIST) ||
    (weight_type == YAC_INTERP_DNN_WEIGHT_GAUSS) ||
    (weight_type == YAC_INTERP_DNN_WEIGHT_RBF),
    "ERROR(yac_cadd_interp_stack_config_dnn): invalid weight type")

  YAC_ASSERT(
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_FIXED) ||
    (search_distance_type == YAC_INTERP_DNN_SEARCH_DISTANCE_CELL_AREA),
    "ERROR(yac_cadd_interp_stack_config_dnn): invalid search distance type")

  yac_interp_stack_config_add_dnn(
    interp_stack_config,
    (enum yac_interp_dnn_weight_type)weight_type,
    (enum yac_interp_dnn_search_distance_type)search_distance_type,
    search_distance, scale);
}

void yac_cadd_interp_stack_config_rbf(
  int interp_stack_config_id,
  size_t n, double max_search_distance, double scale) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_rbf(
    interp_stack_config, n, max_search_distance, scale);
}

void yac_cadd_interp_stack_config_conservative(
  int interp_stack_config_id, int order, int enforced_conserv,
  int partial_coverage, int normalisation) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (normalisation == YAC_INTERP_CONSERV_DESTAREA) ||
    (normalisation == YAC_INTERP_CONSERV_FRACAREA),
    "ERROR(yac_add_interp_stack_config_conservative):"
    "invalid normalisation type")

  yac_interp_stack_config_add_conservative(
    interp_stack_config, order, enforced_conserv, partial_coverage,
    (enum yac_interp_method_conserv_normalisation)normalisation);
}

void yac_cget_ext_spmap_config(int * ext_spmap_config_id) {

  ExtSpmapConfig * ext_spmap_config =
    xmalloc(1 * sizeof(*ext_spmap_config));

  ext_spmap_config->spread_distance =
    YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT;
  ext_spmap_config->max_search_distance =
    YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT;
  ext_spmap_config->weight_type =
    YAC_INTERP_SPMAP_WEIGHTED_DEFAULT;
  ext_spmap_config->scale_type =
    YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT;

  ext_spmap_config->src_cell_area_config.type =
    YAC_INTERP_SPMAP_CELL_AREA_YAC;
  ext_spmap_config->src_cell_area_config.data.yac.sphere_radius =
    YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT;
  ext_spmap_config->tgt_cell_area_config.type =
    YAC_INTERP_SPMAP_CELL_AREA_YAC;
  ext_spmap_config->tgt_cell_area_config.data.yac.sphere_radius =
    YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT;

  *ext_spmap_config_id = yac_pointer_to_unique_id(ext_spmap_config);
}

void yac_cfree_ext_spmap_config(int ext_spmap_config_id) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  if (ext_spmap_config->src_cell_area_config.type ==
      YAC_INTERP_SPMAP_CELL_AREA_FILE) {
    free(ext_spmap_config->src_cell_area_config.data.file.filename);
    free(ext_spmap_config->src_cell_area_config.data.file.varname);
  }
  if (ext_spmap_config->tgt_cell_area_config.type ==
      YAC_INTERP_SPMAP_CELL_AREA_FILE) {
    free(ext_spmap_config->tgt_cell_area_config.data.file.filename);
    free(ext_spmap_config->tgt_cell_area_config.data.file.varname);
  }

  free(ext_spmap_config);
  yac_invalidate_unique_id(ext_spmap_config_id);
}

void yac_cset_ext_spmap_config_spread_distance(
  int ext_spmap_config_id, double spread_distance) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  ext_spmap_config->spread_distance = spread_distance;
}

void yac_cset_ext_spmap_config_max_search_distance(
  int ext_spmap_config_id, double max_search_distance) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  ext_spmap_config->max_search_distance = max_search_distance;
}

void yac_cset_ext_spmap_config_weight_type(
    int ext_spmap_config_id, int weight_type) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  YAC_ASSERT(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_cset_ext_spmap_config_weight_type): invalid weight type");

  ext_spmap_config->weight_type =
    (enum yac_interp_spmap_weight_type)weight_type;
}

void yac_cset_ext_spmap_config_scale_type(
  int ext_spmap_config_id, int scale_type) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  YAC_ASSERT(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_cset_ext_spmap_config_scale_type): invalid scaling type");

  ext_spmap_config->scale_type =
    (enum yac_interp_spmap_scale_type)scale_type;
}

void yac_cset_ext_spmap_config_src_cell_area_config_yac(
  int ext_spmap_config_id, double sphere_radius) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  if (ext_spmap_config->src_cell_area_config.type ==
      YAC_INTERP_SPMAP_CELL_AREA_FILE) {
    free(ext_spmap_config->src_cell_area_config.data.file.filename);
    free(ext_spmap_config->src_cell_area_config.data.file.varname);
  }

  ext_spmap_config->src_cell_area_config.type =
    YAC_INTERP_SPMAP_CELL_AREA_YAC;
  ext_spmap_config->src_cell_area_config.data.yac.sphere_radius = sphere_radius;
}

void yac_cset_ext_spmap_config_tgt_cell_area_config_yac(
  int ext_spmap_config_id, double sphere_radius) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  if (ext_spmap_config->tgt_cell_area_config.type ==
      YAC_INTERP_SPMAP_CELL_AREA_FILE) {
    free(ext_spmap_config->tgt_cell_area_config.data.file.filename);
    free(ext_spmap_config->tgt_cell_area_config.data.file.varname);
  }

  ext_spmap_config->tgt_cell_area_config.type =
    YAC_INTERP_SPMAP_CELL_AREA_YAC;
  ext_spmap_config->tgt_cell_area_config.data.yac.sphere_radius = sphere_radius;
}

void set_cell_area_config_file(
  CellAreaConfig * cell_area_config, char const * filename,
  char const * varname, int min_global_id, char const * role) {

  YAC_ASSERT_F(
    (filename != NULL) && (*filename != '\0'),
    "ERROR(set_cell_area_config_file): missing file name (%s)", role);
  YAC_ASSERT_F(
    (varname != NULL) && (*varname != '\0'),
    "ERROR(set_cell_area_config_file): missing variable name (%s)", role);

  // in case cell area config is already set to file, check consistency of new
  // file name, variable name, and min global ID with existing ones
  YAC_ASSERT_F(
    (cell_area_config->type != YAC_INTERP_SPMAP_CELL_AREA_FILE) ||
    !strcmp(cell_area_config->data.file.filename, filename),
    "ERROR(set_cell_area_config_file): "
    "file name mismatch with existing file name in %s config "
    "(old \"%s\" vs new \"%s\")",
    role, cell_area_config->data.file.filename, filename)
  YAC_ASSERT_F(
    (cell_area_config->type != YAC_INTERP_SPMAP_CELL_AREA_FILE) ||
    !strcmp(cell_area_config->data.file.varname, varname),
    "ERROR(set_cell_area_config_file): "
    "variable name mismatch with existing variable name in %s config "
    "(old \"%s\" vs new \"%s\")",
    role, cell_area_config->data.file.varname, varname)
  YAC_ASSERT_F(
    (cell_area_config->type != YAC_INTERP_SPMAP_CELL_AREA_FILE) ||
    (cell_area_config->data.file.min_global_id ==
     min_global_id),
    "ERROR(set_cell_area_config_file): "
    "min global ID mismatch with existing min global ID in %s config "
    "(old %d vs new %d)",
    role, cell_area_config->data.file.min_global_id,
    min_global_id)

  if (cell_area_config->type != YAC_INTERP_SPMAP_CELL_AREA_FILE) {
    cell_area_config->type = YAC_INTERP_SPMAP_CELL_AREA_FILE;
    cell_area_config->data.file.filename = xstrdup(filename);
    cell_area_config->data.file.varname = xstrdup(varname);
    cell_area_config->data.file.min_global_id = min_global_id;
  }
}

void yac_cset_ext_spmap_config_src_cell_area_config_file(
  int ext_spmap_config_id, char const * filename,
  char const * varname, int min_global_id) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(ext_spmap_config_id, "ext_spmap_config_id");

  set_cell_area_config_file(
    &ext_spmap_config->src_cell_area_config, filename, varname, min_global_id,
    "source");
}

void yac_cset_ext_spmap_config_tgt_cell_area_config_file(
  int ext_spmap_config_id, char const * filename,
  char const * varname, int min_global_id) {

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(ext_spmap_config_id, "ext_spmap_config_id");

  set_cell_area_config_file(
    &ext_spmap_config->tgt_cell_area_config, filename, varname, min_global_id,
    "target");
}

void yac_cget_spmap_overwrite_config(int * spmap_overwrite_config_id) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    xmalloc(1 * sizeof(*spmap_overwrite_config));

  spmap_overwrite_config->src_point_selection.type =
    YAC_POINT_SELECTION_TYPE_EMPTY;

  spmap_overwrite_config->spread_distance =
    YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT;
  spmap_overwrite_config->max_search_distance =
    YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT;
  spmap_overwrite_config->weight_type =
    YAC_INTERP_SPMAP_WEIGHTED_DEFAULT;

  *spmap_overwrite_config_id = yac_pointer_to_unique_id(spmap_overwrite_config);
}

void yac_cfree_spmap_overwrite_config(int spmap_overwrite_config_id) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  free(spmap_overwrite_config);
  yac_invalidate_unique_id(spmap_overwrite_config_id);
}

void yac_cset_spmap_overwrite_config_src_point_selection_bnd_circle(
  int spmap_overwrite_config_id, double center_lon, double center_lat,
  double inc_angle) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  spmap_overwrite_config->src_point_selection.type =
    YAC_POINT_SELECTION_TYPE_BND_CIRCLE;
  spmap_overwrite_config->src_point_selection.data.bnd_circle.center_lon =
    center_lon;
  spmap_overwrite_config->src_point_selection.data.bnd_circle.center_lat =
    center_lat;
  spmap_overwrite_config->src_point_selection.data.bnd_circle.inc_angle =
    inc_angle;
}

void yac_cset_spmap_overwrite_config_spread_distance(
  int spmap_overwrite_config_id, double spread_distance) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  spmap_overwrite_config->spread_distance = spread_distance;
}

void yac_cset_spmap_overwrite_config_max_search_distance(
  int spmap_overwrite_config_id, double max_search_distance) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  spmap_overwrite_config->max_search_distance = max_search_distance;
}

void yac_cset_spmap_overwrite_config_weight_type(
  int spmap_overwrite_config_id, int weight_type) {

  ExtSpmapConfigOverwriteConfig * spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  YAC_ASSERT(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_cset_spmap_overwrite_config_weight_type): invalid weight type");

  spmap_overwrite_config->weight_type =
    (enum yac_interp_spmap_weight_type)weight_type;
}

void yac_cadd_interp_stack_config_spmap(
  int interp_stack_config_id, double spread_distance,
  double max_search_distance, int weight_type, int scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (weight_type == YAC_INTERP_SPMAP_AVG) ||
    (weight_type == YAC_INTERP_SPMAP_DIST),
    "ERROR(yac_add_interp_stack_config_spmap):"
    "invalid weightening type")

  YAC_ASSERT(
    (scale_type == YAC_INTERP_SPMAP_NONE) ||
    (scale_type == YAC_INTERP_SPMAP_SRCAREA) ||
    (scale_type == YAC_INTERP_SPMAP_INVTGTAREA) ||
    (scale_type == YAC_INTERP_SPMAP_FRACAREA),
    "ERROR(yac_add_interp_stack_config_spmap):"
    "invalid scaling type")

  yac_interp_stack_config_add_spmap(
    interp_stack_config, spread_distance, max_search_distance,
    (enum yac_interp_spmap_weight_type)weight_type,
    (enum yac_interp_spmap_scale_type)scale_type,
    src_sphere_radius, src_filename, src_varname, src_min_global_id,
    tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id);
}

static struct yac_spmap_cell_area_config *
  generate_cell_area_config(CellAreaConfig config) {

  struct yac_spmap_cell_area_config * cell_area_config = NULL;

  switch (config.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(generate_cell_area_config): invalid cell area config type");
    case (YAC_INTERP_SPMAP_CELL_AREA_YAC): {
      cell_area_config =
        yac_spmap_cell_area_config_yac_new(config.data.yac.sphere_radius);
      break;
    };
    case (YAC_INTERP_SPMAP_CELL_AREA_FILE): {
      cell_area_config =
        yac_spmap_cell_area_config_file_new(
          config.data.file.filename, config.data.file.varname,
          (yac_int)config.data.file.min_global_id);
      break;
    };
  }

  return cell_area_config;
}

static struct yac_spmap_overwrite_config * generate_overwrite_config(
  int spmap_overwrite_config_id) {

  ExtSpmapConfigOverwriteConfig * ext_spmap_overwrite_config =
    yac_unique_id_to_pointer(
      spmap_overwrite_config_id, "spmap_overwrite_config_id");

  struct yac_point_selection * src_point_selection;

  YAC_ASSERT(
    ext_spmap_overwrite_config->src_point_selection.type !=
    YAC_POINT_SELECTION_TYPE_EMPTY,
    "ERROR(generate_overwrite_config): missing point selection type");

  switch(ext_spmap_overwrite_config->src_point_selection.type) {
    YAC_UNREACHABLE_DEFAULT(
      "ERROR(generate_overwrite_config): invalid point selection type");
    case(YAC_POINT_SELECTION_TYPE_BND_CIRCLE): {
      src_point_selection =
        yac_point_selection_bnd_circle_new(
          ext_spmap_overwrite_config->src_point_selection.data.
            bnd_circle.center_lon,
          ext_spmap_overwrite_config->src_point_selection.data.
            bnd_circle.center_lat,
          ext_spmap_overwrite_config->src_point_selection.data.
            bnd_circle.inc_angle);
      break;
    }
  }

  struct yac_interp_spmap_config * spmap_config =
    yac_interp_spmap_config_new(
      ext_spmap_overwrite_config->spread_distance,
      ext_spmap_overwrite_config->max_search_distance,
      ext_spmap_overwrite_config->weight_type, NULL);

  struct yac_spmap_overwrite_config * overwrite_config =
    yac_spmap_overwrite_config_new(src_point_selection, spmap_config);

  yac_interp_spmap_config_delete(spmap_config);
  yac_point_selection_delete(src_point_selection);

  return overwrite_config;
}

void yac_cadd_interp_stack_config_spmap_ext(
  int interp_stack_config_id, int ext_spmap_config_id,
  int * spmap_overwrite_config_ids, int spmap_overwrite_config_count) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  ExtSpmapConfig * ext_spmap_config =
    yac_unique_id_to_pointer(
      ext_spmap_config_id, "ext_spmap_config_id");

  struct yac_spmap_cell_area_config * src_cell_area_config =
    generate_cell_area_config(ext_spmap_config->src_cell_area_config);
  struct yac_spmap_cell_area_config * tgt_cell_area_config =
    generate_cell_area_config(ext_spmap_config->tgt_cell_area_config);

  struct yac_spmap_scale_config * scale_config =
    yac_spmap_scale_config_new(
      ext_spmap_config->scale_type, src_cell_area_config, tgt_cell_area_config);

  yac_spmap_cell_area_config_delete(tgt_cell_area_config);
  yac_spmap_cell_area_config_delete(src_cell_area_config);

  struct yac_interp_spmap_config * spmap_config =
    yac_interp_spmap_config_new(
      ext_spmap_config->spread_distance, ext_spmap_config->max_search_distance,
      ext_spmap_config->weight_type, scale_config);

  struct yac_spmap_overwrite_config ** overwrite_configs =
    (spmap_overwrite_config_count > 0)?
      xcalloc(
        ((size_t)spmap_overwrite_config_count + 1),
        sizeof(*overwrite_configs)):NULL;

  for (int i = 0; i < spmap_overwrite_config_count; ++i) {
    overwrite_configs[i] =
      generate_overwrite_config(spmap_overwrite_config_ids[i]);
  }

  yac_interp_stack_config_add_spmap_ext(
    interp_stack_config, spmap_config, overwrite_configs);

  for (int i = 0; i < spmap_overwrite_config_count; ++i) {
    yac_spmap_overwrite_config_delete(overwrite_configs[i]);
  }
  free(overwrite_configs);
  yac_interp_spmap_config_delete(spmap_config);
  yac_spmap_scale_config_delete(scale_config);
}

void yac_cadd_interp_stack_config_spmap_f2c(
  int interp_stack_config_id, double spread_distance,
  double max_search_distance, int weight_type, int scale_type,
  double src_sphere_radius, char const * src_filename,
  char const * src_varname, int src_min_global_id,
  double tgt_sphere_radius, char const * tgt_filename,
  char const * tgt_varname, int tgt_min_global_id,
  int * overwrite_config_ids, int overwrite_config_count) {

  if (src_filename && (src_filename[0] == '\0')) src_filename = NULL;
  if (src_varname && (src_varname[0] == '\0')) src_varname = NULL;
  if (tgt_filename && (tgt_filename[0] == '\0')) tgt_filename = NULL;
  if (tgt_varname && (tgt_varname[0] == '\0')) tgt_varname = NULL;

  if (overwrite_config_count == 0) {

    yac_cadd_interp_stack_config_spmap(
      interp_stack_config_id, spread_distance, max_search_distance,
      weight_type, scale_type,
      src_sphere_radius, src_filename, src_varname, src_min_global_id,
      tgt_sphere_radius, tgt_filename, tgt_varname, tgt_min_global_id);

  } else {

    YAC_ASSERT(
      overwrite_config_ids,
      "ERROR(yac_cadd_interp_stack_config_spmap_f2c): "
      "missing overwrite configuration ids");

    int ext_spmap_config_id;
    yac_cget_ext_spmap_config(&ext_spmap_config_id);
    yac_cset_ext_spmap_config_spread_distance(
      ext_spmap_config_id, spread_distance);
    yac_cset_ext_spmap_config_max_search_distance(
      ext_spmap_config_id, max_search_distance);
    yac_cset_ext_spmap_config_weight_type(ext_spmap_config_id, weight_type);
    yac_cset_ext_spmap_config_scale_type(ext_spmap_config_id, scale_type);

    if (src_filename != NULL) {
      YAC_ASSERT_F(
        src_varname != NULL,
        "ERROR(yac_cadd_interp_stack_config_spmap_f2c): source file name "
        "\"%s\" was provided, but variable name is missing", src_filename);
      YAC_ASSERT_F(
        src_sphere_radius == YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT,
        "ERROR(yac_cadd_interp_stack_config_spmap_f2c): source file name "
        "\"%s\" was provided, but sphere radius is set as well", src_filename);
      yac_cset_ext_spmap_config_src_cell_area_config_file(
          ext_spmap_config_id, src_filename, src_varname, src_min_global_id);
    } else {
       yac_cset_ext_spmap_config_src_cell_area_config_yac(
         ext_spmap_config_id, src_sphere_radius);
    }

    if (tgt_filename != NULL) {
      YAC_ASSERT_F(
        tgt_varname != NULL,
        "ERROR(yac_cadd_interp_stack_config_spmap_f2c): target file name "
        "\"%s\" was provided, but variable name is missing", tgt_filename);
      YAC_ASSERT_F(
        tgt_sphere_radius == YAC_INTERP_SPMAP_SPHERE_RADIUS_DEFAULT,
        "ERROR(yac_cadd_interp_stack_config_spmap_f2c): target file name "
        "\"%s\" was provided, but sphere radius is set as well", tgt_filename);
      yac_cset_ext_spmap_config_tgt_cell_area_config_file(
          ext_spmap_config_id, tgt_filename, tgt_varname, tgt_min_global_id);
    } else {
       yac_cset_ext_spmap_config_tgt_cell_area_config_yac(
         ext_spmap_config_id, tgt_sphere_radius);
    }

    yac_cadd_interp_stack_config_spmap_ext(
      interp_stack_config_id, ext_spmap_config_id,
      overwrite_config_ids, overwrite_config_count);

    yac_cfree_ext_spmap_config(ext_spmap_config_id);
  }
}

void yac_cadd_interp_stack_config_hcsbb(int interp_stack_config_id) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_hcsbb(interp_stack_config);
}

void yac_cadd_interp_stack_config_user_file_2(
  int interp_stack_config_id, char const * filename,
  int on_missing_file, int on_succes) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  YAC_ASSERT(
    (on_missing_file == YAC_INTERP_FILE_MISSING_ERROR) ||
    (on_missing_file == YAC_INTERP_FILE_MISSING_CONT),
    "ERROR(yac_cadd_interp_stack_config_user_file_2):"
    "invalid on_missing_file value")

  YAC_ASSERT(
    (on_succes == YAC_INTERP_FILE_SUCCESS_STOP) ||
    (on_succes == YAC_INTERP_FILE_SUCCESS_CONT),
    "ERROR(yac_cadd_interp_stack_config_user_file_2):"
    "invalid on_succes value")

  yac_interp_stack_config_add_user_file(
    interp_stack_config, filename,
    (enum yac_interp_file_on_missing_file)on_missing_file,
    (enum yac_interp_file_on_success)on_succes);
}

void yac_cadd_interp_stack_config_user_file(
  int interp_stack_config_id, char const * filename) {

  yac_cadd_interp_stack_config_user_file_2(
    interp_stack_config_id, filename,
    YAC_INTERP_FILE_ON_MISSING_FILE_DEFAULT,
    YAC_INTERP_FILE_ON_SUCCESS_DEFAULT);
}

void yac_cadd_interp_stack_config_fixed(
  int interp_stack_config_id, double value) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_fixed(interp_stack_config, value);
}

void yac_cadd_interp_stack_config_check(
  int interp_stack_config_id, char const * constructor_key,
  char const * do_search_key) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_check(
    interp_stack_config, constructor_key, do_search_key);
}

void yac_cadd_interp_stack_config_creep(
  int interp_stack_config_id, int creep_distance) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_creep(interp_stack_config, creep_distance);
}

void yac_cadd_interp_stack_config_user_callback(
  int interp_stack_config_id, char const * func_compute_weights_key) {

  struct yac_interp_stack_config * interp_stack_config =
    yac_unique_id_to_pointer(
      interp_stack_config_id, "interp_stack_config_id");

  yac_interp_stack_config_add_user_callback(
    interp_stack_config, func_compute_weights_key);
}

/* ---------------------------------------------------------------------- */

void yac_cadd_compute_weights_callback(
  yac_func_compute_weights compute_weights_callback,
  void * user_data, char const * key) {

  yac_interp_method_callback_add_compute_weights_callback(
    compute_weights_callback, user_data, key);
}

/* ---------------------------------------------------------------------- */

static int yac_cget_interp_stack_config_from_string(
  char const * interp_stack_config, int parse_flags) {


  global_interp_stack_configs =
    xrealloc(
      global_interp_stack_configs,
      (num_global_interp_stack_configs + 1) *
      sizeof(*global_interp_stack_configs));

  global_interp_stack_configs[num_global_interp_stack_configs] =
    yac_yaml_parse_interp_stack_config_string(
      interp_stack_config, parse_flags);

  int interp_stack_config_id =
    yac_pointer_to_unique_id(
      global_interp_stack_configs[num_global_interp_stack_configs]);
  num_global_interp_stack_configs++;

  return interp_stack_config_id;
}

void yac_cget_interp_stack_config_from_string_yaml(
  char const * interp_stack_config, int * interp_stack_config_id) {

  *interp_stack_config_id =
    yac_cget_interp_stack_config_from_string(
      interp_stack_config, YAC_YAML_PARSER_DEFAULT);
}

void yac_cget_interp_stack_config_from_string_json(
  char const * interp_stack_config, int * interp_stack_config_id) {

  *interp_stack_config_id =
    yac_cget_interp_stack_config_from_string(
      interp_stack_config, YAC_YAML_PARSER_JSON_FORCE);
}
