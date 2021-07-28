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

#ifndef FIELDS_H
#define FIELDS_H

#include "grid.h"
#include "dist_grid.h"
#include "interp_grid.h"
#include "component.h"

// general coupling field struct

enum yac_field_exchange_type {
  NOTHING = 0,
  SOURCE  = 1,
  TARGET  = 2,
};

// forward declaration

struct coupling_field;
struct interpolation;

// generation of a field

/**
 * Constructs a coupling field
 *
 * @param[in] field_name        name of the coupling field
 * @param[in] component         component
 * @param[in] grid              grid
 * @param[in] interp_fields     interpolation fields
 * @param[in] num_interp_fields number of entries in interp_fields
 */
struct coupling_field *
yac_coupling_field_new(char const * field_name, struct component * component,
                       struct yac_basic_grid * grid,
                       struct interp_field * interp_fields,
                       unsigned num_interp_fields);

/**
 * Sets the number of vertical levels or bundles for a field. This info
 * is comming from the coupling.xml file and is only available if the
 * field is selected for coupling in the xml config fiĺe.
 *
 * @param[in] field
 * @param[in] collection_size of the field as specified in coupling.xml
 */
void yac_set_coupling_field_collection_size(
  struct coupling_field * field, unsigned collection_size);

/**
 * gets the number of vertical levels or bundles for a field. This info
 * is comming from the coupling.xml file and is only available if the
 * field is selected for coupling in the xml config fiĺe.
 *
 * @param[in] field
 * @return collection size of the field as specified in coupling.xml
 */
unsigned yac_get_coupling_field_collection_size(
  struct coupling_field * field);

/**
 * gets the name of the coupling field
 * @param[in] field
 * @return name of the coupling field
 */
const char * yac_get_coupling_field_name(struct coupling_field * field);

/**
 * gets the component of the coupling field
 * @param[in] field
 * @return component
 */
struct component * yac_get_coupling_field_component(
  struct coupling_field * field);

/**
 * gets the global component id of the coupling field
 * @param[in] field
 * @return global component id
 */
int yac_get_coupling_field_global_comp_id(struct coupling_field * field);

/**
 * gets the global grid id of the coupling field
 * @param[in] field
 * @return global grid id
 */
int yac_get_coupling_field_global_grid_id(struct coupling_field * field);

/**
 * gets the grid_data of the coupling field
 * @param[in] field
 * @return basic grid data of the coupling field
 */
struct yac_basic_grid * yac_coupling_field_get_basic_grid(
  struct coupling_field * field);

/**
 * get point set data location
 * @param[in] field
 * @param[in] points_idx index of point set
 * @return data location of requested point set
 */
enum yac_location
yac_get_coupling_field_pointset_location(struct coupling_field * field,
                                         unsigned points_idx);

/**
 * gets the interpolation fields of the coupling field
 * @param[in] field
 * @return interpolation fields
 * @remarks dimensions: [point set idx]
 */
struct interp_field const * yac_coupling_field_get_interp_fields(
  struct coupling_field * field);

/**
 * gets the number of interpolation fields of the coupling field
 * @param[in] field
 * @return number of interpolation fields
 */
size_t yac_coupling_field_get_num_interp_fields(struct coupling_field * field);

/**
 * gets the number of points in the grids associated with the coupling field
 * @param[in] field
 * @param[in] location
 * @return number of grid points
 */
size_t yac_coupling_field_get_data_size(
  struct coupling_field * field, enum yac_location location);

/**
 * gets the exchange type of the coupling field
 * @param[in] field
 * @return exchange type of the coupling field
 */
enum yac_field_exchange_type
yac_get_coupling_field_exchange_type(struct coupling_field * field);

/**
 * gets the number of put operations of the coupling field
 * @param[in] field
 * @return number of put operations of the coupling field
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 */
unsigned yac_get_coupling_field_num_puts(struct coupling_field * field);

/**
 * gets the event id of a specified put operation
 * @param[in] field
 * @param[in] put_idx index of the put operation
 * @return event id of specified put operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @see get_coupling_field_num_puts
 */
int yac_get_coupling_field_put_op_event_id(struct coupling_field * field,
                                           unsigned put_idx);

/**
 * gets the field interpolation of a specified put operation
 * @param[in] field
 * @param[in] put_idx index of the put operation
 * @return field interpolation of specified put operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @see get_coupling_field_num_puts
 */
struct interpolation *
yac_get_coupling_field_put_op_interpolation(struct coupling_field * field,
                                            unsigned put_idx);

/**
 * gets the send field accumulator of a specified put operation
 * @param[in] field
 * @param[in] put_idx index of the put operation
 * @return send field accumulator accumulator of specified put operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @remarks when this routine is called the first time for a put operation
 *          it will be allocated and initialised with zeros
 * @see get_coupling_field_num_puts
 */
double ***
yac_get_coupling_field_put_op_send_field_acc(struct coupling_field * field,
                                             unsigned put_idx);

/**
 * initialises the send field accumulator of a specified put operation
 * @param[in] field
 * @param[in] put_idx    index of the put operation
 * @param[in] init_value value that is to be used for the initialisation of the
 *                       send field accumulator
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @see get_coupling_field_num_puts
 */
void
yac_init_coupling_field_put_op_send_field_acc(struct coupling_field * field,
                                              unsigned put_idx,
                                              double init_value);

/**
 * gets the time accumulation count of a specified put operation
 * @param[in] field
 * @param[in] put_idx    index of the put operation
 * @return time accumulation count of specified put operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @see get_coupling_field_num_puts
 */
int
yac_get_coupling_field_put_op_time_accumulation_count(struct coupling_field * field,
                                                      unsigned put_idx);

/**
 * sets the time accumulation count of a specified put operation
 * @param[in] field
 * @param[in] put_idx index of the put operation
 * @param[in] count   new time accumulation count
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than SOURCE yields
 *          undefined results
 * @see get_coupling_field_num_puts
 */
void
yac_set_coupling_field_put_op_time_accumulation_count(struct coupling_field * field,
                                                      unsigned put_idx,
                                                      int count);

/**
 * gets the event id of the get operation
 * @param[in] field
 * @return event id of the get operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than TARGET yields
 *          undefined results
 */
int yac_get_coupling_field_get_op_event_id(struct coupling_field * field);

/**
 * gets the field interpolation of the get operation
 * @param[in] field
 * @return field interpolation of the get operation
 * @remarks calling this routine for a coupling field that
 *          has a different exchange type than TARGET yields
 *          undefined results
 */
struct interpolation *
yac_get_coupling_field_get_op_interpolation(struct coupling_field * field);

/**
 * sets the put operation for the coupling field
 * @param[in,out] field
 * @param[in]     event_id      event id of the operation
 * @param[in]     interpolation interpolation to be executed
 * @remarks the coupling field takes control of the input data, it will be
 *          free/deleted by the coupling field
 */
void yac_set_coupling_field_put_op(struct coupling_field * field, int event_id,
                                   struct interpolation * interpolation);

/**
 * set the get operation for the coupling field
 * @param[in,out] field
 * @param[in]     event_id      event id of the operation
 * @param[in]     interpolation interpolation to be executed
 * @remarks the coupling field takes control of the input data, it will be
 *          free/deleted by the coupling field
 */
void yac_set_coupling_field_get_op(struct coupling_field * field, int event_id,
                                   struct interpolation * interpolation);

// destruction of fields
void yac_coupling_field_delete(struct coupling_field * cpl_field);

#endif // FIELDS_H

