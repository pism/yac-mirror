#ifndef FIELDS_H
#define FIELDS_H

/** \file fields.h
  * \brief Structs and interfaces to defined coupling fields
  *
  *        For the coupling fields several types of action have to be stored
  *        like the type of interpolation chosen by the user, the time operation
  *        and results from the search.
 **/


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

struct coupling_field {

  // general field related information

  char * name;

  int local_comp_id;
  int global_comp_id;
  int global_field_id;
  int event_id;

  struct domain * domain;

  // multiple points per subdomain are required when the field data
  // is described by a set of functions that for example use
  // sampling points at the corners and edges (currently only one
  // "struct points" per subdomain is normally required)
  struct points *** points; //!< dimensions [subdomain idx][points idx]
  struct mask *** masks;    //!< dimensions [subdomain idx][points idx]
  unsigned num_pointsets;   //!< number of point indices

  // data exchange

  int *interpolation_id;

  int target_loc_size;
  int source_loc_size;

  struct target *target_locs;
  struct source *source_locs;

  // averaging and accumulation

  int time_accumulation_count;
  double ***send_field_acc;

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
unsigned get_num_points_per_subdomain(struct coupling_field field);

// destruction of fields

void free_field(struct coupling_field * cpl_field);

#endif // FIELDS_H
