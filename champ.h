

/* Stuff for the parallelisation of the coupler
   --------------------------------------------

   - Data types
   - routines
   - macros

   =======================================================================
   Data types supported by the buffered send
   ======================================================================= */

  int noDatatypes = 7;

  int CHAM_Character        = 0;
  int CHAM_Integer          = 1;
  int CHAM_LogicaL          = 2;
  int CHAM_Real             = 3;
  int CHAM_Double_precision = 4;
  int CHAM_Complex          = 5;
  int CHAM_Double_complex   = 6;

/* =======================================================================
   Interfaces
   ======================================================================= */


/* -----------------------------------------------------------------------
   - buffered send
   ----------------------------------------------------------------------- */

void psmile_bsend_init ( int *ierror );

void psmile_bsend (void *buf, int *lenbuf, int *dtype,
		   int *dest, int *tag, int *comm,
		   int *ierror);

/* -----------------------------------------------------------------------
   - routines used by buffered send
   ----------------------------------------------------------------------- */

static	void	error_in_testany (int imin, int ind, int error);
static	int 	free_buffers (long long len_bytes, int free_memory);
static 	int  	release_buffer (int i, long long len_bytes, int *imin,
                                int free_memory);

/* =======================================================================
   Macros
   ======================================================================= */

#define MAX(a,b) (a) > (b) ? (a) : (b)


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
