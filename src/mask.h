#ifndef MASK_H
#define MASK_H

#include "dep_list.h"
#include "grid.h"
#include "points.h"
#include "interpolation.h"

/** \example test_mask.c
 * This shows how to work with struct mask.
 */

/** \file mask.h
  * \brief Structs and interfaces for masks
  *
 **/

enum mask_handling {

   PARTIAL_NO, //!< target points for which at least one but not all associated source
               //!< points are masked get the value of the remaining none masked source
               //!< points
               //!< target points for which all associated source points are masked keep
               //!< their initial value
               //!< (this option works for target grids, but is in this case the same as
               //!< NOVALUE)
   PARTIAL_UN, //!< same as PARITIAL_NO but:
               //!< target points for which all associated source points are masked get the
               //!< undef value, which is set by set_undef_value (default is DBL_MAX)
               //!< (this option works for target grids, but is in this case the same as
               //!< UNDEF)
   NOVALUE, //!< target points for which at least one source point is masked keep
            //!< their initial value
   UNDEF, //!< target points for which at least one source point is masked get
          //!< the undef value, which is set by set_undef_value (default is DBL_MAX)
   NEARNEIGH,  //!< target points for which at least one source point is masked get
               //!< the value of the nearest non mask point
   TNEARNEIGH, //!< target points for which at least one source point is masked get
               //!< the weightened average of the remaining non mask source points, if
               //!< all associated source points are masked it gets the undef value,
               //!< which is set by set_undef_value (default is DBL_MAX)
};

enum mask_type {
   SOURCE,
   TARGET
};

struct mask {

   enum location location;

   unsigned const * mask; //!< array that contains entry for each data point on
                          //!< the grid (!= 0 => points is masked)

   enum mask_type type;

   double undef_value;
};

/** \brief different versions for initialising a mask
 **/
void init_mask (struct mask * mask, enum mask_type type,
                enum location location, unsigned const * points);
      //!< initialises mask data structur
      //!< points contains an entry for every point o the grid
      //!< points[n] != 0 => point n is masked

/** \brief adjust the interpolation results in "interpolation" according to the provided mask data
 **/
void apply_mask(struct mask mask, enum mask_handling handling, struct points src_points,
                unsigned source_point_assembly_index, struct points tgt_points,
                struct interpolation * interpolation);

void set_undef_value(struct mask * mask, double undef);

#endif // MASK_H
