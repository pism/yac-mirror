
module bucket_search

  implicit none

  integer, parameter :: ps =   6
  integer, parameter :: rs =  37

  integer, parameter :: pd =  12
  integer, parameter :: rd = 307

  integer, parameter :: sp = selected_real_kind(ps,rs)
  integer, parameter :: dp = selected_real_kind(pd,rd)

  integer, parameter :: wp = dp

  Type unstruct
     integer           :: nbr_vertices
     integer           :: nbr_corners      ! should this become an array of size nbr_cells to account for
     ! different cells within the same grid?
     integer           :: nbr_cells
     integer, pointer  :: cell(:,:)
     real(wp), pointer :: vertices_x(:)
     real(wp), pointer :: vertices_y(:)
     integer, pointer  :: bucket_i(:)      ! bucket index in x direction
     integer, pointer  :: bucket_j(:)      ! bucket index in y direction
     integer, pointer  :: bucket_index(:)  ! 1d list of bucket indices compiled from bucket_i and bucket_j
     integer, pointer  :: cell_index(:)    ! 1d list of unstruct cell indices
  End Type unstruct

  Type bucket
     real              :: dx, x_min, x_max
     real              :: dy, y_min, y_max
     integer           :: nbr_vertices_i
     integer           :: nbr_vertices_j
     integer           :: nbr_vertices
     integer           :: nbr_buckets
     integer           :: nbr_overlap_cells
     real(wp), pointer :: vertices_x(:)
     real(wp), pointer :: vertices_y(:)
     integer, pointer  :: source_index(:)
  End Type bucket

  Type (unstruct) :: src
  Type (unstruct) :: tgt
  Type (bucket)   :: bct

  ! Loop counts and indices
  ! -----------------------

  integer              :: i, n, idx
  integer              :: bucket_index
  integer              :: count

  integer              :: cell_vertex
  integer              :: cell_index


  ! -----------------------------------------------------------------------

contains

  subroutine create_buckets

    real(wp) :: vertices_x(src%nbr_corners)
    real(wp) :: vertices_y(src%nbr_corners)

    ! Determine resolution of the bucket grid

    bct%x_min = minval(src%vertices_x)
    bct%x_max = maxval(src%vertices_x)

    bct%y_min = minval(src%vertices_y)
    bct%y_max = maxval(src%vertices_y)

    ! Check whether any pole is contained in local domain
    ! and adjust range of bucket grid accordingly.

    do i = 1, src%nbr_cells
       do n = 1, src%nbr_corners
          cell_vertices_x(n)=src%vertices_x(connectivity(i,n))
          cell_vertices_y(n)=src%vertices_y(connectivity(i,n))
       enddo
       if ( cell_covers_pole( src%nbr_corners, cell_vertices_x(n), cell_vertices_y(n) ) ) then
          if ( cell_vertices_y(n) > 0 ) then
             bct%y_max =  90.0_wp
          else
             bct%y_min = -90.0_wp
          endif
       endif
    enddo

    bct%nbr_vertices_i = 256
    bct%nbr_vertices_j = 256

    bct%nbr_vertices   =  bct%nbr_vertices_i    *  bct%nbr_vertices_j
    bct%nbr_buckets    = (bct%nbr_vertices_i-1) * (bct%nbr_vertices_j-1)

    bct%dx = ( bct%x_max - bct%x_min ) / float(bct%nbr_vertices_i-1)
    bct%dy = ( bct%y_max - bct%y_min ) / float(bct%nbr_vertices_j-1)

    ! allocate memory for buckets

    allocate (src%bucket_i(bct%nbr_vertices_i))
    allocate (src%bucket_j(bct%nbr_vertices_j))

    allocate (tgt%bucket_i(bct%nbr_vertices_i))
    allocate (tgt%bucket_j(bct%nbr_vertices_j))

    allocate (bct%vertices_x(bct%nbr_vertices_i))
    allocate (bct%vertices_y(bct%nbr_vertices_j))

    ! build vertices of bucket cells

    bct%vertices_x(1) = bct%x_min

    do idx = 2, bct%nbr_vertices_i
       bct%vertices_x(idx) = bct%vertices_x(idx-1) + bct%dx
    enddo

    bct%vertices_y(1) = bct%y_min

    do idx = 2, bct%nbr_vertices_j
       bct%vertices_y(idx) = bct%vertices_y(idx-1) + bct%dy
    enddo

  end subroutine create_buckets

  ! -----------------------------------------------------------------------

  subroutine search_buckets

    ! ---------------------------------------------------------------------
    ! Find the matching bucket for each source cell
    ! ---------------------------------------------------------------------

    call bisection_search_2dir ( src%vertices_x, src%nbr_vertices, &
                                 bct%vertices_x, bct%nbr_vertices_i, src%bucket_i )

    call bisection_search_2dir ( src%vertices_y, src%nbr_vertices, &
                                 bct%vertices_y, bct%nbr_vertices_j, src%bucket_j )


    allocate (src%bucket_index(src%nbr_vertices))

    do i = 1, src%nbr_vertices
       src%bucket_index(i) = (src%bucket_j(i)-1) * bct%nbr_vertices_i + src%bucket_i(i)
    enddo

    ! ---------------------------------------------------------------------
    ! Search overlaping buckets for all source cells
    ! ---------------------------------------------------------------------

    !
    ! The idea is to loop over the source cells and assign only those bucket
    ! to source cells that have not got any source companion yet resulting in
    ! one bucket per source cell.

    ! First we assign one bucket to each source cell based on the
    ! bi-section search on the vertices.

    allocate (bct%source_index(bct%nbr_buckets))

    allocate (src%cell(src%nbr_cells,src%nbr_corners))

    ! assign value to src%cell

    ! ..... src%cell ... = ....

    bct%source_index(:) = 0

    do i = 1, src%nbr_cells

       do n = 1, src%nbr_corners

          cell_vertex = src%cell(i,n) ! cell connectivity 

          ! determine bucket in which the source cell vertex is located

          bucket_index = src%bucket_index(cell_vertex)

          ! Store one source cell for this bucket

          if ( bct%source_index(bucket_index) == 0 ) then
             bct%source_index(bucket_index) = i
          endif

       enddo
    enddo

    ! next we find source cells for buckets which are not yet assigned.

    do i = 1, bct%nbr_buckets

       if ( bct%source_index(i) == 0 ) then

          ! call find_overlapping_cells ...

       endif

    enddo

    !
    ! *********************************************************************



    ! ---------------------------------------------------------------------
    ! Locate target cell coordinates in buckets
    ! ---------------------------------------------------------------------

    call bisection_search_2dir ( tgt%vertices_x, tgt%nbr_vertices, &
                                 bct%vertices_x, bct%nbr_vertices_i, tgt%bucket_i )

    call bisection_search_2dir ( tgt%vertices_y, tgt%nbr_vertices, &
                                 bct%vertices_y, bct%nbr_vertices_j, tgt%bucket_j )


    allocate (tgt%bucket_index(tgt%nbr_vertices))

    do i = 1, src%nbr_vertices
       tgt%bucket_index(i) = (tgt%bucket_j(i)-1) * bct%nbr_vertices_i + tgt%bucket_i(i)
    enddo


    ! ---------------------------------------------------------------------
    ! Determine first source cell to start the local search
    ! ---------------------------------------------------------------------

    bucket_index = tgt%bucket_index(idx)

    cell_index = bct%source_index(bucket_index)

    if ( cell_index == 0 ) then

       print *, ' Bucket for target does not contain any source cell '

    else

    ! call find_overlapping_cells ...

    endif

    ! call find_overlapping_cells ...


#ifdef One_option 

    ! add rings around initial bucket cell
    ! and continue increasing until no more buckets overlap in outer ring

    n = 1

    found = .false.

    do while ( found )

       jj = (bucket_index+1) / bct%nbr_vertices_i + 1
       ii = bucket_index - ( jj - 1 ) * bct%nbr_vertices_i

       jmn = jj - n
       jpn = jj + n

       imn = ii - n
       ipn = ii + n

       do j = jmn, jpn, jpn-1
          do i = imn, ipn

          enddo
       enddo

       j = jj

       do i = imn, ipn, ipn-1

       enddo

       n = n + 1

    enddo

#endif


#ifdef another_option
    ! oder Pfad wie in psmile_neigh_cells_3d

    ! -----------------------------------------------
    ! start local search for overlapping source cells
    !  beginning with source_cell_index.
    ! -----------------------------------------------


#endif

  end subroutine search_buckets

end module bucket_search
