noinst_LIBRARIES = libyac_core_interp_methods.a

libyac_core_interp_methods_a_SOURCES = \
    interp_method_config.c \
    interp_method_config.h \
    interp_method_config_internal.h \
    config/interp_method_config_param.c \
    config/interp_method_config_param.h \
    config/interp_method_config_param_internal.h \
    config/interp_method_config_param_bool.c \
    config/interp_method_config_param_bool.h \
    config/interp_method_config_param_dble.c \
    config/interp_method_config_param_dble.h \
    config/interp_method_config_param_angle.c \
    config/interp_method_config_param_angle.h \
    config/interp_method_config_param_distance.c \
    config/interp_method_config_param_distance.h \
    config/interp_method_config_param_enum.c \
    config/interp_method_config_param_enum.h \
    config/interp_method_config_param_int.c \
    config/interp_method_config_param_int.h \
    config/interp_method_config_param_list.c \
    config/interp_method_config_param_list.h \
    config/interp_method_config_param_oneof.c \
    config/interp_method_config_param_oneof.h \
    config/interp_method_config_param_str.c \
    config/interp_method_config_param_str.h \
    config/interp_method_config_param_struct.c \
    config/interp_method_config_param_struct.h \
    interp_method.c \
    interp_method.h \
    interp_method_avg.c \
    interp_method_avg.h \
    interp_method_callback.c \
    interp_method_callback.h \
    interp_method_check.c \
    interp_method_check.h \
    interp_method_conserv.c \
    interp_method_conserv.h \
    interp_method_creep.c \
    interp_method_creep.h \
    interp_method_dnn.c \
    interp_method_dnn.h \
    interp_method_file.c \
    interp_method_file.h \
    interp_method_fixed.c \
    interp_method_fixed.h \
    interp_method_hcsbb.c \
    interp_method_hcsbb.h \
    interp_method_internal.h \
    interp_method_ncc.c \
    interp_method_ncc.h \
    interp_method_nnn.c \
    interp_method_nnn.h \
    interp_method_spmap.c \
    interp_method_spmap.h \
    interp_method_utils.c \
    interp_method_utils.h

AM_CPPFLAGS = \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/core/interpolation \
    -I$(top_srcdir)/src/core/interpolation/methods

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

all_local = manifest.txt

manifest.txt: $(libyac_core_interp_methods_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_interp_methods_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

all-local: $(all_local)
