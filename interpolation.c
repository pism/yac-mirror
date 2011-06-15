#include "interpolation.h"
#include "avg_interpolation.h"

void init_interpolation (struct interpolation * interpolation,
                         struct grid src_grid, struct grid tgt_grid,
                         struct const_dep_list deps,
                         enum interpolation_type type) {

   switch (type) {

      case (AVERAGE) :
         interpolation->type = type;
         init_avg_interpolation(&(interpolation->type_dep_data.avg), deps);
         break;
      default:
         //TODO: requires error handling
         break;
   };
}


void do_interpolation (struct interpolation interpolation,
                       double * src_data_points,
                       double * tgt_data_points) {

   switch (interpolation.type) {

      case (AVERAGE):
         do_avg_interpolation(interpolation.type_dep_data.avg,
                              src_data_points, tgt_data_points);
         break;

      default:
         //TODO: requires error handling
         break;
   }
}