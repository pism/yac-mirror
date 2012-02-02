#ifndef UTILS_H
#define UTILS_H

/** \file utils.h
  * \brief Utlity functions
  *
  *        Small general utility functions:
  *         - pointer-id conversion
  *         - hash
  *         - sorting
  *
 **/

/**
 * gives a unique index for a given pointer
 * @param[in] pointer
 * @return unique value associated to pointer
 * @see unique_id_to_pointer
 */
unsigned pointer_to_unique_id(void * pointer);

/**
 * gives the pointer that is associated to the given id
 * @param[in] id unique index previously returned by pointer_to_unique_id
 * @return pointer the is associated to the given id \n NULL if the id is invalid
 */
void *   unique_id_to_pointer(unsigned id);

/**
 * prints a short error message and info from where it was called
 * followed by an exit. 
 */
void abort_message ( char * text, char * file, int line );

/** \example test_quicksort.c
 * This contains an example of how to use quicksort_index.
 */

void quicksort_index ( int * a, int n, int * idx);

/* --------------------------------------------------------------------

   Hash function

   This algorithm (k=33) was first reported by dan bernstein many
   years ago in comp.lang.c. another version of this algorithm (now
   favored by bernstein) uses xor: hash(i) = hash(i - 1) * 33 ^
   str[i]; the magic of number 33 (why it works better than many other
   constants, prime or not) has never been adequately explained.

   Source: http://www.cse.yorku.ca/~oz/hash.html 

   --------------------------------------------------------------------- */

unsigned int hash(const char *str);

/* =======================================================================
   Macros
   ======================================================================= */

#define MAX(a,b) ((a) > (b) ? (a) : (b))

#define MIN(a,b) ((a) < (b) ? (a) : (b))

#define ASSERT(c) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s in %s:%d\n",\
           #c, __FILE__, __LINE__);\
   abort ();\
}

#define ASSERT2(c, a, b) \
if (!(c)) {\
   fprintf(stderr, "### Assertion violation: %s (%s = %d, %s = %d) in %s:%d\n", #c, #a, a, #b, b, __FILE__, __LINE__);\
   abort();\
}

#endif // UTILS_H
