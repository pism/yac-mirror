lib_LIBRARIES = libyac.a

libyac_a_SOURCES = 							\
        area.h                                                          \
        area.c                                                          \
	bisection_search.c						\
	bnd_circle.c							\
	bucket_search.c							\
	check_overlap.c							\
        clipping.c                                                      \
        clipping.h                                                      \
	communicator.c							\
	communicator.h							\
	communicator_local.c						\
	communicator_local.h						\
	communicator_mpi.c						\
	communicator_mpi.h						\
	component.c							\
	component.h							\
        create_task_list.c                                              \
        create_task_list.h                                              \
	data_exchange.c							\
	data_exchange.h							\
	dep_list.c							\
	dep_list.h							\
	direct_data_exchange.c						\
	direct_data_exchange.h						\
	direct_data_exchange_coll.c					\
	direct_data_exchange_coll.h					\
	domain.c							\
	domain.h							\
	ensure_array_size.c						\
	ensure_array_size.h						\
	event.c								\
	event.h								\
	fields.c							\
	fields.h							\
	field_interpolation.c						\
	field_interpolation.h						\
	field_interpolation_src.c					\
	field_interpolation_src.h					\
	field_interpolation_src_tgt.c					\
	field_interpolation_src_tgt.h					\
	field_interpolation_tgt.c					\
	field_interpolation_tgt.h					\
	find_overlapping_cells.c					\
	finterface.F90							\
	finterface_description.F90					\
	global_search.c							\
	global_search.h							\
	grid.c								\
	grid.h								\
	grid_curve2d.c							\
	grid_curve2d.h							\
	grid_packed_cell.c						\
	grid_packed_cell.h						\
	grid_reg2d.c							\
	grid_reg2d.h							\
	grid_unpack.c							\
	grid_unstruct.c							\
	grid_unstruct.h							\
	halo_data_exchange.c						\
	halo_data_exchange.h						\
	interface.c							\
	interface.h							\
	interpolation_method.c						\
	interpolation_method.h						\
	interpolation_method_avg.c					\
	interpolation_method_avg.h					\
	interpolation_method_conserv.c					\
	interpolation_method_conserv.h					\
	interpolation_method_fixed.c					\
	interpolation_method_fixed.h					\
	interpolation_method_nnn.c					\
	interpolation_method_nnn.h					\
	interpolation_plan.c						\
	interpolation_plan.h						\
	mask.c								\
	mask.h								\
	patch_recovery.c                                                \
	patch_recovery.h                                                \
	points.c							\
	points.h							\
	quicksort.c							\
	start_search.c							\
	utils.c		 						\
	utils.h								\
	yac_init.c							\
	yac_finalize.c							\
        yac_send.c                                                      \
        xml/config_xml.c                                                \
        xml/config_xml.h						\
        xml/interpolation_enum.c                                        \
        xml/interpolation_enum.h

AM_FCFLAGS = -I$(srcdir)/../src/xml

AM_CFLAGS = -I$(srcdir)/../src/xml $(XML2_C_INCLUDE)

if ! use_iso_c_fortran
AM_FCFLAGS += $(FPP_DEFOPT)__WITHOUT_ISO_C_BINDING
endif

if USE_MPI
AM_FCFLAGS += $(FPP_DEFOPT)USE_MPI $(MPI_FC_INCLUDE)
AM_CFLAGS += $(FPP_DEFOPT)USE_MPI  $(MPI_C_INCLUDE)
endif

finterface.$(OBJEXT): finterface_description.$(OBJEXT)
