/**
 * @file communicator_mpi.h
 * @brief routines for using of mpi communicators
 *
 * Pendent to communicator_local, but for running parallel programms.
 *
 * @remark comm_split_mpi interpretes negative colors as MPI_UNDEFINED.
 *         Thus, processes calling comm_split with negative colors
 *         will receive the equivalent to MPI_COMM_NULL .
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

#ifndef COMMUNICATOR_MPI_H
#define COMMUNICATOR_MPI_H

#include "yac_config.h"

/** \example test_communicator_mpi.c
 * These are some examples on how to work with a mpi communicator.
 */

#include "communicator.h"
#ifdef YAC_MPI_ENABLED
#include <mpi.h>
MPI_Comm yac_get_comm_mpi(struct communicator * comm);
#endif
struct communicator * yac_mpi_comm_new();
#endif // COMMUNICATOR_MPI_H

