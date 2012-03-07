#include "config_xml.h"
#include <libxml2/libxml/parser.h>

void init(char *filename) {

   document = xmlReadFile(filename, "UTF-8", 0);
   coupling = xmlDocGetRootElement(document);

   fprintf(stdout, "\t Root is <%s> (%i)\n", coupling->name, coupling->type);

}
