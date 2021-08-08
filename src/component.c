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
#include "component.h"
#include "yac_interface.h"
#include "xml/config_xml.h"

// general component struct
struct component {

  // general component data

  char * name;
  unsigned int global_comp_id;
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

  unsigned num_procs_per_node;

  // estimate the number of processes per node
  if (comm_size % 36 == 0) {
    num_procs_per_node = 36;
  } else if (comm_size % 24 == 0) {
    num_procs_per_node = 24;
  } else if (comm_size % 16 == 0) {
    num_procs_per_node = 16;
  } else if (comm_size % 12 == 0) {
    num_procs_per_node = 12;
  } else if (comm_size % 8 == 0) {
    num_procs_per_node = 8;
  } else if (comm_size % 6 == 0) {
    num_procs_per_node = 6;
  } else if (comm_size % 4 == 0) {
    num_procs_per_node = 4;
  } else if (comm_size % 2 == 0) {
    num_procs_per_node = 2;
  } else {
    num_procs_per_node = 1;
  }

  unsigned num_nodes = comm_size / num_procs_per_node;
  unsigned num_io_procs = MIN((unsigned)sqrt((float)num_nodes), 64);
  return ((num_nodes + num_io_procs - 1) / num_io_procs) * num_procs_per_node;
}

//taken from http://beige.ucs.indiana.edu/I590/node85.html
static void mpi_err_handler(int error_code, MPI_Comm comm) {

   if (error_code != MPI_SUCCESS) {

      int rank;

      MPI_Comm_rank(comm, &rank);

      char error_string[1024];
      int length_of_error_string, error_class;

      MPI_Error_class(error_code, &error_class);
      MPI_Error_string(error_class, error_string, &length_of_error_string);
      fprintf(stderr, "%3d: %s\n", rank, error_string);
      MPI_Error_string(error_code, error_string, &length_of_error_string);
      fprintf(stderr, "%3d: %s\n", rank, error_string);
      MPI_Abort(comm, error_code);
   }
}

struct yac_component_config * yac_component_config_new(
  struct config_xml * xml, char const ** names, size_t num_names,
  MPI_Comm comm) {

  for (size_t i = 0; i < num_names; ++i) {

    if (strlen(names[i]) > YAC_MAX_CHARLEN)
      yac_internal_abort_message(
        "ERROR(yac_component_config_new): component name is too long "
        "(maximum is YAC_MAX_CHARLEN)", __FILE__, __LINE__);

    if (!yac_xml_component_name_exists_in_xml(xml, names[i])) {

      char const err_string_format[] =
        "ERROR(yac_component_config_new): "
        "component \"%s\" not in XML configuration file";
      char err_string[sizeof(err_string_format) + YAC_MAX_CHARLEN + 1];
      sprintf(err_string, err_string_format, names[i]);
      yac_internal_abort_message(err_string, __FILE__, __LINE__);
    }
  }

  struct yac_component_config * comp_config = xmalloc(1 * sizeof(*comp_config));

  yac_mpi_call(MPI_Comm_dup(comm, &(comp_config->comm)), comm);
  comm = comp_config->comm;
  comp_config->components =
    xcalloc(num_names, sizeof(*(comp_config->components)));
  comp_config->num_components = num_names;

  size_t num_comp_groups =
    ((comp_config->num_comp_groups =
        (size_t)yac_xml_get_number_of_components(xml)));

  void *attr;
  int flag;
  xt_mpi_call(MPI_Comm_get_attr(MPI_COMM_WORLD, MPI_TAG_UB, &attr, &flag),
              MPI_COMM_WORLD);
  if (!flag)
    yac_internal_abort_message(
      "ERROR(yac_component_config_new): unable to retrieve MPI_TAG_UB value",
      __FILE__, __LINE__);
  int mpi_tag_ub_val = *(int *)attr;

  if (((1 << num_comp_groups) - 1) > mpi_tag_ub_val)
    yac_internal_abort_message(
      "ERROR(yac_component_config_new): too many components, please contact "
      "the author", __FILE__, __LINE__);

  unsigned * global_comp_ids = xmalloc(num_names * sizeof(*global_comp_ids));
  int * idx = xmalloc(num_names * sizeof(*idx));

  // for all names get component ids from xml
  for (unsigned i = 0; i < num_names; ++i) {
    global_comp_ids[i] =
      yac_xml_get_component_id_by_component_name(xml, names[i]);
    if (global_comp_ids[i] == (unsigned)-1) {
      fprintf (stderr, "Check def_comp call and xml file for %s!\n", names[i]);
      yac_internal_abort_message(
        "ERROR(yac_component_config_new): mismatch in component name",
        __FILE__, __LINE__);
    }
    idx[i] = i;
  }

  yac_quicksort_index((int*)global_comp_ids, (size_t)num_names, idx);

  // check for duplicated component ids
  for (unsigned i = 1; i < num_names; ++i) {
    if (global_comp_ids[i-1] == global_comp_ids[i])
      yac_internal_abort_message(
        "ERROR(yac_component_config_new): duplicated component ids",
        __FILE__, __LINE__);
  }

  struct component_groups * comp_groups =
    ((comp_config->comp_groups =
        xmalloc(num_comp_groups * sizeof(*(comp_config->comp_groups)))));

  MPI_Group world_group;
  mpi_err_handler(MPI_Comm_group(comm, &world_group), comm);

  // for all components in xml
  for (size_t i = 0, comp_idx = 0; i < num_comp_groups; ++i) {
    int curr_comp_id = yac_xml_get_component_id(xml, i);
    comp_groups[i].name = yac_xml_get_component_name(xml, i);

    unsigned curr_comp_idx;
    for (curr_comp_idx = 0; curr_comp_idx < num_names; ++curr_comp_idx)
      if (global_comp_ids[curr_comp_idx] == curr_comp_id) break;

    // if the local process has the current component
    if (curr_comp_idx < num_names) {

      struct component * comp = xmalloc(1 * sizeof(*comp));

      comp_config->components[comp_idx++] = comp;

      char const * curr_comp_name = names[idx[curr_comp_idx]];
      comp->name = xmalloc(strlen(curr_comp_name) + 1);
      strcpy(comp->name, curr_comp_name);
      
      comp->global_comp_id = curr_comp_id;
      mpi_err_handler(MPI_Comm_split(comm, 0, 0, &(comp->comm)), comm);

      // create group for all processes in the component communicator
      MPI_Group comp_group;
      mpi_err_handler(
        MPI_Comm_group(comp->comm, &comp_group), comp->comm);
      int comp_group_size;
      mpi_err_handler(
        MPI_Group_size(comp_group, &comp_group_size), comp->comm);
      int * rank_buffer =
        xmalloc(2 * (size_t)comp_group_size * sizeof(*rank_buffer));
      int * comp_ranks = rank_buffer,
          * world_ranks = rank_buffer + (size_t)comp_group_size;
      for (int j = 0; j < comp_group_size; ++j) comp_ranks[j] = j;
      mpi_err_handler(
        MPI_Group_translate_ranks(
          comp_group, comp_group_size, comp_ranks,
          world_group, world_ranks), comp->comm);
      mpi_err_handler(
        MPI_Group_incl(world_group, comp_group_size, world_ranks,
                       &(comp_groups[i].group)), comp->comm);
      mpi_err_handler(MPI_Group_free(&comp_group), comm);
      free(rank_buffer);

      comp->io_proc_step = compute_io_proc_step(comp_group_size);

    } else {

      MPI_Comm dummy_comm;
      mpi_err_handler(MPI_Comm_split(comm, 1, 0, &dummy_comm), comm);

      // create group for all processes in the component communicator
      MPI_Group non_comp_group;
      mpi_err_handler(
        MPI_Comm_group(dummy_comm, &non_comp_group), dummy_comm);
      int non_comp_group_size;
      mpi_err_handler(
        MPI_Group_size(non_comp_group, &non_comp_group_size), dummy_comm);
      int * rank_buffer =
        xmalloc(2 * (size_t)non_comp_group_size * sizeof(*rank_buffer));
      int * non_comp_ranks = rank_buffer,
          * world_ranks = rank_buffer + (size_t)non_comp_group_size;
      for (int j = 0; j < non_comp_group_size; ++j) non_comp_ranks[j] = j;
      mpi_err_handler(
        MPI_Group_translate_ranks(
          non_comp_group, non_comp_group_size, non_comp_ranks,
          world_group, world_ranks), dummy_comm);
      mpi_err_handler(
        MPI_Group_excl(world_group, non_comp_group_size, world_ranks,
                       &(comp_groups[i].group)), comm);
      mpi_err_handler(MPI_Group_free(&non_comp_group), comm);
      free(rank_buffer);
      mpi_err_handler(MPI_Comm_free(&dummy_comm), comm);
    }  
  }

  mpi_err_handler(MPI_Group_free(&world_group), comm);

  free(idx);
  free(global_comp_ids);

  return comp_config;
}

const char * yac_component_get_name(struct component * comp) {

  if (comp == NULL)
    yac_internal_abort_message(
      "ERROR: invalid component pointer", __FILE__, __LINE__ );

  return comp->name;
}

unsigned int yac_component_get_global_id(struct component * comp) {

  if (comp == NULL)
    yac_internal_abort_message(
      "ERROR: invalid component pointer", __FILE__, __LINE__ );

   return comp->global_comp_id;
}

MPI_Comm yac_component_get_communicator(struct component * comp) {

  if (comp == NULL)
    yac_internal_abort_message(
      "ERROR: invalid component pointer", __FILE__, __LINE__ );

   return comp->comm;
}

void yac_component_set_io_proc_step(struct component * comp,
                                    unsigned io_proc_step) {

  if (comp == NULL)
    yac_internal_abort_message(
      "ERROR: invalid component pointer", __FILE__, __LINE__ );

  if (io_proc_step == 0)
    yac_internal_abort_message(
      "ERROR: invalid io_proc_step", __FILE__, __LINE__ );

   comp->io_proc_step = io_proc_step;
}

unsigned yac_component_get_io_proc_step(struct component * comp) {

  if (comp == NULL)
    yac_internal_abort_message(
      "ERROR: invalid component pointer", __FILE__, __LINE__ );

   return comp->io_proc_step;
}

MPI_Comm yac_component_config_get_pair_rootcomm(
  struct yac_component_config * comp_config,
  const char * comp_name1, const char * comp_name2) {

  if (!strcmp(comp_name1, comp_name2))
    yac_internal_abort_message(
      "ERROR(yac_component_config_get_pair_rootcomm): "
      "both component names are identical", __FILE__, __LINE__);

  size_t comp_idx1 = SIZE_MAX, comp_idx2 = SIZE_MAX;

  for (size_t i = 0; i < comp_config->num_comp_groups; ++i) {

    if (!strcmp(comp_config->comp_groups[i].name, comp_name1)) comp_idx1 = i;
    if (!strcmp(comp_config->comp_groups[i].name, comp_name2)) comp_idx2 = i;
  }

  char format_string[] =
    "ERROR(yac_component_config_get_pair_rootcomm): "
    "invalid component name: \"%d\"";
  char err_string[2048];
  if (comp_idx1 == SIZE_MAX) {
    snprintf(err_string, 2048, format_string, comp_name1);
    yac_internal_abort_message(err_string, __FILE__, __LINE__);
  }
  if (comp_idx2 == SIZE_MAX) {
    snprintf(err_string, 2048, format_string, comp_name2);
    yac_internal_abort_message(err_string, __FILE__, __LINE__);
  }

  MPI_Group root_group;

  mpi_err_handler(
    MPI_Group_union(
      comp_config->comp_groups[comp_idx1].group,
      comp_config->comp_groups[comp_idx2].group,
      &root_group), comp_config->comm);

  MPI_Comm root_comm;
  int tag = (1 << comp_idx1) | (1 << comp_idx2);
  mpi_err_handler(
    MPI_Comm_create_group(
      comp_config->comm, root_group, tag, &root_comm), comp_config->comm);

  mpi_err_handler(MPI_Group_free(&root_group), comp_config->comm);

  return root_comm;
}

static void yac_component_delete(struct component * comp) {

   if (comp == NULL)
      yac_internal_abort_message("ERROR: invalid component pointer",
                                 __FILE__, __LINE__ );

  free(comp->name);
  mpi_err_handler(MPI_Comm_free(&(comp->comm)), MPI_COMM_WORLD);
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

  for (size_t i = 0; i < comp_config->num_comp_groups; ++i)
    mpi_err_handler(
      MPI_Group_free(&(comp_config->comp_groups[i].group)), comp_config->comm);
  free(comp_config->comp_groups);

  yac_mpi_call(MPI_Comm_free(&(comp_config->comm)), MPI_COMM_WORLD);
  free(comp_config);
}
