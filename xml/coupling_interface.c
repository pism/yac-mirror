#include <libxml2/libxml/parser.h>
#include "coupling_interface.h"
#include "config_xml.h";

typedef unsigned int boolean;
#define false 0
#define true 1

boolean initialized;

unsigned long numberOfCouples() {
   initialize();
   return xmlChildElementCount(coupling);
}

void initialize() {
   if (!initialized) {
      init(NULL); // TODO filename
      initialized = true;
   }
}
