program bisection_search_perf_test

  implicit none

  integer, parameter :: iter = 10       ! number of calls for performance measure
  integer, parameter :: idim = 511      ! length of auxillary axis
  integer, parameter :: ndim = 1000000  ! length of coordinate array

  integer            :: n

  integer            :: position(ndim)
  logical            :: found(ndim)

  real               :: test(ndim)
  real               :: axis(idim)

  ! ---------------------------------------------------------------------
  ! performance test
  ! ---------------------------------------------------------------------

  do n = 1, idim
     axis (n) = float(n)
  enddo

  do n = 1, ndim
     test(n) = float(n) * (float(idim)/float(ndim))
  enddo

  do n = 1, iter
     call bisection_search      ( test, ndim, axis, idim, position, found )
  enddo

  do n = 1, iter
     call bisection_search_2dir ( test, ndim, axis, idim, position, found )
  enddo

end program bisection_search_perf_test
