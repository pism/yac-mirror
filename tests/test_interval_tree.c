/**
 * @file test_interval_tree.c
 *
 * @copyright Copyright  (C)  2015 Thomas Jahns <jahns@dkrz.de>
 *
 * @version 1.0
 * @author Thomas Jahns <jahns@dkrz.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 * URL: https://doc.redmine.dkrz.de/YAC/html/index.html
 *
 * This file is part of YAC.
 *
 * YAC is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YAC is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
 */
#include "tests.h"
#include "interval_tree.h"
#include "utils.h"

static void do_test(struct interval_node *tree, size_t num_nodes,
                    struct overlaps *overlaps);

enum {
  ntests = 100,
  ntrees = 100,
};


int main(void) {
  struct interval_node *tree;
  struct overlaps overlaps = (struct overlaps){ 0, 0, NULL };
  size_t nmax = 1550;
  tree = xmalloc(nmax * sizeof(tree[0]));
  if (tree)
  {
    size_t i;
    for (i = 0; i < ntrees; ++i)
    {
      size_t n = random()%(nmax + 1);
      do_test(tree, n, &overlaps);
    }
  }

  free(overlaps.overlap_iv);
  free(tree);

  return TEST_EXIT_CODE;
}

static inline struct interval rand_interval() {
  double x, y;
  struct interval iv;
  x = (double)(random() - RAND_MAX/2);
  y = (double)(x + random());
  iv.left = x;
  iv.right = y;
  return iv;
}


static void do_test(struct interval_node *tree, size_t num_nodes,
                    struct overlaps *overlaps)
{
  size_t j, noverlaps;
  unsigned i;
  for (i = 0; i < num_nodes; ++i)
    tree[i].range = rand_interval();
  yac_generate_interval_tree(tree, num_nodes);
  for (i = 0; i < ntests; ++i)
  {
    struct interval iv;
    iv = rand_interval();
    overlaps->num_overlaps = 0;
    yac_search_interval_tree(tree, num_nodes, iv, overlaps);
    for (j = 0; j < overlaps->num_overlaps; ++j)
      if (!overlap_test(iv, tree[overlaps->overlap_iv[j]].range))
        PUT_ERR("overlap result does not overlap\n");
    noverlaps = 0;
    for (j = 0; j < num_nodes; j++)
      noverlaps += overlap_test(iv, tree[j].range) != 0;
    if (noverlaps != overlaps->num_overlaps)
      PUT_ERR("overlap count mismatch\n");
  }
}

