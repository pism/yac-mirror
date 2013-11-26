#ifndef INTERPOLATION_METHOD_PATCH_H
#define INTERPOLATION_METHOD_PATCH_H

#include "interpolation_method.h"

/** \file interpolation_method_patch.h
 *  \brief patch recovery interpolation method
 *
 * cell interpolation method that searches for each target cell the overlapping
 * source cells which make up the patch. A polynomial fit is applied over the
 * which then is used to provide function values at any point within this patch.
 *
 */

enum interpolation_method_patch_mask_handing  {

   PATCH_NO_INTERP, //!< target cells for which one or more associated source
                    //!< cells are masked will not be interpolated
   PATCH_PARTIAL,   //!< if not all associated source cells are masked, the
                    //!< interpolated value will be determined by the contributions
                    //!< of the remaining cells
   PATCH_IGNORE,    //!< ignores the mask (this is the default)
};

/**
 * constructor for a interpolation method of type interpolation_method_patch
 * @param[in] search        global search object that is to be used for the interpolation
 * @param[in] field         sourcefield that is to be used for the interpolation
 * @param[in] polynom_order order of the polynom to be fitted
 * @param[in] gauss_order   gauss_order, is transferred into the number of gauss points per cell
 * @param[in] points_idx    which points set of the domain is to be used for the interpolation
 *
 */
struct interpolation_method *
new_interpolation_method_patch ( struct global_search * search,
                                 struct coupling_field * field,
                                 int polynom_order,
                                 int gauss_order,
                                 unsigned points_idx );

/**
 * constructor for a interpolation method of type interpolation_method_patch
 * @param[in] search        global search object that is to be used for the interpolation
 * @param[in] field         sourcefield that is to be used for the interpolation
 * @param[in] polynom_order order of the polynom to be fitted
 * @param[in] gauss_order   gauss_order, is transferred into the number of gauss points per cell
 * @param[in] mask_handling specifies how to handle masked source cells
 * @param[in] points_idx    which points set of the domain is to be used for the interpolation
 *
 */
struct interpolation_method *
new_interpolation_method_patch_mask ( struct global_search * search,
                                      struct coupling_field * field,
                                      int polynom_order,
                                      int gauss_order,
                                      unsigned points_idx,
                                      enum interpolation_method_patch_mask_handing mask_handling );

#endif // INTERPOLATION_METHOD_PATCH_H
