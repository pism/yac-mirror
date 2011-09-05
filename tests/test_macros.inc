!------------------------------------------------------------------------
! Copyright 2010, DKRZ, Hamburg, Germany.
! All rights reserved. Use is subject to OASIS4 license terms.
!------------------------------------------------------------------------

#define test(arg) test_r((arg), __FILE__, __LINE__)
#define test_v(arg) test_v_r((arg), __FILE__, __LINE__)

module utest

   implicit none

   private

   public :: start_test, stop_test, start_timer, stop_timer, &
             test_v_r, test_r, exit_tests

   integer :: utest_testcount, utest_errorcount
   real    :: start, end

contains

   subroutine start_test (name)
      character(len=*), intent(in) :: name
      utest_errorcount = 0
      utest_testcount = 0
#ifdef VERBOSE
      print *, "testing ", name, ":"
#endif
   end subroutine start_test

   subroutine stop_test ()
#ifdef VERBOSE
      if (utest_errorcount == 0) then
         print *, "all",utest_testcount, "test(s) succeeded"
      else
         write(0,*) utest_errorcount, " out of ", &
                    utest_testcount, " test(s) failed"
      endif
#endif
   end subroutine stop_test

   subroutine start_timer (name)
      character(len=*), intent(in) :: name
      call cpu_time(start)
#ifdef VERBOSE
      print *, "start timing ", name
#endif
   end subroutine start_timer

   subroutine stop_timer ()
      call cpu_time(end)
#ifdef VERBOSE
      print '(" elapsed time:",f6.3," seconds.")',end-start
#endif
   end subroutine stop_timer

   subroutine test_v_r(arg, file, line)

      logical, intent(in) :: arg
      integer, intent(in) :: line
      character(len=*), intent(in) :: file

      utest_testcount = utest_testcount + 1
      if (arg) then
#ifdef VERBOSE
         print *, "- test", utest_testcount, "succeeded"
#endif
         return
      else
         utest_errorcount = utest_errorcount + 1
#ifdef VERBOSE
         write(0,*) "- test", utest_testcount, "failed (",file," :", line, ")"
#endif
      endif

   end subroutine test_v_r

   subroutine test_r(arg, file, line)

      logical, intent(in) :: arg
      integer, intent(in) :: line
      character(len=*), intent(in) :: file

      utest_testcount = utest_testcount + 1
      if (arg) then
#ifdef VERBOSE
         print *, "- test", utest_testcount, "succeeded"
#endif
         return
      else
         utest_errorcount = utest_errorcount + 1
#ifdef VERBOSE
         write(0,*) "- test", utest_testcount, "failed (",file," :", line, ")"
#endif
      endif

   end subroutine test_r

   subroutine exit_tests()

      if (utest_errorcount > 0) then
         stop 1
      endif
   end subroutine exit_tests

end module utest
