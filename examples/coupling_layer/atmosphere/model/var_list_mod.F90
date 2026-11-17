! Copyright (c) 2026 The YAC Authors
!
! SPDX-License-Identifier: BSD-3-Clause

!> The atmosphere's list of its own variables
!!
!! __A stand-in for infrastructure a real model already has.__ Many
!! Earth-system models keep a registry of their variables, for example
!! ICON's `add_var` and `var_list`. The registry records each variable once,
!! under its name, with its metadata and a reference to its values.
!!
!! Written here only because the example has no such infrastructure of its
!! own. It belongs to __the model, not to the coupling layer__.
MODULE atm_var_list_mod

  IMPLICIT NONE

  PRIVATE

  !> Working precision of the model's variables
  INTEGER, PARAMETER, PUBLIC :: wp = SELECTED_REAL_KIND(12, 307)

  !> One variable of the model
  TYPE, PUBLIC :: atm_var_t
    !> How the model calls it
    CHARACTER(LEN=:), ALLOCATABLE :: name
    !> What it is, as `key: value` lines -- `units` and `standard_name` here
    CHARACTER(LEN=:), ALLOCATABLE :: metadata
    !> The model's array, not a copy of it, as (points, levels)
    !!
    !! Rank two for every variable, a surface field included, so that whatever
    !! walks the list handles one level and many without asking which it has.
    !! A model does not hold its surface fields that way, and does not have to:
    !! see `atm_var_list_add`.
    REAL(wp), POINTER :: values(:,:) => NULL()
  END TYPE atm_var_t

  !> Every variable the model is prepared to hand out
  TYPE, PUBLIC :: atm_var_list_t
    TYPE(atm_var_t), ALLOCATABLE :: vars(:)
  END TYPE atm_var_list_t

  !> Record one variable
  !!
  !! Two of them, because a model holds a surface field in a rank one array
  !! and a three-dimensional one in a rank two array, and neither should have
  !! to be reshaped to be recorded. Which one the caller gets is decided by
  !! the array it passes, and the list stores both the same way.
  INTERFACE atm_var_list_add
    MODULE PROCEDURE atm_var_list_add_surface
    MODULE PROCEDURE atm_var_list_add_levels
  END INTERFACE atm_var_list_add

  PUBLIC :: atm_var_list_add
  PUBLIC :: atm_var_list_size
  PUBLIC :: atm_var_list_get
  PUBLIC :: atm_var_list_cleanup

CONTAINS

  !> Record a surface variable
  !!
  !! `values` is the model's own array. The list keeps a pointer to it, so the
  !! array has to stay allocated for as long as the list is in use. The list
  !! stores it as a field of one level. This costs nothing: the routine remaps
  !! the pointer, not the data, and the model keeps holding a rank one array.
  SUBROUTINE atm_var_list_add_surface(list, name, metadata, values)

    TYPE(atm_var_list_t), INTENT(INOUT) :: list
    CHARACTER(LEN=*), INTENT(IN) :: name
    CHARACTER(LEN=*), INTENT(IN) :: metadata
    REAL(wp), TARGET, CONTIGUOUS, INTENT(IN) :: values(:)

    INTEGER :: i

    CALL append(list, name, metadata, i)
    list%vars(i)%values(1:SIZE(values), 1:1) => values

  END SUBROUTINE atm_var_list_add_surface

  !> Record a variable that has more than one level
  !!
  !! The same, for an array the model already holds as (points, levels).
  SUBROUTINE atm_var_list_add_levels(list, name, metadata, values)

    TYPE(atm_var_list_t), INTENT(INOUT) :: list
    CHARACTER(LEN=*), INTENT(IN) :: name
    CHARACTER(LEN=*), INTENT(IN) :: metadata
    REAL(wp), TARGET, INTENT(IN) :: values(:,:)

    INTEGER :: i

    CALL append(list, name, metadata, i)
    list%vars(i)%values => values

  END SUBROUTINE atm_var_list_add_levels

  !> Make room for one more entry and fill in everything but its data
  SUBROUTINE append(list, name, metadata, i)

    TYPE(atm_var_list_t), INTENT(INOUT) :: list
    CHARACTER(LEN=*), INTENT(IN) :: name
    CHARACTER(LEN=*), INTENT(IN) :: metadata
    INTEGER, INTENT(OUT) :: i

    TYPE(atm_var_t), ALLOCATABLE :: grown(:)
    INTEGER :: n

    IF (.NOT. ALLOCATED(list%vars)) ALLOCATE(list%vars(0))

    n = SIZE(list%vars)
    ALLOCATE(grown(n + 1))
    grown(1:n) = list%vars
    grown(n + 1)%name = name
    grown(n + 1)%metadata = metadata
    CALL MOVE_ALLOC(grown, list%vars)

    i = n + 1

  END SUBROUTINE append

  !> How many variables the list holds
  FUNCTION atm_var_list_size(list) RESULT(num_vars)

    TYPE(atm_var_list_t), INTENT(IN) :: list
    INTEGER :: num_vars

    IF (ALLOCATED(list%vars)) THEN
      num_vars = SIZE(list%vars)
    ELSE
      num_vars = 0
    END IF

  END FUNCTION atm_var_list_size

  !> The i-th variable
  FUNCTION atm_var_list_get(list, i) RESULT(var)

    TYPE(atm_var_list_t), INTENT(IN) :: list
    INTEGER, INTENT(IN) :: i
    TYPE(atm_var_t) :: var

    var = list%vars(i)

  END FUNCTION atm_var_list_get

  !> Forget the variables, without touching the arrays they point at
  SUBROUTINE atm_var_list_cleanup(list)

    TYPE(atm_var_list_t), INTENT(INOUT) :: list

    IF (ALLOCATED(list%vars)) DEALLOCATE(list%vars)

  END SUBROUTINE atm_var_list_cleanup

END MODULE atm_var_list_mod
