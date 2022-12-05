!
! @file test_dynamic_config.f90
!
! @copyright Copyright  (C)  2022 DKRZ, MPI-M
!
! @author Nils-Arne Dreier <dreier@dkrz.de>
!         Moritz Hanke <hanke@dkrz.de>
!         Rene Redler  <rene.redler@mpimet.mpg.de>
!
! Keywords:
! Maintainer: Nils-Arne Dreier <dreier@dkrz.de>
!             Moritz Hanke <hanke@dkrz.de>
!             Rene Redler <rene.redler@mpimet.mpg.de>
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

PROGRAM main

  use mpi
  USE utest
  use mo_yac_finterface

  IMPLICIT NONE

  INTEGER :: rank, global_size, ierror
  INTEGER, PARAMETER :: nlon = 360, nlat = 180
  REAL, PARAMETER :: deg2rad = acos(-1.)/180.
  REAL, PARAMETER :: delta_lon=1., delta_lat=1.
  REAL, ALLOCATABLE :: data(:,:)
  INTEGER :: i, comp_id, grid_id, points_id, info, timestep_counter
  INTEGER :: field_1, field_2, field_3

  CALL MPI_Init(ierror)
  CALL MPI_Comm_rank(MPI_COMM_WORLD, rank, ierror)
  CALL MPI_Comm_size(MPI_COMM_WORLD, global_size, ierror)

  IF (global_size /= 4) THEN
    WRITE ( * , * ) "Wrong number of processes (should be 4)"
    CALL error_exit
  ENDIF

  ALLOCATE(data(nlon, nlat))
  data = 0

  timestep_counter = 0

  IF ( MODULO(rank, 2) .eq. 0 ) THEN
     CALL comp1_main()
  ELSE
     CALL comp2_main()
  END IF

  IF (timestep_counter .NE. 11) STOP 2

  CALL MPI_Finalize(ierror)

CONTAINS

  SUBROUTINE comp1_main()
    IMPLICIT NONE


    CALL yac_finit()
    ! this component defines the datetime
    CALL yac_fdef_datetime("2000-01-01T00:00:00", "2000-01-01T00:00:10")
    CALL yac_fdef_calendar(1)
    CALL yac_fdef_timestep_unit(1)
    CALL yac_fdef_comp("comp1", comp_id)
    CALL yac_fdef_grid("grid1", [nlon+1,nlat+1], [0,0], &
         & [((REAL(i)*delta_lon-180.)*deg2rad, i=0, nlon)], &
         & [((REAL(i)*delta_lat-90.)*deg2rad, i=0, nlat)], grid_id)
    CALL yac_fdef_points(grid_id, [nlon, nlat], YAC_LOCATION_CELL, &
         & [(((REAL(i)+0.5)*delta_lon-180.)*deg2rad, i=0, nlon-1)],&
         & [(((REAL(i)+0.5)*delta_lat-90.)*deg2rad, i=0, nlat-1)], points_id)
    CALL yac_fdef_field("1", comp_id, [points_id], 1, 1, "1", field_1)
    CALL yac_fdef_field("2", comp_id, [points_id], 1, 1, "1", field_2)
    CALL yac_fdef_field("3", comp_id, [points_id], 1, 1, "1", field_3)

    CALL yac_fsearch(ierror)

    DO WHILE (.TRUE.)
       timestep_counter = timestep_counter + 1
       data = 42.
       CALL yac_fput(field_1, SIZE(data), 1, 1, RESHAPE(data, [SIZE(data), 1, 1]), info, ierror)
       data = 43.
       CALL yac_fput(field_2, SIZE(data), 1, 1, RESHAPE(data, [SIZE(data), 1, 1]), info, ierror)
       data = 44.
       CALL yac_fput(field_3, SIZE(data), 1, 1, RESHAPE(data, [SIZE(data), 1, 1]), info, ierror)
       IF ( info .EQ. YAC_ACTION_PUT_FOR_RESTART) EXIT
    END DO

    CALL yac_ffinalize()
    
  END SUBROUTINE comp1_main

  SUBROUTINE comp2_main()
    IMPLICIT NONE
    INTEGER :: yac_id, nn_interp

    CALL yac_finit(yac_id)
    CALL yac_fdef_comp(yac_id, "comp2", comp_id)

    CALL yac_fdef_grid("grid2", [nlon+1,nlat+1], [0,0], &
         & [((REAL(i)*delta_lon-180.)*deg2rad, i=0, nlon)], &
         & [((REAL(i)*delta_lat-90.)*deg2rad, i=0, nlat)], grid_id)
    CALL yac_fdef_points(grid_id, [nlon, nlat], YAC_LOCATION_CELL, &
         & [(((REAL(i)+0.5)*delta_lon-180.)*deg2rad, i=0, nlon-1)],&
         & [(((REAL(i)+0.5)*delta_lat-90.)*deg2rad, i=0, nlat-1)], points_id)
    CALL yac_fdef_field("1", comp_id, [points_id], 1, 1, "1", field_1)
    CALL yac_fdef_field("2", comp_id, [points_id], 1, 1, "1", field_2)
    CALL yac_fdef_field("3", comp_id, [points_id], 1, 1, "1", field_3)

    CALL yac_fenddef(yac_id)
    ! this component defines the couples
    CALL yac_fget_interp_stack_config(nn_interp)
    CALL yac_fadd_interp_stack_config_average(nn_interp, 1, 1)

    CALL yac_fdef_couple(yac_id, &
         "comp1", "grid1", "1", &
         "comp2", "grid2", "1", &
         "1", 1, nn_interp)
    CALL yac_fdef_couple(yac_id, &
         "comp1", "grid1", "2", &
         "comp2", "grid2", "2", &
         "1", 1, nn_interp)
    CALL yac_fdef_couple(yac_id, &
         "comp1", "grid1", "3", &
         "comp2", "grid2", "3", &
         "1", 1, nn_interp)

    CALL yac_ffree_interp_stack_config(nn_interp)

    CALL yac_fsearch(yac_id, ierror)

    DO WHILE (.TRUE.)
       timestep_counter = timestep_counter + 1
       CALL yac_fget(field_1, SIZE(data), 1, data, info, ierror)
       IF ((data(1,1) - 42.) > 1E-14) STOP 1
       CALL yac_fget(field_2, SIZE(data), 1, data, info, ierror)
       IF ((data(1,1) - 43.) > 1E-14) STOP 1
       CALL yac_fget(field_3, SIZE(data), 1, data, info, ierror)
       IF ((data(1,1) - 44.) > 1E-14) STOP 1
       IF ( info .EQ. YAC_ACTION_GET_FOR_RESTART) EXIT
    END DO
 
    CALL yac_ffinalize(yac_id)
    
  END SUBROUTINE comp2_main
END PROGRAM main

SUBROUTINE error_exit ()

  USE mpi, ONLY : mpi_abort, MPI_COMM_WORLD
  USE utest

  INTEGER :: ierror

  CALL test ( .FALSE. )
  CALL stop_test
  CALL exit_tests
  CALL mpi_abort ( MPI_COMM_WORLD, 999, ierror )

END SUBROUTINE error_exit
