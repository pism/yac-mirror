!------------------------------------------------------------------------
! Copyright 2010, DKRZ, Hamburg, Germany.
! All rights reserved. Use is subject to OASIS4 license terms.
!------------------------------------------------------------------------

#include "test_macros.inc"

program overlap_test

   use coupham_structs, only : line_dble, shlon
   use utest

   implicit none

   type(line_dble)  :: A(4), B(4)
   logical          :: has_overlap
   integer          :: i

   ! initating global variable needed by overlap_dble :(
   shlon = (/0.0, -360.0, 360.0/)

   call start_test("cells overlap")

      do i = lbound(shlon,1), ubound(shlon,1)
         ! B is within A
         A(1)%p1%x = -16.9189067783954670
         A(2)%p1%x = -14.8983498405395949
         A(3)%p1%x = -14.8663077006549429
         A(4)%p1%x = -16.8935456207927928

         A(1)%p2%x = -14.8983498405395949
         A(2)%p2%x = -14.8663077006549429
         A(3)%p2%x = -16.8935456207927928
         A(4)%p2%x = -16.9189067783954670

         A(1)%p1%y = 42.6693139217827593
         A(2)%p1%y = 42.6505696135177459
         A(3)%p1%y = 44.1537492302363717
         A(4)%p1%y = 44.1757425575779052

         A(1)%p2%y = 42.6505696135177459
         A(2)%p2%y = 44.1537492302363717
         A(3)%p2%y = 44.1757425575779052
         A(4)%p2%y = 42.6693139217827593

         B(1)%p1%x = -15.6117753982543945 + shlon(i)
         B(2)%p1%x = -15.0301752090454102 + shlon(i)
         B(3)%p1%x = -15.2238006591796875 + shlon(i)
         B(4)%p1%x = -15.8087253570556641 + shlon(i)

         B(1)%p2%x = -15.0301752090454102 + shlon(i)
         B(2)%p2%x = -15.2238006591796875 + shlon(i)
         B(3)%p2%x = -15.8087253570556641 + shlon(i)
         B(4)%p2%x = -15.6117753982543945 + shlon(i)

         B(1)%p1%y = 42.9113769531250000
         B(2)%p1%y = 43.0533523559570312
         B(3)%p1%y = 43.4789505004882812
         B(4)%p1%y = 43.3361511230468750
         
         B(1)%p2%y = 43.0533523559570312
         B(2)%p2%y = 43.4789505004882812
         B(3)%p2%y = 43.3361511230468750
         B(4)%p2%y = 42.9113769531250000

         call check_overlap (4, 4, A, B, has_overlap)
         call test (has_overlap)

         call check_overlap (4, 4, B, A, has_overlap)
         call test (has_overlap)
      enddo ! i

   call stop_test

end program overlap_test
