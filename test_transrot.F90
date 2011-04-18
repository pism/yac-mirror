!------------------------------------------------------------------------
! Copyright 2010, DKRZ, Hamburg, Germany.
! All rights reserved. Use is subject to OASIS4 license terms.
!------------------------------------------------------------------------

#include "test_macros.inc"

function points_are_equal(p1, p2) result (are_equal)
   use coupham_structs, only : point, common_grid_range

   type(point), intent(in) :: p1, p2
   logical                      :: are_equal
   type(point)             :: temp_p
   double precision, parameter  :: epsilon = 1.0d-5
!    double precision, parameter  :: epsilon = 1.0d-1 !...this is VERY high...but the transformations are VERY inaccurate
   double precision             :: period

   period = common_grid_range(2,1) - common_grid_range(1,1)

   temp_p = p1

   do while ( temp_p%x < p2%x - period/2 )
      temp_p%x =  temp_p%x + period
   enddo

   do while ( temp_p%x > p2%x + period/2 )
      temp_p%x =  temp_p%x - period
   enddo

   if (90.0d0 - abs(temp_p%y) > epsilon .and. &
       90.0d0 - abs(p2%y)     > epsilon) then

      are_equal = abs(temp_p%x - p2%x) < epsilon .and. &
                  abs(temp_p%y - p2%y) < epsilon
   else
      are_equal = abs(temp_p%y - p2%y) < epsilon
   endif
end

program transrot_test

   use coupham_structs, only : point
   use utest

   implicit none

   interface operator (==)
      function points_are_equal(p1, p2) result (are_equal)
         use coupham_structs, only : point

         type(point), intent(in) :: p1, p2
         logical :: are_equal
      end
   end interface

   ! point to be transformed, result and the expected result
   type(point) :: point_in, point_out, point_ref
   ! ierror > 0 -> an error occured
   integer :: ierror

   call start_test("transrot and transrot_back")

   point_in%x = 0; point_in%y = 90
   point_ref%x = 0; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = 80
   point_ref%x = 10; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = 10
   point_ref%x = 80; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = 0
   point_ref%x = 90; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out%y == point_ref%y)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = -50
   point_ref%x = 140; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = -90
   point_ref%x = 180; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 90; point_in%y = 45
   point_ref%x = 0; point_ref%y = 45
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 0; point_in%y = 80
   point_ref%x = 10; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 90; point_in%y = 80
   point_ref%x = 0; point_ref%y = 10
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 180; point_in%y = 80
   point_ref%x = -10; point_ref%y = 0
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   point_in%x = 270; point_in%y = 80
   point_ref%x = 0; point_ref%y = -10
   call transrot(point_in%x, point_in%y, point_out%x, point_out%y)
   call test(point_out == point_ref)

   call swap_points(point_in, point_ref)
   call transrot_back(point_out%x, point_out%y, point_in%x, point_in%y)
   call test(point_out == point_ref)

   call stop_test

contains

   subroutine swap_points(p1, p2)
      type(point), intent(inout) :: p1, p2
      type(point) :: temp

      temp = p1
      p1 = p2
      p2 = temp
   end subroutine swap_points

end program transrot_test
