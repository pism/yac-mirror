#ifndef INTERPOLATION_METHOD_AVG_H
#define INTERPOLATION_METHOD_AVG_H

#include "interpolation_method.h"

enum interpolation_method_avg_mask_handing  {

   AVG_NO_INTERP, //!< target points for which one or more associated target
                  //!< points are masked will not be interpolated
   AVG_PARTIAL,   //!< if not all associated source points are masked, the
                  //!< interpolated value will be computed by the average of
                  //!< of the remaining points
   AVG_IGNORE,    //!< ignores the mask (this is the default)
};

struct interpolation_method *
new_interpolation_method_avg(struct global_search * search,
                             struct coupling_field * field);

struct interpolation_method *
new_interpolation_method_avg_mask(struct global_search * search,
                                  struct coupling_field * field,
                                  enum interpolation_method_avg_mask_handing mask_handling);

#endif // INTERPOLATION_METHOD_AVG_H
