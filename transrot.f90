SUBROUTINE transrot ( flong, flati, rmlon, rmlat )

  use coupham_structs, only : wp
  !
  ! !INPUT PARAMETERS:
  !
  REAL(wp), INTENT (In)  :: flong, flati
  !
  !     Input: fLong: Geographical longitude
  !            fLati: Geographical latitude
  !            ...all in degrees ...
  !
  ! !OUTPUT PARAMETERS:
  !
  REAL(wp), INTENT (Out) :: rmlat, rmlon
  !
  !     Output:rmlon: transformed longitude
  !            rmlat: transformed latitude
  !            ...all in degrees ...
  !
  ! !LOCAL VARIABLES
  !
  REAL(wp) :: pif, pi

  REAL(wp) :: fl
  REAL(wp) :: sinphi, phi
  REAL(wp) :: coslam, cosphi
  !
  ! !DESCRIPTION:
  !
  ! Routine kindly provided by C. Koeberle, R. Gerdes AWI Bremerhaven
  ! originally used to rotate part of the Atlantic model grid.
  !
  ! The grid is rotated by 90 degree. The points are translated 
  ! by 90 deg towards the Equator. North and South pole are
  ! located on the Equator on the transformed grid.
  !
  !------------------------------------------------------------
  !
  ! !REVISION HISTORY:
  !
  !   Date      Programmer   Description
  ! ----------  ----------   -----------
  ! 08.10.09    R. Redler    created
  !
  !----------------------------------------------------------------------

  pi  = 4.*ATAN(1.)
  pif = pi/180.
  !
  !  Make sure that longitude is 0..360 deg.
  !
  fl = MOD(flong+360.0d0,360.0d0)
  !
  !   Latitude
  !
  sinphi = COS(flati*pif) * SIN(fl*pif)
  phi    = ASIN(sinphi)
  cosphi = COS(phi)
  rmlat  = phi/pif
  !
  !   Longitude
  !
  IF ( cosphi /= 0.0 ) THEN
     coslam = SIN( fLati*pif )/cosphi
     IF ( ABS(coslam) > 1.0 .AND. ABS(coslam)-1.0 <= 1.e-14 ) &
          coslam = SIGN(1.0d0,coslam)
     rmlon = ACOS( coslam )/pif
  ELSE
     rmlon = 0.0
     IF ( phi < 0.0 ) rmlon=180.0
  ENDIF
  !
  !     preserve sign when crossing the greenwich meridian
  !
  IF ( fl > 90.0 .AND. fl < 270.0 ) rmlon = -rmlon
  !
END SUBROUTINE transrot

