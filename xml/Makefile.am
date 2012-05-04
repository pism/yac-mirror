lib_LIBRARIES = libyac.a

libyac_a_SOURCES = 							\
	config_xml.c          \
	config_xml.h

AM_CPPFLAGS = -I$(srcdir)/../src $(XML2_C_INCLUDE)

if USE_MPI
AM_FCFLAGS = $(FPP_DEFOPT)USE_MPI
endif
