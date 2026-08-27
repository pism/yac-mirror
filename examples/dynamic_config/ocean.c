// Copyright (c) 2024 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include <mpi.h>

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "yac.h"

/** \example ocean.c
 *  C model component of the dynamic_config example, which shows how a
 *  coupling configuration can be defined through the interface at run time
 *  instead of being read from a configuration file. The other components of
 *  that example are \ref atmosphere.F90 and \ref output_component.py.
 *
 *  Like every model component of this example, the ocean declares the couples
 *  of which it is the *target*: it knows which inputs it requires and where
 *  they come from, so it names them itself. The component that provides the
 *  data does not have to know about the couple at all - the atmosphere never
 *  mentions the two fields it sends here.
 *
 *  Defining these couples involves another component: they name a component,
 *  a grid and fields that live in a different executable, written in a
 *  different language. Only one component has to define a couple, and a
 *  couple is a property of the coupled system, not of the component that
 *  happens to define it.
 *
 *  Apart from that the ocean is passive: it reads no configuration file and
 *  it never calls \ref yac_csync_def, because it has nothing to look up in
 *  the definitions of the other components.
 *
 *  Not calling \ref yac_csync_def is legal. The synchronisation is collective
 *  for the whole coupled system, but a process is not required to reach it via
 *  \ref yac_csync_def, because \ref yac_cenddef performs it for any process
 *  that did not. A process that does call \ref yac_csync_def returns once
 *  every other process has reached either \ref yac_csync_def or
 *  \ref yac_cenddef.
 */

#define YAC_RAD (0.01745329251994329576923690768489) // M_PI / 180

#define COMP_NAME "ocean"
#define GRID_NAME "ocean_grid"

/* The coupling partner. These names are all this component needs to know
 * about the atmosphere; how and in which language the atmosphere is
 * implemented is irrelevant here. */
#define ATM_COMP_NAME "atmosphere"
#define ATM_GRID_NAME "atmosphere_grid"

/* This component exchanges once per second. */
#define COUPLING_TIMESTEP "1"
#define COUPLING_TIME_UNIT YAC_TIME_UNIT_SECOND

/* The number of time steps this component runs. The simulated period is
 * defined by the atmosphere; its last step falls exactly on the end date, so
 * YAC reports that exchange as YAC_ACTION_PUT_FOR_RESTART /
 * YAC_ACTION_GET_FOR_RESTART. */
enum {NUM_TIMESTEPS = 5};

/* Components normally compute first and exchange at the end of the time
 * step, so the data a put provides belongs to the beginning of the next one.
 * A lag of one time step on both sides of a couple tells YAC about that, by
 * advancing the coupling clock of both accordingly. */
enum {COUPLING_LAG = 1};

/* A global regular longitude-latitude grid at 4 degree resolution, with the
 * field data located at its corners. It is cyclic in longitude, so the
 * duplicate of the first meridian is not part of it. The resolution differs
 * from the one of the atmosphere on purpose, so that the couples actually
 * have something to interpolate. */
enum {
  NUM_LON = 90,
  NUM_LAT = 46,
  NUM_POINTS = NUM_LON * NUM_LAT
};

/* Constants of the toy physics below. The sea surface starts from a zonal
 * profile that is warm at the equator and cold at the poles. */
#define T_FREEZING (273.15)  // K
#define SST_RANGE (27.0)     // K
#define AIR_RANGE (25.0)     // K

/* Forward declarations; the definitions follow main. */

static void log_msg(char const * format, ...)
#ifdef __GNUC__
  __attribute__((format(printf, 1, 2)))
#endif
  ;
static char const * action_name(int action);
static int define_points(double * point_lat);
static void define_field(
  char const * field_name, int comp_id, int point_id, int * field_id);
static void define_input_couple(
  char const * field_name, int interp_stack_config_id);
static void define_couples(void);
static void compute(
  double * sst, double const * temperature, double const * precipitation);
static void put_field(
  int step, char const * field_name, int field_id, double * values);
static void get_field(
  int step, char const * field_name, int field_id, double * values);

int main(void) {

  MPI_Init(NULL, NULL);

  /* Initialisation of the definition phase.
   *   No configuration file is read, so the coupled system starts out with an
   *   empty coupling configuration. The simulated period is defined by the
   *   atmosphere on behalf of the whole coupled system; it only has to be
   *   defined once. */
  yac_cinit();
  yac_cdef_calendar(YAC_PROLEPTIC_GREGORIAN);

  /* Definition of the component. */
  int comp_id;
  yac_cdef_comp(COMP_NAME, &comp_id);

  /* No domain decomposition is applied: every process would define the whole
   * grid, so this component must run on a single process. A parallel version
   * would instead split the grid across the processes of comp_comm and define
   * only its local part below. */
  MPI_Comm comp_comm;
  yac_cget_comp_comm(comp_id, &comp_comm);
  int comp_size;
  MPI_Comm_size(comp_comm, &comp_size);
  MPI_Comm_free(&comp_comm);
  if (comp_size != 1) {
    log_msg("error: this component must run on a single process\n");
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
  }

  /* Definition of the grid and the point set. */
  double point_lat[NUM_POINTS];
  int point_id = define_points(point_lat);

  /* Definition of the fields provided and required by this component. */
  int sst_id, temperature_id, precipitation_id;
  define_field("sea_surface_temperature", comp_id, point_id, &sst_id);
  define_field("temperature", comp_id, point_id, &temperature_id);
  define_field("precipitation", comp_id, point_id, &precipitation_id);

  /* Definition of the couples this component is the target of. */
  define_couples();

  /* End of the definition phase.
   *   yac_csync_def is not called; see the description at the top of this
   *   file. */
  yac_cenddef();

  /* Initial state.
   *   temperature and precipitation are provided by the atmosphere, but the
   *   first exchange only happens at the end of the first time step, so
   *   there is nothing to receive before the loop. They are initialised here
   *   so that the first computation has something to work with. A real
   *   component would read these fields from its restart file instead, or
   *   add an exchange before the time loop. */
  double sst[NUM_POINTS];
  double temperature[NUM_POINTS];
  double precipitation[NUM_POINTS];
  for (int i = 0; i < NUM_POINTS; ++i) {
    double cos_lat = cos(point_lat[i]);
    sst[i] =                                    // own prognostic state
      T_FREEZING + SST_RANGE * cos_lat * cos_lat;
    temperature[i] = T_FREEZING + AIR_RANGE * cos_lat * cos_lat;
    precipitation[i] = 0.0;                     // m/s
  }

  /* Exchange phase.
   *   A model component knows its own schedule, so it simply runs its time
   *   loop. The generic output components of this example do not know it and
   *   iterate until YAC reports the last valid get instead. */
  for (int step = 1; step <= NUM_TIMESTEPS; ++step) {

    /* Computation of the time step, using the data received at the end of
     * the previous one. */
    compute(sst, temperature, precipitation);

    /* Coupling at the end of the time step. What is sent here belongs to the
     * beginning of the next time step, which is what COUPLING_LAG
     * expresses. */
    put_field(step, "sea_surface_temperature", sst_id, sst);
    get_field(step, "temperature", temperature_id, temperature);
    get_field(step, "precipitation", precipitation_id, precipitation);
  }

  yac_cfinalize();

  MPI_Finalize();

  return EXIT_SUCCESS;
}

/* Prefixes every message with the component name, because all components
 * write to the same terminal. */
static void log_msg(char const * format, ...) {

  va_list ap;
  va_start(ap, format);
  printf("%-16s ", COMP_NAME);
  vprintf(format, ap);
  va_end(ap);
  fflush(stdout);
}

/* Name of the action that yac_cput and yac_cget report in their info
 * argument. The YAC_ACTION_* symbols are external constants rather than
 * compile-time ones, so this cannot be a switch. */
static char const * action_name(int action) {

  if (action == YAC_ACTION_NONE) return "NONE";
  if (action == YAC_ACTION_REDUCTION) return "REDUCTION";
  if (action == YAC_ACTION_COUPLING) return "COUPLING";
  if (action == YAC_ACTION_GET_FOR_RESTART) return "GET_FOR_RESTART";
  if (action == YAC_ACTION_PUT_FOR_RESTART) return "PUT_FOR_RESTART";
  if (action == YAC_ACTION_OUT_OF_BOUND) return "OUT_OF_BOUND";
  return "UNKNOWN";
}

/* Registers the global grid of this component together with the point set the
 * field data is located at, and reports the latitude of every point in the
 * order in which YAC expects the field data: longitude varies fastest. Only
 * the point id is returned, because the grid id is not needed any further in
 * this example. */
static int define_points(double * point_lat) {

  double lon[NUM_LON], lat[NUM_LAT];
  for (int i = 0; i < NUM_LON; ++i)
    lon[i] = (-180.0 + 360.0 * (double)i / (double)NUM_LON) * YAC_RAD;
  for (int j = 0; j < NUM_LAT; ++j)
    lat[j] = (-90.0 + 180.0 * (double)j / (double)(NUM_LAT - 1)) * YAC_RAD;

  int num_vertices[2] = {NUM_LON, NUM_LAT};
  int cyclic[2] = {1, 0};   // cyclic in longitude

  int grid_id, point_id;
  yac_cdef_grid_reg2d(
    GRID_NAME, num_vertices, cyclic, lon, lat, &grid_id);
  yac_cdef_points_reg2d(
    grid_id, num_vertices, YAC_LOCATION_CORNER, lon, lat, &point_id);

  for (int j = 0; j < NUM_LAT; ++j)
    for (int i = 0; i < NUM_LON; ++i)
      point_lat[j * NUM_LON + i] = lat[j];

  return point_id;
}

/* Registers one field of this component on the given point set. */
static void define_field(
  char const * field_name, int comp_id, int point_id, int * field_id) {

  yac_cdef_field(
    field_name, comp_id, &point_id, 1, 1, COUPLING_TIMESTEP,
    COUPLING_TIME_UNIT, field_id);
}

/* Defines one couple in which this component is the target. The atmosphere
 * provides all input fields of the ocean. */
static void define_input_couple(
  char const * field_name, int interp_stack_config_id) {

  log_msg(
    "defining couple %s::%s -> %s::%s\n",
    ATM_COMP_NAME, field_name, COMP_NAME, field_name);

  yac_cdef_couple(
    ATM_COMP_NAME, ATM_GRID_NAME, field_name, // source
    COMP_NAME, GRID_NAME, field_name,         // target
    COUPLING_TIMESTEP, COUPLING_TIME_UNIT, YAC_REDUCTION_TIME_AVERAGE,
    interp_stack_config_id, COUPLING_LAG, COUPLING_LAG);
}

/* Defines the couples this component is the target of.
 *
 * A couple involves two components, but only one of them has to define it;
 * the definition is distributed to the whole coupled system by the next
 * synchronisation. The source component (the atmosphere) never mentions
 * these couples. */
static void define_couples(void) {

  /* Nearest neighbour is sufficient here, because all components in this
   * example use identical grids. */
  int interp_stack_config_id;
  yac_cget_interp_stack_config(&interp_stack_config_id);
  yac_cadd_interp_stack_config_nnn(
    interp_stack_config_id, YAC_NNN_AVG, 1, 0.0, 1.0);

  define_input_couple("temperature", interp_stack_config_id);
  define_input_couple("precipitation", interp_stack_config_id);

  yac_cfree_interp_stack_config(interp_stack_config_id);
}

/* Stand-in for what a real ocean would do in a time step.
 *
 * The sea surface relaxes towards the air temperature the atmosphere
 * provided and is cooled by its precipitation. This has no physical ambition
 * whatsoever; it exists so that the received fields are actually used and
 * the effect of the coupling is visible in the output. */
static void compute(
  double * sst, double const * temperature, double const * precipitation) {

  double const relaxation = 0.1;
  double const freshening = 100.0;

  for (int i = 0; i < NUM_POINTS; ++i)
    sst[i] +=
      relaxation * (temperature[i] - sst[i]) - freshening * precipitation[i];
}

/* Sends one field of this component. */
static void put_field(
  int step, char const * field_name, int field_id, double * values) {

  double * point_set[1] = {values};
  double ** collection[1] = {point_set};
  int info, ierr;
  yac_cput(field_id, 1, collection, &info, &ierr);

  log_msg(
    "step %d put %-26s action=%-15s ierr=%d data[0]=%12.6f\n",
    step, field_name, action_name(info), ierr, values[0]);
}

/* Receives one field of this component. An action of NONE means that no
 * exchange is due, in which case values keeps what it held before. */
static void get_field(
  int step, char const * field_name, int field_id, double * values) {

  double * collection[1] = {values};
  int info, ierr;
  yac_cget(field_id, 1, collection, &info, &ierr);

  log_msg(
    "step %d got %-26s action=%-15s ierr=%d data[0]=%12.6f\n",
    step, field_name, action_name(info), ierr, values[0]);
}
