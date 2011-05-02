#include "test_macros.inc"

program test_polecover

  use coupham_structs, only : wp
  use utest

  integer, parameter :: nbr_corners = 5
  integer, parameter :: nbr_cells   = 2

  real(wp) :: clon(nbr_corners)
  real(wp) :: clat(nbr_corners)

  logical  :: pole_covered, cell_covers_pole

  call start_test("cell_covers_pole")

  ! pole cell
  ! -------------------
  clat(:) = 88.0

  clon(1) =  10.0
  clon(2) =  70.0
  clon(3) = 130.0
  clon(4) = 190.0
  clon(5) = 250.0

  pole_covered = cell_covers_pole ( 5, clon, clat )

  call test(pole_covered)

  ! not a pole cell
  ! -------------------

  clat(1) = 88.0; clon(1) =  50.0
  clat(1) = 88.0; clon(2) =  70.0
  clat(1) = 89.0; clon(3) =  75.0
  clat(1) = 89.5; clon(4) =  60.0
  clat(1) = 89.0; clon(5) =  45.0

  pole_covered = cell_covers_pole ( 5, clon, clat )

  call test(.not. pole_covered)

  call stop_test

end program test_polecover
