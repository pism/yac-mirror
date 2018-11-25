!!
!! @file test_init_final.F90
!!
!! @copyright Copyright  (C)  2013 DKRZ, MPI-M
!!
!! @version 1.0
!!
!! @author Moritz Hanke <hanke@dkrz.de>
!!
!
!  Keywords:
!
!  Maintainer: Moritz Hanke <hanke@dkrz.de>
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
#include "yac_config.h"

program test_init_finalize

  use utest
  use mo_yac_finterface, only : yac_finit, &
                                yac_ffinalize, YAC_MAX_CHARLEN
  implicit none
#ifdef VERBOSE
#ifdef YAC_MPI_ENABLED
  include 'mpif.h'
#endif
#endif

  character(len=YAC_MAX_CHARLEN) :: comp_name
  character(len=YAC_MAX_CHARLEN) :: xml_name
  character(len=YAC_MAX_CHARLEN) :: schema_name

  integer  :: comp_id
#ifdef VERBOSE
  integer  :: npes, mype
#endif
#ifdef VERBOSE
#ifdef YAC_MPI_ENABLED
  integer  :: ierror
  integer  :: local_communicator
#endif
#endif

  call start_test("yac_init and yac_finalize")

  xml_name    = 'coupling.xml'
  schema_name = 'coupling.xsd'
  call yac_finit ( xml_name , schema_name )

  comp_name = 'ICON-ocean'
  call yac_fdef_comp ( comp_name, comp_id )

#ifdef VERBOSE
#ifdef YAC_MPI_ENABLED
  call yac_fget_localcomm ( local_communicator, comp_id )

  call MPI_COMM_SIZE ( local_communicator, npes, ierror )
  call MPI_COMM_RANK ( local_communicator, mype, ierror )
#else
  mype = 0
  npes = 1
#endif
  print *, mype, ':', ' we are running on ', npes, ' processors.'
#endif

  call yac_ffinalize ( )

  call stop_test

  call exit_tests

end program test_init_finalize

