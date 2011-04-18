!-----------------------------------------------------------------------
! Copyright 2006-2010, NEC Europe Ltd., London, UK.
! All rights reserved. Use is subject to OASIS4 license terms.
!-----------------------------------------------------------------------

subroutine check_overlap ( n_corners_src, src, n_corners_tgt, tgt, overlap )
  !
  use coupham_structs, only : line_dble
  !
  implicit none
  !
  ! !INPUT PARAMETERS:
  !
  Integer, Intent(In)           :: n_corners_src
  Integer, Intent(In)           :: n_corners_tgt
  Type (line_dble), Intent(In)  :: src(n_corners_src)
  Type (line_dble), Intent(In)  :: tgt(n_corners_tgt)
  !
  ! !OUTPUT PARAMETERS:
  !
  Logical, Intent(Out)          :: overlap
  !
  ! !LOCAL VARIABLES
  !
  Integer                       :: i, j

  Logical                       :: intersect_dble
  Logical                       :: inside_dble
  Logical                       :: exact_dble
  !
  ! !DESCRIPTION:
  !
  ! http://local.wasp.uwa.edu.au/~pbourke/geometry/lineline2d/index.html
  ! http://local.wasp.uwa.edu.au/~pbourke/geometry/insidepoly/
  ! http://en.wikipedia.org/wiki/Point_in_polygon
  !
  ! !REVISION HISTORY:
  !
  !   Date      Programmer   Description
  ! ----------  ----------   -----------
  ! 07.12.04    R. Redler    created
  !
  !EOP
  !----------------------------------------------------------------------
  !
  !  Initialization
  !
  overlap = .false.
  !
  !  Test intersection of two edges
  !
  do j = 1, n_corners_tgt
     do i = 1, n_corners_src
        overlap = intersect_dble ( src(i), tgt(j) )
        if ( overlap ) return
     enddo
  enddo
  !
  !  Test whether one point is inside the cell
  !
  overlap = inside_dble ( n_corners_src, n_corners_tgt, src, tgt )
  if ( overlap ) return
  !
  !  Test whether source and target cell have an exact match
  !
  if ( n_corners_src == n_corners_tgt ) &
       overlap = exact_dble ( n_corners_src, src, tgt )

end subroutine check_overlap



logical function intersect_dble ( line1, line2 )

  use coupham_structs, only : shlon, line_dble, zero, one
  implicit none

  type(line_dble) :: line1
  type(line_dble) :: line2

  Double Precision, Parameter :: tol = 1.0d-12

  Double Precision :: determinant
  Double Precision :: numer1
  Double Precision :: numer2

  integer          :: i

  ! For calculating the intersection of two lines see e.g.
  ! http://local.wasp.uwa.edu.au/~pbourke/geometry/lineline2d/index.html

  intersect_dble = .false.

  determinant = ( line2%p2%y - line2%p1%y ) * ( line1%p2%x - line1%p1%x ) - &
                ( line2%p2%x - line2%p1%x ) * ( line1%p2%y - line1%p1%y )

  if ( abs(determinant) < tol ) return ! lines are parallel

  ! We add or subtract 360.0 deg from the x-coordinates of
  ! the two points belonging to line 1 in addition to the
  ! standard case

  do i = 0, 2

     numer1 = ( line2%p2%x - line2%p1%x                ) * &
              ( line1%p1%y - line2%p1%y                ) - &
              ( line2%p2%y - line2%p1%y                ) * &
              ( line1%p1%x - line2%p1%x +     shlon(i) )

     numer2 = ( line1%p2%x - line1%p1%x                ) * &
              ( line1%p1%y - line2%p1%y                ) - &
              ( line1%p2%y - line1%p1%y                ) * &
              ( line1%p1%x - line2%p1%x +     shlon(i) )

     if ( ( numer1/determinant >= zero .and. numer1/determinant <= one ) .and. &
          ( numer2/determinant >= zero .and. numer2/determinant <= one ) ) then
        intersect_dble = .true.

        return
     endif

  enddo

end function intersect_dble



logical function inside_dble ( nbr_corners_src, nbr_corners_tgt, src, tgt )

  use coupham_structs, only : shlon, line_dble
  implicit none

  Integer, Intent(In)           :: nbr_corners_src
  Integer, Intent(In)           :: nbr_corners_tgt
  Type (line_dble), Intent(In)  :: src(nbr_corners_src)
  Type (line_dble), Intent(In)  :: tgt(nbr_corners_tgt)

  Double Precision :: nominator, denominator, xinters

  integer          :: i, k, n, counter

  ! Here we use a ray casting algorithm, see e.g.
  ! http://en.wikipedia.org/wiki/Point_in_polygon
  ! http://local.wasp.uwa.edu.au/~pbourke/geometry/insidepoly/

  inside_dble = .false.

  ! We add or subtract 360.0 deg from the x-coordinates of the element
  ! for which we do the investigation in the n-loop

  do n = 0, 2

     ! First we check whether any of the target corners falls
     ! into the source element. In case of dealing with parallel
     ! edges between source and target cells this test is more
     ! robust than the above (testing for intersection between any
     ! two edges).

     do k = 1, nbr_corners_tgt

        counter = 0

        do i = 1, nbr_corners_src
#if 0
           if ( (src(i)%p1%y <= tgt(k)%p1%y  .and. &
                 tgt(k)%p1%y <  src(i)%p2%y) .or.  &
                (src(i)%p2%y <= tgt(k)%p1%y  .and. &
                 tgt(k)%p1%y <  src(i)%p1%y) ) then
              nominator   = (src(i)%p2%x-src(i)%p1%x) * (tgt(k)%p1%y-src(i)%p1%y)
              denominator =  src(i)%p2%y-src(i)%p1%y
              xinters     = nominator/denominator + src(i)%p1%x
              if ( tgt(k)%p1%x + shlon(n) < xinters ) counter = counter + 1
           endif
#else
           if ( tgt(k)%p1%y > min(src(i)%p1%y,src(i)%p2%y) ) then
              if ( tgt(k)%p1%y <= max(src(i)%p1%y,src(i)%p2%y) ) then
                 if ( tgt(k)%p1%x + shlon(n) <= max(src(i)%p1%x,src(i)%p2%x) ) then 
                    if ( src(i)%p1%y /= src(i)%p2%y ) then
                       nominator   = (tgt(k)%p1%y-src(i)%p1%y) * (src(i)%p2%x-src(i)%p1%x)
                       denominator = (src(i)%p2%y-src(i)%p1%y)
                       xinters     = nominator / denominator + src(i)%p1%x
                       if ( src(i)%p1%x == src(i)%p2%x .or. &
                            tgt(k)%p1%x + shlon(n) <= xinters ) counter = counter + 1
                    endif
                 endif
              endif
           endif
#endif
        enddo

        if ( mod(counter,2) /= 0 ) then
           inside_dble = .true.
           return
        endif

     enddo

     ! Second we check whether any of the source corners falls
     ! into the target element.

     do k = 1, nbr_corners_src

        counter = 0

        do i = 1, nbr_corners_tgt
#if 0
           if ( (tgt(i)%p1%y <= src(k)%p1%y  .and. &
                 src(k)%p1%y <  tgt(i)%p2%y) .or.  &
                (tgt(i)%p2%y <= src(k)%p1%y  .and. &
                 src(k)%p1%y <  tgt(i)%p1%y) ) then
              nominator   = (tgt(i)%p2%x-tgt(i)%p1%x) * (src(k)%p1%y-tgt(i)%p1%y)
              denominator =  tgt(i)%p2%y-tgt(i)%p1%y
              xinters     = nominator/denominator + tgt(i)%p1%x
              if ( src(k)%p1%x + shlon(n) < xinters ) counter = counter + 1
           endif
#else
           if ( src(k)%p1%y > min(tgt(i)%p1%y,tgt(i)%p2%y) ) then
              if ( src(k)%p1%y <= max(tgt(i)%p1%y,tgt(i)%p2%y) ) then
                 if ( src(k)%p1%x + shlon(n) <= max(tgt(i)%p1%x,tgt(i)%p2%x) ) then 
                    if ( tgt(i)%p1%y /= tgt(i)%p2%y ) then
                       nominator   = (src(k)%p1%y-tgt(i)%p1%y) * (tgt(i)%p2%x-tgt(i)%p1%x)
                       denominator = (tgt(i)%p2%y-tgt(i)%p1%y)
                       xinters     = nominator / denominator + tgt(i)%p1%x
                       if ( tgt(i)%p1%x == tgt(i)%p2%x .or. &
                            src(k)%p1%x + shlon(n) <= xinters ) counter = counter + 1
                    endif
                 endif
              endif
           endif
#endif
        enddo

        if ( mod(counter,2) /= 0 ) then
           inside_dble = .true.
           return
        endif

     enddo

  enddo

end function inside_dble



logical function exact_dble ( nbr_corners, src, tgt )

  use coupham_structs, only : shlon, line_dble
  implicit none

  Integer, Intent(In)           :: nbr_corners
  Type (line_dble), Intent(In)  :: src(nbr_corners)
  Type (line_dble), Intent(In)  :: tgt(nbr_corners)

  Double Precision :: tol = 1.0d-12

  integer          :: i, j, k, n

  exact_dble = .false.

  ! We add or subtract 360.0 deg from the x-coordinates of
  ! the two points belonging the source point 1 in addition
  ! to the standard case.

  do k = 0, 2
     n = 0
     do i = 1, nbr_corners
        do j = 1, nbr_corners
           if ( abs(src(i)%p1%x + shlon(k) - tgt(j)%p1%x) < tol .and. &
                abs(src(i)%p1%y            - tgt(j)%p1%y) < tol ) then
              n = n + 1
              exit
           endif
        enddo
     enddo
     exact_dble = ( n > 2 ) ! this may not detect all cases
     if ( exact_dble ) return
  enddo

end function exact_dble
