!!
!! @file test_query_routines.f90
!!
!! @copyright Copyright  (C)  2022 DKRZ, MPI-M
!!
!! @author Moritz Hanke <hanke@dkrz.de>
!!         Rene Redler  <rene.redler@mpimet.mpg.de>
!!         Nils-Arne Dreier  <dreier@dkrz.de>
!!
!
! Keywords:
! Maintainer: Moritz Hanke <hanke@dkrz.de>
!             Rene Redler <rene.redler@mpimet.mpg.de>
!             Nils-Arne Dreier  <dreier@dkrz.de>
! URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
!
! This file is part of YAC.
!
! Redistribution and use in source and binary forms, with or without
! modification, are  permitted provided that the following conditions are
! met:
!
! Redistributions of source code must retain the above copyright notice,
! this list of conditions and the following disclaimer.
!
! Redistributions in binary form must reproduce the above copyright
! notice, this list of conditions and the following disclaimer in the
! documentation and/or other materials provided with the distribution.
!
! Neither the name of the DKRZ GmbH nor the names of its contributors
! may be used to endorse or promote products derived from this software
! without specific prior written permission.
!
! THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
! IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
! TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
! PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
! OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
! EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
! PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
! PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
! LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
! NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
! SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
!

#include "test_macros.inc"

PROGRAM test_query_routines

  USE utest
  USE mpi, ONLY : MPI_COMM_WORLD
  use yaxt, ONLY: xt_initialize
  USE mo_yac_finterface, ONLY: yac_finit, yac_fdef_calendar, &
       YAC_PROLEPTIC_GREGORIAN, yac_ffinalize, &
       yac_fdef_comp, yac_fenddef, yac_fget_nbr_comps, &
       yac_fget_comp_names, yac_fdef_grid, yac_fget_nbr_grids, &
       yac_fget_grid_names, yac_fdef_points, YAC_LOCATION_CELL, &
       yac_fdef_field, YAC_TIME_UNIT_ISO_FORMAT, &
       yac_fget_nbr_fields, yac_fget_field_names, &
       yac_fget_field_timestep, yac_fget_field_role, &
       yac_fget_field_collection_size, &
       YAC_MAX_CHARLEN, &
       yac_fget_component_name, &
       yac_fget_grid_name, &
       yac_fget_field_name
  IMPLICIT NONE

  INTEGER :: global_rank, global_size, ierror, i, j
  INTEGER :: yac_id, comp_id, comp_id_instance, nbr_comps, grid_id, nbr_grids, point_id, &
       field_id, field_id_instance, nbr_fields
  CHARACTER (LEN=YAC_MAX_CHARLEN) :: comp_name, grid_name, field_name, timestep, timestep_instance
  CHARACTER (LEN=YAC_MAX_CHARLEN), ALLOCATABLE :: comp_names(:), comp_names_instance(:), &
       grid_names(:), grid_names_instance(:), field_names(:), field_names_instance(:)

  CALL start_test("test_query_routines")

  CALL MPI_Init(ierror)
  CALL xt_initialize(MPI_COMM_WORLD)

  CALL yac_fdef_calendar(YAC_PROLEPTIC_GREGORIAN)
  CALL yac_finit()
  CALL yac_finit(yac_id)

  CALL MPI_Comm_rank(MPI_COMM_WORLD, global_rank, ierror)
  CALL MPI_Comm_size(MPI_COMM_WORLD, global_size, ierror)


  WRITE ( comp_name , '(A5,I3)' ) 'comp_', global_rank
  CALL yac_fdef_comp( comp_name, comp_id )
  CALL yac_fdef_comp( yac_id, comp_name, comp_id_instance )

  WRITE ( grid_name , '(A5,I3)' ) 'grid_', global_rank/2
  CALL yac_fdef_grid(grid_name, [2, 2], [0,0], [0.,180.], [0.,180.], grid_id)
  CALL yac_fdef_points(grid_id, [1,1], YAC_LOCATION_CELL, [90.], [90.], point_id)
  WRITE ( field_name , '(A6,I3)' ) 'field_', global_rank
  CALL yac_fdef_field(field_name, comp_id, [point_id], 1, 1, "PT5M", &
       YAC_TIME_UNIT_ISO_FORMAT, field_id)
  CALL yac_fdef_field(field_name, comp_id_instance, [point_id], 1, 1, "PT5M", &
       YAC_TIME_UNIT_ISO_FORMAT, field_id_instance)

  CALL test(comp_name == yac_fget_component_name(field_id))
  CALL test(comp_name == yac_fget_component_name(field_id_instance))
  CALL test(grid_name == yac_fget_grid_name(field_id))
  CALL test(grid_name == yac_fget_grid_name(field_id_instance))
  CALL test(field_name == yac_fget_field_name(field_id))
  CALL test(field_name == yac_fget_field_name(field_id_instance))

  CALL yac_fenddef()
  CALL yac_fenddef(yac_id)

  nbr_comps = yac_fget_nbr_comps()
  CALL test(nbr_comps == global_size)
  CALL test(nbr_comps == yac_fget_nbr_comps(yac_id))

  ALLOCATE(comp_names(nbr_comps))
  ALLOCATE(comp_names_instance(nbr_comps))
  CALL yac_fget_comp_names(nbr_comps, comp_names)
  CALL yac_fget_comp_names(yac_id, nbr_comps, comp_names_instance)
  CALL test(ALL(comp_names == comp_names_instance))
  DO i=1,nbr_comps
     ! we cannot assume any order
     CALL test(comp_names(i)(1:5) == 'comp_')
  END DO

  nbr_grids = yac_fget_nbr_grids()
  CALL test(nbr_grids == yac_fget_nbr_grids(yac_id))
  CALL test(nbr_grids == CEILING(global_size/2.))
  ALLOCATE(grid_names(nbr_grids))
  ALLOCATE(grid_names_instance(nbr_grids))
  CALL yac_fget_grid_names(nbr_grids, grid_names)
  CALL yac_fget_grid_names(yac_id, nbr_grids, grid_names_instance)
  CALL test(ALL(grid_names == grid_names_instance))
  DO i=1,nbr_grids
     ! we cannot assume any order
     CALL test(grid_names(i)(1:5) == 'grid_')
  END DO

  DO i=1,nbr_comps
     WRITE ( comp_name , '(A5,I3)' ) 'comp_', i-1
     WRITE ( field_name , '(A6,I3)' ) 'field_', i-1
     DO j=1,nbr_grids
        WRITE ( grid_name , '(A5,I3)' ) 'grid_', j-1
        nbr_fields = yac_fget_nbr_fields(comp_name, grid_name)
        CALL test(nbr_fields == yac_fget_nbr_fields(yac_id, comp_name, grid_name))
        ALLOCATE(field_names(nbr_fields))
        ALLOCATE(field_names_instance(nbr_fields))
        CALL yac_fget_field_names(comp_name, grid_name, nbr_fields, field_names)
        CALL yac_fget_field_names(yac_id, comp_name, grid_name, nbr_fields, field_names_instance)
        CALL test(ALL(field_names == field_names_instance))
        IF ( CEILING(i/2.) == j ) THEN
           CALL test(nbr_fields == 1)
           CALL test(field_names(1) == field_name)
           timestep = yac_fget_field_timestep( comp_name, grid_name, field_name)
           timestep_instance = yac_fget_field_timestep( yac_id, comp_name, grid_name, field_name)
           CALL test(timestep == timestep_instance)
           CALL test(yac_fget_field_role(comp_name, grid_name, field_name) == yac_fget_field_role(yac_id, comp_name, grid_name, field_name))
           CALL test(yac_fget_field_collection_size(comp_name, grid_name, field_name) == yac_fget_field_collection_size(yac_id, comp_name, grid_name, field_name))
        ELSE
           CALL test(nbr_fields == 0)
        END IF
        DEALLOCATE(field_names)
        DEALLOCATE(field_names_instance)
     END DO
  END DO

  CALL yac_ffinalize(yac_id)
  CALL yac_ffinalize()
  CALL MPI_Finalize()

END PROGRAM test_query_routines
