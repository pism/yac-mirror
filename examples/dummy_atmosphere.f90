!
! Keywords:
! Maintainer: Moritz Hanke <hanke@dkrz.de>
!             Rene Redler <rene.redler@mpimet.mpg.de>
! URL: https://doc.redmine.dkrz.de/YAC/html/index.html
!
! This file is part of YAC.
!
! Redistribution and use in source and binary forms, with or without
! modification, are  permitted provided that the following conditions are
! met:
!
! Redistributions of source code must retain the above copyright notice,
! this list of conditions and the following disclaimer.
!
! Redistributions in binary form must reproduce the above copyright
! notice, this list of conditions and the following disclaimer in the
! documentation and/or other materials provided with the distribution.
!
! Neither the name of the DKRZ GmbH nor the names of its contributors
! may be used to endorse or promote products derived from this software
! without specific prior written permission.
!
! THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
! IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
! TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
! PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
! OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
! EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
! PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
! PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
! LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
! NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
! SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
!
#include "yac_config.h"

PROGRAM dummy_atmosphere

#ifdef YAC_MPI_ENABLED
  USE mpi
#endif

  USE mo_yac_finterface, ONLY: yac_finit, yac_fdef_comp, yac_fget_localcomm, &
       &                       yac_fdef_subdomain, yac_fconnect_subdomains,  &
       &                       yac_fdef_elements, yac_fdef_points,           &
       &                       yac_fdef_mask, yac_fdef_field, yac_fsearch,   &
       &                       yac_ffinalize, yac_fput, yac_fget,            &
       &                       yac_fget_nbr_fields, yac_fget_field_ids,      &
       &                       yac_fget_model_timestep,                      &
       &                       yac_fget_coupling_timestep,                   &
       &                       yac_fget_role_of_field,                       &
       &                       yac_fget_field_name_from_id,                  &
       &                       yac_fget_field_id_from_name,                  &
       &                       yac_abort_message, YAC_LOCATION_CELL,         &
       &                       yac_fget_version


  IMPLICIT NONE

  INTEGER, PARAMETER :: pd =  12
  INTEGER, PARAMETER :: rd = 307

  INTEGER, PARAMETER :: dp = SELECTED_REAL_KIND(pd,rd) !< double precision
  INTEGER, PARAMETER :: wp = dp                        !< selected working precision

  INTEGER, PARAMETER :: no_of_fields = 14
  INTEGER, PARAMETER :: max_char_length = 132

  INTEGER, PARAMETER :: nbr_subdomain_ids = 1

  INTEGER, PARAMETER :: nbr_cells = 2
  INTEGER, PARAMETER :: nbr_vertices = 4

  CHARACTER(LEN=max_char_length) :: dummy_name
  CHARACTER(LEN=max_char_length) :: field_name(no_of_fields)
  CHARACTER(LEN=max_char_length) :: xml_filename
  CHARACTER(LEN=max_char_length) :: xsd_filename
  CHARACTER(LEN=max_char_length) :: grid_name
  CHARACTER(LEN=max_char_length) :: comp_name
  CHARACTER(LEN=max_char_length) :: timestep_string

  INTEGER :: id, role
  INTEGER :: i, info, ierror
  INTEGER :: comp_id
  INTEGER :: comp_ids(1)
  INTEGER :: cell_point_ids(1)
  INTEGER :: cell_mask_ids(1)
  INTEGER :: domain_id
  INTEGER :: subdomain_id
  INTEGER :: subdomain_ids(nbr_subdomain_ids)

  INTEGER :: nbr_fields
  INTEGER :: glb_index(nbr_cells)
  INTEGER :: owner_local(nbr_cells)
  INTEGER :: nbr_vertices_per_cell

  REAL(wp), ALLOCATABLE :: buffer(:,:)
  REAL(wp), ALLOCATABLE :: buffer_lon(:)
  REAL(wp), ALLOCATABLE :: buffer_lat(:)
  INTEGER, ALLOCATABLE  :: cell_to_vertex(:,:)

  INTEGER, ALLOCATABLE  :: cell_mask(:)
  INTEGER, ALLOCATABLE  :: field_id(:)

  INTEGER :: local_comm, npes, rank

#ifdef YAC_MPI_ENABLED
  CALL mpi_init (ierror)
#endif

  ! Initialise the coupler
  xml_filename = "dummy_coupling.xml"
  xsd_filename = "coupling.xsd"
  CALL yac_finit ( xml_filename, xsd_filename )

  ! Inform the coupler about what we are
  comp_name = "dummy_atmosphere"
  CALL yac_fdef_comp ( comp_name, comp_id )
  comp_ids(1) = comp_id

  print *, "YAC Version: ", TRIM(yac_fget_version())

  CALL yac_fget_localcomm ( local_comm, comp_id )
  print *, 'Local Comm', local_comm

#ifdef YAC_MPI_ENABLED
  CALL mpi_comm_rank ( local_comm, rank, ierror )
  CALL mpi_comm_size ( local_comm, npes, ierror )
#else
  npes = 1
  rank = 1
#endif

  WRITE ( 6 , * ) TRIM(comp_name), " rank ", rank, ": local size is ", npes

  ! Announce one subdomain (patch) to the coupler
  grid_name = "dummy_atmosphere_grid"
  CALL yac_fdef_subdomain ( comp_id, grid_name, subdomain_id )

  subdomain_ids(1) = subdomain_id

  ALLOCATE(buffer_lon(nbr_vertices))
  ALLOCATE(buffer_lat(nbr_vertices))
  ALLOCATE(cell_to_vertex(3,nbr_cells))

  nbr_vertices_per_cell = 3

  ! Define vertices

  !      1 
  !     / \
  !    / o \
  !   /     \
  !  2-------3   Eq.
  !   \     /
  !    \ o /
  !     \ /
  !      4

  buffer_lon(1) =  0.0; buffer_lat(1) =  1.0
  buffer_lon(2) = -1.0; buffer_lat(2) =  0.0
  buffer_lon(3) =  1.0; buffer_lat(3) =  0.0
  buffer_lon(4) =  0.0; buffer_lat(4) = -1.0

  ! Connectivity
  cell_to_vertex(1,1) = 1; cell_to_vertex(2,1) = 2; cell_to_vertex(3,1) = 3 ! cell 1
  cell_to_vertex(1,2) = 2; cell_to_vertex(2,2) = 4; cell_to_vertex(3,2) = 3 ! cell 2

  ! Description of elements, here as unstructured grid
  CALL yac_fdef_elements (         &
       & subdomain_id,             &
       & nbr_vertices,             &
       & nbr_cells,                &
       & nbr_vertices_per_cell,    &
       & buffer_lon,               &
       & buffer_lat,               &
       & cell_to_vertex )

  ! Center points in cells (needed e.g. for patch recovery and nearest neighbour)

  buffer_lon(1) = 0.0; buffer_lat(1) =  0.5
  buffer_lon(2) = 0.0; buffer_lat(2) = -0.5

  CALL yac_fdef_points (           &
       & subdomain_id,             &
       & nbr_cells,                &
       & YAC_LOCATION_CELL,        &
       & buffer_lon,               &
       & buffer_lat,               &
       & cell_point_ids(1) )

  DEALLOCATE (buffer_lon, buffer_lat, cell_to_vertex)

  ! Decomposition information

  DO i = 1, nbr_cells
     glb_index(i) = i
     owner_local(i) = -1
  ENDDO

  CALL yac_fdef_index_location (   &
       & subdomain_id,             &
       & nbr_cells,                &
       & YAC_LOCATION_CELL,        &
       & glb_index,                &
       & owner_local )

  ! Connect subdomains
  CALL yac_fconnect_subdomains (   &
       & comp_id,                  &
       & nbr_subdomain_ids,        &
       & subdomain_ids,            &
       & domain_id )

  ! Mask generation
  ALLOCATE(cell_mask(nbr_cells))
  DO i = 1, nbr_cells
     cell_mask(i) = 1
  ENDDO

  CALL yac_fdef_mask (      &
       & nbr_cells,         &
       & cell_mask,         &
       & cell_point_ids(1), &
       & cell_mask_ids(1) )

  DEALLOCATE (cell_mask)

  field_name(1) =  "surface_downward_eastward_stress"  ! bundled field containing two components
  field_name(2) =  "surface_downward_northward_stress" ! bundled field containing two components
  field_name(3) =  "surface_fresh_water_flux"          ! bundled field containing three components
  field_name(4) =  "surface_temperature"
  field_name(5) =  "total_heat_flux"                   ! bundled field containing four components
  field_name(6) =  "atmosphere_sea_ice_bundle"         ! bundled field containing four components
  field_name(7) =  "sea_surface_temperature"
  field_name(8) =  "eastward_sea_water_velocity"
  field_name(9) =  "northward_sea_water_velocity"
  field_name(10) = "ocean_sea_ice_bundle"              ! bundled field containing four components
  field_name(11) = "atmos_out1"                        ! output field
  field_name(12) = "atmos_out2"                        ! output field
  field_name(13) = "atmos_out3"                        ! output field
  field_name(14) = "atmos_out4"                        ! output field

  ALLOCATE(field_id(no_of_fields))

  ! fields for coupling

  DO i = 1, no_of_fields-4
     CALL yac_fdef_field (  &
          & field_name(i),  &
          & comp_id,        &
          & domain_id,      &
          & cell_point_ids, &
          & cell_mask_ids,  &
          & 1,              &
          & field_id(i) )
  ENDDO

  ! fields for output server

  DO i = no_of_fields-3, no_of_fields
     CALL yac_fdef_field (  &
          & field_name(i),  &
          & comp_id,        &
          & domain_id,      &
          & cell_point_ids, &
          & cell_mask_ids,  &
          & 1,              &
          & field_id(i) )
  ENDDO

  CALL yac_fsearch ( 1, comp_ids, no_of_fields, field_id, ierror )

  DEALLOCATE(field_id)

  ! Data exchange

  ALLOCATE(buffer(nbr_cells,5))
  buffer(:,:) = 0.0_wp

  !   field_id(1) represents "TAUX"   wind stress component
  !   field_id(2) represents "TAUY"   wind stress component
  !   field_id(3) represents "SFWFLX" surface fresh water flux
  !   field_id(4) represents "SFTEMP" surface temperature
  !   field_id(5) represents "THFLX"  total heat flux
  !   field_id(6) represents "ICEATM" ice temperatures and melt potential
  !
  !   field_id(7) represents "SST"    sea surface temperature
  !   field_id(8) represents "OCEANU" u component of ocean surface current
  !   field_id(9) represents "OCEANV" v component of ocean surface current
  !   field_id(10)represents "ICEOCE" ice thickness, concentration and temperatures
  !
  !   field_id(11) - field_id(14) represent output fields
  !
  !   Get some info back from the xml files
  !
  CALL yac_fget_nbr_fields ( nbr_fields )
  ALLOCATE(field_id(nbr_fields))
  CALL yac_fget_field_ids ( nbr_fields, field_id )

  DO i = 1, nbr_fields
    CALL yac_fget_model_timestep ( field_id(i), &
                                   timestep_string )
    WRITE ( 6 , * ) "Field ID ", field_id(i), TRIM(timestep_string)
  ENDDO

  DO i = 1, nbr_fields
    CALL yac_fget_coupling_timestep ( field_name(i), timestep_string )
    WRITE ( 6 , * ) "Field Name ", TRIM(field_name(i)), " ", TRIM(timestep_string)
  ENDDO

  DO i = 1, nbr_fields
    CALL yac_fget_field_id_from_name ( field_name(i), id )
    IF ( id .NE. field_id(i) ) &
      CALL yac_abort_message ( "field IDs do not match", "dummy_atmosphere.f90" , 247 )
  ENDDO

  DO i = 1, nbr_fields
    CALL yac_fget_role_of_field ( field_id(i), role )
    CALL yac_fget_field_name_from_id ( field_id(i), dummy_name )
    WRITE ( 6 , * ) "Requested role for ", TRIM(dummy_name) , " is ", role
  ENDDO

  DO i = 1, nbr_fields
    CALL yac_fget_role_of_field ( field_name(i), role )
    CALL yac_fget_field_id_from_name ( field_name(i), id )
    WRITE ( 6 , * ) "Requested role for ID ", id , " is ", role
  ENDDO

  !
  ! Send fields from atmosphere to ocean
  ! ------------------------------------

  ! meridional wind stress
  buffer(:,1) = 10.1_wp
  buffer(:,2) = 10.2_wp

  CALL yac_fput ( field_id(1), nbr_cells, 2, 1, 1, buffer(1:nbr_cells,1:2), info, ierror )
  IF ( info > 0 ) &
       WRITE ( 6 , * ) "atmosphere CPL TAUX 1", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))
  IF ( info > 0 ) WRITE ( 6 , * ) "atmosphere CPL TAUX 2", minval(buffer(1:nbr_cells,2:2)), maxval(buffer(1:nbr_cells,2:2))

  ! zonal  wind stress
  buffer(:,1) = 20.1_wp
  buffer(:,2) = 20.2_wp

  CALL yac_fput ( field_id(2), nbr_cells, 2, 1, 1, buffer(1:nbr_cells,1:2), info, ierror )
  IF ( info > 0 ) &
       WRITE ( 6 , * ) "atmosphere CPL TAUY 1", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))
  IF ( info > 0 ) &
       WRITE ( 6 , * ) "atmosphere CPL TAUY 2", minval(buffer(1:nbr_cells,2:2)), maxval(buffer(1:nbr_cells,2:2))

  ! surface fresh water flux
  buffer(:,1) = 30.1_wp
  buffer(:,2) = 30.2_wp
  buffer(:,3) = 30.3_wp

  CALL yac_fput ( field_id(3), nbr_cells, 3, 1, 1, buffer(1:nbr_cells,1:3), info, ierror )

  ! surface temperature
  buffer(:,1) = 40.1_wp
  CALL yac_fput ( field_id(4), nbr_cells, 1, 1, 1, buffer(1:nbr_cells,1:1), info, ierror )

  ! total heat flux
  buffer(:,1) = 50.1_wp
  buffer(:,2) = 50.2_wp
  buffer(:,3) = 50.3_wp
  buffer(:,4) = 50.4_wp

  CALL yac_fput ( field_id(5), nbr_cells, 4, 1, 1, buffer(1:nbr_cells,1:4), info, ierror )

  ! ice temperatures and melt potential
  buffer(:,1) = 60.1_wp
  buffer(:,2) = 60.2_wp
  buffer(:,3) = 60.3_wp
  buffer(:,4) = 60.4_wp

  CALL yac_fput ( field_id(6), nbr_cells, 4, 1, 1, buffer(1:nbr_cells,1:4), info, ierror )

  !
  ! Receive fields from ocean
  ! -------------------------

  ! SST
  CALL yac_fget ( field_id(7), nbr_cells, 1, 1, 1, buffer(1:nbr_cells,1:1), info, ierror )
  IF ( info > 0 ) &
     WRITE ( 6 , * ) "atmosphere CPL SST", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))

  ! zonal velocity
  CALL yac_fget ( field_id(8), nbr_cells, 1, 1, 1, buffer(1:nbr_cells,1:1), info, ierror )
  IF ( info > 0 ) &
     WRITE ( 6 , * ) "atmosphere CPL OCEANU", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))

  ! meridional velocity
  CALL yac_fget ( field_id(9), nbr_cells, 1, 1, 1, buffer(1:nbr_cells,1:1), info, ierror )
  IF ( info > 0 ) &
     WRITE ( 6 , * ) "atmosphere CPL OCEANV", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))

  ! Ice thickness, concentration, T1 and T2

  CALL yac_fget ( field_id(10), nbr_cells, 5, 1, 1, buffer(1:nbr_cells,1:5), info, ierror )
  IF ( info > 0 ) THEN
     WRITE ( 6 , * ) "atmosphere CPL ice 1", minval(buffer(1:nbr_cells,1:1)), maxval(buffer(1:nbr_cells,1:1))
     WRITE ( 6 , * ) "atmosphere CPL ice 2", minval(buffer(1:nbr_cells,2:2)), maxval(buffer(1:nbr_cells,2:2))
     WRITE ( 6 , * ) "atmosphere CPL ice 3", minval(buffer(1:nbr_cells,3:3)), maxval(buffer(1:nbr_cells,3:3))
     WRITE ( 6 , * ) "atmosphere CPL ice 4", minval(buffer(1:nbr_cells,4:4)), maxval(buffer(1:nbr_cells,4:4))
     WRITE ( 6 , * ) "atmosphere CPL ice 5", minval(buffer(1:nbr_cells,5:5)), maxval(buffer(1:nbr_cells,5:5))
  ENDIF

  DEALLOCATE(buffer)
  DEALLOCATE(field_id)

  CALL yac_ffinalize

#ifdef YAC_MPI_ENABLED
  CALL mpi_finalize (ierror)
#endif

END PROGRAM dummy_atmosphere
