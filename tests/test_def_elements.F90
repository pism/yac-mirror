!#define VERBOSE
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

#ifdef USE_MPI
  call yac_finit ( )
#endif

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

#ifdef USE_MPI
  call yac_ffinalize ( )
#endif

end program test_def_elements
