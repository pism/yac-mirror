#include <stdlib.h>
#include <stdio.h>

unsigned err_count__ = 0;

#ifdef VERBOSE
#define PUT_ERR(string) err_count__++, fputs((string), stderr);
#else
#define PUT_ERR(string) err_count__++;
#endif

#define TEST_EXIT_CODE ((!err_count__)?EXIT_SUCCESS:EXIT_FAILURE)