#include <stdio.h>
#include <stdlib.h>

#include "ensure_array_size.h"

void
realloc_array(void **array, size_t elem_size, size_t *curr_array_size,
              size_t requested_size)
{
  const size_t array_inc_size = (1024 + elem_size - 1)/ elem_size;
  *curr_array_size = array_inc_size
    * ((requested_size + array_inc_size) / array_inc_size);
  *array = realloc(*array, *curr_array_size * elem_size);
  if (*array == NULL && (*curr_array_size * elem_size)) {
     fprintf(stderr, "error in realloc\n");
     exit(EXIT_FAILURE);
  }
}
