#include "test_macros.inc"

program test_init_finalize

  use utest
  use mo_finterface, only : cham_finit, cham_ffinalize

  implicit none

  logical  :: result

  call start_test("cham_init and cham_finalize")

  call cham_finit ( )

  call cham_ffinalize ( )

  call stop_test

end program test_init_finalize

