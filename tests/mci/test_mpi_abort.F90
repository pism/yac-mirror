! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \file test_mpi_abort.F90
!! \test
!! This contains an example of how to use yac_abort_message.

program test_mpi_abort

  use mpi
  use yac, only : yac_abort_message
  implicit none

  integer :: ierror, rank

  CALL MPI_Init(ierror)
  CALL MPI_Comm_rank(MPI_COMM_WORLD, rank, ierror)

  if (rank == 0) then
    CALL yac_abort_message("some error message", __FILE__, __LINE__)
  end if

  CALL MPI_Finalize(ierror)

end program test_mpi_abort
