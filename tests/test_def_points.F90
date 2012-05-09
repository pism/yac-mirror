#include "test_macros.inc"

program test_def_points

  use utest
  use finterface_description, only : yac_fdef_comp,      &
                                     yac_fdef_subdomain, &
                                     yac_fdef_elements,  &
                                     yac_fdef_points, YAC_MAX_CHARLEN

  implicit none

  integer :: comp_id
  integer :: subdomain_id
  integer :: point_id
  integer :: location

  integer, parameter :: nbr_points = 5

  integer, parameter :: nbr_vertices = 5
  integer, parameter :: nbr_cells    = 20
  integer            :: nbr_vertices_per_cell(nbr_cells)
  integer            :: cell_to_vertex(nbr_cells,nbr_vertices)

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

  integer  :: i, j
  logical  :: result

#ifdef USE_MPI
  call yac_finit ( )
#endif

  comp_name = "dummy comp"
  ! set up dummy component
  call yac_fdef_comp ( comp_name, comp_id )

  grid_name = "dummy grid"
  ! set up dummy subdomain
  call yac_fdef_subdomain ( comp_id,    &
                            grid_name,  &
                            subdomain_id )

  ! add dummy element data
  nbr_vertices_per_cell(:) = 4

  ! MoHa: this is no valid subdomain data, therefore it is not guaranteed that
  !       everything works fine...
  do i = 1, nbr_vertices
      x_vertices(i) = 170.0
      y_vertices(i) = -80.0
      do j = 1, nbr_cells
         cell_to_vertex(j,i) = 1
     enddo
  enddo

  call yac_fdef_elements ( subdomain_id,          &
                           nbr_vertices,          &
                           nbr_cells,             &
                           nbr_vertices_per_cell, &
                           x_vertices,            &
                           y_vertices,            &
                           cell_to_vertex )

  call start_test("def_points")

     location = 0 ! one point per cell (see definition of enum location in points.h)

     do i = 1, nbr_points
         x_points(i) = 170.0 + float(i)
         y_points(i) =  10.0 + float(i)
     enddo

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

#ifdef USE_MPI
  call yac_ffinalize ( )
#endif

end program test_def_points
