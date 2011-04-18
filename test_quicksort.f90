program quicksort_test

  integer, parameter :: iter      = 100
  integer, parameter :: data_size = 1000000

  integer            :: i, n
  integer            :: number

  real               :: harvest
  integer            :: a(data_size)
  integer            :: index(data_size)

  ! data_size = 10^6 dauert 0.07 Sekunden für ein quicksort.

  do i = 1, iter
     do n = 1, data_size
        a(n) = n ! data_size - n + 1
     enddo
     call quicksort ( a, n )
     call quicksort_index ( a, n, index )
  enddo

end program quicksort_test

