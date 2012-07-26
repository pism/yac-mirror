#ifndef MASK_H
#define MASK_H

#include "points.h"

/** \example test_mask.c
 * This shows how to work with struct mask.
 */

/** \file mask.h
  * \brief Mask data structure
  *
 **/

struct mask {

   unsigned * mask; //!< array that contains entry for each data point on
                    //!< the grid (!= 0 => points is masked)
};

/**
  * initialises mask data structur
  * @param[in,out] mask        mask data structur that is to be initialised
  * @param[in]     mask_values contains for each point the mask value
  * @param[in]     points      points set the mask is associated with
  */
void init_mask(struct mask * mask, unsigned const * mask_values,
               struct points * points);

/**
 * frees all memory associated with the given mask object
 * @param[in] mask
 */
void free_mask(struct mask * mask);

#endif // MASK_H
