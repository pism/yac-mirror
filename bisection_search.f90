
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
