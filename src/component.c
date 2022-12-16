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

// exchanges component names between all processes and adds missing ones to
// coupling configuration
// (it is assumed that the contents of couple_config is identical on
//  all processes)
static void exchange_component_names(
  struct yac_couple_config * couple_config, char const ** names,
  size_t num_names, MPI_Comm comm) {

  int me;
  yac_mpi_call(MPI_Comm_rank(comm, &me), comm);

  while(1) {

    // check if this rank has a component that is not yet in couple_config
    const char * name = NULL;
    for (size_t i = 0; (i < num_names) && !name; ++i)
      if(!yac_couple_config_component_name_is_valid(couple_config, names[i]))
        name = names[i];

    int broadcasting_rank = name ? me : INT_MAX;

    // determine the rank with the smallest number that has a new component
    yac_mpi_call(
      MPI_Allreduce(
        MPI_IN_PLACE, &broadcasting_rank, 1, MPI_INT, MPI_MIN, comm), comm);

    // stop if no process wants to broadcast any component anymore
    if (broadcasting_rank == INT_MAX) break;

    // broadcast the name of the new component and add it to the couple_config
    char name_buffer[YAC_MAX_CHARLEN];
    if (broadcasting_rank == me) strncpy(name_buffer, name, YAC_MAX_CHARLEN-1);
    yac_mpi_call(
      MPI_Bcast(
        name_buffer, YAC_MAX_CHARLEN, MPI_CHAR, broadcasting_rank, comm), comm);

    // determine a free id for the component
    int id = yac_couple_config_get_free_component_id(couple_config);
    yac_couple_config_add_component(couple_config, name_buffer, id);
  }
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

  // check names
  for (size_t i = 0; i < num_names; ++i) {
    YAC_ASSERT(
      names[i],
      "ERROR(yac_component_config_new): "
      "NULL is not a valid value for a component name")
    YAC_ASSERT_F(
      strlen(names[i]) < YAC_MAX_CHARLEN,
      "ERROR(yac_component_config_new): "
      "component name \"%s\" is to long (maximum length is YAC_MAX_CHARLEN)",
      names[i])
  }

  exchange_component_names(couple_config, names, num_names, comm);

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
      MPI_Group comp_group;
      yac_mpi_call(MPI_Comm_group(comp_comm, &comp_group), comp_comm);
      int comp_group_size;
      yac_mpi_call(MPI_Group_size(comp_group, &comp_group_size), comp_comm);
      int * rank_buffer =
        xmalloc(2 * (size_t)comp_group_size * sizeof(*rank_buffer));
      int * comp_ranks = rank_buffer,
          * world_ranks = rank_buffer + (size_t)comp_group_size;
      for (int j = 0; j < comp_group_size; ++j) comp_ranks[j] = j;
      yac_mpi_call(
        MPI_Group_translate_ranks(
          comp_group, comp_group_size, comp_ranks,
          world_group, world_ranks), comp_comm);
      yac_mpi_call(
        MPI_Group_incl(world_group, comp_group_size, world_ranks,
                       &(comp_groups[i].group)), comp_comm);
      yac_mpi_call(MPI_Group_free(&comp_group), comm);
      free(rank_buffer);

      comp->comm = comp_comm;
      comp->io_proc_step = compute_io_proc_step(comp_group_size);

    } else {

      MPI_Comm dummy_comm;
      yac_mpi_call(MPI_Comm_split(comm, 1, 0, &dummy_comm), comm);

      // create group for all processes in the component communicator
      MPI_Group non_comp_group;
      yac_mpi_call(MPI_Comm_group(dummy_comm, &non_comp_group), dummy_comm);
      int non_comp_group_size;
      yac_mpi_call(
        MPI_Group_size(non_comp_group, &non_comp_group_size), dummy_comm);
      int * rank_buffer =
        xmalloc(2 * (size_t)non_comp_group_size * sizeof(*rank_buffer));
      int * non_comp_ranks = rank_buffer,
          * world_ranks = rank_buffer + (size_t)non_comp_group_size;
      for (int j = 0; j < non_comp_group_size; ++j) non_comp_ranks[j] = j;
      yac_mpi_call(
        MPI_Group_translate_ranks(
          non_comp_group, non_comp_group_size, non_comp_ranks,
          world_group, world_ranks), dummy_comm);
      yac_mpi_call(
        MPI_Group_excl(world_group, non_comp_group_size, world_ranks,
                       &(comp_groups[i].group)), comm);
      yac_mpi_call(MPI_Group_free(&non_comp_group), comm);
      free(rank_buffer);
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

MPI_Comm yac_component_config_get_pair_rootcomm(
  struct yac_component_config * comp_config,
  const char * comp_name1, const char * comp_name2) {

  YAC_ASSERT(
    strcmp(comp_name1, comp_name2),
    "ERROR(yac_component_config_get_pair_rootcomm): "
    "both component names are identical")

  size_t comp_idx1 = SIZE_MAX, comp_idx2 = SIZE_MAX;

  for (size_t i = 0; i < comp_config->num_comp_groups; ++i) {

    if (!strcmp(comp_config->comp_groups[i].name, comp_name1)) comp_idx1 = i;
    if (!strcmp(comp_config->comp_groups[i].name, comp_name2)) comp_idx2 = i;
  }

  YAC_ASSERT_F(
    (comp_idx1 != SIZE_MAX) && (comp_idx2 != SIZE_MAX),
    "ERROR(yac_component_config_get_pair_rootcomm): "
    "invalid component name: \"%s\"",
    (comp_idx1 == SIZE_MAX)?comp_name1:comp_name2);

  MPI_Group root_group;

  yac_mpi_call(
    MPI_Group_union(
      comp_config->comp_groups[MIN(comp_idx1, comp_idx2)].group,
      comp_config->comp_groups[MAX(comp_idx1, comp_idx2)].group,
      &root_group), comp_config->comm);

  MPI_Comm root_comm;
  int tag = (1 << comp_idx1) | (1 << comp_idx2);
  yac_mpi_call(
    MPI_Comm_create_group(
      comp_config->comm, root_group, tag, &root_comm), comp_config->comm);

  yac_mpi_call(MPI_Group_free(&root_group), comp_config->comm);

  return root_comm;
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
