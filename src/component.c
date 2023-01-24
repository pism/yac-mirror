/**
 * @file component.c
 *
 * @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
 *                                 Rene Redler <rene.redler@mpimet.mpg.de>
 *
 * @version 1.0
 * @author Moritz Hanke <hanke@dkrz.de>
 *         Rene Redler <rene.redler@mpimet.mpg.de>
 */
/*
 * Keywords:
 * Maintainer: Moritz Hanke <hanke@dkrz.de>
 *             Rene Redler <rene.redler@mpimet.mpg.de>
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

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include "utils.h"
#include "yac_mpi.h"
#include "component.h"
#include "yac_interface.h"

// general component struct
struct component {

  // general component data

  char * name;
  MPI_Comm comm;
  unsigned io_proc_step;
};

struct component_groups {
  char const * name;
  MPI_Group group;
};

struct yac_component_config {

  MPI_Comm comm;

  struct component ** components;
  size_t num_components;

  struct component_groups * comp_groups;
  size_t num_comp_groups;
};


static unsigned compute_io_proc_step(unsigned comm_size) {

  unsigned num_procs_per_node = (unsigned)-1;
  // last entry has to be 1
  unsigned potential_node_sizes[] = {36, 24, 16, 12, 8, 6, 4, 2, 1};

  // estimate the number of processes per node
  for (size_t i = 0;
       (i < sizeof(potential_node_sizes) / sizeof(potential_node_sizes[0])) &&
       (num_procs_per_node == (unsigned)-1); ++i)
    if (comm_size % potential_node_sizes[i] == 0)
      num_procs_per_node = potential_node_sizes[i];

  YAC_ASSERT(num_procs_per_node != (unsigned)-1, "internal error")

  unsigned num_nodes = comm_size / num_procs_per_node;
  unsigned num_io_procs = MIN((unsigned)sqrt((float)num_nodes), 64);
  return ((num_nodes + num_io_procs - 1) / num_io_procs) * num_procs_per_node;
}

static int get_max_num_comps() {

  void *attr;
  int flag;
  yac_mpi_call(MPI_Comm_get_attr(MPI_COMM_WORLD, MPI_TAG_UB, &attr, &flag),
              MPI_COMM_WORLD);
  YAC_ASSERT(
    flag, "ERROR(get_max_num_comps): unable to retrieve MPI_TAG_UB value")
  int mpi_tag_ub_val = *(int *)attr;

  YAC_ASSERT(
    mpi_tag_ub_val >= 3, "ERROR(get_max_num_comps): MPI_TAG_UB value is < 3")

  int max_num_comps;
  for (max_num_comps = 2;
       ((3 << (max_num_comps - 2)) <= mpi_tag_ub_val) &&
       (max_num_comps < sizeof(int) * 8);
       ++max_num_comps);
  return max_num_comps;
}

static int compare_component_groups(void const * a, void const * b) {
  return strcmp(((struct component_groups const *)a)->name,
                ((struct component_groups const *)b)->name);
}

struct yac_component_config * yac_component_config_new(
  struct yac_couple_config * couple_config, char const ** names,
  size_t num_names, MPI_Comm comm) {

  size_t num_global_components =
    yac_couple_config_get_num_components(couple_config);

  YAC_ASSERT_F(
    num_global_components <= (size_t)get_max_num_comps(),
    "ERROR(yac_component_config_new): too many components \"%zu\"",
    num_global_components)

  struct yac_component_config * comp_config = xmalloc(1 * sizeof(*comp_config));

  yac_mpi_call(MPI_Comm_dup(comm, &(comp_config->comm)), comm);
  comm = comp_config->comm;

  // initialise components
  comp_config->components =
    xmalloc(num_names * sizeof(*(comp_config->components)));
  comp_config->num_components = num_names;
  for (size_t i = 0; i < num_names; ++i) {
    comp_config->components[i] =
      xmalloc(1 * sizeof(*(comp_config->components[i])));
    comp_config->components[i]->name = strdup(names[i]);
    comp_config->components[i]->comm = MPI_COMM_NULL;
    comp_config->components[i]->io_proc_step = -1;
  }

  MPI_Group world_group;
  yac_mpi_call(MPI_Comm_group(comm, &world_group), comm);

  struct component_groups * comp_groups =
    ((comp_config->comp_groups =
        xmalloc(num_global_components * sizeof(*(comp_config->comp_groups)))));
  comp_config->num_comp_groups = num_global_components;

  // get the names of all components in couple_config
  for (size_t i = 0; i < num_global_components; ++i)
    comp_groups[i].name =
      strdup(yac_couple_config_get_component_name(couple_config, i));

  // sort comp_groups by name --> ensure identical processing order of
  // comp_groups on all processes
  qsort(comp_groups, num_global_components, sizeof(*comp_groups),
        compare_component_groups);

  // for all sorted component groups
  for (size_t i = 0; i < num_global_components; ++i) {

    char const * comp_name = comp_groups[i].name;

    // search for current component in list of locally defined components
    struct component * comp = NULL;
    for (size_t j = 0; (j < num_names) && !comp; ++j)
      if (!strcmp(comp_name, names[j]))
        comp = comp_config->components[j];

    // if the local process has the current component
    if (comp) {

      // generate communicator for all process that defined the current
      // component
      MPI_Comm comp_comm;
      yac_mpi_call(MPI_Comm_split(comm, 0, 0, &comp_comm), comm);

      // create group for all processes in the comp communicator
      yac_mpi_call(
        MPI_Comm_group(comp_comm, &(comp_groups[i].group)), comp_comm);
      int comp_group_size;
      yac_mpi_call(
        MPI_Group_size(comp_groups[i].group, &comp_group_size), comp_comm);

      comp->comm = comp_comm;
      comp->io_proc_step = compute_io_proc_step(comp_group_size);

    } else {

      MPI_Comm dummy_comm;
      yac_mpi_call(MPI_Comm_split(comm, 1, 0, &dummy_comm), comm);

      // create group for all processes in the component communicator
      MPI_Group non_comp_group;
      yac_mpi_call(MPI_Comm_group(dummy_comm, &non_comp_group), dummy_comm);
      yac_mpi_call(
        MPI_Group_difference(
          world_group, non_comp_group, &(comp_groups[i].group)), comm);
      yac_mpi_call(MPI_Group_free(&non_comp_group), dummy_comm);
      yac_mpi_call(MPI_Comm_free(&dummy_comm), comm);
    }
  }

  yac_mpi_call(MPI_Group_free(&world_group), comm);

  return comp_config;
}

const char * yac_component_get_name(struct component * comp) {

  YAC_ASSERT(comp != NULL, "ERROR: invalid component pointer")

  return comp->name;
}

MPI_Comm yac_component_get_communicator(struct component * comp) {

  YAC_ASSERT(comp != NULL, "ERROR: invalid component pointer")

   return comp->comm;
}

void yac_component_set_io_proc_step(struct component * comp,
                                    unsigned io_proc_step) {

  YAC_ASSERT(comp != NULL, "ERROR: invalid component pointer")
  YAC_ASSERT(io_proc_step != 0, "ERROR: invalid io_proc_step")

   comp->io_proc_step = io_proc_step;
}

unsigned yac_component_get_io_proc_step(struct component * comp) {

  YAC_ASSERT(comp != NULL, "ERROR: invalid component pointer")

   return comp->io_proc_step;
}

static inline int compare_size_t(const void * a, const void * b) {

  size_t const * a_ = a, * b_ = b;

  return (*a_ > *b_) - (*b_ > *a_);
}

MPI_Comm yac_component_config_get_comps_comm(
  struct yac_component_config * comp_config,
  const char ** names, size_t num_names) {

  if (num_names == 0) return MPI_COMM_NULL;

  size_t * comp_idxs = xmalloc(num_names * sizeof(*comp_idxs));
  for (size_t i = 0, comp_idx; i < num_names; ++i) {
    comp_idx = SIZE_MAX;
    for (size_t j = 0;
         (j < comp_config->num_comp_groups) && (comp_idx == SIZE_MAX); ++j)
      if (!strcmp(comp_config->comp_groups[j].name, names[i])) comp_idx = j;
    YAC_ASSERT_F(
      comp_idx != SIZE_MAX,
      "ERROR(yac_component_config_get_comps_comm): "
      "invalid component name: \"%s\"", names[i]);
    comp_idxs[i] = comp_idx;
  }

  qsort(comp_idxs, num_names, sizeof(*comp_idxs), compare_size_t);

  MPI_Group comps_group = MPI_GROUP_EMPTY;
  size_t tag = 0;
  int group_rank = MPI_UNDEFINED;
  for (size_t i = 0; i < num_names; ++i) {
    size_t comp_idx = comp_idxs[i];
    MPI_Group comp_group = comp_config->comp_groups[comp_idx].group;
    MPI_Group union_group;
    yac_mpi_call(
      MPI_Group_union(comps_group, comp_group, &union_group),
      comp_config->comm);
    if (comps_group != MPI_GROUP_EMPTY)
      yac_mpi_call(MPI_Group_free(&comps_group), comp_config->comm);
    comps_group = union_group;
    tag |= 1 << comp_idx;
    if (group_rank == MPI_UNDEFINED)
      yac_mpi_call(MPI_Group_rank(comp_group, &group_rank), comp_config->comm);
  }
  free(comp_idxs);

  YAC_ASSERT(
    group_rank != MPI_UNDEFINED,
    "ERROR(yac_component_config_get_comps_comm): "
    "local process not included in any component provided to this routine");

  MPI_Comm comps_comm;
  yac_mpi_call(
    MPI_Comm_create_group(
      comp_config->comm, comps_group, tag, &comps_comm), comp_config->comm);

  yac_mpi_call(MPI_Group_free(&comps_group), comp_config->comm);

  return comps_comm;
}

static void yac_component_delete(struct component * comp) {

  YAC_ASSERT(comp != NULL, "ERROR: invalid component pointer")

  free(comp->name);
  yac_mpi_call(MPI_Comm_free(&(comp->comm)), MPI_COMM_WORLD);
  free(comp);
}

struct component ** yac_component_config_get_components(
  struct yac_component_config * comp_config) {

  return comp_config->components;
}

size_t yac_component_config_get_num_components(
  struct yac_component_config * comp_config) {

  return comp_config->num_components;
}

void yac_component_config_delete(struct yac_component_config * comp_config) {

  if (comp_config == NULL) return;

  for (size_t i = 0; i < comp_config->num_components; ++i)
    yac_component_delete(comp_config->components[i]);
  free(comp_config->components);

  for (size_t i = 0; i < comp_config->num_comp_groups; ++i) {
    free((void*)comp_config->comp_groups[i].name);
    yac_mpi_call(
      MPI_Group_free(&(comp_config->comp_groups[i].group)), comp_config->comm);
  }
  free(comp_config->comp_groups);

  yac_mpi_call(MPI_Comm_free(&(comp_config->comm)), MPI_COMM_WORLD);
  free(comp_config);
}
