# ACX_FC_C_MPI_COMPATIBLE([MPI_LAUNCH],[CONDITION])
# ---------------------------------------------------------------------
# Checks whether C and FC MPI libraries are compatible. Compiles C code
# that make calls to MPI functions and tries to link it to a Fortran
# program. It is implied that the Fortran compiler supports C binding
# and all the compiler and linking flags are already set. To make the
# result of the test more reliable, the resulting program can be run
# with an MPI_LAUNCH command. The run is performed if the CONDITION
# is satisfied. If CONDITION is not specified but MPI_LAUNCH is, the
# program will be run unconditionally. The result is either "yes" or
# "no" and is cached as acx_cv_fc_c_mpi_compatible.
AC_DEFUN([ACX_FC_C_MPI_COMPATIBLE], [
AC_REQUIRE([AC_PROG_CC])dnl
AC_REQUIRE([AC_PROG_FC])dnl
AC_CACHE_CHECK([whether C and Fortran MPI libraries are compatible], [acx_cv_fc_c_mpi_compatible],
  [acx_cv_fc_c_mpi_compatible=no
   AC_LANG_PUSH([C])
   ac_compile="$ac_compile && cp conftest.$ac_objext conftest_foo.$ac_objext"
   AC_COMPILE_IFELSE([AC_LANG_SOURCE([[
#include <stdlib.h>
#include <mpi.h>
void foo()
{ int world_size, world_rank, name_len;
  char processor_name[MPI_MAX_PROCESSOR_NAME];
  MPI_Init(NULL, NULL);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Get_processor_name(processor_name, &name_len);
  MPI_Finalize(); }]])],
     [AC_LANG_PUSH([Fortran])
      acx_fc_c_mpi_compatible_LIBS_save=$LIBS
      LIBS="conftest_foo.$ac_objext $acx_fc_c_mpi_compatible_LIBS_save"
      AC_LINK_IFELSE([AC_LANG_SOURCE([[
     program conftest
       implicit none
       interface
         subroutine foo() bind(c)
         end subroutine
       end interface
       call foo
     end]])],
        [m4_ifval([$1],
           [AS_IF([test m4_default([$2],[true])],
              [acx_fc_c_mpi_compatible_try='$1 -n 1 ./conftest$ac_exeext >&AS_MESSAGE_LOG_FD 2>&1'
               AC_TRY_EVAL([acx_fc_c_mpi_compatible_try])
               AS_IF([test $ac_status -eq 0],
                 [acx_cv_fc_c_mpi_compatible=yes])],
              [acx_cv_fc_c_mpi_compatible=yes])],
           [acx_cv_fc_c_mpi_compatible=yes])])
      LIBS=$acx_fc_c_mpi_compatible_LIBS_save
      AC_LANG_POP([Fortran])])
   rm -f conftest_foo.$ac_objext
   AC_LANG_POP([C])])])
