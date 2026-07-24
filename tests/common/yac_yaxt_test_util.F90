! Copyright (c) 2025 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \file yac_yaxt_test_util.F90
!! \test
!! Fortran interface to the test-only yaxt initialisation helpers (see
!! yac_yaxt_test_util_c.c). Using these instead of the yaxt Fortran module keeps YAC's
!! test suite - and therefore YAC itself - free of a dependency on the yaxt
!! Fortran bindings.
module yac_yaxt_test_util

  use yac_core, only : YAC_MPI_FINT_KIND

  implicit none

  private

  public :: test_yaxt_init, test_yaxt_finalize

  interface

    ! initialise yaxt on the given (Fortran) MPI communicator
    subroutine test_yaxt_init(comm) &
      bind(c, name='yac_test_yaxt_init_f2c')
      import :: YAC_MPI_FINT_KIND
      ! C-interoperable kind matching MPI_Fint, i.e. the kind of the MPI
      ! communicator handles (e.g. MPI_COMM_WORLD) passed here.
      integer(kind=YAC_MPI_FINT_KIND), value :: comm
    end subroutine test_yaxt_init

    ! finalise yaxt
    subroutine test_yaxt_finalize() &
      bind(c, name='yac_test_yaxt_finalize')
    end subroutine test_yaxt_finalize

  end interface

end module yac_yaxt_test_util
