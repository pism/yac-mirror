#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#include <libxml2/libxml/parser.h>

xmlDoc *document;
xmlNode *coupling;

struct coupling {
   struct couple couples[];
};

struct couple {
   struct component component1;
   struct component component2;
   struct minimal_period minimal_period;
   struct transient_couple transient_couples[];
};

struct component {
   unsigned int local_id;
   char *local_name;
   char *model;
   enum simulated simulated;
};

enum simulated {
   OCEAN = 0, ATMOSPHERE = 1, LAND = 2,
};

struct minimal_period {
   char *unit;
   int value;
};

struct transient_couple {
   unsigned int *from;
   unsigned int *to;
   struct transient source;
   struct transient target;
   struct physical_unit physical_unit;
   struct numerics numerics;
   unsigned int period_multiple;
   struct interpolation_requirements interpolation;
};

struct transient {
   char *transient_standard_name;
};

struct physical_unit {
   enum unit source_unit;
   enum unit target_unit;
   char *conversion; // TODO specify
};

enum unit {
   KM = "km", M = "m", // TODO complete
};

struct numerics {
   char *datatype;
};

// TODO deviates from schema
struct interpolation_requirements {
   unsigned int *interpolation_done_by;
   struct specification specifications[];
};

struct specification {
   char *spec;
   enum interpolation_algorithm algorithm;
   // TODO complete w/ algorithm
};

enum interpolation_algorithm {
   NONE, USER_DEFINED, LINEAR, BILINEAR,
};

void init(char *filename);

#endif /* CONFIG_XML_H */
