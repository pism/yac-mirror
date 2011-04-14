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
  real               :: test1(5)
  real               :: axis(idim)

  ! ---------------------------------------------------------------------
  ! Test boundaries and one point
  ! ---------------------------------------------------------------------

  test1(1) = float(1)-1.0
  test1(2) = float(1) 
  test1(3) = 40.0
  test1(4) = float(idim) 
  test1(5) = float(idim)+1.0 

  do i = 1, idim
     axis (i) = float(idim-i+1)
  enddo

  print *, ' ----- backward bisection_search_2dir ------ '

  do n = 1, 5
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

  do n = 1, 5

     call bisection_search ( test1(n), 1, axis, idim, position, found )

     if ( found(1) ) then
        print 9980 , test1(n), ' in box ', position(1), ':', &
             axis(position(1)), ' - ', axis(position(1)+1), found(1)
     else
        print 9990 , test1(n), ' in box ', position(1), ':', found(1)
     endif

  enddo

  print *, ' ------ forward bisection_search ------------- '

  do n = 1, 5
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

! ***********************************************************************

subroutine bisection_search ( value, data_length, axis, axis_length, position, found )

  ! ---------------------------------------------------------------------
  ! bisection_search which relies on the assumption that to
  ! array elements in axis are monotonically increasing in value
  ! ---------------------------------------------------------------------

  implicit none

  integer, intent (in)  :: axis_length
  integer, intent (in)  :: data_length

  real, intent (in)     :: axis(axis_length)
  real, intent (in)     :: value(data_length)

  integer, intent (out) :: position(data_length)
  logical, intent (out) :: found(data_length)

  integer :: item

  integer :: upper, lower, middle

  real    :: lbnd
  real    :: ubnd

  found = .true.

  lbnd = axis(1)
  ubnd = axis(axis_length)

  ! ---------------------------------------------------------------------
  ! test upper and lower bounds
  ! ---------------------------------------------------------------------

  do item = 1, data_length

     lower = 0
     upper = axis_length+1

     if ( value(item) <= lbnd .or. value(item) >= ubnd ) then

        if ( value(item) == lbnd ) then
           position(item) = 1
           cycle
        endif

        if ( value(item) == ubnd ) then
           position(item) = axis_length-1
           cycle
        endif

        if ( value(item) < lbnd ) then
           found(item)    = .false. 
           position(item) = lower
           cycle
        endif

        if ( value(item) > ubnd ) then
           found(item)    = .false. 
           position(item) = upper
           cycle
        endif

     endif

     ! ---------------------------------------------------------------------
     ! bisection search
     ! ---------------------------------------------------------------------

     do while ( upper - lower > 1 )

        middle = ( upper + lower ) / 2

        if ( value(item) > axis(middle) ) then
           lower = middle
        else  
           upper = middle
        endif

     enddo

     position(item) = lower

  enddo

end subroutine bisection_search

! ***********************************************************************

subroutine bisection_search_2dir ( value, data_length, axis, axis_length, position, found )

  ! ---------------------------------------------------------------------
  ! variant of bisection search which is able to handle monotonous
  ! increasing and decreasing axis that have to be searched
  ! bisection_search_2dir 20% slower than bisection_search for small array lengths.
  ! Both routines are faster when they can work on value arrays.
  ! The longer the axis arrays are the less pronounced becomes the
  ! performance difference.
  ! ---------------------------------------------------------------------

  integer, intent (in)  :: axis_length
  integer, intent (in)  :: data_length

  real, intent (in)     :: axis(axis_length)
  real, intent (in)     :: value(data_length)

  integer, intent (out) :: position(data_length)
  logical, intent (out) :: found(data_length)

  integer :: upper, lower, middle
  integer :: item

  real    :: lower_bound, lbnd
  real    :: upper_bound, ubnd

  found = .true.

  lower_bound = min(axis(1),axis(axis_length))
  upper_bound = max(axis(1),axis(axis_length))

  lbnd = axis(1)
  ubnd = axis(axis_length)

  ! ---------------------------------------------------------------------
  ! test upper and lower bounds
  ! ---------------------------------------------------------------------

  do item = 1, data_length

     lower = 0
     upper = axis_length+1

     if ( value(item) <= lower_bound .or. value(item) >= upper_bound ) then

        if ( value(item) == lbnd ) then
           position(item) = 1
           cycle
        endif

        if ( value(item) == ubnd ) then
           position(item) = axis_length-1
           cycle
        endif

        if ( value(item) < lbnd .EQV. ubnd > lbnd ) then
           found(item)    = .false.
           position(item) = lower
           cycle
        endif

        if ( value(item) > ubnd .EQV. ubnd > lbnd ) then
           found(item)    = .false.
           position(item) = upper
           cycle
        endif

     endif

     ! ---------------------------------------------------------------------
     ! bisectional search
     ! ---------------------------------------------------------------------

     do while ( upper - lower > 1 )

        middle = ( upper + lower ) / 2

        if ( ( ubnd > lbnd ) .EQV. value(item) > axis(middle) ) then
           lower = middle
        else  
           upper = middle
        endif

     enddo

     position(item) = lower

  enddo

end subroutine bisection_search_2dir
