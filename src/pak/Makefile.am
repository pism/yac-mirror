lib_LIBRARIES = libyac_pak.a

libyac_pak_a_SOURCES = \
    yac_pak.c \
    yac_pak.h \
    yac_pak_internal.h \
    yac_pak_config.c \
    yac_pak_config.h \
    yac_pak_file.c \
    yac_pak_file.h \
    yac_pak_format.c \
    yac_pak_format.h \
    yac_pak_event_buffer.c \
    yac_pak_event_buffer.h \
    yac_pak_writer.c \
    yac_pak_writer.h \
    yac_pak_writer_internal.h \
    yac_pak_writer_buffered_per_rank.c \
    yac_pak_writer_unbuffered_per_rank.c \
    yac_pak_writer_buffered_per_io_rank.c \
    yac_pak_strbuf.c \
    yac_pak_strbuf.h \
    yac_pak_timer.c \
    yac_pak_instrument.c \
    yac_pak_instrument.h

include_HEADERS = \
    yac_pak.h \
    yac_pak_instrument.h

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/core \
    -I$(top_builddir)/src

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS)

all_local =

if ENABLE_DEPRECATED

all_local += manifest.txt

manifest.txt: $(libyac_pak_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_pak_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

endif ENABLE_DEPRECATED

all-local: $(all_local)
