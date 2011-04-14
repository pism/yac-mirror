!-----------------------------------------------------------------------
! Copyright 2006-2010, NEC Europe Ltd., London, UK.
! Copyright 2011, DKRZ, Hamburg, Germany.
! All rights reserved. Use is subject to OASIS4 license terms.
!-----------------------------------------------------------------------
!BOP
!
#if 0
#define GRIDPOINT 1642
#define META_RANK 2
#define META_POST
#endif
! #define DEBUGX
!
SUBROUTINE find_overlapping_cells ( )

  !
  ! !USES:
  !
  USE PRISM_constants
  USE PSMILe, dummy_interface => PSMILe_Neigh_cells_3d_dble
  USE psmile_reallocate

  IMPLICIT NONE
  !
  ! !INPUT PARAMETERS:
  !
  INTEGER, INTENT (In)            ::
  !
  !     container of information  under consideration
  !
  INTEGER, INTENT (In)            :: grid_shape (2, ndim_3d)
  !
  !     Specifies the valid block shape for the "ndim_3d"-dimensional block
  !
  INTEGER, INTENT (In)            :: nbr_corners
  !
  !     Number of corners of local corners corner_x, corner_y, corner_z
  !
  ! !OUTPUT PARAMETERS:
  !
  INTEGER, INTENT (Out)           :: 
  !
  !     Number of cells found per target cell
  !
  INTEGER, INTENT (Out)           :: 
  !
  ! !DEFINED PARAMETERS:
  !
  INTEGER, PARAMETER              :: 
  !
  ! !LOCAL VARIABLES
  !
  !     ... for local cell search
  !
  TYPE (line_dble), ALLOCATABLE  :: tgt(:), rotated_tgt(:)
  TYPE (line_dble), ALLOCATABLE  :: src(:), rotated_src(:)

  INTEGER, POINTER     :: gauss_stack(:)
  INTEGER, POINTER     :: stack(:,:)
  INTEGER              :: curr_src_cell(2), curr_tgt_cell
  LOGICAL              :: is_inital_cell
  LOGICAL              :: is_boundary_cell
  INTEGER              :: num_boundary_cells
  INTEGER, POINTER     :: tmp_neighcells_3d(:,:)
  INTEGER, ALLOCATABLE :: visited(:,:)
  LOGICAL              :: overlap
  LOGICAL              :: need_rotation, have_rotated_tgt_cell

  LOGICAL              :: northern_boundary_is_checked
  LOGICAL              :: southern_boundary_is_checked

  INTEGER, PARAMETER   :: stacksize_inc = 512
  INTEGER, PARAMETER   :: bnd_size_inc  = 512
  INTEGER              :: nbr_cells_inc

  INTEGER              :: stacksize

  INTEGER              :: i, j, n
  INTEGER              :: n_corners
  INTEGER              :: num_found_overlaps
  !
  !     ... For locations controlled
  !
  INTEGER              :: length (ndim_3d)
  !
#ifdef META_POST
  REAL(WP)             :: meta_shift_x, meta_shift_y
  LOGICAL              :: do_meta_post
  CHARACTER (len=64)   :: meta_post_string
#endif
#ifdef DEBUGX
  REAL(WP), PARAMETER  :: srch_tgt_ubound = 1.0d0
  REAL(WP), PARAMETER  :: srch_tgt_lbound = -1.0d0
#endif
  !
  ! !DESCRIPTION:
  !
  ! Subroutine "PSMILe_Neigh_cells_3d_dble" searches the cells on the donor
  ! grid that overlap with a given target cell.
  !
  ! Subroutine "PSMILe_Neigh_cells_3d_dble" is designed for (target) grids
  ! of type "PRISM_irrlonlatvrt".
  !
  ! !TO DO:
  !
  !===> Check what we have to do for linear interpolation (interpolation_mode) in the vertical
  !      Is this already covered by a subsequent call to neigh_trili_3d?
  !
  !===> Cyclic boundary conditions
  !
  !
  ! !REVISION HISTORY:
  !
  !   Date      Programmer   Description
  ! ----------  ----------   -----------
  ! 11.04.2011  R. Redler    created, idea based on OASIS4 psmile_neigh_cells_3d
  !                          R. Redler, M. Hanke
  !EOP
  !----------------------------------------------------------------------
  !
  !===> Prologue
  !
  !===> Control interpolation mode
  !
  !===> Initialization
  !
  ierror  = 0
  overlap = .FALSE.

  gp => Grids(grid_id)

  shlon(0) =    0.0
  shlon(1) = -360.0
  shlon(2) =  360.0

  ! set an increment close to ncpl but an
  ! integer multiple of some power of two

  nbr_cells_inc = ((ncpl/16)+1)*16

  length(1) = grid_shape(2,1) - grid_shape(1,1) + 1
  length(2) = grid_shape(2,2) - grid_shape(1,2) + 1
  length(3) = grid_shape(2,3) - grid_shape(1,3) + 1

#ifdef PRISM_ASSERTION
  ! check whether srclocs only contains valid indices
  DO n = 1, ncpl
     IF ( srclocs(1,n) < grid_shape(1,1) .OR. &
          srclocs(1,n) > grid_shape(2,1) .OR. &
          srclocs(2,n) < grid_shape(1,2) .OR. &
          srclocs(2,n) > grid_shape(2,2) .OR. &
          srclocs(3,n) < grid_shape(1,3) .OR. &
          srclocs(3,n) > grid_shape(2,3)) THEN

        PRINT *, 'Incorrect index in n', n, srclocs (:, n)
        PRINT *, 'grid shape ', grid_shape
        CALL psmile_assert (__FILE__, __LINE__, &
             'wrong index')
     ENDIF
  ENDDO
#endif

#ifdef META_POST
  ! 595 points width for an A4 page, scaled by 180
  ! a shift my have to be applied in order to get
  ! the boxes on display
  IF ( global_rank == META_RANK ) THEN
     OPEN ( unit=99, file='cell_search.txt', form='formatted')
     WRITE(99,'(a)') 'beginfig(-1)'
     WRITE(99,'(a)') 'numeric u;'
     WRITE(99,'(a3,f8.4,a1)') 'u:=', 595.0/180, ';'
     WRITE(99,'(a)') 'pickup pencircle scaled .1pt;'

     meta_shift_x = 0
     meta_shift_y = 0
  ENDIF
#endif

  ALLOCATE(visited(grid_shape(1,1):grid_shape(2,1),  &
                   grid_shape(1,2):grid_shape(2,2)), &
           search%boundary_cell(bnd_size_inc,5),     &
           tmp_neighcells_3d(3,nbr_cells_inc),       &
           tgt(tgt_corners(1)), src(n_corners),      &
           rotated_tgt(tgt_corners(1)),              &
           rotated_src(n_corners), stat=ierror)

  IF ( ierror > 0 ) THEN
     ierrp (1) = ierror
     ierrp (2) = length(1) * length(2) + 5*bnd_size_inc + 3*nbr_cells_inc + 8
     ierror = PRISM_Error_Alloc
     CALL psmile_error ( ierror, 'various variables', &
          ierrp, 2, __FILE__, __LINE__ )
     RETURN
  ENDIF

  ! initialisation

  visited(:,:)              = 0
  search%boundary_cell(:,:) = PSMILe_Undef
  nbr_cells(:)              = 0
  num_boundary_cells        = 0
  num_found_overlaps        = 0
  curr_tgt_cell             = 0

  ! if the local grid is a reduced gauss grid

  IF ( search_grid is unstructured ) THEN

     ALLOCATE(gauss_stack(stacksize_inc), stat=ierror)

     IF ( ierror > 0 ) THEN
        ierrp (1) = ierror
        ierrp (2) = stacksize_inc
        ierror = PRISM_Error_Alloc
        CALL psmile_error ( ierror, 'gauss_stack', &
             ierrp, 2, __FILE__, __LINE__ )
        RETURN
     ENDIF

     ! for all target points

     DO n = 1, npoints

        ! msklocs contains source cells that shall not be considered
        ! as starting cells for further local search. In particular
        ! this is required for reglonlatvrt source cell grids.

        IF ( .NOT. msklocs(n) ) CYCLE

        curr_tgt_cell  = curr_tgt_cell + 1

#ifdef META_POST
        do_meta_post = curr_tgt_cell == GRIDPOINT .AND. global_rank == META_RANK
#endif

        CALL get_tgt_cell (tgt, tgt_corners(1), curr_tgt_cell)

        have_rotated_tgt_cell = .FALSE.
        is_boundary_cell      = .FALSE.

        ! add the initial cell to the stack

        is_inital_cell         = .TRUE.
        stacksize              = 0

        CALL add_unstruct_neigh_to_stack (srclocs(1,n), stacksize)

        stacksize              = stacksize + 1
        gauss_stack(stacksize) = srclocs(1,n)

        ! as long as there are cells on the stack

        DO WHILE (stacksize > 0)

           ! get the top element from the stack

           curr_src_cell(1) = gauss_stack(stacksize)
           stacksize        = stacksize - 1

           ! if the current source cell is a remote cell

           IF ( curr_src_cell(1) < grid_shape(1,1) .OR. &
                curr_src_cell(1) > grid_shape(2,1) ) THEN

              is_boundary_cell = .TRUE.
              CYCLE
           ENDIF

           ! if the cell was already visited

           IF ( visited(curr_src_cell(1),1) == curr_tgt_cell ) THEN
              CYCLE
           ELSE

              ! mark cell as being visited

              visited(curr_src_cell(1),1) = curr_tgt_cell
           ENDIF

           ! get the coordinates of the current source cell

           CALL get_src_cell (src, rotated_src, n_corners, curr_src_cell, &
                need_rotation)

           ! if the source cell was rotated because it was close to the pole

           IF (need_rotation) THEN

              ! do we already have a rotated version of the current tgt cell?

              IF (.NOT. have_rotated_tgt_cell) THEN

                 CALL rotate_tgt(tgt, rotated_tgt, tgt_nbr_corners, &
                                      rotated_src, src_nbr_corners )

                 have_rotated_tgt_cell = .TRUE.

              ENDIF


              CALL check_overlap ( src_nbr_corners, rotated_src, &
                                   tgt_nbr_corners, rotated_tgt, overlap )
           ELSE

              CALL check_overlap ( src_nbr_corners, src, tgt_nbr_corners, tgt, overlap )


           ENDIF

#ifdef META_POST
           IF ( do_meta_post ) THEN

              IF (is_inital_cell) THEN
                 meta_shift_x = -tgt(1)%p1%x+180.0/6.0
                 meta_shift_y = -tgt(1)%p1%y+180.0/6.0
              ENDIF

              IF (overlap) THEN
                 meta_post_string = ' source cell point o'
              ELSE
                 meta_post_string = ' source cell point v'
              ENDIF
              CALL mp_fill  ( overlap, src(1)%p1, src(2)%p1, src(3)%p1, src(4)%p1 )

              DO j = 1, n_corners
                 PRINT *, TRIM(meta_post_string), curr_src_cell(1), curr_tgt_cell, &
                      src(j)%p1%x, src(j)%p1%y
                 CALL mp_draw ( src(j)%p1, src(j)%p2, .FALSE. )
              ENDDO
              PRINT *, ' --------- '
           ENDIF
#endif
           ! if there was an overlap

           IF (overlap) THEN

              IF (num_found_overlaps+1 > SIZE(tmp_neighcells_3d,2)) THEN
                 tmp_neighcells_3d => psmile_realloc(tmp_neighcells_3d, &
                      (/3,num_found_overlaps+nbr_cells_inc/))
              ENDIF

              num_found_overlaps = num_found_overlaps + 1

              ! save the cell in neighcells_3d

              tmp_neighcells_3d(1,num_found_overlaps) = curr_src_cell(1)
              tmp_neighcells_3d(2,num_found_overlaps) = 1
              tmp_neighcells_3d(3,num_found_overlaps) = srclocs(3,n)

              nbr_cells(curr_tgt_cell) = nbr_cells(curr_tgt_cell) + 1
           ENDIF

           ! if there was an overlap or if this not is the first cell

           IF (overlap .AND. .NOT. is_inital_cell) THEN

              ! add the neighbours of the current cell to the stack

              CALL add_unstruct_neigh_to_stack (curr_src_cell(1), stacksize)
           ENDIF

           is_inital_cell = .FALSE.

        ENDDO ! (stacksize > 0)

        ! if the current target cell is at the boundary of the local source grid

        IF ( is_boundary_cell .AND. nbr_cells(curr_tgt_cell) > 0) THEN

           IF (num_boundary_cells + 1 > SIZE(search%boundary_cell,1)) THEN

              search%boundary_cell => psmile_realloc(search%boundary_cell, &
                   (/SIZE(search%boundary_cell,1) + &
                   bnd_size_inc,5/))
              search%boundary_cell(num_boundary_cells+1:,:) = PSMILe_Undef
           ENDIF

           num_boundary_cells = num_boundary_cells + 1

           search%boundary_cell(num_boundary_cells,1) = curr_tgt_cell
           search%boundary_cell(num_boundary_cells,5) = psmile_rank
        ENDIF

#ifdef META_POST
        IF ( do_meta_post ) THEN
           DO j = 1, tgt_corners(1)
              CALL mp_draw ( tgt(j)%p1, tgt(j)%p2, .TRUE. )
              PRINT *, ' target cell point ', curr_tgt_cell, &
                   tgt(j)%p1%x, tgt(j)%p1%y
           ENDDO
           PRINT *, ' --------- '
        ENDIF
#endif
     ENDDO ! n loop over npoints

     DEALLOCATE (gauss_stack)

  ELSE ! PRISM_Gaussreduced_regvrt

     ALLOCATE(stack(2,stacksize_inc), stat=ierror)

     IF ( ierror > 0 ) THEN
        ierrp (1) = ierror
        ierrp (2) = nbr_cells_inc
        ierror = PRISM_Error_Alloc
        CALL psmile_error ( ierror, 'stack', ierrp, 2, &
             __FILE__, __LINE__ )
        RETURN
     ENDIF

     ! for all target points

     DO n = 1, npoints

        ! msklocs contains source cells that shall not be considered
        ! as starting cells for further local search. In particular
        ! this is required for reglonlatvrt source cell grids.

        IF ( .NOT. msklocs(n) ) CYCLE

        curr_tgt_cell  = curr_tgt_cell + 1

#ifdef META_POST
        do_meta_post = curr_tgt_cell == GRIDPOINT .AND. global_rank == META_RANK
#endif
        CALL get_tgt_cell (tgt, tgt_corners(1), curr_tgt_cell)

        have_rotated_tgt_cell = .FALSE.
        is_boundary_cell = .FALSE.

        ! add the initial cell to the stack

        is_inital_cell = .TRUE.
        stacksize      = 0

        CALL add_bucket_neigh_to_stack (srclocs(1,n), srclocs(2,n), stacksize)

        stacksize      = stacksize + 1

        ! adjust size of stack if necessary

        IF (SIZE(stack,2) < stacksize) THEN
           stack => psmile_realloc(stack, (/2,SIZE(stack) + stacksize_inc/))
        ENDIF

        stack(1, stacksize) = srclocs(1,n)
        stack(2, stacksize) = srclocs(2,n)

#ifdef EXTRA_NORTH_SOUTH_BOUND_CHECK
        northern_boundary_is_checked = .FALSE.
        southern_boundary_is_checked = .FALSE.
#else
        northern_boundary_is_checked = .TRUE.
        southern_boundary_is_checked = .TRUE.
#endif

        ! as long as there are cells on the stack

        DO WHILE (stacksize > 0)

           ! get the top element from the stack

           curr_src_cell(:) = stack(:,stacksize)
           stacksize        = stacksize - 1

           ! if the current source cell is a remote cell

           IF ( curr_src_cell(1) < grid_shape(1,1) .OR. &
                curr_src_cell(1) > grid_shape(2,1) .OR. &
                curr_src_cell(2) < grid_shape(1,2) .OR. &
                curr_src_cell(2) > grid_shape(2,2) ) THEN

              IF ( gp%grid_type == PRISM_Irrlonlat_regvrt ) THEN

                 IF ( curr_src_cell(2) < grid_shape(1,2) .AND. &
                      .NOT. southern_boundary_is_checked) THEN

                    southern_boundary_is_checked = .TRUE.

                    CALL add_boundary_to_stack(.FALSE., stacksize)
                 ENDIF

                 IF ( curr_src_cell(2) > grid_shape(2,2) .AND. &
                      .NOT. northern_boundary_is_checked) THEN

                    northern_boundary_is_checked = .TRUE.

                    CALL add_boundary_to_stack(.TRUE., stacksize)
                 ENDIF
              ENDIF

              is_boundary_cell = .TRUE.
              CYCLE
           ENDIF

           ! if the cell was already visited

           IF ( visited(curr_src_cell(1),curr_src_cell(2)) == curr_tgt_cell ) THEN
              CYCLE
           ELSE
              ! mark cell as being visited

              visited(curr_src_cell(1),curr_src_cell(2)) = curr_tgt_cell
           ENDIF

           ! get the coordinates of the current source cell

           CALL get_src_cell(src, rotated_src, n_corners, curr_src_cell, need_rotation)

           ! if the source cell was rotated because it was close to the pole

           IF ( need_rotation ) THEN

              ! do we already have a rotated version of the current tgt cell?

              IF ( .NOT. have_rotated_tgt_cell ) THEN

                 CALL rotate_tgt(tgt, rotated_tgt, tgt_nbr_corners, &
                                      rotated_src, src_nbr_corners )

                 have_rotated_tgt_cell = .TRUE.

              ENDIF

              CALL check_overlap ( src_nbr_corners, rotated_src, &
                                   tgt_nbr_corners, rotated_tgt, overlap )
           ELSE

              CALL check_overlap ( src_nbr_corners, src, tgt_nbr_corners, tgt, overlap )

           ENDIF

#ifdef META_POST
           IF ( do_meta_post ) THEN

              IF (is_inital_cell) THEN
                 meta_shift_x = -tgt(1)%p1%x+180.0/6.0
                 meta_shift_y = -tgt(1)%p1%y+180.0/6.0
              ENDIF

              IF (overlap) THEN
                 meta_post_string = ' source cell point o'
              ELSE
                 meta_post_string = ' source cell point v'
              ENDIF
              CALL mp_fill  ( overlap, src(1)%p1, src(2)%p1, src(3)%p1, src(4)%p1 )

              DO j = 1, n_corners
                 PRINT *, TRIM(meta_post_string), curr_src_cell(:), curr_tgt_cell, &
                      src(j)%p1%x, src(j)%p1%y
                 CALL mp_draw ( src(j)%p1, src(j)%p2, .FALSE. )
              ENDDO
              PRINT *, ' --------- '
           ENDIF
#endif
           ! if there was an overlap

           IF (overlap) THEN

              IF (num_found_overlaps+1 > SIZE(tmp_neighcells_3d,2)) THEN
                 tmp_neighcells_3d => psmile_realloc(tmp_neighcells_3d, &
                      (/3,num_found_overlaps+nbr_cells_inc/))
              ENDIF

              num_found_overlaps = num_found_overlaps + 1

              ! save the cell in neighcells_3d

              tmp_neighcells_3d(1:2,num_found_overlaps) = curr_src_cell(1:2)
              tmp_neighcells_3d(3,num_found_overlaps)   = srclocs(3,n)

              nbr_cells(curr_tgt_cell)                  = nbr_cells(curr_tgt_cell) + 1
           ENDIF

           ! if there was an overlap or if this not is the first cell

           IF (overlap .AND. .NOT. is_inital_cell) THEN

              ! add the neighbours of the current cell to the stack

              CALL add_bucket_neigh_to_stack (curr_src_cell(1), curr_src_cell(2), stacksize)
           ENDIF

           is_inital_cell = .FALSE.
        ENDDO ! (stacksize > 0)

        ! if the current target cell is at the boundary of the local source grid

        IF ( is_boundary_cell .AND. nbr_cells(curr_tgt_cell) > 0) THEN

           IF (num_boundary_cells + 1 > SIZE(search%boundary_cell,1)) THEN

              search%boundary_cell => psmile_realloc(search%boundary_cell, &
                   (/SIZE(search%boundary_cell,1) + &
                   bnd_size_inc,5/))

              search%boundary_cell(num_boundary_cells+1:,:) = PSMILe_Undef
           ENDIF

           num_boundary_cells = num_boundary_cells + 1

           search%boundary_cell(num_boundary_cells,1) = curr_tgt_cell
           search%boundary_cell(num_boundary_cells,5) = psmile_rank
        ENDIF

#ifdef META_POST
        IF ( do_meta_post ) THEN
           DO j = 1, tgt_corners(1)
              CALL mp_draw ( tgt(j)%p1, tgt(j)%p2, .TRUE. )
              PRINT *, ' target cell point ', curr_tgt_cell, &
                   tgt(j)%p1%x, tgt(j)%p1%y
           ENDDO
           PRINT *, ' --------- '
        ENDIF
#endif
     ENDDO ! n loop over npoints

     DEALLOCATE (stack)

  ENDIF ! Gaussreduced_regvrt

#ifdef META_POST
  IF ( global_rank == META_RANK ) THEN
     WRITE(99,'(a)') 'endfig'
     WRITE(99,'(a)') 'end'
     CLOSE(unit=99)
  ENDIF
#endif
  !
  ! Copy temporary results to final destination and deallocate temporary buffer
  !
  SELECT CASE ( gp%grid_type )

  CASE ( PRISM_Reglonlatvrt )

     ALLOCATE ( neighcells_3d(ndim_3d,num_found_overlaps,n_corners), STAT=ierror)

     IF (ierror /= 0) THEN
        ierrp (1) = 3 * num_found_overlaps * n_corners
        ierror = PRISM_Error_Alloc
        CALL psmile_error ( ierror, 'neighcells_3d', &
             ierrp, 1, __FILE__, __LINE__ )
        RETURN
     ENDIF

     neighcells_3d(1:3,1:num_found_overlaps,1) = tmp_neighcells_3d(1:3,1:num_found_overlaps)

     neighcells_3d(1,1:num_found_overlaps,2) = neighcells_3d(1,1:num_found_overlaps,1) + 1
     neighcells_3d(1,1:num_found_overlaps,3) = neighcells_3d(1,1:num_found_overlaps,1) + 1
     neighcells_3d(1,1:num_found_overlaps,4) = neighcells_3d(1,1:num_found_overlaps,1)

     neighcells_3d(2,1:num_found_overlaps,2) = neighcells_3d(2,1:num_found_overlaps,1)
     neighcells_3d(2,1:num_found_overlaps,3) = neighcells_3d(2,1:num_found_overlaps,1) + 1
     neighcells_3d(2,1:num_found_overlaps,4) = neighcells_3d(2,1:num_found_overlaps,1) + 1

     neighcells_3d(3,1:num_found_overlaps,2) = neighcells_3d(3,1:num_found_overlaps,1)
     neighcells_3d(3,1:num_found_overlaps,3) = neighcells_3d(3,1:num_found_overlaps,1)
     neighcells_3d(3,1:num_found_overlaps,4) = neighcells_3d(3,1:num_found_overlaps,1)
     !
     !===> Store other corner indices for corners 5, 6, 7, and 8 when required, e.g.
     !     for 2D1D interpolation with 1D in the vertical.
     !
     IF ( n_corners == 8 ) THEN
        DO n = 5, n_corners
           neighcells_3d(1,1:num_found_overlaps,n) = neighcells_3d(1,1:num_found_overlaps,n-4)
           neighcells_3d(2,1:num_found_overlaps,n) = neighcells_3d(2,1:num_found_overlaps,n-4)
           neighcells_3d(3,1:num_found_overlaps,n) = neighcells_3d(3,1:num_found_overlaps,1)+1
        ENDDO
     ENDIF
     !
     !===> Set indices for cyclic coordinate directions
     !
     DO i = 1, ndim_3d

        IF (CYCLIC(i) .AND. length(i) > 1) THEN

           DO n = 1, n_corners

              DO j = 1, num_found_overlaps

                 IF ( neighcells_3d(i,j,n) < grid_shape(1,i)) THEN
                    neighcells_3d(i,j,n) = neighcells_3d(i,j,n) + length (i)
                 ELSE IF ( neighcells_3d(i,j,n) > grid_shape(2,i)) THEN
                    neighcells_3d(i,j,n) = neighcells_3d(i,j,n) - length (i)
                 ENDIF

              ENDDO

           END DO ! n

        ENDIF

     END DO ! j
     !
     !===> Control special cases (2d hyperplanes)
     !
     DO i = 1, ndim_3d
        IF (length(i) == 1) THEN
           neighcells_3d(i,1:num_found_overlaps,:) = grid_shape(1,i)
        ENDIF
     END DO

  CASE DEFAULT

     ALLOCATE(neighcells_3d(3,num_found_overlaps,1), STAT=ierror)

     IF ( ierror > 0 ) THEN
        ierrp (1) = ierror
        ierrp (2) = 3 * num_found_overlaps
        ierror = PRISM_Error_Alloc
        CALL psmile_error ( ierror, 'neighcells_3d', &
             ierrp, 2, __FILE__, __LINE__ )
        RETURN
     ENDIF

     neighcells_3d(1:3,1:num_found_overlaps,1) = tmp_neighcells_3d(1:3,1:num_found_overlaps)

  END SELECT ! ( gp%grid_type )

  IF ( num_boundary_cells > 0 ) THEN

     search%boundary_cell => psmile_realloc(search%boundary_cell, (/num_boundary_cells,5/))

     ! We should memorise a cell only when neighbours have been found

     DO i = 1, num_boundary_cells
        IF ( search%boundary_cell(i,1) /= PSMILe_Undef ) THEN
           IF (nbr_cells(search%boundary_cell(i,1)) == 0 ) &
                search%boundary_cell(i,1) = PSMILe_Undef
        ENDIF
#ifdef DEBUGX
        !
        ! boundary cell indices 2, 3 and 4 are set in psmile_info_trs_loc_*
        !
        IF ( search%boundary_cell(i,1) /= PSMILe_Undef ) THEN
           PRINT '(a,4i8)', 'boundary cell info ', &
                i, search%boundary_cell(i,1), search%boundary_cell(i,5), &
                nbr_cells(search%boundary_cell(i,1))
        ENDIF
#endif /* DEBUGX */
     ENDDO
  ELSE

     DEALLOCATE(search%boundary_cell, STAT=ierror)

     IF ( ierror > 0 ) THEN
        ierrp (1) = ierror
        ierrp (2) = 3 * num_found_overlaps
        ierror = PRISM_Error_Dealloc
        CALL psmile_error ( ierror, 'search%boundary_cell', ierrp, 2, &
             __FILE__, __LINE__ )
        RETURN
     ENDIF

  ENDIF ! ( num_boundary_cells > 0 )
  !
  !===> Deallocate local memory
  !
  DEALLOCATE(visited, tgt, src, rotated_tgt, rotated_src, &
       tmp_neighcells_3d, stat=ierror)

  IF ( ierror > 0 ) THEN
     ierrp (1) = ierror
     ierrp (2) = PRODUCT(length(1:2)) + tgt_corners(1) + n_corners + 3 * num_found_overlaps
     ierror = PRISM_Error_Dealloc
     CALL psmile_error ( ierror, 'visited, tmp_neighcells_3d, tgt and src', ierrp, 2, &
          __FILE__, __LINE__ )
     RETURN
  ENDIF

  !
  !===> All done
  !
  !-------------------------------------------------------------------------------------

CONTAINS

  !-------------------------------------------------------------------------------------

  SUBROUTINE get_unstruct_cell (tgt, num_corners, tgt_cell_index)

    IMPLICIT NONE

    INTEGER, INTENT (in)              :: num_corners, tgt_cell_index
    TYPE (line_dble), INTENT (inout)  :: tgt(num_corners)

    INTEGER  ::  i, i_
    REAL(WP) :: tgt_max, tgt_min

    DO i = 0, num_corners-1
       i_ = MOD(i+1,num_corners)
       tgt(i+1)%p1%x = tgt_cell(1)%vector(i *ncpl+tgt_cell_index)
       tgt(i+1)%p1%y = tgt_cell(2)%vector(i *ncpl+tgt_cell_index)
       tgt(i+1)%p2%x = tgt_cell(1)%vector(i_*ncpl+tgt_cell_index)
       tgt(i+1)%p2%y = tgt_cell(2)%vector(i_*ncpl+tgt_cell_index)
    ENDDO
    !
    ! convert target longitudes to [0,360] interval if necessary
    !
    tgt_min =  999.0d0
    tgt_max = -999.0d0

    DO i = 1, num_corners
       tgt_min = MIN(tgt_min,tgt(i)%p1%x)
       tgt_max = MAX(tgt_max,tgt(i)%p1%x)
    ENDDO

#ifdef DEBUGX
    !
    ! Find a particular entry
    !
    IF ( tgt(1)%p1%y > srch_tgt_lbound .AND. &
         tgt(1)%p1%y < srch_tgt_ubound ) THEN
       PRINT *, ' selected x Corners for ', tgt_cell_index, tgt(:)%p1%x
       PRINT *, ' selected y Corners for ', tgt_cell_index, tgt(:)%p1%y
    ENDIF
#endif /* DEBUGX */

    IF ( tgt_max - tgt_min > 180.0d0 ) THEN

       DO i = 1, num_corners

          IF ( tgt(i)%p1%x > 360.0d0 ) THEN
             tgt(i)%p1%x = tgt(i)%p1%x - 360.0d0
             tgt_cell(1)%vector((i-1)*ncpl+tgt_cell_index) = &
             tgt_cell(1)%vector((i-1)*ncpl+tgt_cell_index) - 360.0d0
          ENDIF

          IF ( tgt(i)%p1%x < zero    ) THEN
             tgt(i)%p1%x = tgt(i)%p1%x + 360.0d0
             tgt_cell(1)%vector((i-1)*ncpl+tgt_cell_index) = &
             tgt_cell(1)%vector((i-1)*ncpl+tgt_cell_index) + 360.0d0
          ENDIF

          i_ = MOD(i,num_corners)

          IF ( tgt(i)%p2%x > 360.0d0 ) THEN
             tgt(i)%p2%x = tgt(i)%p2%x - 360.0d0
             tgt_cell(1)%vector(i_*ncpl+tgt_cell_index) = &
             tgt_cell(1)%vector(i_*ncpl+tgt_cell_index) - 360.0d0
          ENDIF

          IF ( tgt(i)%p2%x < zero    ) THEN
             tgt(i)%p2%x = tgt(i)%p2%x + 360.0d0
             tgt_cell(1)%vector(i_*ncpl+tgt_cell_index) = &
             tgt_cell(1)%vector(i_*ncpl+tgt_cell_index) + 360.0d0
          ENDIF

       ENDDO

    ENDIF

  END SUBROUTINE get_unstruct_cell

  !-------------------------------------------------------------------------------------

  SUBROUTINE get_bucket_cell (src, rotated_src, num_corners, src_cell_index, &
       need_rotation)

    USE psmile_grid, ONLY : common_grid_range, pole_threshold
    IMPLICIT NONE

    INTEGER, INTENT (in)           :: num_corners, src_cell_index(2)
    TYPE (line_dble), INTENT (out) :: src(num_corners), rotated_src(num_corners)
    LOGICAL, INTENT(out)           :: need_rotation

    INTEGER            :: j, j_
    REAL(WP)   :: period
    INTEGER, PARAMETER :: edge(2,4) = RESHAPE ((/1,1,2,1,2,2,1,2/), (/2,4/))

    need_rotation = .FALSE.

    DO j = 1, num_corners
       j_ = MOD(j,num_corners)+1
       src(j)%p1%x = corner_x(src_cell_index(1),               1,1,edge(1,j))
       src(j)%p1%y = corner_y(               1,src_cell_index(2),1,edge(2,j))
       src(j)%p2%x = corner_x(src_cell_index(1),               1,1,edge(1,j_))
       src(j)%p2%y = corner_y(               1,src_cell_index(2),1,edge(2,j_))
    ENDDO

    ! if we are close to the pole we have to rotate the cell in order to be
    ! able to handle distorted cell that are very close to or on the pole

    IF ( MINVAL(src(:)%p1%y) >  pole_threshold .OR. &
         MAXVAL(src(:)%p1%y) < -pole_threshold ) THEN

       need_rotation = .TRUE.

       ! translate source grid coordintates to the equator

       DO j = 1, num_corners
          CALL transrot (         src(j)%p1%x,         src(j)%p1%y, &
                          rotated_src(j)%p1%x, rotated_src(j)%p1%y )
       ENDDO

       ! the transformation might cause some bad coordinates

       period = common_grid_range(2,1) - common_grid_range(1,1)

       CALL transform_cell_cyclic ( rotated_src(:)%p1%x, period, ierror )

       DO j = 1, num_corners
          j_ = MOD(j,num_corners)+1
          rotated_src(j)%p2 = rotated_src(j_)%p1
       ENDDO
    ENDIF

  END SUBROUTINE get_bucket_cell

  !-------------------------------------------------------------------------------------

  SUBROUTINE rotate_cell ( tgt, rotated_tgt, tgt_nbr_corners, &
                                rotated_src, src_nbr_corners )

    USE psmile_grid, ONLY : common_grid_range

    IMPLICIT NONE

    INTEGER, INTENT (in)           :: tgt_nbr_corners, src_nbr_corners
    TYPE (line_dble), INTENT (in)  :: tgt(tgt_num_corners)
    TYPE (line_dble), INTENT (in)  :: rotated_src(src_nbr_corners)
    TYPE (line_dble), INTENT (out) :: rotated_tgt(tgt_nbr_corners)

    INTEGER  :: j, j_, ierror
    REAL(WP) :: period, period2

    period = common_grid_range(2,1) - common_grid_range(1,1)
    period2 = period * 0.5d0

    ! translate target grid coordintates to the equator
    ! -------------------------------------------------

    DO j = 1, tgt_nbr_corners

       CALL transrot (        tgt(j)%p1%x,         tgt(j)%p1%y, &
                      rotated_tgt(j)%p1%x, rotated_tgt(j)%p1%y )
    ENDDO

    ! the transformation might cause some bad coordinates
    ! ---------------------------------------------------

    CALL transform_cell_cyclic ( rotated_tgt(:)%p1%x, period, ierror )

    ! move target longitudes into the common local longitude range
    ! ------------------------------------------------------------

    DO WHILE ( MINVAL(rotated_tgt(:)%p1%x) < MINVAL(rotated_src(:)%p1%x) - period2 )
       rotated_tgt(:)%p1%x =  rotated_tgt(:)%p1%x + period
    ENDDO

    DO WHILE ( MAXVAL(rotated_tgt(:)%p1%x) > MAXVAL(rotated_src(:)%p1%x) + period2 )
       rotated_tgt(:)%p1%x =  rotated_tgt(:)%p1%x - period
    ENDDO

    DO j = 1, tgt_nbr_corners
       j_ = MOD(j,tgt_nbr_corners)+1
       rotated_tgt(j)%p2 = rotated_tgt(j_)%p1
    ENDDO

  END SUBROUTINE rotate_cell

  !-------------------------------------------------------------------------------------

  SUBROUTINE add_unstruct_neigh_to_stack (base, stack_entries)

    USE psmile_grid_reduced_gauss

    IMPLICIT NONE

    INTEGER, INTENT(in)             :: base
    INTEGER, INTENT(inout)          :: stack_entries

    INTEGER          :: base_3d(ndim_3d)
    INTEGER, POINTER :: stencil_lookup(:)
    INTEGER, POINTER :: nbr_points_per_lat(:)

    stencil_lookup => gp%reduced_gauss_data%local_1d_stencil_lookup(:,base)
    nbr_points_per_lat => gp%reduced_gauss_data%nbr_points_per_lat

    ! adjust size of stack if necessary

    IF (SIZE(gauss_stack) < stack_entries + 8) THEN
       gauss_stack => psmile_realloc(gauss_stack, SIZE(gauss_stack) + stacksize_inc)
    ENDIF

    ! get the global 3d index of the base

    base_3d = psmile_gauss_local_1d_to_3d (grid_id, base)

    ! add the eastern and western neighbours to the stack
    gauss_stack(stack_entries+1) = stencil_lookup(5)
    gauss_stack(stack_entries+2) = stencil_lookup(7)
    stack_entries = stack_entries + 2

    ! add the northern neighbour(s)

    IF (nbr_points_per_lat(base_3d(2)) /= &
         nbr_points_per_lat(MIN(base_3d(2)+1,SIZE(nbr_points_per_lat)))) THEN

       gauss_stack(stack_entries+1) = stencil_lookup(9)
       gauss_stack(stack_entries+2) = stencil_lookup(10)
       gauss_stack(stack_entries+3) = stencil_lookup(11)
       stack_entries = stack_entries + 3
    ELSE
       gauss_stack(stack_entries+1) = stencil_lookup(10)
       stack_entries = stack_entries + 1
    ENDIF

    ! add the southern neighbour(s)

    IF (nbr_points_per_lat(base_3d(2)) /= &
         nbr_points_per_lat(MAX(base_3d(2)-1,1))) THEN

       gauss_stack(stack_entries+1) = stencil_lookup(1)
       gauss_stack(stack_entries+2) = stencil_lookup(2)
       gauss_stack(stack_entries+3) = stencil_lookup(3)
       stack_entries = stack_entries + 3
    ELSE
       gauss_stack(stack_entries+1) = stencil_lookup(2)
       stack_entries = stack_entries + 1
    ENDIF

  END SUBROUTINE add_unstruct_neigh_to_stack

  !-------------------------------------------------------------------------------------

  SUBROUTINE add_bucket_neigh_to_stack (base_i, base_j, stack_entries)

    IMPLICIT NONE

    INTEGER, INTENT(in)             :: base_i, base_j
    INTEGER, INTENT(inout)          :: stack_entries

    INTEGER :: neighbors_i(4)
    INTEGER :: neighbors_j(4)

    ! adjust size of stack if necessary

    IF (SIZE(stack, 2) < stack_entries + 4) THEN
       stack => psmile_realloc(stack, (/2,SIZE(stack) + stacksize_inc/))
    ENDIF

    ! compute the indices of the four neighbours

    neighbors_i(:) = base_i + (/-1, 0,1,0/)
    neighbors_j(:) = base_j + (/ 0,-1,0,1/)

    ! apply cyclic boundary conditions if required

    IF ( CYCLIC(1) ) neighbors_i(:) = MOD(neighbors_i(:)+length(1)-grid_shape(1,1), &
         length(1))+grid_shape(1,1)
    IF ( CYCLIC(2) ) neighbors_j(:) = MOD(neighbors_j(:)+length(2)-grid_shape(1,2), &
         length(2))+grid_shape(1,2)

    stack(1,stack_entries+1:stack_entries+4) = neighbors_i(:)
    stack(2,stack_entries+1:stack_entries+4) = neighbors_j(:)

    stack_entries = stack_entries + 4

  END SUBROUTINE add_bucket_neigh_to_stack

  !-------------------------------------------------------------------------------------

  SUBROUTINE add_boundary_to_stack ( northern, stack_entries )

    USE psmile_grid_reduced_gauss

    IMPLICIT NONE

    LOGICAL, INTENT(in)    :: northern
    INTEGER, INTENT(inout) :: stack_entries

    INTEGER :: i

    ! adjust size of stack if necessary
    IF (SIZE(stack,2) < stack_entries + length(1)) THEN
       stack => psmile_realloc(stack, (/2,SIZE(stack) + &
            MAX(stacksize_inc, length(1))/))
    ENDIF

    stack(1,stack_entries+1:stack_entries+length(1)) = &
         (/(i, i=grid_shape(1,1), grid_shape(2,1))/)

    IF (northern) THEN
       stack(2,stack_entries+1:stack_entries+length(1)) = grid_shape(2,2)
    ELSE
       stack(2,stack_entries+1:stack_entries+length(1)) = grid_shape(1,2)
    ENDIF

    stack_entries = stack_entries + length(1)

  END SUBROUTINE add_boundary_to_stack

  !-------------------------------------------------------------------------------------
#ifdef META_POST

  SUBROUTINE mp_fill ( overlaps, s1, s2, s3, s4, s5, s6 )

    USE PSMILe, ONLY : point_dble

    LOGICAL, INTENT(in)                    :: overlaps
    TYPE(point_dble), INTENT(in)           :: s1, s2, s3, s4
    TYPE(point_dble), OPTIONAL, INTENT(in) :: s5, s6

    TYPE(point_dble)  :: p1, p2, p3, p4, p5, p6
    CHARACTER(len=32) :: line_ending

    IF (overlaps) THEN
       line_ending = '--cycle withcolor .6*white;'
    ELSE
       line_ending = '--cycle withcolor .9*white;'
    ENDIF

    p1 = s1
    p2 = s2
    p3 = s3
    p4 = s4

    p1%x = s1%x + meta_shift_x
    p2%x = s2%x + meta_shift_x
    p3%x = s3%x + meta_shift_x
    p4%x = s4%x + meta_shift_x

    p1%y = s1%y + meta_shift_y
    p2%y = s2%y + meta_shift_y
    p3%y = s3%y + meta_shift_y
    p4%y = s4%y + meta_shift_y

    IF ( PRESENT(s5) .AND. .NOT. PRESENT(s6) ) THEN

       p5   = s5
       p5%x = s5%x + meta_shift_x
       p5%y = s5%y + meta_shift_y

       WRITE(99,'(a6,4(f9.3,a2,f9.3,a5),a27)') 'fill (' &
            ,p1%x,'u,',p1%y,'u)--(' &
            ,p2%x,'u,',p2%y,'u)--(' &
            ,p3%x,'u,',p3%y,'u)--(' &
            ,p4%x,'u,',p4%y,'u)--(' &
            ,p5%x,'u,',p5%y,'u)',TRIM(line_ending)
    ENDIF

    IF ( PRESENT(s5) .AND.  PRESENT(s6) ) THEN

       p5 = s5
       p6 = s6

       p5%x = s5%x + meta_shift_x
       p6%x = s6%x + meta_shift_x

       p5%y = s5%y + meta_shift_y
       p6%y = s6%y + meta_shift_y

       WRITE(99,'(a6,4(f9.3,a2,f9.3,a5),a27)') 'fill (' &
            ,p1%x,'u,',p1%y,'u)--(' &
            ,p2%x,'u,',p2%y,'u)--(' &
            ,p3%x,'u,',p3%y,'u)--(' &
            ,p4%x,'u,',p4%y,'u)--(' &
            ,p5%x,'u,',p5%y,'u)--(' &
            ,p6%x,'u,',p6%y,'u)',TRIM(line_ending)
    ENDIF

    IF ( .NOT. PRESENT(s5) .AND. .NOT. PRESENT(s6) ) THEN

       WRITE(99,'(a6,4(f9.3,a2,f9.3,a5),a27)') 'fill (' &
            ,p1%x,'u,',p1%y,'u)--(' &
            ,p2%x,'u,',p2%y,'u)--(' &
            ,p3%x,'u,',p3%y,'u)--(' &
            ,p4%x,'u,',p4%y,'u)',TRIM(line_ending)
    ENDIF

  END SUBROUTINE mp_fill

  !-------------------------------------------------------------------------------------

  SUBROUTINE mp_draw ( s1, s2, is_target )

    USE PSMILe, ONLY : point_dble

    TYPE(point_dble), INTENT(in) :: s1, s2
    LOGICAL, INTENT(in)          :: is_target

    TYPE(point_dble)  :: p1, p2
    CHARACTER(len=32) :: line_ending

    IF (is_target) THEN
       line_ending = '--cycle withcolor black;'
    ELSE
       line_ending = '--cycle withcolor red;'
    ENDIF

    p1 = s1
    p2 = s2
    p1%x = s1%x + meta_shift_x
    p2%x = s2%x + meta_shift_x

    p1%y = s1%y + meta_shift_y
    p2%y = s2%y + meta_shift_y

    WRITE(99,'(a6,2(f9.3,a2,f9.3,a5),a25)') &
         'draw (',p1%x,'u,',p1%y,'u)--(' &
         ,p2%x,'u,',p2%y,'u)',TRIM(line_ending)

  END SUBROUTINE mp_draw
#endif

END SUBROUTINE find_overlapping
