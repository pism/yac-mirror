#include "test_macros.inc"

program test_init_finalize

#ifdef __with_MPI
  use mpi
#endif
  use utest
  use finterface_description, only : yac_finit, &
                                     yac_ffinalize, YAC_MAX_CHARLEN
  implicit none

  character(len=YAC_MAX_CHARLEN) :: comp_name
  integer  :: comp_id
  integer  :: ierror
  integer  :: npes, mype, local_communicator
  logical  :: result

  call start_test("yac_init and yac_finalize")

  call yac_finit ( )

  comp_name = 'testcomp'
  call yac_fdef_comp ( comp_name, comp_id )

  call yac_fget_localcomm ( local_communicator, comp_id )

#ifdef __with_MPI
  call MPI_COMM_SIZE ( local_communicator, npes, ierror )
  call MPI_COMM_RANK ( local_communicator, mype, ierror )

#ifdef VERBOSE
  print *, mype, ':', ' we are running on ', npes, ' processors.'
#endif
#else
  mype = 0
  npes = 1
#ifdef VERBOSE
  print *, mype, ':', ' we are running on ', npes, ' processors.'
#endif
#endif

  call yac_ffinalize ( )

  call stop_test

  call exit_tests

end program test_init_finalize

