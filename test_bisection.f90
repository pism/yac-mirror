program bisection_search_test

  implicit none

  integer, parameter :: iter = 10       ! number of calls for performance measure
  integer, parameter :: idim = 511      ! length of auxillary axis
  integer, parameter :: ndim = 1000000  ! length of coordinate array

  integer            :: i, n

  integer            :: position(ndim)

  logical            :: found(ndim)

  real               :: frac
  real               :: test(ndim)
  real               :: test1(8)
  real               :: axis(idim)

  ! ---------------------------------------------------------------------
  ! Test boundaries and one point
  ! ---------------------------------------------------------------------

  test1(1) = float(1)-0.5
  test1(2) = float(1) 
  test1(3) = float(1)+0.5
  test1(4) = 40.5
  test1(5) = 250.5  
  test1(6) = float(idim)-0.5 
  test1(7) = float(idim) 
  test1(8) = float(idim)+0.5 

  do i = 1, idim
     axis (i) = float(idim-i+1)
  enddo

  print *, ' ----- backward bisection_search_2dir ------ '

  do n = 1, size(test1)
     call bisection_search_2dir ( test1(n), 1, axis, idim, position, found )

     if ( found(1) ) then
        print 9980 , test1(n), ' in box ', position(1), ':', &
             axis(position(1)), ' - ', axis(position(1)+1), found(1)
     else
        print 9990 , test1(n), ' in box ', position(1), ':', found(1)
     endif

  enddo

  print *, ' ----- forward bisection_search ------------ '

  do i = 1, idim
     axis (i) = float(i)
  enddo

  do n = 1, size(test1)

     call bisection_search ( test1(n), 1, axis, idim, position, found )

     if ( found(1) ) then
        print 9980 , test1(n), ' in box ', position(1), ':', &
             axis(position(1)), ' - ', axis(position(1)+1), found(1)
     else
        print 9990 , test1(n), ' in box ', position(1), ':', found(1)
     endif

  enddo

  print *, ' ------ forward bisection_search ------------- '

  do n = 1, size(test1)
     call bisection_search_2dir ( test1(n), 1, axis, idim, position, found )

     if ( found(1) ) then
        print 9980 , test1(n), ' in box ', position(1), ':', &
             axis(position(1)), ' - ', axis(position(1)+1), found(1)
     else
        print 9990 , test1(n), ' in box ', position(1), ':', found(1)
     endif

  enddo

  ! ---------------------------------------------------------------------
  ! work on whole array, for performance comparision test both
  ! ---------------------------------------------------------------------

  do n = 1, ndim
     frac = float(idim)/float(ndim)
     test(n) = float(n) * frac
  enddo

  do n = 1, iter
     call bisection_search      ( test, ndim, axis, idim, position, found )
  enddo

  ! too prevent form being optimized away write result to file
  write ( unit = 10 )  position

  do n = 1, iter
     call bisection_search_2dir ( test, ndim, axis, idim, position, found )
  enddo

  ! too prevent form being optimized away write result to file
  write ( unit = 11 )  position

9980 format (f6.1,a8,i4,a3,f6.1,a3,f6.1,l2)
9990 format (f6.1,a8,i4,a18,l2)

end program bisection_search_test
