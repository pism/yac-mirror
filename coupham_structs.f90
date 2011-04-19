Module coupham_structs

  Integer, Parameter  :: sp = Selected_real_kind(6,37)
  Integer, Parameter  :: dp = Selected_real_kind(12,307)
  Integer, Parameter  :: qp = Selected_real_kind(24,307)
  Integer, Parameter  :: wp = dp

  Integer, Parameter  :: i4 = Selected_int_kind(9)
  Integer, Parameter  :: i8 = Selected_int_kind(14)

  Real(wp), Parameter :: zero    = 0.0d0
  Real(wp), Parameter :: one     = 1.0d0
  Real(wp), Parameter :: common_grid_range(2,3) = &
      Reshape( (/-180, 180, -90, 90, 0, 0/), (/2, 3/) )

  Real(wp), Parameter :: shlon(3) = (/0.0, -360.0, 360.0/)

  Type memo
     Integer :: i
     Integer :: j
     Integer :: dir
     Logical :: overlap
  End Type memo

  Type point
     Real(wp) :: x
     Real(wp) :: y
  End Type point

  Type line
     Type(point) :: p1
     Type(point) :: p2
  End Type line

End Module coupham_structs
