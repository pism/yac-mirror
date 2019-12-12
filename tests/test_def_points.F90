!!
!! @file test_def_points.F90
!!
!! @copyright Copyright  (C)  2013 DKRZ, MPI-M
!!
!! @version 1.0
!!
!! @author Moritz Hanke <hanke@dkrz.de>
!!         Rene Redler  <rene.redler@mpimet.mpg.de>
!!
!  Keywords:
! 
!  Maintainer: Moritz Hanke <hanke@dkrz.de>
!              Rene Redler  <rene.redler@mpimet.mpg.de>
! 
!  URL: https://doc.redmine.dkrz.de/YAC/html/index.html
! 
!  This file is part of YAC.
! 
!  YAC is free software: you can redistribute it and/or modify
!  it under the terms of the GNU General Public License as published by
!  the Free Software Foundation, either version 3 of the License, or
!  (at your option) any later version.
! 
!  YAC is distributed in the hope that it will be useful,
!  but WITHOUT ANY WARRANTY; without even the implied warranty of
!  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
!  GNU General Public License for more details.
! 
!  You should have received a copy of the GNU General Public License
!  along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
!

#include "test_macros.inc"

program test_def_points

  use utest
  use mo_yac_finterface, only : yac_fdef_comp,      &
                                yac_fdef_subdomain, &
                                yac_fdef_elements,  &
                                yac_fdef_points,    &
                                YAC_LOCATION_CELL,  &
                                YAC_MAX_CHARLEN

  implicit none

  integer :: comp_id
  integer :: subdomain_id
  integer :: point_id
  integer :: location

  integer, parameter :: nbr_points = 2

  integer, parameter :: nbr_vertices = 6
  integer, parameter :: nbr_cells    = 2
  integer, parameter :: nbr_vertices_per_cell = 4
  integer            :: cell_to_vertex(nbr_vertices_per_cell,nbr_cells)

#ifdef __use_REAL
  real :: x_vertices(nbr_vertices)
  real :: y_vertices(nbr_vertices)
#else
  double precision :: x_vertices(nbr_vertices)
  double precision :: y_vertices(nbr_vertices)
#endif

#ifdef __use_REAL
  real :: x_points(nbr_points)
  real :: y_points(nbr_points)
#else
  double precision :: x_points(nbr_points)
  double precision :: y_points(nbr_points)
#endif

  character(len=YAC_MAX_CHARLEN) :: comp_name
  character(len=YAC_MAX_CHARLEN) :: grid_name
  character(len=YAC_MAX_CHARLEN) :: xml_name
  character(len=YAC_MAX_CHARLEN) :: schema_name

  logical  :: result

  xml_name    = 'coupling.xml'
  schema_name = 'coupling.xsd'
  call yac_finit ( xml_name , schema_name )

  comp_name = "ICON-ocean"
  ! set up dummy component
  call yac_fdef_comp ( comp_name, comp_id )

  grid_name = "name1"
  ! set up dummy subdomain
  call yac_fdef_subdomain ( comp_id,    &
                            grid_name,  &
                            subdomain_id )

  ! same element for each subdomain, but who cares

  !  1-------2
  !  |       |
  !  |   o   |
  !  |       |
  !  3-------4   Equator
  !  |       |
  !  |   o   |
  !  |       |
  !  5-------6

  x_vertices(1) = -0.5; y_vertices(1) =  1.0
  x_vertices(2) =  0.5; y_vertices(2) =  1.0
  x_vertices(3) = -0.5; y_vertices(3) =  0.0
  x_vertices(4) =  0.5; y_vertices(4) =  0.0
  x_vertices(5) = -0.5; y_vertices(5) = -1.0
  x_vertices(6) =  0.5; y_vertices(6) = -1.0

  cell_to_vertex(1,1) = 1
  cell_to_vertex(2,1) = 3
  cell_to_vertex(3,1) = 4
  cell_to_vertex(4,1) = 2
  cell_to_vertex(1,2) = 3
  cell_to_vertex(2,2) = 5
  cell_to_vertex(3,2) = 6
  cell_to_vertex(4,2) = 4

  call yac_fdef_elements ( subdomain_id,          &
                           nbr_vertices,          &
                           nbr_cells,             &
                           nbr_vertices_per_cell, &
                           x_vertices,            &
                           y_vertices,            &
                           cell_to_vertex )

  call start_test("def_points")

  location = YAC_LOCATION_CELL ! one point per cell

  x_points(1) =   0.0
  y_points(1) =   0.5
  x_points(2) =   0.0
  y_points(2) =  -0.5

  point_id = 99

  call yac_fdef_points ( subdomain_id, &
                         nbr_points,   &
                         location,     &
                         x_points,     &
                         y_points,     &
                         point_id )
     
  result = point_id /= 99

  call test ( result )

  call stop_test

#ifdef VERBOSE
  print *, ' def_points returned point_id ', point_id
#endif

  call exit_tests

  call yac_ffinalize ( )

end program test_def_points
