#ifndef FIELD_INTERPOLATION_H
#define FIELD_INTERPOLATION_H

#include "fields.h"
#include "communicator.h"
#include "interpolation.h"
#include "interpolation_method.h"
#include "interpolation_plan.h"
#include "global_search.h"

/** \example test_field_interpolation.c
 * This shows how to use the field interpolation routines.
 */

/** \example test_field_interpolation_parallel.c
 * This contains a parallel example for the usage of field interpolation. The
 * example uses two source and two target processes.
 */

struct field_interpolation_tags {

   unsigned interpolation_results_send;
   unsigned interpolation_results_recv;
   unsigned interpolation_point_data_send;
   unsigned interpolation_point_data_recv;
   unsigned interpolation_point_data_header_send;
   unsigned interpolation_point_data_header_recv;
   unsigned interpolation_halo_send;
   unsigned interpolation_halo_recv;
   unsigned interpolation_halo_data_send;
   unsigned interpolation_halo_data_recv;
   unsigned interpolation_halo_exchange_send;
   unsigned interpolation_halo_exchange_recv;
   unsigned interpolation_put;
   unsigned interpolation_get;
};

/**
 * request from target processes for data that needs to be interpolated
 */
struct field_interpolation_request {

   double * x_coordinates;
   double * y_coordinates;
   int * global_ids;
   unsigned num_points;

   enum location point_location;

   unsigned rank;
};

struct field_interpolation {

   struct communicator * comm;

   struct coupling_field * field;

   struct global_search * search;

   char * other_field_name;

   unsigned is_source; //!< local domain is the source for the interpolation
   unsigned is_target; //!< local domain is the target for the interpolation

   struct field_interpolation_tags tags;

   // data required by the source side

   struct interpolation_method ** methods;
   struct interpolation_plan_element ** plans;
   unsigned num_interpolation_methods;
   unsigned * num_interpolated_points_per_method;
   unsigned total_num_interpolated_points;

   struct field_interpolation_request * target_requests;
   unsigned num_target_requests;
   unsigned num_open_target_requests;

   int * collected_global_ids;       //!< global ids of all target points that are to be
                                     //!< interpolated
   double * collected_x_coordinates; //!< x coordinates of all target points that are to
                                     //!< be interpolated
   double * collected_y_coordinates; //!< y coordinates of all target points that are to
                                     //!< be interpolated
   unsigned total_num_points;        //!< total number of target points that are to be
                                     //!< interpolated

   struct {
      unsigned subdomain_idx;
      unsigned points_set_idx;
      unsigned local_id;
   } * halo_send_points;
   struct {
      unsigned position;
      unsigned points_set_idx;
   } * halo_recv_points;
   unsigned * num_halo_send_points_per_msg,
            * num_halo_recv_points_per_msg,
            * num_halo_recv_points_per_points_set;
   unsigned * halo_send_ranks, * halo_recv_ranks;
   unsigned num_halo_send_messages, num_halo_recv_messages;

   struct dep_list send_list; //!< contains for each target process, that gets interpolated
                              //!< points from this process, the points from the array, 
                              //!< that is returned by
                              //!< \ref execute_interpolation_plan_element, that need to
                              //!< be sent in the put operation
                              //!<
                              //!< \todo this should be replace by a better communication scheme/library (e.g. yaxt)
   unsigned * send_ranks;     //!< target process ranks for the messages in send_list
   unsigned max_send_buffer_size;

   // data required by the target side

   unsigned num_open_result_requests;

   struct dep_list * recv_list; //!< contains for each source process that interpolates
                                //!< points for the local process the positions where to
                                //!< copy the interpolated points in a get operation
                                //!< (dimension [#message]; element in recv_list = domain)
   unsigned num_recv_messages;  //!< number of message to receive in a get operation
   unsigned * recv_ranks;       //!< source process ranks for the messages in recv_list
   unsigned max_recv_buffer_size;
};

/**
 * initiates a field interpolation
 * @param[out] interpolation
 * @param[in]  field            coupling field the is to be interpolated/is to be used
 *                              for interpolating
 * @param[in]  search           global search data that is to be used for the
 *                              interpolation
 * @param[in]  other_field_name name of partner field
 * @param[in]  is_source        is the local process the source for the interpolation
 * @param[in]  is_target        is the local process the target for the interpolation
 * @param[in]  methods          interpolation methods that are to be used for the
 *                              interpolation
 *
 * \remarks - a process can be source and target
 *          - methods argument is ignored on processes that are no source
 * \remarks - for target processes it is assumed that the first struct points of
 *            each subdomain is to be interpolated
 */
void init_field_interpolation(struct field_interpolation * interpolation,
                              struct coupling_field * field,
                              struct global_search * search,
                              char * other_field_name,
                              unsigned is_source, unsigned is_target,
                              struct interpolation_method ** methods);

void enddef_field_interpolation(struct field_interpolation * interpolation);

// dimensions of data: [subdomain idx][points set idx]
void put_field(struct field_interpolation * interpolation, double *** data);
void get_field(struct field_interpolation * interpolation, double ** data);

void free_field_interpolation(struct field_interpolation * interpolation);

#endif // FIELD_INTERPOLATION_H
