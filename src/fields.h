/**
 * @file fields.c
 * @brief Structs and interfaces to defined coupling fields
 *
 * For the coupling fields several types of action have to be stored
 * like the type of interpolation chosen by the user, the time operation
 * and results from the search.
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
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
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */

#ifndef FIELDS_H
#define FIELDS_H


#include "mask.h"
#include "points.h"
#include "domain.h"

// general coupling field struct

struct target {
  int source_rank;
  int source_list_len;
  int *source_list;
  int offset;
};

struct source {
  int target_rank;
  int source_list_len;
  int * source_list;
};

enum field_exchange_type {
  NOTHING,
  SOURCE,
  TARGET,
};

// forward declaration
struct field_interpolation;

struct coupling_field {

  // general field related information

  char * name;

  int local_comp_id;
  int global_comp_id;
  int global_field_id;

  struct domain * domain;

  // multiple points per subdomain are required when the field data
  // is described by a set of functions that for example use
  // sampling points at the corners and edges (currently only one
  // "struct points" per subdomain is normally required)
  struct points *** points; //!< dimensions [subdomain idx][points idx]
  struct mask *** masks;    //!< dimensions [subdomain idx][points idx]
  unsigned num_pointsets;   //!< number of point indices

  // data exchange

  int exchange_type;

  union {
    struct {
      struct {
        int event_id;
        struct field_interpolation * interpolation;
        int time_accumulation_count;
        double ***send_field_acc;
      } * puts;
      unsigned num_puts;
    } put;
    struct {
      int event_id;
      struct field_interpolation * interpolation;
    } get;
  } exchange_data;
};

// initialisation of fields

void init_coupling_field(struct coupling_field * cpl_field, char * field_name,
                         const int local_comp_id,
                         struct domain * domain, struct points *** points,
                         struct mask *** masks, unsigned num_pointsets);

/**
 * gets the number of points sets per subdomain (it is assumes that all subdomains
 * have the same number of points sets, in the same order(in respect to their
 * location type))
 * @param[in] field
 * @return number of points sets per subdomain
 */
unsigned get_num_pointsets(struct coupling_field field);

/**
 * gets the name of the coupling field
 * @param[in] field
 * @return name of the coupling field
 */
const char * get_coupling_field_name(struct coupling_field * field);

/**
 * sets the put operation for the coupling field
 * @param[in,out] field
 * @param[in]     event_id      event id of the operation
 * @param[in]     interpolation interpolation to be executed
 * @remarks the coupling field takes control of the input data, it will be
 *          free/deleted by the coupling field
 */
void set_coupling_field_put(struct coupling_field * field, int event_id,
                            struct field_interpolation * interpolation);

/**
 * set the get operation for the coupling field
 * @param[in,out] field
 * @param[in]     event_id      event id of the operation
 * @param[in]     interpolation interpolation to be executed
 * @remarks the coupling field takes control of the input data, it will be
 *          free/deleted by the coupling field
 */
void set_coupling_field_get(struct coupling_field * field, int event_id,
                            struct field_interpolation * interpolation);

// destruction of fields

void free_field(struct coupling_field * cpl_field);

#endif // FIELDS_H
