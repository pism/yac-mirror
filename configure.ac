AC_PREREQ([2.61])
AC_INIT([yac],[1.5.1],[hanke@dkrz.de],,[https://doc.redmine.dkrz.de/YAC/html/index.html])
AC_CONFIG_SRCDIR([src/grid.c])
AC_CONFIG_AUX_DIR([config])
AC_CONFIG_MACRO_DIR([m4])
AC_CANONICAL_HOST
AM_INIT_AUTOMAKE([1.10.1 foreign subdir-objects])
AM_MAINTAINER_MODE
AC_CONFIG_HEADERS([src/config.h])
dnl Temporarily remove the generation of the public header.
dnl
dnl prevent yac_config from overriding macros defined in config.h
dnl when both headers are included
dnl AC_DEFINE([YAC_CONFIG_H],[],[do not include yac_config.h])
dnl avoid C-style block comments in yac_config.h to safely include
dnl it into a Fortran source file
dnl AC_CONFIG_HEADERS([src/yac_config.h],
dnl [sed 's%/\*.*\*/%%g' "$ac_file" > "$tmp/yac_config.h" || AC_MSG_ERROR([could not postprocess $ac_file])
dnl rm -f "$ac_file"
dnl mv "$tmp/yac_config.h" "$ac_file" || AC_MSG_ERROR([could not postprocess $ac_file])])

# tests for programs and corresponding features
AC_PROG_CC
AC_PROG_CC_C99
# make sure "long double" actually gives the expected precision
ACX_C99_TEST_LDBL_MAX_GT_DBL_MAX
AC_C_RESTRICT
AC_HEADER_STDC
AC_PROG_FC
AC_FC_SRCEXT([f90])
AC_LANG_PUSH([Fortran])
ACX_PROG_FC_CHECK_FPP
FCFLAGS="$FCFLAGS $FC_FPP_FLAG"
AC_PROG_FPP
dnl Delete directory that gets created on MacOS
rm -rf ./a.out.dSYM
AC_LANG_POP([Fortran])
ACX_FORTRAN_CHECK_MODULE([ISO_C_BINDING], [integer(c_int) :: a])
AS_IF([test x"$acx_cv_fortran_have_module_ISO_C_BINDING" != xyes],
  [AC_MSG_FAILURE([ISO_C_BINDING is not supported by the chosen Fortran compiler!])])
ACX_SL_FC_MOD_SUFFIX(,[FCMODEXT=mod])
AM_CONDITIONAL([FORTRAN_MOD_UC],[test "x$FCMODCASE" = "xuc"])
# the following AR substitutions are needed to use extended archiver
# features for IBM XL, Mac OS X multi-arch and Intel ipo builds
AR="${AR:-ar}"
ARFLAGS="${ARFLAGS:-cru}"
AC_SUBST([AR])
AC_PROG_RANLIB

AC_ARG_ENABLE([lib-only],
  [AC_HELP_STRING([--enable-lib-only],
     [omit building examples and utility programs @<:@default=yes@:>@])],,
  [enable_lib_only=yes])
AM_CONDITIONAL([ENABLE_LIB_ONLY],[test x"$enable_lib_only" = xyes])

dnl Variables for pkg-config file generation
YAC_PKGCONF_CFLAGS=
YAC_PKGCONF_LIBS=

dnl User might have provided -I flags for MPI headers via CPPFLAGS or CFLAGS:
acx_prev_flag=
for acx_flag in $CPPFLAGS $CFLAGS; do
  AS_IF([test -n "$acx_prev_flag"],
    [AS_VAR_APPEND([YAC_PKGCONF_CFLAGS], [" $acx_prev_flag"])])
  AS_CASE([$acx_flag],
    [-I], [acx_prev_flag=$acx_flag],
    [-I*], [AS_VAR_APPEND([YAC_PKGCONF_CFLAGS],[" $acx_flag"])
            acx_prev_flag=],
    [AS_IF([test -n "$acx_prev_flag"],
       [AS_VAR_APPEND([YAC_PKGCONF_CFLAGS],[" $acx_flag"])])
     acx_prev_flag=])
done

AS_IF([test -n "$LDFLAGS"],
  [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $LDFLAGS"])])
AS_VAR_APPEND([YAC_PKGCONF_LIBS],[" -lyac"])

dnl Check for libm
AC_SUBST([LIBM])
dnl Check for unconditionally included <math.h> and trigger the
dnl expansion of AC_INCLUDE_DEFAULT here, on the top level,
dnl to avoid multiple re-checking of the default headers later.
ACX_LANG_CHECK_INCLUDE_IFELSE([math.h],,
  [AC_MSG_FAILURE([math.h not found or not compilable])])
ACX_OPTION_SEARCH_LIBS_MULTI([cos], [m],
  [LIBM=$ac_Search], [AC_MSG_FAILURE([cannot link to the math library])])
AS_IF([test -n "$LIBM"],
  [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $LIBM"])])

dnl Checks for LAPACK library functions LAPACKE_dgels/dgels
dnl There are several options for enabling LAPACK functions:
dnl   1. Intel MKL lapacke interface.
dnl   2. Netlib lapacke interface (Netlib LAPACK, OpenBLAS, etc.).
dnl   3. ATLAS clapack interface (incompatible with Netlib clapack).
dnl   4. cfortran-based interface to an external Fortran LAPACK library.
dnl   5. Netlib clapack interface.
dnl   6. bundled Netlib clapack library containing only those LAPACK
dnl      functions that are required by YAC.
dnl Users can set the command line argument '--with-external-lapack' to
dnl specify which of the options the configure script should consider.
dnl The value of the argument is either one or a space-separated list of the
dnl following:
dnl   mkl - Intel MKL lapacke interface;
dnl   lapacke - Netlib lapacke interface;
dnl   atlas - ATLAS clapack interface;
dnl   fortran - Fortran LAPACK interface;
dnl   clapack - Netlib clapack interface.
dnl If '--with-external-lapack=yes', the configure script goes through
dnl the list of all possible values (in the mentioned order) and takes
dnl the first usable option. If none of the options is usable, the
dnl configuration fails. If '--with-external-lapack=no', the configure
dnl script enables usage of the bundled LAPACK library.
dnl If '--with-external-lapack' is set to a single option, the configure
dnl script checks only that option and fails if the check fails.
dnl If '--with-external-lapack' is set to a list of options, the
dnl configure script goes through the list (respecting order) and
dnl enables the first usable option. If none of the options is usable,
dnl the configure script fails. By default, '--with-external-lapack=auto',
dnl which means the same as '--with-external-lapack=yes' but if none of
dnl the options is usable, the sconfigure script enables usage of the
dnl bundled LAPACK library.
dnl ---------------------------------------------------------------------------
AC_ARG_WITH([external-lapack],
  [  --with-external-lapack  specify the interface to be used for enabling LAPACK
                          functions. The value of the argument is either
                          'yes', 'no', 'auto' or a space-separated list of the
                          following:
                              'mkl' - Intel MKL lapacke interface;
                              'lapacke' - Netlib lapacke interface;
                              'atlas' - ATLAS clapack interface;
                              'fortran' - Fortran LAPACK interface;
                              'clapack' - Netlib clapack interface;
                          If set to 'no', the bundled (very limited) version
                          of LAPACK library is used. @<:@default=auto@:>@],,
     [with_external_lapack=auto])

AS_CASE([$with_external_lapack],
  [yes|auto], [external_lapack_options='mkl lapacke atlas fortran'],
  [no], [external_lapack_options=],
  [external_lapack_options=$with_external_lapack])

lapack_interface_found=no
for option in $external_lapack_options; do
  AS_CASE([$option],
    [mkl], [ACX_C_PACKAGE([mkl],[mkl_lapacke.h],,,,
              [LAPACKE_dgels_work],,[[-mkl]])
            AS_IF([test x"$have_mkl_c_bindings" = xyes],
              [AC_DEFINE([HAVE_MKL_LAPACKE],[1],[Use Intel MKL lapacke interface])
               LAPACK_INCLUDE="\$(MKL_C_INCLUDE)"
               LAPACK_LIB="\$(MKL_C_LIB)"
               AS_IF([test -n "$MKL_C_LIB"],
                 [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $MKL_C_LIB"])])
               lapack_interface_found=yes
               AC_MSG_NOTICE([using Intel MKL lapacke interface])])],
    [lapacke], [ACX_C_PACKAGE([lapacke],[lapacke.h],,,,
                  [LAPACKE_dgels_work],[lapacke lapack essl],[[-llapack],[-lessl],[-pgf90libs]])
                AS_IF([test x"$have_lapacke_c_bindings" = xyes],
                  [AC_DEFINE([HAVE_LAPACKE],[1],[Use Netlib lapacke interface])
                   LAPACK_INCLUDE="\$(LAPACKE_C_INCLUDE)"
                   LAPACK_LIB="\$(LAPACKE_C_LIB)"
                   AS_IF([test -n "$LAPACKE_C_LIB"],
                     [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $LAPACKE_C_LIB"])])
                   lapack_interface_found=yes
                   AC_MSG_NOTICE([using Netlib lapacke interface])])],
    [atlas], [ACX_C_PACKAGE([atlas],[clapack.h],,,,
                [clapack_dgels],[lapack],[[-lf77blas -lcblas -latlas]])
              AS_IF([test x"$have_atlas_c_bindings" = xyes],
                [AC_DEFINE([HAVE_ATLAS_CLAPACK],[1],[Use ATLAS clapack interface])
                 AC_CHECK_DECL([CBLAS_LAYOUT],,
                   [AC_DEFINE([YAC_CBLAS_ENUM_TYPEDEF_MISSING],[1],
                      [use older enum declaration for CBLAS_LAYOUT, CBLAS_TRANSPOSE and CBLAS_UPLO])],
                   [AC_INCLUDES_DEFAULT
[@%:@include <clapack.h>]])
                 LAPACK_INCLUDE="\$(ATLAS_C_INCLUDE)"
                 LAPACK_LIB="\$(ATLAS_C_LIB)"
                 AS_IF([test -n "$ATLAS_C_LIB"],
                   [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $ATLAS_C_LIB"])])
                 lapack_interface_found=yes
                 AC_MSG_NOTICE([using ATLAS clapack interface])])],
    [fortran], [ACX_FORTRAN_PACKAGE([lapack],,,,,[dgels],[lapack essl])
                AS_IF([test x"$have_lapack_fc_bindings" = xyes],
                  [ACX_FIND_CFORTRAN_DEF([cfortran_error=$acx_failure_msg])
                   AS_VAR_SET_IF([cfortran_error],
                     [AC_MSG_WARN([$cfortran_error])],
                     [ACX_XLF_QEXTNAME_ADD_APPENDUS([cfortran_error=$acx_failure_msg])
                      AS_VAR_SET_IF([cfortran_error],
                        [AC_MSG_WARN([$cfortran_error])],
                        [ACX_CHECK_CFORTRAN([$srcdir/src],
                           [AC_DEFINE([HAVE_FORTRAN_LAPACK],[1],[Use Fortran LAPACK interface])
                            LAPACK_INCLUDE=
                            LAPACK_LIB="\$(LAPACK_FC_LIB)"
                            AS_IF([test -n "$LAPACK_FC_LIB"],
                              [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $LAPACK_FC_LIB"])])
                            lapack_interface_found=yes
                            AC_MSG_NOTICE([using Fortran LAPACK interface])],
                           [AC_MSG_WARN([cannot link Fortran libraries to C programs using cfortran.h])])])])])],
    [clapack], [ACX_C_PACKAGE([clapack],[clapack.h],[@%:@include <f2c.h>],,,[dgels_])
                AS_IF([test x"$have_clapack_c_bindings" = xyes],
                  [AC_DEFINE([HAVE_CLAPACK],[1],[Use Netlib clapack interface])
                   LAPACK_INCLUDE="\$(CLAPACK_C_INCLUDE)"
                   LAPACK_LIB="\$(CLAPACK_C_LIB)"
                   AS_IF([test -n "$CLAPACK_C_LIB"],
                     [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $CLAPACK_C_LIB"])])
                   lapack_interface_found=yes
                   AC_MSG_NOTICE([using Netlib clapack interface])])],
    [yes|no|auto], [AC_MSG_ERROR(['yes', 'no' and 'auto' cannot be elements of the dnl
list provided as a value of the argument --with-external-lapack; dnl
valid elements are 'mkl', 'lapacke', 'atlas', and 'fortran'])],
    [AC_MSG_ERROR([unexpected value of the argument --with-external-lapack='$option'; dnl
valid values are either 'yes', 'no', 'auto' or a space-separated list of the dnl
following: 'mkl', 'lapacke', 'atlas', 'fortran'])])
  AS_IF([test x"$lapack_interface_found" = xyes], [break])
done

AS_IF([test x"$lapack_interface_found" = xno],
  [AS_IF(
     [test x"$with_external_lapack" = xyes],
        [AC_MSG_FAILURE([none of the supported LAPACK interfaces is available])],
     [test x"$with_external_lapack" = xno || test x"$with_external_lapack" = xauto],
        [AC_MSG_NOTICE([using bundled LAPACK functionality])],
        [AC_MSG_FAILURE([none of the requested LAPACK interfaces is available])])])

AS_IF([test x"$lapack_interface_found" = xno],
  [AC_DEFINE([HAVE_CLAPACK],[1],[Use Netlib clapack interface])
   LAPACK_INCLUDE="-I\$(top_srcdir)/clapack/INCLUDE"
   LAPACK_LIB="\$(top_builddir)/clapack/libyac_clapack.a \$(LIBM)"
   AS_VAR_APPEND([YAC_PKGCONF_LIBS],[" -lyac_clapack"])])
AM_CONDITIONAL([EXTERNAL_LAPACK], [test x"$lapack_interface_found" = xyes])
AC_SUBST([LAPACK_INCLUDE])
AC_SUBST([LAPACK_LIB])

dnl Checks for mtime library
dnl We allow for linking against an external libmtime that has not been built
dnl yet. This is useful when YAC and mtime are bundled packages of some other
dnl package A (e.g. ICON). In this case, mtime is a bundled package for A and
dnl an external package for YAC. We want the configure script of A to run the
dnl configure scripts of mtime and YAC and we want Makefile of A to call, first,
dnl Makefile of mtime and then Makefile of YAC, which implies that mtime does
dnl not exist when configuring YAC but it does exist when building YAC.
dnl ---------------------------------------------------------------------------
AC_ARG_WITH([external-mtime],
  [AC_HELP_STRING([--with-external-mtime],
     [use external mtime instead of the bundled one @<:@default=no@:>@])],,
  [with_external_mtime=no])

AS_IF([test x"$with_external_mtime" = xyes],
  [MTIME_C_LIB_set_by_user=no
   AS_VAR_SET_IF([MTIME_C_LIB], [MTIME_C_LIB_set_by_user=yes])
   ACX_C_PACKAGE([mtime], [mtime_datetime.h],,,
     [AC_MSG_FAILURE([mtime_datetime.h not found, enable usage of the bundled dnl
mtime library by re-configuring with the argument --without-external-mtime])],
     [datetimeToString], [mtime],,,
     [AS_VAR_SET_IF([with_mtime_lib],
        [MTIME_C_LIB="$acx_pkg_lib $ac_res"],
        [AS_VAR_SET_IF([MTIME_C_LIB],
           [AS_IF([test x"$MTIME_C_LIB_set_by_user" = xno],
              [MTIME_C_LIB="$acx_pkg_lib $ac_res"])],
           [MTIME_C_LIB=$ac_res])])
      AC_MSG_WARN([cannot link to the external mtime library now, make sure it is dnl
available at the building stage with the following extra linking flags: '$MTIME_C_LIB'])])
   AS_IF([test -n "$MTIME_C_LIB"], [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $MTIME_C_LIB"])])],
  [MTIME_C_INCLUDE="-I\$(top_srcdir)/mtime/include"
   MTIME_C_LIB="\$(top_builddir)/mtime/libmtime.a"
   AS_VAR_APPEND([YAC_PKGCONF_LIBS],[" -lmtime"])])
AM_CONDITIONAL([EXTERNAL_MTIME], [test x"$with_external_mtime" = xyes])

dnl Check for XML library
dnl Libxml2 might directly or indirectly depend on several libraries,
dnl e.g. -lz, -llzma, -lm, -lpthread, etc. Thus, as we do with NetCDF
dnl library, we try only -lxml2 and if this doesn't work, users are
dnl expected to set LDFLAGS, LIBS or XML2_C_LIB accordingly.
dnl ---------------------------------------------------------------------------
AC_ARG_ENABLE([xml],
  [AC_HELP_STRING([--enable-xml],
     [enable XML parsing @<:@default=auto@:>@])],,
     [enable_xml=auto])

AS_IF([test x"$enable_xml" != xno],
  [ACX_C_PACKAGE([xml2],[libxml/xmlversion.h],,,
     [AS_IF([test x"$enable_xml" = xauto],
        [AC_MSG_WARN([libxml/xmlversion.h not found or not compilable, XML parsing is disabled])
         enable_xml=no],
        [AC_MSG_FAILURE([libxml/xmlversion.h not found or not compilable])])],
     [xmlReadFile],[xml2],,,
     [AS_IF([test x"$enable_xml" = xauto],
        [AC_MSG_WARN([cannot link to libxml2, XML parsing is disabled])
         enable_xml=no],
        [AC_MSG_FAILURE([cannot link to libxml2])])])])

AC_SUBST([XML_ENABLED], [0])
AS_IF([test x"$enable_xml" != xno],
  [AS_IF([test x"$enable_xml" = xauto],
     [enable_xml=yes
      AC_MSG_NOTICE([XML parsing is enabled])])
   XML_ENABLED=1
   AC_DEFINE([USE_XML2],[1],[enable XML parsing])],
  [XML2_C_INCLUDE=
   XML2_C_LIB=])
AM_CONDITIONAL([XML_ENABLED], [test x"$enable_xml" = xyes])
AS_IF([test -n "$XML2_C_LIB"], [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $XML2_C_LIB"])])

dnl Check for NetCDF
dnl NetCDF library might directly or indirectly depend on about a dozen
dnl of libraries, e.g. -lhdf5_hl, -lhdf5, -ldf, -lpthread, -lsz, -lm,
dnl -lcurl, -lssl, -lcrypto -lz, -ljpeg, -lmpi, -lszip, -lpnetcdf, etc.
dnl This makes it almost impossible to guess how to link to -lnetcdf
dnl correctly. Thus, we try only -lnetcdf and if this doesn't work,
dnl users are expected to set LDFLAGS, LIBS or NETCDF_C_LIB accordingly.
dnl ---------------------------------------------------------------------------
AC_ARG_ENABLE([netcdf],
  [AC_HELP_STRING([--enable-netcdf],
     [enable NetCDF support @<:@default=auto@:>@])],,
     [enable_netcdf=auto])

AS_IF([test x"$enable_netcdf" != xno],
  [ACX_C_PACKAGE([NetCDF],[netcdf.h],,,
     [AS_IF([test x"$enable_netcdf" = xauto],
        [AC_MSG_WARN([netcdf.h not found or not compilable, NetCDF support is disabled])
         enable_netcdf=no],
        [AC_MSG_FAILURE([netcdf.h not found or not compilable])])],
     [nc_open],[netcdf],,,
     [AS_IF([test x"$enable_netcdf" = xauto],
        [AC_MSG_WARN([cannot link to NetCDF library, NetCDF support is disabled])
         enable_netcdf=no],
        [AC_MSG_FAILURE([cannot link to NetCDF library])])])])

AC_SUBST([NETCDF_ENABLED], [0])
AS_IF([test x"$enable_netcdf" != xno],
  [AS_IF([test x"$enable_netcdf" = xauto],
     [enable_netcdf=yes
      AC_MSG_NOTICE([NetCDF support is enabled])])
   NETCDF_ENABLED=1
   AC_DEFINE([HAVE_C_NETCDF],[1],[enable NetCDF support])],
   [NETCDF_C_INCLUDE=
    NETCDF_C_LIB=])
AM_CONDITIONAL([NETCDF_ENABLED], [test x"$enable_netcdf" = xyes])
AS_IF([test -n "$NETCDF_C_LIB"], [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $NETCDF_C_LIB"])])

dnl Checks for MPI
dnl ---------------------------------------------------------------------------
AC_ARG_ENABLE([mpi],
  [AC_HELP_STRING([--enable-mpi],
     [enable MPI (parallelization) support @<:@default=auto@:>@])],,
     [enable_mpi=auto])

AS_IF([test x"$enable_mpi" != xno],
  [ACX_C_PACKAGE([MPI],[mpi.h],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([mpi.h not found or not compilable, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([mpi.h not found or not compilable])])],
     [MPI_Waitall],[mpi mpich],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([cannot link C MPI programs, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([cannot link C MPI programs])])])])

AS_IF([test x"$enable_mpi" != xno],
  [ACX_FORTRAN_PACKAGE([MPI],[mpif.h],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([mpif.h not found or not compatible, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([mpif.h not found or not compatible])])],
     [mpi_waitall], [mpi mpi_f90 mpi_f77 mpich],[[-lmpi_f77 -lmpi],[-lmpi]],,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([cannot link Fortran MPI programs, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([cannot link C MPI programs])])])])

AS_IF([test x"$enable_mpi" != xno],
  [saved_CFLAGS=$CFLAGS
   saved_FCFLAGS=$FCFLAGS
   saved_LIBS=$LIBS
   CFLAGS="$CFLAGS $MPI_C_INCLUDE"
   FCFLAGS="$FCFLAGS $MPI_FC_INCLUDE"
   LIBS="$LIBS $MPI_FC_LIB"
   ACX_FORTRAN_CHECK_MODULE([MPI], [
      implicit none
      integer :: ierror
      call mpi_init(ierror)])
   AS_IF([test x"$acx_cv_fortran_have_module_MPI" != xyes],
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([Fortran module MPI not found or not compatible, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_FAILURE([Fortran module MPI not found or not compatible])])])
   AS_IF([test x"$enable_mpi" != xno],
     [LIBS="$saved_LIBS $MPI_C_LIB"
      ACX_MPIRUN(,,[AC_MSG_WARN([cannot find a launcher for MPI programs, skipping MPI tests])])
      AS_IF([test x"$MPI_LAUNCH" != xtrue],
        [AC_ARG_WITH([regard-for-quality],
           [AS_HELP_STRING([--without-regard-for-quality],
              [ignore results of checks for known defects @<:@default=yes, with regard for quiality: abort on error@:>@])],,
              [with_regard_for_quality=yes])
         AC_ARG_WITH([mpi-pack-external],
           [AS_HELP_STRING([--without-mpi-pack-external],
              [use MPI_Pack (not guaranteed to work) instead of MPI_Pack_external @<:@default=yes, use MPI_Pack_external@:>@])],,
              [with_mpi_pack_external=yes])
         AS_IF([test x"$with_mpi_pack_external" != xyes],
           [CPPFLAGS="${CPPFLAGS+$CPPFLAGS }-DWITHOUT_PACK_EXTERNAL"])
         ACX_MPI_DEFECTS(,,
           [AS_CASE(["$CPPFLAGS$acx_subtestname"],
              [*-DWITHOUT_PACK_EXTERNAL*test_mpi_pack_external_*],
                 [AS_IF([test x"$acx_mpi_defects_result" = xerror],
                    [acx_mpi_defects_result='error (work-around active)'])],
              [AS_IF([test x"$with_regard_for_quality" != xno],
                 [AC_MSG_RESULT([$acx_mpi_defects_result])
                  ACX_MPI_DEFECTS_DOCUMENT
                  AS_IF([test x"$enable_mpi" = xauto],
                    [AC_MSG_WARN([test for known defect $acx_subtestname failed, dnl
MPI support is disabled, re-configure with --without-regard-for-quality in case dnl
you must use the given MPI implementation (some tests might fail)])
                     enable_mpi=no],
                    [AC_MSG_FAILURE([test for known defect $acx_subtestname failed, dnl
re-configure with --without-regard-for-quality in case you must use the dnl
given MPI implementation, but some tests might fail])])],
                 [AS_IF([test x"$acx_mpi_defects_result" = xerror],
                    [acx_mpi_defects_result='error (suppressed)'])])])])])])
   AS_IF([test x"$enable_mpi" != xno],
     [LIBS="$saved_LIBS $MPI_FC_LIB"
      ACX_FC_C_MPI_COMPATIBLE([$MPI_LAUNCH],
        [x"$MPI_LAUNCH" != xtrue -a \
           \( x"$enable_cross_mpi_defect_checks" = xyes -o x"$cross_compiling" != xyes \)])
      AS_IF([test x"$acx_cv_fc_c_mpi_compatible" = xno],
        [AS_IF([test x"$enable_mpi" = xauto],
           [AC_MSG_WARN([FC and C MPI libraries are not compatible, MPI support is disabled])
            enable_mpi=no],
           [AC_MSG_FAILURE([FC and C MPI libraries are not compatible])])])])
   FCFLAGS=$saved_FCFLAGS
   CFLAGS=$saved_CFLAGS
   LIBS=$saved_LIBS])

AC_SUBST([MPI_ENABLED], [0])
AS_IF([test x"$enable_mpi" != xno],
  [AS_IF([test x"$enable_mpi" = xauto],
     [enable_mpi=yes
      AC_MSG_NOTICE([MPI support is enabled])])
   MPI_ENABLED=1
   AC_DEFINE([USE_MPI],[1],[enable MPI (parallelization) support])],
  [MPI_C_INCLUDE=
   MPI_C_LIB=
   MPI_FC_INCLUDE=
   MPI_FC_LIB=])
AM_CONDITIONAL([MPI_ENABLED], [test x"$enable_mpi" = xyes])
AS_IF([test -n "$MPI_C_INCLUDE"], [AS_VAR_APPEND([YAC_PKGCONF_CFLAGS], [" $MPI_C_INCLUDE"])])
AS_IF([test -n "$MPI_C_LIB"], [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $MPI_C_LIB"])])
AS_IF([test -n "$LIBS"], [AS_VAR_APPEND([YAC_PKGCONF_LIBS], [" $LIBS"])])

AC_SUBST([YAC_PKGCONF_CFLAGS])
AC_SUBST([YAC_PKGCONF_LIBS])

# output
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

AC_CONFIG_FILES([
	input/cube_10x10.csv
        input/check_smooth_patch_recovery.xml
        input/couple_config_test_1.xml
        input/couple_config_test_2.xml
        input/couple_config_test_3.xml
        input/couple_config_test_4.xml
        input/couple_config_test_5.xml
        input/couple_config_test_6.xml
        input/couple_config_test_7.xml
        input/couple_config_test_8.xml
        input/coupling.xml
        input/coupling.xsd
        input/coupling_OASIS3_MCT.xml
        input/coupling_grid.xml
        input/coupling_test.xml
        input/coupling_toy.xml
        input/coupling_toy_multi.xml
        input/coupling_toy_runoff.xml
        input/coupling_woa_step1.xml
        input/coupling_woa_step2.xml
        input/coupling_woa_step3.xml
        input/dummy_coupling.xml
        input/mesh_compA_convex.txt
        input/mesh_compA_exact.txt
        input/perf_toy.xml
],
[as_dir=examples; as_fn_mkdir_p examples
as_dir=tests; as_fn_mkdir_p
ln -s -f ../"$ac_file" examples/
ln -s -f ../"$ac_file" tests/])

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
