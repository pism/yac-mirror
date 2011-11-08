#ifndef UTILS_H
#define UTILS_H

// dependency list
struct dep_list {
   unsigned num_elements;
   unsigned * num_deps_per_element;
   unsigned * dependencies;

   unsigned * prescan; //exclusive prefix sum ([0]=0, [1]=num_dep[0], 
                       //                      [2]=num_dep[0]+num_dep[1], ...)
};

// const_dep_list has the same memory layout as dep_list, 
// however the contents is constant
struct const_dep_list {
   unsigned const num_elements;
   unsigned const * const num_deps_per_element;
   unsigned const * const dependencies;

   unsigned const * const prescan; //exclusive prefix sum ([0]=0, [1]=num_dep[0], 
                                   //                      [2]=num_dep[0]+num_dep[1], ...)
};

void init_dep_list (struct dep_list * list); // initlizes a dependency list
void init_empty_dep_list(struct dep_list * list, unsigned num_elements);
void set_dependencies (struct dep_list * list, unsigned num_elements,
                       unsigned * num_deps_per_element, unsigned * dependencies);
void add_dependencies (struct dep_list * list, unsigned element,
                       unsigned num_dependencies, unsigned * dependencies);
unsigned const * get_dependencies_of_element (struct const_dep_list list, unsigned index);
unsigned get_total_num_dependencies(struct dep_list list);
unsigned get_dependency_index(struct dep_list list, unsigned index, unsigned element);
unsigned get_dependency_offset(struct dep_list list, unsigned index);
unsigned dependency_contains_element(struct dep_list list, unsigned element);
void get_dependency(struct dep_list list, unsigned dep_index,
                    unsigned * index, unsigned * element);
void invert_dep_list(struct const_dep_list dep, struct dep_list * inv_dep); // generates an inverted
                                                                            // dependency list
void remove_dependencies_of_elements(struct dep_list * dep, unsigned * element_indices,
                                     unsigned num_elements);
                                                // removes all dependencies of the provided
                                                // elements
void remove_dependencies_of_indices(struct dep_list * dep, unsigned * indices,
                                     unsigned num_indices);
                                                // removes all dependencies that are in the list
                                                // of provided indices
void copy_dep_list(struct const_dep_list src, struct dep_list * tgt);
void pack_dep_list(struct dep_list list, unsigned ** buf, unsigned offset,
                   unsigned * data_size, unsigned * buf_size);
void unpack_dep_list(struct dep_list * list, unsigned * buf, unsigned * data_size);
void free_dep_list(struct dep_list * list);

unsigned pointer_to_unique_id(void * pointer);
void *   unique_id_to_pointer(unsigned id);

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

void quicksort_index ( int * a, int n, int * idx);

#endif // UTILS_H
