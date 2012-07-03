#include <stdlib.h>

#include "interpolation_method.h"
#include "interpolation_method_fixed.h"
#include "interpolation_plan.h"
#include "communicator.h"

static void
do_search_interpolation_method_fixed(struct interpolation_method ** method,
                                     struct interpolation_plan_element ** plan_stack,
                                     int * global_ids, double * x_coordinates,
                                     double * y_coordinates, unsigned num_points,
                                     unsigned * num_interpolated_points,
                                     struct interpolation_method_data_request * data_request);
static void 
enddef_interpolation_method_fixed(struct interpolation_method ** method);
static void 
get_source_exchance_data_interpolation_method_fixed(
   struct interpolation_method ** method,
   struct interpolation_method_data_request ** data_request);
void free_interpolation_method_fixed(struct interpolation_method * method);
static struct global_search const *
get_global_search(struct interpolation_method * method);
static void
set_finish_callback(struct interpolation_method * method,
                    void (*callback)(void * user_data),
                    void * user_data);

static struct interpolation_method_vtable
   interpolation_method_fixed_vtable = {do_search_interpolation_method_fixed,
                                        enddef_interpolation_method_fixed,
                                        get_source_exchance_data_interpolation_method_fixed,
                                        free_interpolation_method_fixed,
                                        get_global_search,
                                        set_finish_callback};

struct interpolation_method_fixed {

   struct interpolation_method_vtable * vtable;
   void (*finish_callback)(void * user_data);
   void * finish_user_data;
   struct global_search * search;
   double fixed_value;
   struct communicator * comm;
   struct interpolation_method_data_request * data_request;
};

struct interpolation_method *
new_interpolation_method_fixed(double fixed_value,
                               struct global_search * search,
                               struct communicator * comm) {

   struct interpolation_method_fixed * method;

   method = malloc(1 * sizeof(*method));

   method->fixed_value = fixed_value;
   method->search = search;
   method->comm = comm;
   method->vtable = &interpolation_method_fixed_vtable;
   method->finish_callback = NULL;
   method->finish_user_data = NULL;

   return (struct interpolation_method *)method;
}

struct search_data_fixed {

   struct interpolation_method ** method_stack;
   struct interpolation_plan_element ** plan_stack;

   int * global_ids;
   double * x_coordinates;
   double * y_coordinates;
   unsigned num_points;
   unsigned * num_interpolated_points;
};

static void do_search_continue_fixed(void * user_data,
                                     int * global_ids_to_remove,
                                     unsigned num_global_ids) {

   struct search_data_fixed * data;

   data = user_data;

   unsigned i, j, new_num_points, new_num_interpolated_points;

   if (num_global_ids > 0) {

      new_num_interpolated_points = *(data->num_interpolated_points);

      // remove points from global ids array, that are interpolated by
      // other source processes
      for (i = 0, new_num_points = 0; i < data->num_points; ++i) {

         for (j = 0; j < num_global_ids; ++j)
            if (global_ids_to_remove[j] == data->global_ids[i])
               break;

         // if the current point is not to be removed
         if (j >= num_global_ids) {

            if (i == new_num_points) {
               ++new_num_points;
               continue;
            }

            data->global_ids[new_num_points] = data->global_ids[i];
            data->x_coordinates[new_num_points] = data->x_coordinates[i];
            data->y_coordinates[new_num_points] = data->y_coordinates[i];

            ++new_num_points;

         } else if (i < *(data->num_interpolated_points))
            --new_num_interpolated_points;
      }

      *(data->num_interpolated_points) = new_num_interpolated_points;
      data->num_points = new_num_points;
   }

   struct interpolation_method_fixed * method_fixed;

   method_fixed = (struct interpolation_method_fixed*)data->method_stack[0];

   // generate interpolation plan
   if (data->num_interpolated_points > 0) {

      // generate a plan to execute the interpolation
      struct interpolation_plan_element * plan;

      plan = malloc(1 * sizeof(*plan));

      init_interpolation_plan_element_fixed(plan, *(data->num_interpolated_points),
                                    method_fixed->fixed_value);

      data->plan_stack[0] = plan;
      data->plan_stack++;
   }

   // call the do search interpolation_method for the next method
   // however, there are no points left
   if (data->method_stack[1] != NULL)
      data->method_stack[1]->vtable->do_search(
         data->method_stack+1, data->plan_stack, NULL, NULL, NULL, 0,
         data->num_interpolated_points+1, method_fixed->data_request+1);

   free(data);

   if (method_fixed->finish_callback != NULL)
      method_fixed->finish_callback(method_fixed->finish_user_data);
}

static void
do_search_interpolation_method_fixed(struct interpolation_method ** method,
                                     struct interpolation_plan_element ** plan_stack,
                                     int * global_ids, double * x_coordinates,
                                     double * y_coordinates, unsigned num_points,
                                     unsigned * num_interpolated_points,
                                     struct interpolation_method_data_request * data_request) {

   struct interpolation_method_fixed * method_fixed;

   method_fixed = (struct interpolation_method_fixed *)(method[0]);
   method_fixed->data_request = data_request;

   // we can process all points
   *num_interpolated_points = num_points;

   // we do not need to send or receive any points
   data_request->num_corner_points = 0;
   data_request->num_cell_points = 0;
   data_request->num_edge_points = 0;
   data_request->global_corner_ids = NULL;
   data_request->global_cell_ids = NULL;
   data_request->global_edge_ids = NULL;
   data_request->corner_ranks = NULL;
   data_request->cell_ranks = NULL;
   data_request->edge_ranks = NULL;

   struct search_data_fixed * data;

   data = malloc(1 * sizeof(*data));

   data->method_stack = method;
   data->plan_stack = plan_stack;
   data->global_ids = global_ids;
   data->x_coordinates = x_coordinates;
   data->y_coordinates = y_coordinates;
   data->num_points = num_points;
   data->num_interpolated_points = num_interpolated_points;

   // exchange results with other source processes
   exchange_results_init(method[0], global_ids, *num_interpolated_points,
                         num_points, method_fixed->comm,
                         do_search_continue_fixed, data);

   return;
}

static void
enddef_interpolation_method_fixed(struct interpolation_method ** method) {

   struct interpolation_method_fixed * method_fixed;

   method_fixed = (struct interpolation_method_fixed *)(method[0]);

   exchange_results_finish(method[0], method_fixed->comm);

   if (method[1] != NULL)
      method[1]->vtable->enddef(method + 1);
}

static void
get_source_exchance_data_interpolation_method_fixed(
   struct interpolation_method ** method,
   struct interpolation_method_data_request ** data_request) {

   struct interpolation_method_fixed * method_fixed;

   method_fixed = (struct interpolation_method_fixed *)(method[0]);

   *data_request = method_fixed->data_request;
   method_fixed->data_request = NULL;
}

void free_interpolation_method_fixed(struct interpolation_method * method) {

   free(method);
}

static struct global_search const *
get_global_search(struct interpolation_method * method) {

   return ((struct interpolation_method_fixed*)(method))->search;
}

 static void
 set_finish_callback(struct interpolation_method * method,
                     void (*callback)(void * user_data),
                     void * user_data) {

   struct interpolation_method_fixed * method_fixed;

   method_fixed = (struct interpolation_method_fixed*)method;

   method_fixed->finish_callback = callback;
   method_fixed->finish_user_data = user_data;
}