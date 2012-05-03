lib_LIBRARIES = libyac.a

libyac_a_SOURCES = 							\
	config_xml.c          \
	config_xml.h

AM_CFLAGS = -I$(srcdir)/../src -I$(XML_C_INCLUDE)

if USE_MPI
AM_CFLAGS += $(FPP_DEFOPT)USE_MPI
endif
