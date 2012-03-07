#include <libxml2/libxml/parser.h>
#include "coupling_interface.h"

struct component {
	int local_id;
	char * local_name;
	char * model;
	enum simulated simulated;
};

enum simulated {
	OCEAN = 0,
	ATMOSPHERE = 1,
	LAND = 2,
};

struct minimal_period {
	char * unit;
	int value;
};

struct transient_couple {
	int from;
	int to;
	// TODO maybe pointers to components?
};
