/**
 * @file test_interpolation.c
 *
 * @copyright Copyright  (C)  2019 DKRZ, MPI-M
 *
 * @version 1.0
 *
 * @author Moritz Hanke <hanke@dkrz.de>
 *
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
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
#include <stdlib.h>

#include "tests.h"
#include "test_common.h"
#include "interpolation.h"

int main(void) {

  {
    struct interpolation * interp = yac_interpolation_new(1);

    double value[2] = {-1.0, 1.0};
    size_t count[2] = {8, 8};
    size_t pos[2][8] = {{0, 2, 4, 6, 8, 10, 12, 14},
                        {1, 3, 5, 7, 9, 11, 13, 15}};
    for (int i = 0; i < 2; ++i)
      yac_interpolation_add_fixed(interp, value[i], count[i], pos[i]);

    double tgt_field[16];
    for (int i = 0; i < sizeof(tgt_field)/sizeof(tgt_field[0]); ++i)
      tgt_field[i] = 0.0;
    double * p_tgt_field = &(tgt_field[0]);

    yac_interpolation_execute(interp, NULL, &p_tgt_field);

    double ref_value = -1.0;
    for (int i = 0; i < sizeof(tgt_field)/sizeof(tgt_field[0]);
         ++i, ref_value *= -1.0)
      if (tgt_field[i] != ref_value) PUT_ERR("wrong result");

    yac_interpolation_delete(interp);
  }

  return TEST_EXIT_CODE;
}
