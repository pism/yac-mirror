#include "interpolation.h"
#include "avg_interpolation.h"
#include "wavg_interpolation.h"

void init_interpolation (struct interpolation * interpolation,
                         struct grid src_grid, struct grid tgt_grid,
                         struct const_dep_list deps,
                         enum interpolation_type type) {

   switch (type) {

      case (AVERAGE) :
         interpolation->type = type;
         init_avg_interpolation(&(interpolation->type_dep_data.avg), deps);
         break;
      case (WAVERAGE) :
         interpolation->type = type;
         init_wavg_interpolation(&(interpolation->type_dep_data.wavg),
                                 src_grid, tgt_grid, deps);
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

      case (WAVERAGE):
         do_wavg_interpolation(interpolation.type_dep_data.wavg,
                               src_data_points, tgt_data_points);
         break;

      default:
         //TODO: requires error handling
         break;
   }
}