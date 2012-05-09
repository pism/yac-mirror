#include "test_macros.inc"

program test_def_subdomain

  use utest
  use finterface_description, only : yac_fdef_comp, &
                                     yac_fdef_subdomain, YAC_MAX_CHARLEN
  implicit none

  integer :: comp_id
  integer :: subdomain_id

  integer, parameter :: ndim = 3

  character(len=YAC_MAX_CHARLEN) :: comp_name
  character(len=YAC_MAX_CHARLEN) :: grid_name

  logical  :: result

  call start_test("def_subdomain")

  subdomain_id = -99

  comp_name = 'test_comp'

#ifdef USE_MPI
  call yac_finit ( )
#endif
  call yac_fdef_comp ( comp_name, comp_id )

#ifdef VERBOSE
  print *, ' def_comp returned comp_id ', comp_id
#endif

  grid_name = 'Test_Grid'

  call yac_fdef_subdomain ( comp_id,    &
                            grid_name,  &
                            subdomain_id )

  result = ( subdomain_id /= -99 )

  call test ( result )

#ifdef VERBOSE
  print *, ' def_subdomain returned subdomain_id ', subdomain_id
#endif

  call yac_fdef_subdomain ( comp_id,    &
                            grid_name,  &
                            subdomain_id )

  result = ( subdomain_id /= -99 )

  call test ( result )

#ifdef VERBOSE
  print *, ' def_subdomain returned subdomain_id ', subdomain_id
#endif

#ifdef USE_MPI
  call yac_ffinalize ( )
#endif

  call stop_test

  call exit_tests

end program test_def_subdomain
