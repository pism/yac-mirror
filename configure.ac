AC_PREREQ([2.69])
AC_INIT([yac], [1.5.5], [hanke@dkrz.de], [],
  [https://doc.redmine.dkrz.de/YAC/html/index.html])
AC_CONFIG_MACRO_DIR([m4])
AC_CONFIG_AUX_DIR([config])
AC_CONFIG_SRCDIR([src/grid.c])

dnl Generate the private config header:
AC_CONFIG_HEADERS([src/config.h])
dnl Generate the public config header and avoid C-style block comments in
dnl it to safely include it into a Fortran source file:
AC_CONFIG_HEADERS([src/yac_config.h],
[sed 's%/\*.*\*/%%g' "$ac_file" > "$tmp/yac_config.h" || dnl
AC_MSG_ERROR([could not postprocess $ac_file])
rm -f "$ac_file"
mv "$tmp/yac_config.h" "$ac_file" || dnl
AC_MSG_ERROR([could not postprocess $ac_file])])
dnl Prevent yac_config from overriding macros defined in config.h when both
dnl headers are included:
AC_DEFINE([YAC_CONFIG_H], [], [do not include yac_config.h])

AC_CANONICAL_HOST

AM_INIT_AUTOMAKE([1.16.1 foreign subdir-objects])
dnl Enable silent rules by default with a workaround for the case when the
dnl version constraint above is relaxed:
m4_ifdef([AM_SILENT_RULES], [AM_SILENT_RULES([yes])])
AM_MAINTAINER_MODE

dnl Tests for the C compiler:
AC_PROG_CC_C99
AS_VAR_IF([ac_cv_prog_cc_c99], [no],
  [AC_MSG_FAILURE([unable to detect C compiler flag needed to accept C99])])
AC_C_RESTRICT
AC_TYPE_LONG_DOUBLE_WIDER
AS_VAR_IF([ac_cv_type_long_double_wider], [no],
  [AC_MSG_WARN([C "long double" does not have higher precision and/or dnl
greater range than "double"])])

dnl Tests for the Fortran compiler:
AC_PROG_FC
AC_LANG_PUSH([Fortran])
dnl Automake does not trace AC_FC_PP_SRCEXT/ACX_FC_PP_SRCEXT and therefore
dnl does not add their results to the compilation rules. But AC_FC_SRCEXT is
dnl traced, therefore, we temporarily redefine AC_FC_SRCEXT so it would
dnl expand to ACX_FC_PP_SRCEXT:
m4_pushdef([AC_FC_SRCEXT], [ACX_FC_PP_SRCEXT($@)])
AC_FC_SRCEXT([f90])
m4_popdef([AC_FC_SRCEXT])
dnl Handle possibly long expansions of the preprocessor macro __FILE__:
ACX_FC_LINE_LENGTH([unlimited])
ACX_FC_MODULE_NAMING([AC_SUBST([FCMODEXT], ["$acx_cv_fc_module_naming_ext"])])
AM_CONDITIONAL([FCMODUC], [test x"$acx_cv_fc_module_naming_upper" = xyes])
ACX_FC_MODULE_IN_FLAG([AC_SUBST([FCMODINC], ["$acx_cv_fc_module_in_flag"])])
ACX_FC_INCLUDE_FLAG([AC_SUBST([FCINC], ["$acx_cv_fc_ftn_include_flag"])])
ACX_FC_INCLUDE_FLAG_PP([AC_SUBST([FCPPINC], ["$acx_cv_fc_pp_include_flag"])])
ACX_FC_MODULE_CHECK([ISO_C_BINDING])
AC_LANG_POP([Fortran])

dnl Tests for static library generation tools:
AC_ARG_VAR([AR], [archiver command])
AC_CHECK_TOOL([AR], [ar], [:])
AS_VAR_IF([AR], [:], [AC_MSG_ERROR([the archiver command not found])])
AC_ARG_VAR([ARFLAGS], [archiver flags])
ARFLAGS=${ARFLAGS-cr}
AC_ARG_VAR([RANLIB], [archive indexer command])
AC_PROG_RANLIB

AC_ARG_VAR([MPI_LAUNCH], [MPI launcher command])

AC_ARG_ENABLE([lib-only],
  [AC_HELP_STRING([--enable-lib-only],
     [omit building examples and utility programs @<:@default=no@:>@])], [],
  [enable_lib_only=no])
AM_CONDITIONAL([ENABLE_LIB_ONLY],[test x"$enable_lib_only" = xyes])

dnl Variables for pkg-config file generation:
AC_SUBST([YAC_PKGCONF_CLIBS], ["-lyac"])
AS_IF([test -n "$LDFLAGS"],
  [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $LDFLAGS"])])

dnl Declare --with-external-* arguments so they would be on the top of the
dnl "Optional Packages" sections of the help message of the configure script:
AC_ARG_WITH([external-lapack],
[  --with-external-lapack  specify the interface to be used for enabling LAPACK
                          functions. The value of the argument is either 'yes',
                          'no', 'auto' or a space-separated list of the
                          following:
                              'mkl' - Intel MKL LAPACKE interface;
                              'lapacke' - Netlib LAPACKE interface;
                              'atlas' - ATLAS CLAPACK interface;
                              'clapack' - Netlib CLAPACK interface;
                              'fortran' - Fortran LAPACK interface.
                          If set to 'no', the bundled (very limited) version of
                          CLAPACK library is used. @<:@default=auto@:>@], [],
[with_external_lapack=auto])

AC_ARG_WITH([external-mtime],
  [AC_HELP_STRING([--with-external-mtime],
     [use external mtime instead of the bundled one @<:@default=no@:>@])], [],
  [with_external_mtime=no])

dnl Check for required libraries. There are several considerations regarding
dnl how the detection of the required libraries should be implemented:
dnl   1. A library might directly or indirectly depend on many other libraries.
dnl      For example, NetCDF, depending on how it is configured, might require
dnl      a subset of the following libraries: -lhdf5_hl, -lhdf5, -ldf,
dnl      -lpthread, -lsz, -lm, -lcurl, -lssl, -lcrypto -lz, -ljpeg, -lmpi,
dnl      -lszip, -lpnetcdf, etc. This makes it very hard to guess how to link
dnl      to -lnetcdf correctly. Especially if some of the libraries are static.
dnl      Thus, we try only -lnetcdf, and libnetcdf.so is expected to exist and
dnl      to have all the NEEDED and RPATH entries required to link it
dnl      correctly. If it's not the case, the users are expected to set
dnl      LDFLAGS, LIBS or PACKAGE_LANG_LIB (e.g. NETCDF_C_LIB, MPI_FC_LIB,
dnl      etc.) accordingly.
dnl   2. The same is applicable for Fortran intrinsic and runtime libraries
dnl      (e.g. libgfortran.so) required for linking a C application to a
dnl      Fortran library (e.g. liblapack.so). There is a standard Autoconf
dnl      macro AC_FC_LIBRARY_LDFLAGS that could help with this but it does not
dnl      always work (e.g. for NAG compiler), it does not know about
dnl      vendor-specific flags (e.g. -pgf90libs), and it's result often contain
dnl      many redundant flags. Thus, the users are expected to provide the
dnl      required flags manually when they want to link to a Fortran library
dnl      that does not have the NEEDED and RPATH entries for Fortran intrinsic
dnl      and runtime Fortran libraries. The only exception implemented so far
dnl      is for PGI compiler.

dnl Check for libm.
AC_SEARCH_LIBS([cos], [m])

dnl Checks for LAPACK library functions LAPACKE_dgels/dgels.
dnl There are several options for enabling LAPACK functions:
dnl   1. Intel MKL LAPACKE interface.
dnl   2. Netlib LAPACKE interface (Netlib LAPACK, OpenBLAS, etc.).
dnl   3. ATLAS CLAPACK interface (incompatible with Netlib CLAPACK).
dnl   4. Netlib CLAPACK interface.
dnl   5. Name-mangling interface to an external Fortran LAPACK library.
dnl   6. bundled Netlib CLAPACK library containing only those functions that
dnl      are required by YAC.
dnl Users can set the command line argument '--with-external-lapack' to specify
dnl which of the options the configure script should consider. The value of the
dnl argument is either one or a space-separated list of the following:
dnl   mkl - Intel MKL LAPACKE interface;
dnl   lapacke - Netlib LAPACKE interface;
dnl   atlas - ATLAS CLAPACK interface;
dnl   clapack - Netlib CLAPACK interface;
dnl   fortran - Fortran LAPACK interface.
dnl If '--with-external-lapack=yes', the configure script goes through the list
dnl of all possible values (in the mentioned order) and takes the first usable
dnl option. If none of the options is usable, the configuration fails. If
dnl '--with-external-lapack=no', the configure script enables usage of the
dnl bundled CLAPACK library. If '--with-external-lapack' is set to a single
dnl option, the configure script checks only that option and fails if the check
dnl fails. If '--with-external-lapack' is set to a list of options, the
dnl configure script goes through the list (respecting order) and enables the
dnl first usable option. If none of the options is usable, the configure script
dnl fails. By default, '--with-external-lapack=auto', which means the same as
dnl '--with-external-lapack=yes' but if none of the options is usable, the
dnl configure script enables usage of the bundled CLAPACK library.

AH_VERBATIM([YAC_LAPACK_INTERFACE_ID],
  [/* Define to the ID of LAPACK interface to be used:
   1 - for Intel MKL LAPACKE;
   2 - for Netlib LAPACKE;
   3 - for ATLAS CLAPACK;
   4 - for Netlib CLAPACK;
   5 - for Fortran LAPACK. */
#undef YAC_LAPACK_INTERFACE_ID])

ACX_LANG_PACKAGE_INIT([MKL], [-I], [-L])
AM_SUBST_NOTMAKE([MKL_CFLAGS])
AM_SUBST_NOTMAKE([MKL_CLIBS])
ACX_LANG_PACKAGE_INIT([LAPACKE], [-I], [-L])
AM_SUBST_NOTMAKE([LAPACKE_CFLAGS])
AM_SUBST_NOTMAKE([LAPACKE_CLIBS])
ACX_LANG_PACKAGE_INIT([ATLAS], [-I], [-L])
AM_SUBST_NOTMAKE([ATLAS_CFLAGS])
AM_SUBST_NOTMAKE([ATLAS_CLIBS])
ACX_LANG_PACKAGE_INIT([CLAPACK], [-I], [-L])
AM_SUBST_NOTMAKE([CLAPACK_CFLAGS])
AM_SUBST_NOTMAKE([CLAPACK_CLIBS])
ACX_LANG_PACKAGE_INIT([Fortran LAPACK], [], [-L])
AM_SUBST_NOTMAKE([FORTRAN_LAPACK_CLIBS])

AC_SUBST([LAPACK_CFLAGS])
AC_SUBST([LAPACK_CLIBS])
AC_SUBST([LAPACK_FCLIBS])

AS_CASE([$with_external_lapack],
  [yes|auto], [external_lapack_options='mkl lapacke atlas clapack fortran'],
  [no], [external_lapack_options=],
  [external_lapack_options=$with_external_lapack])

lapack_interface_found=no
yac_save_CFLAGS=$CFLAGS
for option in $external_lapack_options; do
  AS_CASE([$option],

    [mkl],
    [AS_UNSET([acx_cv_c_lib_func_LAPACKE_dgels_work])
     MKL_CFLAGS=${MKL_CFLAGS-$acx_c_MKL_inc_search_args}
     CFLAGS="$MKL_CFLAGS $CFLAGS"
     AC_CHECK_HEADER([mkl_lapacke.h],
       [ACX_LANG_LIB_SEARCH([MKL_CLIBS], [LAPACKE_dgels_work],
          [-mkl],
          [MKL_CLIBS=$acx_cv_c_lib_func_LAPACKE_dgels_work
           LAPACK_CFLAGS=$MKL_CFLAGS
           LAPACK_CLIBS=$MKL_CLIBS
           AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [1])
           AC_MSG_NOTICE([using Intel MKL LAPACKE interface])
           lapack_interface_found=yes], [:])], [:], [//])],

    [lapacke],
    [AS_UNSET([acx_cv_c_lib_func_LAPACKE_dgels_work])
     LAPACKE_CFLAGS=${LAPACKE_CFLAGS-$acx_c_LAPACKE_inc_search_args}
     CFLAGS="$LAPACKE_CFLAGS $CFLAGS"
     AC_CHECK_HEADER([lapacke.h],
       [ACX_LANG_LIB_SEARCH([LAPACKE_CLIBS], [LAPACKE_dgels_work],
          [ASX_PREPEND_LDFLAGS([$acx_c_LAPACKE_lib_search_args],
             [-llapacke], [-lopenblas], [-llapack -pgf77libs],
             [-llapack -lblas -pgf77libs])],
          [LAPACKE_CLIBS=$acx_cv_c_lib_func_LAPACKE_dgels_work
           LAPACK_CFLAGS=$LAPACKE_CFLAGS
           LAPACK_CLIBS=$LAPACKE_CLIBS
           AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [2])
           AC_MSG_NOTICE([using Netlib LAPACKE interface])
           lapack_interface_found=yes], [:])], [:], [//])],

    [atlas],
    [AS_UNSET([ac_cv_header_clapack_h])
     ATLAS_CFLAGS=${ATLAS_CFLAGS-$acx_c_ATLAS_inc_search_args}
     CFLAGS="$ATLAS_CFLAGS $CFLAGS"
     AC_CHECK_HEADER([clapack.h],
       [ACX_LANG_LIB_SEARCH([ATLAS_CLIBS], [clapack_dgels],
          [ASX_PREPEND_LDFLAGS([$acx_c_ATLAS_lib_search_args],
             [-lsatlas], [-ltatlas], [-latlas], [-llapack],
             [-llapack -lcblas -lf77blas -latlas])],
          [ATLAS_CLIBS=$acx_cv_c_lib_func_clapack_dgels
           LAPACK_CFLAGS=$ATLAS_CFLAGS
           LAPACK_CLIBS=$ATLAS_CLIBS
           AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [3])
           AC_MSG_NOTICE([using ATLAS CLAPACK interface])
           lapack_interface_found=yes], [:])], [:], [//])],

    [clapack],
    [AS_UNSET([ac_cv_header_clapack_h])
     AS_UNSET([acx_cv_c_lib_func_dgels_])
     CLAPACK_CFLAGS=${CLAPACK_CFLAGS-$acx_c_CLAPACK_inc_search_args}
     CFLAGS="$CLAPACK_CFLAGS $CFLAGS"
     AC_CHECK_HEADER([clapack.h],
       [ACX_LANG_LIB_SEARCH([CLAPACK_CLIBS], [dgels_],
          [],
          [CLAPACK_CLIBS=$acx_cv_c_lib_func_dgels_
           LAPACK_CFLAGS=$CLAPACK_CFLAGS
           LAPACK_CLIBS=$CLAPACK_CLIBS
           AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [4])
           AC_MSG_NOTICE([using Netlib CLAPACK interface])
           lapack_interface_found=yes], [:])], [:], [[#include <f2c.h>]])],

    [fortran],
    [AS_UNSET([acx_cv_c_lib_func_dgels_])
     ACX_FC_MANGLING_GLOBAL
     ACX_FC_MANGLING_SHVAR([dgels],
       [ACX_LANG_LIB_SEARCH([FORTRAN_LAPACK_CLIBS],
          [$acx_cv_fc_mangling_shvar_DGELS],
          [ASX_PREPEND_LDFLAGS([$acx_c_Fortran_LAPACK_lib_search_args],
             [-llapack], [-lopenblas], [-llapack -pgf77libs],
             [-llapack -lblas -pgf77libs])],
          [ACX_FC_MANGLING_DEFINE([YAC_FC],
             [LAPACK_CFLAGS=
              AS_VAR_COPY([LAPACK_CLIBS],
                [acx_cv_c_lib_func_$acx_cv_fc_mangling_shvar_DGELS])
              AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [5])
              AC_MSG_NOTICE([using Fortran LAPACK interface])
              lapack_interface_found=yes], [:])], [:])], [:])],

    [yes|no|auto],
    [AC_MSG_ERROR(['yes', 'no' and 'auto' cannot be elements of the list dnl
provided as a value of the argument --with-external-lapack; valid elements dnl
are 'mkl', 'lapacke', 'atlas', 'fortran', and 'clapack'])],

    [AC_MSG_ERROR([unexpected value of the argument dnl
--with-external-lapack='$option'; valid values are either 'yes', 'no', dnl
'auto' or a space-separated list of the following: 'mkl', 'lapacke', dnl
'atlas', 'fortran', 'clapack'])])

  CFLAGS=$yac_save_CFLAGS
  AS_VAR_IF([lapack_interface_found], [yes], [break])
done

AS_VAR_IF([lapack_interface_found], [yes],
  [AS_IF([test -n "$LAPACK_CLIBS"],
     [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $LAPACK_CLIBS"])])],
  [AS_CASE([$with_external_lapack],

     [yes],
     [AC_MSG_FAILURE([none of the supported LAPACK interfaces is available])],

     [no|auto],
     [LAPACK_CFLAGS="-I\$(top_srcdir)/clapack/INCLUDE"
      LAPACK_CLIBS="\$(top_builddir)/clapack/libyac_clapack.a"
      AS_VAR_APPEND([YAC_PKGCONF_CLIBS],[" -lyac_clapack"])
      AC_DEFINE([YAC_LAPACK_INTERFACE_ID], [4])
      AC_MSG_NOTICE([using bundled Netlib CLAPACK])
      with_external_lapack=no],

     [AC_MSG_FAILURE(
        [none of the requested LAPACK interfaces is available])])])
AM_CONDITIONAL([EXTERNAL_LAPACK], [test x"$with_external_lapack" != xno])

dnl Checks for mtime library.

ACX_LANG_PACKAGE_INIT([mtime], [-I], [-L])

AS_VAR_IF([with_external_mtime], [yes],
  [yac_save_CFLAGS=$CFLAGS
   MTIME_CFLAGS=${MTIME_CFLAGS-$acx_c_mtime_inc_search_args}
   CFLAGS="$MTIME_CFLAGS $CFLAGS"
   AC_CHECK_HEADER([mtime_datetime.h],
     [ACX_LANG_LIB_SEARCH([MTIME_CLIBS], [datetimeToString],
        [ASX_PREPEND_LDFLAGS([$acx_c_mtime_lib_search_args], [-lmtime])],
        [MTIME_CLIBS=$acx_cv_c_lib_func_datetimeToString
         AS_IF([test -n "$MTIME_CLIBS"],
           [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $MTIME_CLIBS"])])],
        [AC_MSG_FAILURE([cannot link to mtime library])])],
     [AC_MSG_FAILURE([mtime_datetime.h not found, enable usage of the dnl
bundled mtime library by re-configuring with the argument dnl
--without-external-mtime])], [//])
   CFLAGS=$yac_save_CFLAGS],
  [MTIME_CFLAGS="-I\$(top_srcdir)/mtime/include"
   MTIME_CLIBS="\$(top_builddir)/mtime/libyac_mtime.a"
   AS_VAR_APPEND([YAC_PKGCONF_CLIBS],[" -lyac_mtime"])])
AM_CONDITIONAL([EXTERNAL_MTIME], [test x"$with_external_mtime" = xyes])

dnl Checks for XML library.

AC_ARG_ENABLE([xml],
  [AC_HELP_STRING([--enable-xml],
     [enable XML parsing @<:@default=auto@:>@])], [],
  [enable_xml=auto])

ACX_LANG_PACKAGE_INIT([xml2], [-I], [-L], [/include/libxml2])

AS_IF([test x"$enable_xml" != xno],
  [yac_save_CFLAGS=$CFLAGS
   XML2_CFLAGS=${XML2_CFLAGS-$acx_c_xml2_inc_search_args}
   CFLAGS="$XML2_CFLAGS $CFLAGS"
   AC_CHECK_HEADER([libxml/xmlversion.h],
     [ACX_LANG_LIB_SEARCH([XML2_CLIBS], [xmlReadFile],
        [ASX_PREPEND_LDFLAGS([$acx_c_xml2_lib_search_args], [-lxml2])],
        [XML2_CLIBS=$acx_cv_c_lib_func_xmlReadFile
         AS_IF([test -n "$XML2_CLIBS"],
           [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $XML2_CLIBS"])])
         AC_DEFINE([YAC_XML_ENABLED], [], [Enable XML parsing])
         AC_MSG_NOTICE([XML parsing is enabled])
         enable_xml=yes],
        [AS_VAR_IF([enable_xml], [auto],
           [AC_MSG_WARN([cannot link to libxml2 library, dnl
XML parsing is disabled])
            enable_xml=no],
           [AC_MSG_FAILURE([cannot link to libxml2 library])])])],
     [AS_VAR_IF([enable_xml], [auto],
        [AC_MSG_WARN([libxml/xmlversion.h not found, XML parsing is disabled])
         enable_xml=no],
        [AC_MSG_FAILURE([libxml/xmlversion.h not found])])], [//])
   CFLAGS=$yac_save_CFLAGS])

AS_VAR_IF([enable_xml], [no], [XML2_CLIBS=;XML2_CFLAGS=])
AM_CONDITIONAL([HAVE_XML], [test x"$enable_xml" = xyes])
AM_CONDITIONAL([TEST_XML], [test x"$enable_xml" = xyes])

dnl Checks for NetCDF library.

AC_ARG_ENABLE([netcdf],
  [AC_HELP_STRING([--enable-netcdf],
     [enable NetCDF support @<:@default=auto@:>@])], [],
  [enable_netcdf=auto])

ACX_LANG_PACKAGE_INIT([NetCDF], [-I], [-L])

AS_IF([test x"$enable_netcdf" != xno],
  [yac_save_CFLAGS=$CFLAGS
   NETCDF_CFLAGS=${NETCDF_CFLAGS-$acx_c_NetCDF_inc_search_args}
   CFLAGS="$NETCDF_CFLAGS $CFLAGS"
   AC_CHECK_HEADER([netcdf.h],
     [ACX_LANG_LIB_SEARCH([NETCDF_CLIBS], [nc_open],
        [ASX_PREPEND_LDFLAGS([$acx_c_NetCDF_lib_search_args], [-lnetcdf])],
        [NETCDF_CLIBS=$acx_cv_c_lib_func_nc_open
         AS_IF([test -n "$NETCDF_CLIBS"],
           [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $NETCDF_CLIBS"])])
         AC_DEFINE([YAC_NETCDF_ENABLED], [], [Enable NetCDF support])
         AC_MSG_NOTICE([NetCDF support is enabled])
         enable_netcdf=yes],
        [AS_VAR_IF([enable_netcdf], [auto],
           [AC_MSG_WARN([cannot link to NetCDF library, dnl
NetCDF support is disabled])
            enable_netcdf=no],
           [AC_MSG_FAILURE([cannot link to NetCDF library])])])],
     [AS_VAR_IF([enable_netcdf], [auto],
        [AC_MSG_WARN([netcdf.h not found, NetCDF support is disabled])
         enable_netcdf=no],
        [AC_MSG_FAILURE([netcdf.h not found])])], [//])
   CFLAGS=$yac_save_CFLAGS])

AS_VAR_IF([enable_netcdf], [no], [NETCDF_CLIBS=;NETCDF_CFLAGS=])
AM_CONDITIONAL([HAVE_NETCDF], [test x"$enable_netcdf" = xyes])
AM_CONDITIONAL([TEST_NETCDF], [test x"$enable_netcdf" = xyes])

dnl Checks for YAXT library.

AC_ARG_ENABLE([yaxt],
  [AC_HELP_STRING([--enable-yaxt],
     [enable YAXT support @<:@default=auto@:>@])], [],
  [enable_yaxt=auto])

ACX_LANG_PACKAGE_INIT([YAXT], [-I], [-L])

AS_IF([test x"$enable_yaxt" != xno],
  [yac_save_CFLAGS=$CFLAGS
   YAXT_CFLAGS=${YAXT_CFLAGS-$acx_c_YAXT_inc_search_args}
   CFLAGS="$YAXT_CFLAGS $CFLAGS"
   AC_CHECK_HEADER([yaxt.h],
     [ACX_LANG_LIB_SEARCH([YAXT_CLIBS], [xt_initialized],
        [ASX_PREPEND_LDFLAGS([$acx_c_YAXT_lib_search_args], [-lyaxt -lyaxt_c])],
        [YAXT_CLIBS=$acx_cv_c_lib_func_xt_initialized
         AS_IF([test -n "$YAXT_CLIBS"],
           [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $YAXT_CLIBS"])])
         AC_DEFINE([YAC_YAXT_ENABLED], [], [Enable YAXT support])
         AC_MSG_NOTICE([YAXT support is enabled])
         enable_yaxt=yes],
        [AS_VAR_IF([enable_yaxt], [auto],
           [AC_MSG_WARN([cannot link to YAXT library, dnl
YAXT support is disabled])
            enable_yaxt=no],
           [AC_MSG_FAILURE([cannot link to YAXT library])])])],
     [AS_VAR_IF([enable_yaxt], [auto],
        [AC_MSG_WARN([yaxt.h not found, YAXT support is disabled])
         enable_yaxt=no],
        [AC_MSG_FAILURE([yaxt.h not found])])], [//])
   CFLAGS=$yac_save_CFLAGS])

AS_VAR_IF([enable_yaxt], [no], [YAXT_CLIBS=;YAXT_CFLAGS=])
AM_CONDITIONAL([HAVE_YAXT], [test x"$enable_yaxt" = xyes])
AM_CONDITIONAL([TEST_YAXT], [test x"$enable_yaxt" = xyes])

dnl Checks for MPI libraries.

AC_ARG_ENABLE([mpi],
  [AC_HELP_STRING([--enable-mpi],
     [enable MPI (parallelization) support @<:@default=auto@:>@])], [],
  [enable_mpi=auto])

AC_ARG_ENABLE([mpi-pack-external],
  [AC_HELP_STRING([--enable-mpi-pack-external],
     [enable usage of MPI_Pack_external instead of less portable MPI_Pack ]dnl
[@<:@default=yes@:>@])], [],
  [enable_mpi_pack_external=yes])

AC_ARG_ENABLE([mpi-checks],
  [AC_HELP_STRING([--enable-mpi-checks],
     [enable configure-time checks of MPI library for known defects ]dnl
[@<:@default=yes@:>@])], [],
  [enable_mpi_checks=yes])

dnl Checks for C MPI headers and libraries.
ACX_LANG_PACKAGE_INIT([MPI], [-I], [-L])

yac_save_CFLAGS=$CFLAGS; yac_save_LIBS=$LIBS

AS_IF([test x"$enable_mpi" != xno],
  [MPI_CFLAGS=${MPI_CFLAGS-$acx_c_MPI_inc_search_args}
   CFLAGS="$MPI_CFLAGS $CFLAGS"
   AC_CHECK_HEADER([mpi.h],
     [ACX_LANG_LIB_SEARCH([MPI_CLIBS], [MPI_Init], [],
        [MPI_CLIBS=$acx_cv_c_lib_func_MPI_Init
         LIBS="$MPI_CLIBS $LIBS"],
        [AS_VAR_IF([enable_mpi], [auto],
           [AC_MSG_WARN([cannot link to MPI C library, MPI support is dnl
disabled])
            enable_mpi=no],
           [AC_MSG_FAILURE([cannot link to MPI C library])])])],
     [AS_VAR_IF([enable_mpi], [auto],
        [AC_MSG_WARN([mpi.h not found, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([mpi.h not found])])], [//])])

dnl Check for MPI_LAUNCH command.
AS_IF([test x"$enable_mpi" != xno],
  [ACX_PROG_MPIRUN([MPI_LAUNCH],
     [MPI_LAUNCH=$acx_cv_prog_mpirun],
     [AS_VAR_IF([enable_mpi_checks], [yes],
        [AC_MSG_FAILURE([unable to find a valid MPI launch program, which dnl
is required for the MPI checks (see --enable-mpi-checks)])])])])

dnl Checks for MPI defects.
AS_IF([test x"$enable_mpi" != xno],
  [AS_VAR_IF([enable_mpi_checks], [yes],
     [AS_VAR_IF([enable_mpi_pack_external], [yes],
        [ACX_LANG_MPI_CHECK([$MPI_LAUNCH],
           [config/checksrc/mpi_pack_external], [],
           [ACX_LANG_MPI_CHECK_FAIL_MSG([yac_mpi_error],
              [$acx_prog_mpi_test_file], [config/checkdoc/mpi_pack_external])
            AS_VAR_IF([enable_mpi], [auto],
              [AC_MSG_WARN([$yac_mpi_error])
               AC_MSG_WARN([MPI support is disabled])
               enable_mpi=no
               break],
              [AC_MSG_FAILURE([$yac_mpi_error])])])])],
     [AC_MSG_NOTICE([skipping MPI checks])])])

CFLAGS=$yac_save_CFLAGS; LIBS=$yac_save_LIBS

dnl Checks for Fortran MPI headers, modules and libraries.
AC_LANG([Fortran])
ACX_LANG_PACKAGE_INIT([MPI], ["$FCMODINC" "$FCINC"], [-L])

yac_save_FCFLAGS=$FCFLAGS; yac_save_LIBS=$LIBS

AS_IF([test x"$enable_mpi" != xno],
  [MPI_FCFLAGS=${MPI_FCFLAGS-$acx_fc_MPI_inc_search_args}
   FCFLAGS="$MPI_FCFLAGS $FCFLAGS"
   ACX_FC_MODULE_CHECK([MPI],
     [ACX_LANG_LIB_SEARCH([MPI_FCLIBS], [mpi_init], [],
        [MPI_FCLIBS=$acx_cv_fc_lib_func_MPI_INIT
         LIBS="$MPI_FCLIBS $LIBS"],
        [AS_VAR_IF([enable_mpi], [auto],
           [AC_MSG_WARN([cannot link to MPI Fortran library, MPI support is dnl
disabled])
            enable_mpi=no],
           [AC_MSG_FAILURE([cannot link to MPI Fortran library])])],
        [AC_LANG_PROGRAM([],[[      use MPI, only : MPI_INIT
      implicit none
      integer :: ierror
      call MPI_INIT(ierror)]])])],
     [AS_VAR_IF([enable_mpi], [auto],
        [AC_MSG_WARN([MPI Fortran module is not available, MPI support is dnl
disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([MPI Fortran module is not available])])])])

dnl Check for compatibility of Fortran and C MPI libraries
AS_IF([test x"$enable_mpi" != xno],
  [yac_save_CFLAGS=$CFLAGS; yac_save_MPI_LAUNCH=$MPI_LAUNCH
   CFLAGS="$MPI_CFLAGS $CFLAGS"
   AS_VAR_SET_IF([acx_cv_prog_mpirun], [], [MPI_LAUNCH=true])
   ACX_FC_C_COMPATIBLE_MPI([$MPI_LAUNCH], [],
     [AS_VAR_IF([enable_mpi], [auto],
        [AC_MSG_WARN([FC and C MPI libraries are not compatible, MPI dnl
support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([FC and C MPI libraries are not compatible])])])
   CFLAGS=$yac_save_CFLAGS; MPI_LAUNCH=$yac_save_MPI_LAUNCH])

FCFLAGS=$yac_save_FCFLAGS; LIBS=$yac_save_LIBS

AS_IF([test x"$enable_mpi" != xno],
  [AS_IF([test -n "$MPI_CLIBS"],
     [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $MPI_CLIBS"])])
   AC_DEFINE([YAC_MPI_ENABLED], [], [Enable MPI (parallelization) support])
   AS_VAR_IF([enable_mpi_pack_external], [yes],
     [AC_DEFINE([YAC_MPI_PACK_EXTERNAL], [], [Use MPI_Pack_external])])
   AC_MSG_NOTICE([MPI support is enabled])
   enable_mpi=yes],
  [MPI_CFLAGS=;MPI_CLIBS=;MPI_FCFLAGS=;MPI_FCLIBS=])
AM_CONDITIONAL([HAVE_MPI], [test x"$enable_mpi" = xyes])
AM_CONDITIONAL([TEST_MPI],
  [test x"$enable_mpi" = xyes && AS_VAR_TEST_SET([acx_cv_prog_mpirun])])

dnl Extract all paths provided with -L flag and prepend them to the
dnl LD_LIBRARY_PATH (or its analogue) environment variable when running tests
dnl (see Automake docs for the description of the TESTS_ENVIRONMENT variable):
AC_SUBST([TESTS_ENVIRONMENT], [''])
AS_CASE([$host_os],
  [darwin*],
  [dnl
dnl We should not do this for MacOS for the following reasons:
dnl   1) the linker puts all the information required for locating the dynamic
dnl      libraries into the executables by default;
dnl   2) setting DYLD_LIBRARY_PATH (even if the System Integrity Protection is
dnl      enabled) might break the dynamic linking due to incompatibilities of
dnl      the system libraries and the libraries provided with MacPorts (e.g.
dnl      see https://trac.macports.org/ticket/57821).
  ],
  [yac_libdirs=
   ASX_EXTRACT_ARGS([yac_L_args],
     ["$YAC_PKGCONF_CLIBS $MPI_FCLIBS $LIBS"], ['-L@<:@ @:>@*'])
   for yac_L_arg in $yac_L_args; do
     if test -d "$yac_L_arg"; then
       ASX_VAR_APPEND_UNIQ([yac_libdirs], ["$yac_L_arg"], ["$PATH_SEPARATOR"])
     fi
   done
   AS_IF([test -n "$yac_libdirs"],
     [ACX_SHLIB_PATH_VAR
      AS_VAR_SET([TESTS_ENVIRONMENT],
        ["$acx_cv_shlib_path_var=dnl
\"$yac_libdirs:\$\$$acx_cv_shlib_path_var\""])])])

AS_IF([test -n "$LIBS"], [AS_VAR_APPEND([YAC_PKGCONF_CLIBS], [" $LIBS"])])

AC_CONFIG_FILES([
        examples/OASIS3_MCT_example.sh
        examples/toy_coupling.sh
        examples/toy_multi.sh
        tests/test_communicator_local_fail.sh
        tests/test_communicator_mpi.sh
        tests/test_config_xml.sh
        tests/test_couple_config_parallel1.sh
        tests/test_couple_config_parallel2.sh
        tests/test_couple_config_parallel3.sh
        tests/test_def_comps.sh
        tests/test_def_datetime.sh
        tests/test_def_elements.sh
        tests/test_def_grid.sh
        tests/test_def_points.sh
        tests/test_dist_grid_pair_parallel.sh
        tests/test_interp_grid_parallel.sh
        tests/test_interp_method_parallel.sh
        tests/test_interp_method_avg_parallel.sh
        tests/test_interp_method_nnn_parallel.sh
        tests/test_interp_method_nnn_parallel2.sh
        tests/test_interp_weights_parallel.sh
        tests/test_dummy_coupling.sh
        tests/test_dummy_coupling_c.sh
        tests/test_field_interpolation.sh
        tests/test_field_interpolation_parallel1.sh
        tests/test_field_interpolation_parallel2.sh
        tests/test_field_interpolation_parallel3.sh
        tests/test_field_interpolation_parallel4.sh
        tests/test_field_interpolation_parallel5.sh
        tests/test_field_interpolation_parallel6.sh
        tests/test_field_interpolation_parallel7.sh
        tests/test_global_search_parallel1.sh
        tests/test_global_search_parallel2.sh
        tests/test_global_search_parallel3.sh
        tests/test_init_final.sh
        tests/test_interpolation_method_conserv_parallel.sh
        tests/test_interpolation_method_file.sh
        tests/test_interpolation_method_nnn_parallel.sh
        tests/test_interpolation_method_parallel.sh
        tests/test_interpolation_method_patch_parallel.sh
        tests/test_interpolation_method_patch_smooth_parallel.sh
        tests/test_interpolation_method_spmap_parallel.sh
        tests/test_nnn_search_parallel1.sh
        tests/test_nnn_search_parallel2.sh
        tests/test_read_fesom.sh
        tests/test_read_icon.sh
        tests/test_read_icon_parallel.sh
        tests/test_read_mpiom.sh
        tests/test_sphere_part.sh
        tests/test_version.sh
],
[chmod a+x "$ac_file"])

AC_CONFIG_LINKS(m4_foreach_w([file],
        check_smooth_patch_recovery.xml
        couple_config_test_1.xml
        couple_config_test_2.xml
        couple_config_test_3.xml
        couple_config_test_4.xml
        couple_config_test_5.xml
        couple_config_test_6.xml
        couple_config_test_7.xml
        couple_config_test_8.xml
        coupling.xml
        coupling.xsd
        coupling_OASIS3_MCT.xml
        coupling_grid.xml
        coupling_test.xml
        coupling_toy.xml
        coupling_toy_multi.xml
        coupling_toy_runoff.xml
        coupling_woa_step1.xml
        coupling_woa_step2.xml
        coupling_woa_step3.xml
        cube_10x10.csv
        dummy_coupling.xml
        mesh_compA_convex.txt
        mesh_compA_exact.txt
        perf_toy.xml
, [examples/file:input/file tests/file:input/file ]))

AC_CONFIG_FILES([
        Makefile
        clapack/Makefile
        contrib/Makefile
        examples/Makefile
        mtime/Makefile
        perf/Makefile
        src/Makefile
        src/pkgconfig/yac.pc
        tests/Makefile
])

AC_CONFIG_LINKS([
        examples/GR30_lsm.nc:grids/GR30_lsm.nc
        examples/icon_grid_R02B03_G.nc:grids/icon_grid_R02B03_G.nc
        examples/icon_grid_R02B03_O.nc:grids/icon_grid_R02B03_O.nc
        tests/GR30_lsm.nc:grids/GR30_lsm.nc
        tests/icon_grid_R02B00.nc:grids/icon_grid_R02B00.nc
        tests/icon_grid_R02B02.nc:grids/icon_grid_R02B02.nc
        tests/icon_grid_R02B03_G.nc:grids/icon_grid_R02B03_G.nc
])

AC_OUTPUT
