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
ACX_FORTRAN_CHECK_MODULE([ISO_C_BINDING], [integer(c_int) :: a])
AM_CONDITIONAL([use_iso_c_fortran],
  [test x"$acx_cv_fortran_have_module_ISO_C_BINDING" = xyes])
AS_IF([test x"$acx_cv_fortran_have_module_ISO_C_BINDING" != xyes],
  [AC_DEFINE([__WITHOUT_ISO_C_BINDING],,[Fortran ISO C module is working])])
AC_PROG_RANLIB
AC_CONFIG_FILES([Makefile src/Makefile tests/Makefile perf/Makefile \
                 examples/Makefile])
AC_OUTPUT
