AC_PREREQ([2.61])
AC_INIT([coupham],[0.0.1],[hanke@dkrz.de])
AC_CONFIG_SRCDIR([src/grid.c])
AC_CONFIG_AUX_DIR([config])
AC_CONFIG_MACRO_DIR([m4])
AM_INIT_AUTOMAKE([1.10.1 foreign])
AM_MAINTAINER_MODE
AC_CONFIG_HEADER([include/config.h])

# tests for programs and corresponding features
AC_PROG_CC
AC_PROG_CC_C99
AC_C_RESTRICT
AC_PROG_FC
AC_FC_SRCEXT([F90])
AC_LANG_PUSH([Fortran])
AC_PROG_FPP
AC_LANG_POP([Fortran])
ACX_FORTRAN_CHECK_MODULE([ISO_C_BINDING], [integer(c_int) :: a])
AM_CONDITIONAL([use_iso_c_fortran],
  [test x"$acx_cv_fortran_have_module_ISO_C_BINDING" = xyes])
AS_IF([test x"$acx_cv_fortran_have_module_ISO_C_BINDING" != xyes],
  [AC_DEFINE([__WITHOUT_ISO_C_BINDING],,[Fortran ISO C module is working])])
AC_PROG_RANLIB

# MPI check
AC_ARG_ENABLE([MPI],
  [AC_HELP_STRING([--enable-MPI],dnl
   [compile for and use MPI environment @<:@default: auto@:>@])],
   [AS_IF([test x"$enable_MPI" != no],
      [force_enable_MPI=yes])])
AS_IF([test x"$enable_MPI" = xno],
  [MPI_LIB=""],
  [enable_MPI=yes
   ACX_FORTRAN_PACKAGE([MPI], [mpif.h],,,dnl
     [AC_MSG_WARN([Required include mpif.h not found or not compilable.])
      enable_MPI=no],[mpi_waitall],dnl
[mpi mpi_f90 mpi_f77 mpich],[[-lmpi_f77 -lmpi],[-lmpi]],,dnl
     [AC_MSG_WARN([Cannot link Fortran MPI programs.])
      enable_MPI=no],[])
   ACX_C_PACKAGE([MPI],[mpi.h],,,dnl
     [AC_MSG_WARN([Required header mpi.h not found or not compilable.])
      enable_MPI=no],[MPI_Waitall],[mpi mpich],,,dnl
     [AC_MSG_WARN([Cannot link C MPI programs.])
      enable_MPI=no])
  ])
AS_IF([test x"$enable_MPI" = xyes],
  [AC_DEFINE([USE_MPI],[1],[use MPI parallel process environment])])
AM_CONDITIONAL([USE_MPI],
  [test x"$enable_MPI" = xyes])

# output
AC_CONFIG_FILES([Makefile src/Makefile tests/Makefile perf/Makefile \
                 examples/Makefile])
AC_OUTPUT
