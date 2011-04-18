
subroutine transrot_back ( flong, flati, rmlon, rmlat )

  use coupham_structs, only : wp

  implicit none
  !
  ! !INPUT PARAMETERS:
  !
  real(wp), intent (In) :: rmlat, rmlon
  !
  !     Output:rmlon: transformed longitude
  !            rmlat: transformed latitude
  !            ...all in degrees ...
  !
  ! !OUTPUT PARAMETERS:
  !
  real(wp), intent (Out)  :: flong, flati
  !
  !     Input: fLong: Geographical longitude
  !            fLati: Geographical latitude
  !            ...all in degrees ...
  !
  ! !LOCAL VARIABLES
  !
  real(wp) :: pif, pi

  real(wp) :: fl
  real(wp) :: sinphi, phi
  real(wp) :: coslam, cosphi
  !
  ! !DESCRIPTION:
  !
  ! Routine kindly provided by C. Koeberle, R. Gerdes AWI Bremerhaven
  ! originally used to rotate part of the Atlantic model grid.
  !
  ! Is the reverse operation to transrot
  !
  !------------------------------------------------------------
  !
  ! !REVISION HISTORY:
  !
  !   Date      Programmer   Description
  ! ----------  ----------   -----------
  ! 08.10.09    R. Redler    created
  ! 16.09.09    M. Hanke     changed to transrot_back
  !----------------------------------------------------------------------
  !
  !   Latitude
  !
  pi  = 4.0d0*atan(1.0d0)
  pif = pi/180.0d0

  sinphi=cos( rmlat*pif ) * cos( rmlon*pif )
  phi   =asin( sinphi )
  cosphi=cos ( phi )
  fLati =max(-90.0d0,min(90.0d0,phi/pif))
  !
  !   Longitude
  !
  if ( cosphi /= 0.0d0 ) then

     coslam=cos( rmlat*pif )*sin ( rmlon*pif )/cosphi
     if(abs(coslam) > 1.0d0.and.(1.0d0-abs(coslam)) > 1.e-10) &
          write(*,*) '*** WARNING ==> coslam out of [-1,1]:',coslam
     coslam=min(1.0d0,max(-1.0d0,coslam))
     fLong =sign(acos( coslam )/pif,rmlat)

  else
     fLong =90.0d0
     if (phi < 0.0d0) fLong=270.0d0
  endif

  fLong =mod(fLong+360.0d0,360.0d0)

end subroutine transrot_back

