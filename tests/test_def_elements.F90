!#define VERBOSE

!!
!! @file test_def_elements.F90
!!
!! @copyright Copyright  (C)  2013 DKRZ, MPI-M
!!
!! @version 1.0
!!
!! @author Moritz Hanke <hanke@dkrz.de>
!!         Rene Redler  <rene.redler@mpimet.mpg.de>
!!
!
!  Keywords:
! 
!  Maintainer: Moritz Hanke <hanke@dkrz.de>
!              Rene Redler  <rene.redler@mpimet.mpg.de>
! 
!  URL: https://redmine.dkrz.de/doc/YAC/html/index.html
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

program test_def_elements

  use utest
  use finterface_description, only : yac_fdef_comp, yac_fdef_subdomain, &
                                     yac_fdef_elements, YAC_MAX_CHARLEN

  implicit none

  integer, parameter :: nbr_subdomains = 3
  integer, parameter :: nbr_vertices   = 5
  integer, parameter :: nbr_cells      = 20

  integer :: domain_id
  integer :: subdomain_id(nbr_subdomains)
  integer :: comp_id

  character(len=YAC_MAX_CHARLEN)  :: comp_name
  character(len=YAC_MAX_CHARLEN)  :: grid_name
  character(len=YAC_MAX_CHARLEN) :: xml_name
  character(len=YAC_MAX_CHARLEN) :: schema_name

#ifdef __use_REAL
  real :: x_vertices(nbr_vertices)
  real :: y_vertices(nbr_vertices)
#else
  double precision :: x_vertices(nbr_vertices)
  double precision :: y_vertices(nbr_vertices)
#endif

  integer  :: cell_to_vertex(nbr_cells,nbr_vertices)
  integer  :: nbr_vertices_per_cell(nbr_cells)

  integer  :: i, j
  logical  :: result

  xml_name    = 'coupling.xml'
  schema_name = 'coupling.xsd'
  call yac_finit ( xml_name , schema_name )

  call start_test("yac_fdef_elements")

  comp_id      = -99
  subdomain_id = -99

  comp_name = 'ICON-ocean'

  !
  ! Get a comp_id
  !
  call yac_fdef_comp ( comp_name, comp_id )

  !
  ! Get the subdomain_ids
  !

  do i = 1, nbr_subdomains

     grid_name = 'name1'

     call yac_fdef_subdomain ( comp_id,    &
                               grid_name,  &
                               subdomain_id(i) )

     result = subdomain_id(1) /= -99

     call test ( result )

#ifdef VERBOSE
     print *, ' yac_fdef_elements works with subdomain_id ', subdomain_id(i)
#endif

  enddo

  ! same element for each subdomain in this test, but who cares

  nbr_vertices_per_cell(:) = 4

  do i = 1, nbr_vertices
      x_vertices(i) = 170.0
      y_vertices(i) = -80.0
  enddo

  do j = 1, nbr_vertices
     do i = 1, nbr_cells
         cell_to_vertex(i,j) = 1
     enddo
  enddo

  do i = 1, nbr_subdomains

     call yac_fdef_elements ( subdomain_id(i),       &
                              nbr_vertices,          &
                              nbr_cells,             &
                              nbr_vertices_per_cell, &
                              x_vertices,            &
                              y_vertices,            &
                              cell_to_vertex )
  enddo

  ! perform another reasonable test for def_elements

  ! Finally, connect the subdomains

  domain_id = 0

  call yac_fconnect_subdomains ( comp_id, nbr_subdomains, subdomain_id, domain_id )  
 
#ifdef VERBOSE
  print *, ' yac_fconnect_subdomains worked with domain_id ', domain_id
#endif

  result = ( domain_id /= -99 )

  call test ( result )

  call stop_test

  call exit_tests

  call yac_ffinalize ( )

end program test_def_elements
