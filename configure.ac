AC_PREREQ([2.61])
AC_INIT([yac],[1.4.1],[hanke@dkrz.de])
AC_CONFIG_SRCDIR([src/grid.c])
AC_CONFIG_AUX_DIR([config])
AC_CONFIG_MACRO_DIR([m4])
AM_INIT_AUTOMAKE([1.10.1 foreign subdir-objects])
AM_MAINTAINER_MODE
AC_CONFIG_HEADER([include/config.h])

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
AC_LANG_POP([Fortran])
ACX_FORTRAN_CHECK_MODULE([ISO_C_BINDING], [integer(c_int) :: a])
AM_CONDITIONAL([use_iso_c_fortran],
  [test x"$acx_cv_fortran_have_module_ISO_C_BINDING" = xyes])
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

dnl Checks for MPI
AC_ARG_ENABLE([mpi],
  [AC_HELP_STRING([--enable-mpi],
     [enable MPI (parallelization) support @<:@default=auto@:>@])],,
     [enable_mpi=auto])

AS_IF([test x"$enable_mpi" != xno],
  [ACX_C_PACKAGE([MPI],[mpi.h],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([mpi.h not found or not compilable, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_ERROR([mpi.h not found or not compilable])])],
     [MPI_Waitall],[mpi mpich],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([cannot link C MPI programs, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_ERROR([cannot link C MPI programs])])])])

AS_IF([test x"$enable_mpi" != xno],
  [ACX_FORTRAN_PACKAGE([MPI],[mpif.h],,,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([mpif.h not found or not compatible, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_ERROR([mpif.h not found or not compatible])])],
     [mpi_waitall], [mpi mpi_f90 mpi_f77 mpich],[[-lmpi_f77 -lmpi],[-lmpi]],,
     [AS_IF([test x"$enable_mpi" = xauto],
        [AC_MSG_WARN([cannot link Fortran MPI programs, MPI support is disabled])
         enable_mpi=no],
        [AC_MSG_ERROR([cannot link C MPI programs])])])])

AS_IF([test x"$enable_mpi" != xno],
  [saved_CFLAGS=$CFLAGS
   saved_FCFLAGS=$FCFLAGS
   saved_LIBS=$LIBS
   CFLAGS="$CFLAGS $MPI_C_INCLUDE"
   FCFLAGS="$FCFLAGS $MPI_FC_INCLUDE"
   LIBS="$LIBS $MPI_C_LIB"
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
                 [acx_mpi_defects_result='error (suppressed)'])])])])])
   FCFLAGS=$saved_FCFLAGS
   CFLAGS=$saved_CFLAGS
   LIBS=$saved_LIBS])

AC_SUBST([USE_MPI], [0])
AS_IF([test x"$enable_mpi" != xno],
  [AS_IF([test x"$enable_mpi" = xauto],
     [enable_mpi=yes
      AC_MSG_NOTICE([MPI support is enabled])])
   USE_MPI=1
   AC_DEFINE([USE_MPI],[1],[use MPI parallel process environment])],
  [MPI_C_INCLUDE=
   MPI_C_LIB=
   MPI_FC_INCLUDE=
   MPI_FC_LIB=])
AM_CONDITIONAL([USE_MPI], [test x"$enable_mpi" = xyes])

dnl Check for libm
AC_SUBST([LIBM])
ACX_OPTION_SEARCH_LIBS_MULTI([cos], [m],
  [LIBM=$ac_Search], [AC_MSG_ERROR([cannot link to the math library])])

dnl Check for NetCDF
dnl NetCDF library might directly or indirectly depend on about a dozen
dnl of libraries, e.g. -lhdf5_hl, -lhdf5, -ldf, -lpthread, -lsz, -lm,
dnl -lcurl, -lssl, -lcrypto -lz, -ljpeg, -lmpi, -lszip, -lpnetcdf, etc.
dnl This makes it almost impossible to guess how to link to -lnetcdf
dnl correctly. Thus, we try only -lnetcdf and if this doesn't work,
dnl users are expected to set LDFLAGS, LIBS or NETCDF_C_LIB accordingly.

AC_ARG_ENABLE([netcdf],
  [AC_HELP_STRING([--enable-netcdf],
     [enable NetCDF support @<:@default=auto@:>@])],,
     [enable_netcdf=auto])

AS_IF([test x"$enable_netcdf" != xno],
  [ACX_C_PACKAGE([NetCDF],[netcdf.h],,,
     [AS_IF([test x"$enable_netcdf" = xauto],
        [AC_MSG_WARN([netcdf.h not found or not compilable, NetCDF support is disabled])
         enable_netcdf=no],
        [AC_MSG_ERROR([netcdf.h not found or not compilable])])],
     [nc_open],[netcdf],,,
     [AS_IF([test x"$enable_netcdf" = xauto],
        [AC_MSG_WARN([cannot link to NetCDF library, NetCDF support is disabled])
         enable_netcdf=no],
        [AC_MSG_ERROR([cannot link to NetCDF library])])])])

AC_SUBST([HAVE_C_NETCDF], [0])
AS_IF([test x"$enable_netcdf" != xno],
  [AS_IF([test x"$enable_netcdf" = xauto],
     [enable_netcdf=yes
      AC_MSG_NOTICE([NetCDF support is enabled])])
   HAVE_C_NETCDF=1
   AC_DEFINE([HAVE_C_NETCDF],[1],[netCDF C bindings present if defined to 1])],
   [NETCDF_C_INCLUDE=
    NETCDF_C_LIB=])
AM_CONDITIONAL([HAVE_C_NETCDF], [test x"$enable_netcdf" = xyes])

dnl Check for XML library
dnl Libxml2 might directly or indirectly depend on several libraries,
dnl e.g. -lz, -llzma, -lm, -lpthread, etc. Thus, as we do with NetCDF
dnl library, we try only -lxml2 and if this doesn't work, users are
dnl expected to set LDFLAGS, LIBS or XML2_C_LIB accordingly.

AC_ARG_ENABLE([xml2],
  [AC_HELP_STRING([--enable-xml2],
     [enable XML parsing with libxml2 @<:@default=auto@:>@])],,
     [enable_xml2=auto])

AS_IF([test x"$enable_xml2" != xno],
  [ACX_C_PACKAGE([xml2],[libxml/xmlversion.h],,,
     [AS_IF([test x"$enable_xml2" = xauto],
        [AC_MSG_WARN([libxml/xmlversion.h not found or not compilable, XML parsing is disabled])
         enable_xml2=no],
        [AC_MSG_ERROR([libxml/xmlversion.h not found or not compilable])])],
     [xmlReadFile],[xml2],,,
     [AS_IF([test x"$enable_xml2" = xauto],
        [AC_MSG_WARN([cannot link to libxml2, XML parsing is disabled])
         enable_xml2=no],
        [AC_MSG_ERROR([cannot link to libxml2])])])])

AC_SUBST([USE_XML2], [0])
AS_IF([test x"$enable_xml2" != xno],
  [AS_IF([test x"$enable_xml2" = xauto],
     [enable_xml2=yes
      AC_MSG_NOTICE([XML parsing is enabled])])
   USE_XML2=1
   AC_DEFINE([USE_XML2],[1],[enable library parts making use of xml2])],
  [XML2_C_INCLUDE=
   XML2_C_LIB=])
AM_CONDITIONAL([USE_XML2], [test x"$enable_xml2" = xyes])

dnl
dnl ----------------------------------------------------------------------
dnl   test for LAPACK library functions LAPACKE_dgels/dgels
dnl
AC_ARG_WITH([lapacke],
  [AC_HELP_STRING([--without-lapacke],
     [disable checking for base lapacke, use MKL, Atlas clapack or internal Fortran dgels wrapper instead @<:@default=auto@:>@])],
  [AS_IF([test x"$with_lapacke" = xyes],[],[test x"$with_lapacke" != xno],[with_lapacke=auto])],
  [with_lapacke=auto])
AS_IF([test $with_lapacke = yes -o $with_lapacke = auto],
  [ACX_C_PACKAGE([lapack],[lapacke.h],,,,[LAPACKE_dgels_work],[lapacke lapack essl],
     [[-llapack],[-lessl],[-pgf90libs]],,
     [AC_MSG_NOTICE([cannot link LAPACK library with C interface])])])

AC_ARG_WITH([mkl-lapacke],
  [AC_HELP_STRING([--without-mkl-lapacke],
     [disable checking for Intel MKL lapacke, use base lapacke, Atlas clapack or internal Fortran dgels wrapper instead @<:@default=auto@:>@])],
  [AS_IF([test x"$with_mkl_lapacke" = xyes],[],[test x"$with_mkl_lapacke" != xno],[with_mkl_lapacke=auto])],
  [with_mkl_lapacke=auto])
AS_IF([test $with_mkl_lapacke = yes -o $with_mkl_lapacke = auto],
  [ACX_C_PACKAGE([mkl],[mkl_lapacke.h],,,,[LAPACKE_dgels_work],[],
     [[-mkl]],,
     [AC_MSG_NOTICE([cannot link MKL library with C interface])])])

AC_ARG_WITH([clapack],
  [AC_HELP_STRING([--without-clapack],
     [disable checking for Atlas clapack interface, use base or MKL lapacke or internal Fortran dgels wrapper instead @<:@default=auto@:>@])],
  [AS_IF([test x"$with_clapack" = xyes],[],[test x"$with_clapack" != xno],[with_clapack=auto])],
  [with_clapack=auto])
AS_IF([test $with_clapack = yes -o $with_clapack = auto],
  [ACX_C_PACKAGE([clapack],[clapack.h],,,,[clapack_dgels],[lapack],[[-lf77blas -lcblas -latlas]],,
     [AC_MSG_NOTICE([cannot link clapack library with C interface])])])

AS_IF([test x"$have_mkl_c_bindings" = xyes],
  [AC_DEFINE([HAVE_MKL_LAPACKE],[1],[Make use of MKL LAPACK C interface])
   LAPACK_C_LIB=$MKL_C_LIB
   LAPACK_C_INCLUDE=$MKL_C_INCLUDE],
  [test x"$have_lapack_c_bindings" = xyes],
  [AC_DEFINE([HAVE_LAPACKE],[1],[Make direct use of LAPACK C interface])],
  [test x"$have_clapack_c_bindings" = xyes],
  [LAPACK_C_LIB=$CLAPACK_C_LIB
   LAPACK_C_INCLUDE=$CLAPACK_C_INCLUDE
   AC_DEFINE([HAVE_CLAPACK],[1],[Make use of ATLAS CLAPACK interface])
   AC_CHECK_DECL([CBLAS_LAYOUT],,[AC_DEFINE([YAC_CBLAS_ENUM_TYPEDEF_MISSING],[1],
     [use older enum declaration for CBLAS_LAYOUT, CBLAS_TRANSPOSE and CBLAS_UPLO])],[AC_INCLUDES_DEFAULT
[@%:@include <clapack.h>]])
  ],
  [ACX_FORTRAN_PACKAGE([lapack],,,,,
     [dgels],[lapack essl],,,
     [AC_MSG_FAILURE([LAPACK function dgels is required but dnl
neither C nor Fortran version can be linked.])])
   LAPACK_C_LIB=$LAPACK_FC_LIB])

dnl
dnl check whether cfortran.h works, still required if lapacke is not available.
dnl
ACX_FIND_CFORTRAN_DEF
ACX_XLF_QEXTNAME_ADD_APPENDUS
ACX_CHECK_CFORTRAN([$srcdir/src])

dnl Check for mtime library
AC_ARG_WITH([external-mtime],
  [AC_HELP_STRING([--with-external-mtime],
     [use external mtime instead of the bundled one @<:@default=no@:>@])],,
  [with_external_mtime=no])

AS_IF([test x"$with_external_mtime" = xyes],
  [MTIME_C_LIB_set_by_user=no
   AS_VAR_SET_IF([MTIME_C_LIB], [MTIME_C_LIB_set_by_user=yes])
   ACX_C_PACKAGE([mtime], [mtime_datetime.h],,,
     [AC_MSG_ERROR([mtime_datetime.h not found, enable usage of the bundled dnl
mtime library by re-configuring with the argument --without-external-mtime])],
     [datetimeToString], [mtime],,,
dnl We allow for linking against an external libmtime that has not been built
dnl yet. This is useful when YAC and mtime are bundled packages of some other
dnl package A (e.g. ICON). In this case, mtime is a bundled package for A and
dnl an external package for YAC. We want the configure script of A to run the
dnl configure scripts of mtime and YAC and we want Makefile of A to call, first,
dnl Makefile of mtime and then Makefile of YAC, which implies that mtime does
dnl not exist when configuring YAC but it does exist when building YAC.
     [AS_VAR_SET_IF([with_mtime_lib],
        [MTIME_C_LIB="$acx_pkg_lib $ac_res"],
        [AS_VAR_SET_IF([MTIME_C_LIB],
           [AS_IF([test x"$MTIME_C_LIB_set_by_user" = xno],
              [MTIME_C_LIB="$acx_pkg_lib $ac_res"])],
           [MTIME_C_LIB=$ac_res])])
      AC_MSG_WARN([cannot link to the external mtime library now, make sure it is dnl
available at the building stage with the following extra linking flags: '$MTIME_C_LIB'])])],
  [MTIME_C_INCLUDE="-I\$(top_srcdir)/mtime/include"
   MTIME_C_LIB="\$(top_builddir)/mtime/libmtime.a"])
AM_CONDITIONAL([EXTERNAL_MTIME], [test x"$with_external_mtime" = xyes])

# output
AC_CONFIG_FILES([tests/test_communicator_mpi.sh              \
        tests/test_sphere_part.sh                            \
        tests/test_config_xml.sh                             \
        tests/test_init_final.sh                             \
        tests/test_field_interpolation.sh                    \
        tests/test_interpolation_method_file.sh              \
        tests/test_interpolation_method_parallel.sh          \
        tests/test_interpolation_method_conserv_parallel.sh  \
        tests/test_interpolation_method_patch_parallel.sh    \
        tests/test_interpolation_method_patch_smooth_parallel.sh    \
        tests/test_interpolation_method_spmap_parallel.sh    \
        tests/test_interpolation_method_nnn_parallel.sh      \
        tests/test_field_interpolation_parallel.sh           \
        tests/test_field_interpolation_parallel2.sh          \
        tests/test_field_interpolation_parallel3.sh          \
        tests/test_field_interpolation_parallel4.sh          \
        tests/test_field_interpolation_parallel5.sh          \
        tests/test_field_interpolation_parallel6.sh          \
        tests/test_field_interpolation_parallel7.sh          \
        tests/test_global_search_parallel.sh                 \
        tests/test_global_search_parallel2.sh                \
        tests/test_global_search_parallel3.sh                \
        tests/test_couple_config_parallel.sh                 \
        tests/test_couple_config_2_parallel.sh               \
        tests/test_couple_config_3_parallel.sh               \
        tests/test_dummy_coupling.sh                         \
        tests/test_dummy_coupling_c.sh                       \
        tests/test_communicator_local_fail.sh                \
        tests/test_read_icon_parallel.sh                     \
        tests/test_nnn_search_parallel.sh                    \
        tests/test_nnn_search_parallel_2.sh                  \
        tests/test_version.sh                                \
        tests/test_read_icon.sh                              \
        tests/test_read_mpiom.sh                             \
        tests/test_read_fesom.sh                             \
        examples/toy_coupling.sh                             \
        examples/toy_multi.sh                                \
        examples/OASIS3_MCT_example.sh],[chmod a+x "$ac_file"])
AC_CONFIG_FILES([input/coupling.xml                          \
        input/coupling.xsd                                   \
        input/couple_config_test_1.xml                       \
        input/couple_config_test_2.xml                       \
        input/couple_config_test_3.xml                       \
        input/couple_config_test_4.xml                       \
        input/couple_config_test_5.xml                       \
        input/couple_config_test_6.xml                       \
        input/couple_config_test_7.xml                       \
        input/couple_config_test_8.xml                       \
        input/coupling_toy.xml                               \
        input/coupling_toy_runoff.xml                        \
        input/check_smooth_patch_recovery.xml                \
        input/dummy_coupling.xml                             \
        input/coupling_test.xml                              \
        input/coupling_woa_step1.xml                         \
        input/coupling_woa_step2.xml                         \
        input/coupling_woa_step3.xml                         \
        input/coupling_grid.xml                              \
        input/coupling_toy_multi.xml                         \
        input/perf_toy.xml                                   \
        input/coupling_OASIS3_MCT.xml                        \
        input/mesh_compA_convex.txt                          \
        input/mesh_compA_exact.txt                           \
	input/cube_10x10.csv],[as_dir=examples; as_fn_mkdir_p examples
as_dir=tests; as_fn_mkdir_p
ln -s -f ../"$ac_file" examples/
ln -s -f ../"$ac_file" tests/])
AC_CONFIG_FILES([Makefile src/Makefile mtime/Makefile contrib/Makefile tests/Makefile perf/Makefile \
                 examples/Makefile])
AC_CONFIG_LINKS([examples/GR30_lsm.nc:grids/GR30_lsm.nc  \
    examples/iconR2B03-grid.nc:grids/iconR2B03-grid.nc   \
    tests/iconR2B00-grid.nc:grids/iconR2B00-grid.nc      \
    tests/iconR2B02-grid.nc:grids/iconR2B02-grid.nc      \
    tests/iconR2B03-grid.nc:grids/iconR2B03-grid.nc      \
    tests/GR30_lsm.nc:grids/GR30_lsm.nc])
AC_OUTPUT
