! Copyright (c) 2024 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

#include "test_macros.inc"

program test_init_finalize

  use utest
  use mo_yac_finterface
#ifdef VERBOSE
  use mpi
#endif
  implicit none

  character(len=YAC_MAX_CHARLEN) :: comp_name

  integer  :: comp_id
#ifdef VERBOSE
  integer  :: npes, mype
#endif
#ifdef VERBOSE
  integer  :: ierror
  integer  :: local_communicator
#endif

  call start_test("yac_finit and yac_ffinalize")

  call yac_finit ( )

  comp_name = 'ICON-ocean'
  call yac_fdef_comp ( comp_name, comp_id )

#ifdef VERBOSE
  call yac_fget_comp_comm ( comp_id, local_communicator )

  call MPI_COMM_SIZE ( local_communicator, npes, ierror )
  call MPI_COMM_RANK ( local_communicator, mype, ierror )
  print *, mype, ':', ' we are running on ', npes, ' processors.'
#endif

  call yac_ffinalize ( )

  call stop_test

  call exit_tests

end program test_init_finalize

