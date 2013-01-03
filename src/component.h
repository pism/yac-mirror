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
 * URL: https://redmine.dkrz.de/doc/YAC/html/index.html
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

// general component struct
struct component {

  // general component data

  char * name;
  int numOfGrids;
  unsigned int global_comp_id;
  struct grid ** grids;
  struct communicator communicator;
  struct communicator active_communicator;
};

void init_component (struct component * component, char const * name);
void add_grid_to_component (struct component * component, struct grid * grid);

#endif
