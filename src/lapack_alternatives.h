#if !defined HAVE_LAPACKE && !defined HAVE_MKL_LAPACKE
#  if defined HAVE_CLAPACK
#    define LAPACK_COL_MAJOR CblasColMajor
static int
LAPACKE_dgels_work(int matrix_order, char trans, int M, int N,
                   int NRHS, double *A, int LDA, double *B, int LDB,
                   double *work, int lwork)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  return clapack_dgels((enum CBLAS_ORDER)matrix_order,
                       (enum CBLAS_TRANSPOSE)trans,
                       M, N, NRHS, A, LDA, B, LDB);
}

static int
LAPACKE_dgelsd_work(int matrix_order, int M, int N,
                   int NRHS, double *A, int LDA, double *B, int LDB,
                   double *work, int lwork)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  return clapack_dgelsd((enum CBLAS_ORDER)matrix_order,
                       M, N, NRHS, A, LDA, B, LDB);
}

static int
LAPACKE_dgetrf(int matrix_order, int M, int N,
               double *A, int LDA, int *IPIV)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  return clapack_dgetrf((enum CBLAS_ORDER)matrix_order,
                        M, N, A, LDA, IPIV);
}

static int
LAPACKE_dgetri_work(int matrix_order, int N, double *A,
                    int LDA, const int *IPIV,
                    double *WORK, int LWORK)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  return clapack_dgetri((enum CBLAS_ORDER)matrix_order,
                        N, A, LDA, IPIV);
}

#  else
#    define LAPACK_COL_MAJOR 102
static int
LAPACKE_dgels_work(int matrix_order, char trans, int M, int N,
                   int NRHS, double *A, int LDA, double *B, int LDB,
                   double *work, int lwork)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  PROTOCCALLSFSUB11(DGELS,dgels,STRING,INT,INT,INT,DOUBLEV,
                    INT,DOUBLEV,INT,DOUBLEV,INT,
                    PINT);

  int info;
  char trans_farg[2] = { trans, '\0' };

  CCALLSFSUB11(DGELS,dgels,STRING,INT,INT,INT,DOUBLEV,
               INT,DOUBLEV,INT,DOUBLEV,INT,PINT,
               trans_farg,M,N,NRHS,A,LDA,B,LDB,work,lwork,info);

  return info;
}

static int
LAPACKE_dgelsd_work(int matrix_order, int M, int N,
                   int NRHS, double *A, int LDA, double *B, int LDB,
                   double *work, int lwork)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  PROTOCCALLSFSUB10(DGELSD,dgelsd,INT,INT,INT,DOUBLEV,
                    INT,DOUBLEV,INT,DOUBLEV,INT,
                    PINT);

  int info;

  CCALLSFSUB10(DGELSD,dgelsd,INT,INT,INT,DOUBLEV,
               INT,DOUBLEV,INT,DOUBLEV,INT,PINT,
               M,N,NRHS,A,LDA,B,LDB,work,lwork,info);

  return info;
}

static int
LAPACKE_dgetrf(int matrix_order, int M, int N,
               double *A, int LDA, int *IPIV)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  PROTOCCALLSFSUB6(DGETRF,dgetrf,INT,INT,DOUBLEV,INT,INTV,PINT);

  int info;

  CCALLSFSUB6(DGETRF,dgetrf,INT,INT,DOUBLEV,INT,INTV,PINT,
               M,N,A,LDA,IPIV,info);
  return info;
}

static int
LAPACKE_dgetri_work(int matrix_order, int N, double *A,
                    int LDA, const int *IPIV,
                    double *WORK, int LWORK)
{
  assert(matrix_order == LAPACK_COL_MAJOR);
  PROTOCCALLSFSUB7(DGETRI,dgetri,INT,DOUBLEV,INT,INTV,DOUBLEV,INT,PINT);

  int info;

  CCALLSFSUB7(DGETRI,dgetri,INT,DOUBLEV,INT,INTV,DOUBLEV,INT,PINT,
              N,A,LDA,(int *)IPIV,WORK,LWORK,info);
  return info;
}

#  endif
#endif
