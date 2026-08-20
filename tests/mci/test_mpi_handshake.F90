! Copyright (c) 2024 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> \file test_mpi_handshake.F90
!! \test
!! Fortran version of \ref test_mpi_handshake_c.c

#include "test_macros.inc"

program test_mpi_handshake

  use utest
  use yac
  use yac_yaxt_test_util
  use mpi
  implicit none

  integer :: global_rank, global_size
  integer :: ierror

  call mpi_init(ierror)

  call utest_yaxt_init()

  call mpi_comm_rank ( mpi_comm_world, global_rank, ierror )
  call mpi_comm_size ( mpi_comm_world, global_size, ierror )

  if (global_size /= 6) then
    write ( * , * ) "wrong number of processes (should be 6)"
    call utest_error_exit
  endif

  call utest_fmpi_handshake()

  call utest_yaxt_finalize()

  call mpi_finalize(ierror)

  call utest_stop_test
  call utest_exit_tests

contains

  subroutine utest_fmpi_handshake ()

    integer :: color

    integer :: ref_group_comm, ref_main_comm
    integer :: main_comm, group_comm
    integer :: result
    integer :: group_comms(2)
    CHARACTER(len=YAC_MAX_CHARLEN) :: group_names(2)

    color = mpi_undefined
    main_comm = mpi_comm_null
    group_comm = mpi_comm_null

    select case(global_rank)
      case (0:1)
         ! first two ranks are part of group A
         group_names(1) = "main"
         group_names(2) = "group a"
         CALL yac_fmpi_handshake(MPI_COMM_WORLD, group_names, group_comms)
         main_comm = group_comms(1)
         group_comm = group_comms(2)
         color = 0
      case (2:3)
         ! next two ranks are part of group B
         group_names(1) = "group b"
         group_names(2) = "main"
         CALL yac_fmpi_handshake(MPI_COMM_WORLD, group_names, group_comms)
         group_comm = group_comms(1)
         main_comm = group_comms(2)
        color = 1
      case (4)
         ! rank four does not provide a group
         group_names(1) = "main"
         CALL yac_fmpi_handshake(MPI_COMM_WORLD, group_names(1:1), group_comms(1:1))
         main_comm = group_comms(1)
      case (5)
        ! rank five does a dummy initialisation
         CALL yac_fmpi_handshake(MPI_COMM_WORLD, group_names(2:1), group_comms(2:1))
    end select

    call mpi_comm_split(mpi_comm_world, color, 0, ref_group_comm, ierror)
    call mpi_comm_split( &
      mpi_comm_world, MERGE(mpi_undefined, 0, global_rank == 5), 0, &
      ref_main_comm, ierror)

    if (ref_group_comm /= mpi_comm_null) then

      call mpi_comm_compare(ref_group_comm, group_comm, result, ierror);

      call test((result == MPI_CONGRUENT) .OR. (result == MPI_IDENT))

      call MPI_Comm_free(ref_group_comm, ierror)
      call MPI_Comm_free(group_comm, ierror)

    else
      call test(group_comm == mpi_comm_null)
    end if

    if (ref_main_comm /= mpi_comm_null) then

      call mpi_comm_compare(ref_main_comm, main_comm, result, ierror);

      call test((result == MPI_CONGRUENT) .OR. (result == MPI_IDENT))

      call MPI_Comm_free(ref_main_comm, ierror)
      call MPI_Comm_free(main_comm, ierror)

    else
      call test(main_comm == mpi_comm_null)
    end if

  end subroutine utest_fmpi_handshake

  subroutine utest_error_exit ()

    use mpi, only : mpi_abort, mpi_comm_world
    use utest

    integer :: ierror

    call test ( .false. )
    call utest_stop_test
    call utest_exit_tests
    call mpi_abort ( mpi_comm_world, 999, ierror )

  end subroutine utest_error_exit

end program test_mpi_handshake

