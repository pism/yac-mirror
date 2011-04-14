!------------------------------------------------------------------------
! Copyright 2010, DKRZ, Hamburg, Germany.
! All rights reserved. Use is subject to OASIS4 license terms.
!------------------------------------------------------------------------
!
! !DESCRIPTION:
!
! Subroutine "transform_cell_cyclic" turns cells that cross
! cyclic coordinate ranges into valid cells that other routines
! can easily deal with.
! example:
! cyclic_grid_extent = 360
!  input cell: ([359,80],[  1,80],[  1,81],[359,81])
! output cell: ([359,80],[361,80],[361,81],[359,81])
!
! !REVISION HISTORY:
!
!   Date      Programmer   Description
! ----------  ----------   -----------
! 07.09.10    M. Hanke     created
!
!----------------------------------------------------------------------
!
SUBROUTINE transform_cell_cyclic ( cell, cyclic_grid_extent, ierror )
!
! !INPUT PARAMETERS:
!
   REAL(wp), INTENT(in) :: cyclic_grid_extent
!
! !INOUT PARAMETERS:
!
   REAL(wp), INTENT(inout) :: cell (4)
!
! !OUTPUT PARAMETERS:
!
!     Returns the error code of psmile_Transform_extent_back;
!             ierror = 0 : No error
!             ierror > 0 : Severe error (currently not used)
   INTEGER, INTENT (out) :: ierror
!
! !LOCAL VARIABLES
!
   LOGICAL :: trans_req                ! true if transformation of a cell corner is required

   REAL(wp) :: half_cyclic_grid_extent ! contains half of cyclic_grid_extent
   REAL(wp) :: edge_length             ! distance between two adjacent corners of the cell

   INTEGER :: i                        ! loop variable
   INTEGER :: index1, index2           ! indices for accessing a single edge

   ierror = 0

   trans_req = .FALSE.
   half_cyclic_grid_extent = cyclic_grid_extent / 2._wp

   index2 = 4

   DO i = 1, 8

      ! computes the indices for the current edge
      ! (some bit twiddeling is used to generate the following index sequence:
      !  1-2, 3-4, 3-2, 1-4, 1-2, 3-4, 1-2, 3-4

      index1 = IAND(IOR(i, 1), 3)
      index2 = IEOR(index2, 6)

      ! compute the distance between the corners of the current edge

      edge_length = cell(index1) - cell(index2)

      ! if corner i is too small

      DO WHILE (edge_length < - half_cyclic_grid_extent)

         ! shift up corner i by cyclic_grid_extent

         cell(index1) = cell(index1) + cyclic_grid_extent

         ! compute the new distance between the corners of the current edge

         edge_length = cell(index1) - cell(index2)

      ENDDO

      ! if corner i+1 is too small

      DO WHILE (edge_length > half_cyclic_grid_extent)

         ! shift up corner i+1 by cyclic_grid_extent

         cell(index2) = cell(index2) + cyclic_grid_extent

         ! compute the new distance between the corners of the current edge

         edge_length = cell(index1) - cell(index2)

      ENDDO

   ENDDO

END SUBROUTINE psmile_transform_cell_cyclic_dble
