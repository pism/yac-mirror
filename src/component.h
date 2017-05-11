/**
 * @file component.h
 * @brief Structs and interfaces to define model components
 *
 *        For each component a struct is generated to store component-specific
 *        information like the grids defined by a particular component.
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

#ifndef COMPONENT_H
#define COMPONENT_H

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "communicator.h"
#include "grid.h"
#include "dep_list.h"


struct component;

struct component * yac_component_new(char const * name);
void yac_components_new(char const ** names, unsigned num_names,
                        struct component ** comps);

const char * yac_component_get_name(struct component * component);
unsigned int yac_component_get_global_id(struct component * comp);
struct communicator * yac_component_get_communicator(struct component * comp);
unsigned yac_component_get_io_proc_step(struct component * comp);
void yac_component_set_io_proc_step(struct component * comp,
                                    unsigned io_proc_step);

void yac_component_delete(struct component * component);

void yac_components_new_first_call_reset();

#endif
