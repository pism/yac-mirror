#ifndef CONFIG_XML_H
#define CONFIG_XML_H

#include <libxml2/libxml/parser.h>

xmlDoc *document;
xmlNode *coupling;

void init(char *filename);

#endif /* CONFIG_XML_H */
