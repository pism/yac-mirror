PROGRAM dummy_io

#ifdef USE_MPI
  USE mpi
#endif

  USE mo_yac_finterface, ONLY: yac_finit, yac_fget_localcomm, &
       &                       yac_fsearch, yac_ffinalize

  IMPLICIT NONE

  INTEGER, PARAMETER :: pd =  12
  INTEGER, PARAMETER :: rd = 307

  INTEGER, PARAMETER :: dp = SELECTED_REAL_KIND(pd,rd) !< double precision
  INTEGER, PARAMETER :: wp = dp                        !< selected working precision

  INTEGER, PARAMETER :: max_char_length = 132

  CHARACTER(LEN=max_char_length) :: xml_filename
  CHARACTER(LEN=max_char_length) :: xsd_filename
  CHARACTER(LEN=max_char_length) :: comp_name

  INTEGER :: i, ierror
  INTEGER :: comp_ids(1), field_ids(1)

  INTEGER :: local_comm, npes, rank

#ifdef USE_MPI
  CALL mpi_init (ierror)
#endif

  ! Initialise the coupler
  xml_filename = "coupling_aquaplanet.xml"
  xsd_filename = "coupling.xsd"
  CALL yac_finit ( xml_filename, xsd_filename )

  ! Inform the coupler about what we are
  comp_name = "dummy_io"
  CALL yac_fdef_comp ( comp_name, comp_ids(1) )

  CALL yac_fget_localcomm ( local_comm, comp_ids(1) )

#ifdef USE_MPI
  CALL mpi_comm_rank ( local_comm, rank, ierror )
  CALL mpi_comm_size ( local_comm, npes, ierror )
#else
  rank = 0
  npes = 1
#endif

  WRITE ( 6 , * ) TRIM(comp_name), " rank ", rank, ": local size is ", npes

  comp_ids(1) = 0

  CALL yac_fsearch ( 1, comp_ids, 0, field_ids, ierror )

  ! CALL yac_fget_pair_rootcomm ( local_comm, TRIM(comp_name), "dummy_ocean" )
  ! CALL mpi_comm_size ( local_comm, npes, ierror )
  ! WRITE ( 6 , * ) TRIM(comp_name), " rank ", rank, ": size of pair is ", npes

  CALL yac_ffinalize

#ifdef USE_MPI
  CALL mpi_finalize (ierror)
#endif

END PROGRAM dummy_io
