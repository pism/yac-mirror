#ifndef INTERPOLATION_METHOD_CONSERV_H
#define INTERPOLATION_METHOD_CONSERV_H

#include "interpolation_method.h"

/** \file interpolation_method_conserv.h
 *  \brief 1st order conservative interpolation method
 *
 * cell interpolation method that searches for each target cell the overlapping
 * source cells. Polygon intersections are determined and partial areas are 
 * calculated. The target value is determined by adding up the partial contributions
 * from each overlapping source cell. Weights are provided as partial areas nomalised
 * by the target cell area.
 *
 * Currently it is assumend that the first struct points of each subdomain is of type
 * CELL. This is used for the interpolation.
 */

enum interpolation_method_conserv_mask_handing  {

   CONSERV_NO_INTERP, //!< target cells for which one or more associated source
                      //!< cells are masked will not be interpolated
   CONSERV_PARTIAL,   //!< if not all associated source cells are masked, the
                      //!< interpolated value will be detetermined by the contributions
                      //!< of the remaining cells
   CONSERV_IGNORE,    //!< ignores the mask (this is the default)
};

/**
 * constructor for a interpolation method of type interpolation_method_conserv
 * @param[in] search     global search object that is to be used for the interpolation
 * @param[in] field      sourcefield that is to be used for the interpolation
 * @param[in] points_idx which points set of the domain is to be used for the
 *                       interpolation
 */
struct interpolation_method *
new_interpolation_method_conserv ( struct global_search * search,
                                   struct coupling_field * field,
                                   unsigned points_idx );

/**
 * constructor for a interpolation method of type interpolation_method_conserv
 * @param[in] search        global search object that is to be used for the interpolation
 * @param[in] field         sourcefield that is to be used for the interpolation
 * @param[in] mask_handling specifies how to handle masked source cells
 * @param[in] points_idx    which points set of the domain is to be used for the
 *                          interpolation
 */
struct interpolation_method *
new_interpolation_method_conserv_mask ( struct global_search * search,
                                        struct coupling_field * field,
                                        unsigned points_idx,
                                        enum interpolation_method_conserv_mask_handing mask_handling );

#endif // INTERPOLATION_METHOD_CONSERV_H
