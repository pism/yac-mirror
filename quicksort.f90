program quicksort_test

  integer, parameter :: iter      = 100
  integer, parameter :: data_size = 1000000

  integer            :: i, n
  integer            :: number

  real               :: harvest
  integer            :: a(data_size)

  ! data_size = 10^6 dauert 0.07 Sekunden für ein quicksort.

  do i = 1, iter
     do n = 1, data_size
        a(n) = n ! data_size - n + 1
     enddo
     call quicksort ( a, n )
  enddo

end program quicksort_test


subroutine quicksort(a, n)

  implicit none
  !
  ! !INPUT PARAMETERS:
  !
  integer, intent(In)    :: n
  !
  ! !INPUT/OUTPUT PARAMETERS:
  !
  integer, intent(InOut) :: a(n)
  !
  ! !LOCAL VARIABLES
  !
  integer, Parameter     :: pointer_inc = 64
  integer                :: pointer_size
  integer, pointer       :: stackl(:), stackr(:)
  integer, pointer       :: new_stackl(:), new_stackr(:)

  integer                :: i, j, k, l, r, s
  integer                :: w, x
  !
  ! !DESCRIPTION:
  !
  ! Non-recursive stack version of Quicksort from N. Wirth's Pascal Book,
  ! 'Algorithms + Data Structures = Programms'.
  !
  ! taken from:
  !    http://www.nag.com/nagware/examples.asp
  !    http://www.nag.com/nagware/Examples/nur.f90
  !
  ! see also:
  !    http://en.wikipedia.org/wiki/Quicksort
  !
  ! !REVISION HISTORY:
  !
  !   Date      Programmer   Description
  ! ----------  ----------   -----------
  ! 19.07.95    Alan Miller  created
  ! 07.04.10    R. Redler    revised
  !
  !----------------------------------------------------------------------
  !
  !  Initialization
  !
  pointer_size = pointer_inc

  allocate(new_stackl(pointer_inc), new_stackr(pointer_inc))

  stackl => new_stackl
  stackr => new_stackr

  s = 1
  stackl(1) = 1
  stackr(1) = n
  !
  !  Start sorting
  !        
  ! ... keep taking the top request from the stack until s = 0.

  do while (s /= 0)

     l = stackl(s)
     r = stackr(s)
     s = s - 1

     ! ... keep splitting a(l), ... ,a(r) until l>= r.

     do while (l < r)

        i = l
        j = r
        k = (l+r) / 2
        x = a(k)

        ! ... repeat until i > j.

        do
           do
              if (a(i) < x) then ! Search from lower end
                 i = i + 1
                 cycle
              else
                 exit
              end if
           end do

           do
              if (x < a(j)) then ! Search from upper end
                 j = j - 1
                 cycle
              else
                 exit
              end if
           end do

           if (i <= j) then ! Swap positions i & j
              w = a(i)
              a(i) = a(j)
              a(j) = w
              i = i + 1
              j = j - 1
              if (i.gt.j) exit
           else
              exit
           end if
        end do

        if (j-l >= r-i) then

           if (l < j) then

              if ( s+1 > pointer_size ) then
                 pointer_size = pointer_size + pointer_inc
                 allocate(new_stackl(pointer_size), new_stackr(pointer_size))
                 new_stackl(1:pointer_size-pointer_inc) = &
                      stackl(1:pointer_size-pointer_inc)
                 new_stackr(1:pointer_size-pointer_inc) = &
                      stackr(1:pointer_size-pointer_inc)
                 deallocate(stackl, stackr)
                 stackl => new_stackl
                 stackr => new_stackr
              endif

              s = s + 1
              stackl(s) = l
              stackr(s) = j
           end if
           l = i

        else

           if (i < r) then

              if ( s+1 > pointer_size ) then
                 pointer_size = pointer_size + pointer_inc
                 allocate(new_stackl(pointer_size), new_stackr(pointer_size))
                 new_stackl(1:pointer_size-pointer_inc) = &
                      stackl(1:pointer_size-pointer_inc)
                 new_stackr(1:pointer_size-pointer_inc) = &
                      stackr(1:pointer_size-pointer_inc)
                 deallocate(stackl, stackr)
                 stackl => new_stackl
                 stackr => new_stackr
              endif

              s = s + 1
              stackl(s) = i
              stackr(s) = r
           end if
           r = j

        end if

     enddo ! while ( l < r)

  enddo ! while (s /= 0)

end subroutine quicksort
