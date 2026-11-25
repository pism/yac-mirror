# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# This module contains the Python bindings of YAC. It is is compiled by Cython
# in "pure Python mode": it is valid Python syntax, so ordinary Python tooling
# can read it, but it is *not* importable as plain Python -- every declaration
# below resolves against the C declarations in the accompanying _yac.pxd.
#
# Guidance on how to structure the code through which a model component
# talks to YAC is installed alongside this package:
#
#   <prefix>/share/yac/AGENTS.md
#       index of the installed documentation; start here
#   <prefix>/share/yac/doc/coupling_interface_design.dox
#       how to build a coupling layer: a narrow interface to the model,
#       the coupled system defined in the coupling configuration file
#       rather than in code, no assumptions about the partner, tolerance
#       of an absent or optional partner, actions as control flow, lag
#       conventions, and restart-consistent time handling
#   <prefix>/share/yac/doc/reference.dox
#       which C, Fortran and Python routine corresponds to which
#
# `pkg-config --variable=yac_datadir yac-core` prints that directory. This
# file is installed there as interface/_yac.py, because the installed
# package is a compiled extension module and carries no source.
#
# The same guide is the page "Coupling Interface Design" of the full YAC
# documentation:
#
#   https://dkrz-sw.gitlab-pages.dkrz.de/yac/


import cython
import sys
import threading
import traceback
from enum import Enum
import numpy as _np
import numpy.typing as _npt
import logging
from types import coroutine, TracebackType
from dataclasses import dataclass, field

from cython.cimports.libc.stdlib import malloc, free
# The C declarations in the accompanying _yac.pxd, under an explicit namespace
# so that Python tooling sees where they come from.
from cython.cimports.yac import _yac as c

_logger = logging.getLogger("yac")
_logger.addHandler(logging.NullHandler())


@cython.cfunc
def _size_t_dtype() -> object:
    """
    The numpy dtype matching C `size_t`.
    """
    dtype = _np.dtype(_np.uintp)
    assert dtype.itemsize == cython.sizeof(cython.size_t), \
        "numpy uintp does not match C size_t"
    return dtype


@cython.cfunc
def _copy_c_buffer(ptr: cython.p_char, count: cython.Py_ssize_t, dtype) -> object:
    """
    Copy `count` items of `dtype` out of the C memory at `ptr` into a fresh
    numpy array.

    Replaces `_np.array(<dtype[:count]>ptr)`, which has no equivalent in pure
    Python mode. The copy is essential: every caller free()s the C memory
    immediately afterwards.
    """
    if count <= 0:
        return _np.empty(shape=[0], dtype=dtype)
    itemsize: cython.Py_ssize_t = _np.dtype(dtype).itemsize
    mem = c.PyMemoryView_FromMemory(ptr, count * itemsize, c.PyBUF_READ)
    return _np.array(_np.frombuffer(mem, dtype=dtype))


class Location(Enum):
    """
    Location for points

    Refers to @ref YAC_LOCATION_CELL, @ref YAC_LOCATION_CORNER and @ref YAC_LOCATION_EDGE
    """
    CELL = c._LOCATION_CELL
    CORNER = c._LOCATION_CORNER
    EDGE = c._LOCATION_EDGE


class ExchangeType(Enum):
    """
    Exchange type of a field

    Refers to @ref YAC_EXCHANGE_TYPE_NONE, @ref YAC_EXCHANGE_TYPE_SOURCE and @ref YAC_EXCHANGE_TYPE_TARGET
    """
    NONE = c._EXCHANGE_TYPE_NONE
    SOURCE = c._EXCHANGE_TYPE_SOURCE
    TARGET = c._EXCHANGE_TYPE_TARGET


class Action(Enum):
    """
    @ingroup yac_actions
    What a `put` or `get` did, as reported by its `info` argument.

    The members mirror the C constants @ref YAC_ACTION_NONE,
    @ref YAC_ACTION_REDUCTION, @ref YAC_ACTION_COUPLING,
    @ref YAC_ACTION_GET_FOR_RESTART, @ref YAC_ACTION_PUT_FOR_RESTART and
    @ref YAC_ACTION_OUT_OF_BOUND, which describe the individual actions.
    """
    NONE = c._ACTION_NONE
    REDUCTION = c._ACTION_REDUCTION
    COUPLING = c._ACTION_COUPLING
    GET_FOR_RESTART = c._ACTION_GET_FOR_RESTART
    PUT_FOR_RESTART = c._ACTION_PUT_FOR_RESTART
    OUT_OF_BOUND = c._ACTION_OUT_OF_BOUND

    @property
    def update_only(self):
        """Whether calling `Field.update` instead of `put`/`get` is safe.

        True for `NONE` and `OUT_OF_BOUND`.
        """
        return self in (Action.NONE, Action.OUT_OF_BOUND)

    @property
    def for_restart(self):
        """Whether this is the last exchange of the run.

        True for `GET_FOR_RESTART` and `PUT_FOR_RESTART`.
        """
        return self in (Action.GET_FOR_RESTART, Action.PUT_FOR_RESTART)

    @property
    def out_of_bound(self):
        """Whether the field has passed the end date of the run.

        True for `OUT_OF_BOUND`.
        """
        return self is Action.OUT_OF_BOUND


class Reduction(Enum):
    """
    @ingroup yac_time_reductions
    How source data between two exchanges is condensed into one value.

    The members mirror the C constants @ref YAC_REDUCTION_TIME_NONE,
    @ref YAC_REDUCTION_TIME_ACCUMULATE, @ref YAC_REDUCTION_TIME_AVERAGE,
    @ref YAC_REDUCTION_TIME_MINIMUM and @ref YAC_REDUCTION_TIME_MAXIMUM,
    which describe the individual operations.
    """
    TIME_NONE = c._REDUCTION_TIME_NONE
    TIME_ACCUMULATE = c._REDUCTION_TIME_ACCUMULATE
    TIME_AVERAGE = c._REDUCTION_TIME_AVERAGE
    TIME_MINIMUM = c._REDUCTION_TIME_MINIMUM
    TIME_MAXIMUM = c._REDUCTION_TIME_MAXIMUM


class Calendar(Enum):
    """
    Calendar type for use in def_calendar

    Refers to @ref YAC_CALENDAR_NOT_SET, @ref YAC_PROLEPTIC_GREGORIAN etc.
    """
    CALENDAR_NOT_SET = c._CALENDAR_NOT_SET
    PROLEPTIC_GREGORIAN = c._PROLEPTIC_GREGORIAN
    YEAR_OF_365_DAYS = c._YEAR_OF_365_DAYS
    YEAR_OF_360_DAYS = c._YEAR_OF_360_DAYS


def def_calendar(calendar: Calendar):
    """
    @see yac_cdef_calendar
    """
    c.yac_cdef_calendar(Calendar(calendar).value)


def get_calendar():
    """
    @see yac_cget_calendar
    """
    return Calendar(c.yac_cget_calendar())


class TimeUnit(Enum):
    """
    @ingroup yac_time_units
    How a time interval string is read.

    The members mirror the C constants @ref YAC_TIME_UNIT_MILLISECOND,
    @ref YAC_TIME_UNIT_SECOND, @ref YAC_TIME_UNIT_MINUTE,
    @ref YAC_TIME_UNIT_HOUR and @ref YAC_TIME_UNIT_ISO_FORMAT. `DAY`, `MONTH`
    and `YEAR` exist, but are not supported by YAC; use `ISO_FORMAT` with
    "P1D", "P1M" or "P1Y" instead.
    """
    MILLISECOND = c._TIME_UNIT_MILLISECOND
    SECOND = c._TIME_UNIT_SECOND
    MINUTE = c._TIME_UNIT_MINUTE
    HOUR = c._TIME_UNIT_HOUR
    DAY = c._TIME_UNIT_DAY
    MONTH = c._TIME_UNIT_MONTH
    YEAR = c._TIME_UNIT_YEAR
    ISO_FORMAT = c._TIME_UNIT_ISO_FORMAT


class AverageReductionType(Enum):
    """
    Reduction type for average interpolation

    Refers to @ref YAC_AVG_ARITHMETIC, @ref YAC_AVG_DIST and @ref YAC_AVG_BARY
    """
    AVG_ARITHMETIC = c._AVG_ARITHMETIC
    AVG_DIST = c._AVG_DIST
    AVG_BARY = c._AVG_BARY


class NCCReductionType(Enum):
    """
    Reduction type for ncc interpolation

    Refers to @ref YAC_NCC_AVG and @ref YAC_NCC_DIST
    """
    AVG = c._NCC_AVG
    DIST = c._NCC_DIST


class NNNReductionType(Enum):
    """
    Reduction type for nnn interpolation

    Refers to @ref YAC_NNN_AVG, @ref YAC_NNN_DIST etc.
    """
    AVG = c._NNN_AVG
    DIST = c._NNN_DIST
    GAUSS = c._NNN_GAUSS
    RBF = c._NNN_RBF


class DNNReductionType(Enum):
    """
    Reduction type for dnn interpolation

    Refers to @ref YAC_DNN_AVG, @ref YAC_DNN_DIST, @ref YAC_DNN_GAUSS,
    and @ref YAC_DNN_RBF
    """
    AVG = c._DNN_AVG
    DIST = c._DNN_DIST
    GAUSS = c._DNN_GAUSS
    RBF = c._DNN_RBF


class DNNSearchDistanceType(Enum):
    """
    Search distance type for dnn interpolation

    Refers to @ref YAC_DNN_SEARCH_DISTANCE_FIXED and
    @ref YAC_DNN_SEARCH_DISTANCE_CELL_AREA
    """
    FIXED = c._DNN_SEARCH_DISTANCE_FIXED
    CELL_AREA = c._DNN_SEARCH_DISTANCE_CELL_AREA


class ConservNormalizationType(Enum):
    """
    Normalization type for conservative interpolation

    Refers to @ref YAC_CONSERV_DESTAREA and @ref YAC_CONSERV_FRACAREA
    """
    DESTAREA = c._CONSERV_DESTAREA
    FRACAREA = c._CONSERV_FRACAREA


class SPMAPWeightType(Enum):
    """
    Refers to @ref YAC_SPMAP_AVG and @ref YAC_SPMAP_DIST
    """
    AVG = c._SPMAP_AVG
    DIST = c._SPMAP_DIST


class SPMAPScaleType(Enum):
    """
    Refers to @ref YAC_SPMAP_NONE, @ref YAC_SPMAP_SRCAREA
    @ref YAC_SPMAP_INVTGTAREA, and @ref YAC_SPMAP_FRACAREA
    """
    NONE = c._SPMAP_NONE
    SRCAREA = c._SPMAP_SRCAREA
    INVTGTAREA = c._SPMAP_INVTGTAREA
    FRACAREA = c._SPMAP_FRACAREA


class UserFileOnMissingFile(Enum):
    """
    Refers to @ref YAC_FILE_MISSING_ERROR, @ref YAC_FILE_MISSING_CONT
    """
    ERROR = c._FILE_MISSING_ERROR # abort on missing file
    CONT = c._FILE_MISSING_CONT # continue on missing file


class UserFileOnSuccess(Enum):
    """
    Refers to @ref YAC_FILE_SUCCESS_STOP, @ref YAC_FILE_SUCCESS_CONT
    """
    # prevents following interpolation method from computating further weights
    STOP = c._FILE_SUCCESS_STOP
    # continue weight computation with following interpolation methods
    CONT = c._FILE_SUCCESS_CONT


class ConfigOutputFormat(Enum):
    YAML = c._CONFIG_OUTPUT_FORMAT_YAML
    JSON = c._CONFIG_OUTPUT_FORMAT_JSON


class ConfigOutputSyncLoc(Enum):
    # after component definition
    DEF_COMP = c._CONFIG_OUTPUT_SYNC_LOC_DEF_COMP
    # after synchronization of definition
    SYNC_DEF = c._CONFIG_OUTPUT_SYNC_LOC_SYNC_DEF
    # after end of definitions
    ENDDEF   = c._CONFIG_OUTPUT_SYNC_LOC_ENDDEF


class WeightFileOnExisting(Enum):
    """
    Handling of existing files, if weight file is to be written

    Refers to @ref YAC_WGT_ON_EXISTING_ERROR, @ref YAC_WGT_ON_EXISTING_KEEP and
    @ref YAC_WGT_ON_EXISTING_OVERWRITE
    """
    # generate error and abort if file with
    ERROR     = c._WGT_ON_EXISTING_ERROR
                                       # same name already exists
    KEEP      = c._WGT_ON_EXISTING_KEEP # keep existing file
    # overwrite existing file
    OVERWRITE = c._WGT_ON_EXISTING_OVERWRITE


# replaces @classmethod @property (removed in Python 3.13)
# see https://stackoverflow.com/questions/1697501/staticmethod-with-property
class _classproperty(property):
    def __get__(self, cls, owner):
        return classmethod(self.fget).__get__(None, owner)()


def _is_successful_exit(error: BaseException) -> bool:
    """
    Whether `error` comes from sys.exit with a success status.

    @param[in] error  the exception
    """
    if not isinstance(error, SystemExit):
        return False
    code = error.code
    return code is None or (isinstance(code, int) and code == 0)


class YAC:
    """
    Initializies a YAC instance and provides further functionality

    The destructor finalizes the YAC instance by calling yac_cfinalize_instance
    """
    def __init__(self, comm=None, default_instance=False):
        """
        @see yac_cinit_instance
        """
        instance_id: cython.int
        if comm is None:
            if default_instance:
                _logger.debug("init")
                c.yac_cinit()
                assert(YAC.default_instance_id_defined)
                instance_id = c.yac_cget_default_instance_id()
            else:
                _logger.debug("init_instance")
                c.yac_cinit_instance(cython.address(instance_id))
        else:
            from mpi4py import MPI
            if type(comm) is MPI.Intracomm:
                comm = MPI.Comm.py2f(comm)
            if default_instance:
                _logger.debug("init_comm")
                c.yac_cinit_comm(c.MPI_Comm_f2c(comm))
                assert(YAC.default_instance_id_defined)
                instance_id = c.yac_cget_default_instance_id()
            else:
                _logger.debug("init_comm_instance")
                c.yac_cinit_comm_instance(
                  c.MPI_Comm_f2c(comm), cython.address(instance_id))
        _logger.debug(f"instance_id={instance_id}")
        self.instance_id = instance_id
        self.owned_instance = True

    @_classproperty
    def default_instance_id_defined(cls):
        """
        @return True if default_instance_id is defined
        """
        return c.yac_cdefault_instance_defined() != 0

    @_classproperty
    def default_instance(cls):
        """
        @see yac_cget_default_instance_id

        @return Default instance if exists, None if no default instance exists
        """
        if cls.default_instance_id_defined:
            default_instance_id = c.yac_cget_default_instance_id()
            return cls.from_id(default_instance_id)
        else:
            return None  # cannot raise Exception here because this would break auto-completion

    @classmethod
    def from_id(cls, id):
        yac = cls.__new__(cls)
        yac.instance_id = id
        yac.owned_instance = False
        return yac

    def __del__(self):
        self.cleanup()

    def cleanup(self):
        """
        @see yac_ccleanup_instance
        """
        if self.owned_instance:
            if _logger is not None:  # might already be deconstructed
                _logger.debug(f"cleanup instance_id={self.instance_id}")
            c.yac_ccleanup_instance(self.instance_id)
            self.owned_instance = False

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, tb):
        """
        Cleans the instance up after the block ended normally or through
        `sys.exit` with a success status. After any other exception, prints
        its traceback and ends the run through the abort handler, like an
        uncaught exception: the other processes may be waiting for this one
        in a collective call, and a cleanup would wait for them forever.
        """
        if exc_value is None or _is_successful_exit(exc_value):
            self.cleanup()
            return False
        try:
            traceback.print_exception(exc_value)
        finally:
            abort(exc_value)

    @property
    def size(self):
        """
        number of processes in this instance
        """
        size = cython.declare(cython.int)
        c.yac_cget_instance_size_c2py(self.instance_id, cython.address(size))
        return size

    @property
    def rank(self):
        """
        process index in this instance
        """
        rank = cython.declare(cython.int)
        c.yac_cget_instance_rank_c2py(self.instance_id, cython.address(rank))
        return rank

    def def_comp(self, comp_name: str):
        """
        @see yac_cdef_comp_instance
        """
        comp_id = cython.declare(cython.int)
        _logger.debug(f"def_comp: comp_name={comp_name}")
        c.yac_cdef_comp_instance(
            self.instance_id, comp_name.encode(), cython.address(comp_id))
        _logger.debug(f"comp_id={comp_id}")
        return Component(comp_id)

    def def_comps(self, comp_names=[]):
        """
        @see yac_cdef_comps_instance
        """
        comp_len: cython.int = len(comp_names)
        c_comp_names: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(comp_len * cython.sizeof(cython.p_const_char)))
        c_comp_ids: cython.p_int = cython.cast(
            cython.p_int, malloc(comp_len * cython.sizeof(cython.int)))
        _logger.debug(f"def_comps: comp_names={comp_names}")
        byte_comp_names = [n.encode() for n in comp_names]
        for i in range(comp_len):
            c_comp_names[i] = byte_comp_names[i]
        c.yac_cdef_comps_instance(
          self.instance_id, c_comp_names, comp_len, c_comp_ids)
        comp_list = [Component(c_comp_ids[i]) for i in range(comp_len)]
        free(c_comp_names)
        free(c_comp_ids)
        _logger.debug("comp_list={comp_list}")
        return comp_list

    def predef_comp(self, comp_name: str):
        """
        @see yac_cpredef_comp_instance
        """
        comp_id = cython.declare(cython.int)
        _logger.debug(f"predef_comp: comp_name={comp_name}")
        c.yac_cpredef_comp_instance(
            self.instance_id, comp_name.encode(), cython.address(comp_id))
        _logger.debug("comp_id={comp_id}")
        return Component(comp_id)

    def def_datetime(self, start_datetime, end_datetime):
        """
        @see yac_cdef_datetime_instance

        The parameters can be given either as a string in iso8601
        format or as datetime objects

        Datetimes are interpreted with UTC semantics and are stored without a
        timezone offset. If no time zone is provided, UTC is assumed.
        Explicitly specifying UTC as `Z` or `+00:00` is allowed; using other
        time zones than UTC is not supported and will lead to an error.
        """
        try:
            import datetime
            if(type(start_datetime) is datetime.datetime):
                start_datetime = start_datetime.isoformat()
        except Exception:
            pass
        if start_datetime is not None:
            _logger.debug(f"def_datetime start: {start_datetime}")
            c.yac_cdef_datetime_instance(
                self.instance_id, start_datetime.encode(), cython.NULL)

        try:
            if(type(end_datetime) is datetime.datetime):
                end_datetime = end_datetime.isoformat()
        except Exception:
            pass
        if end_datetime is not None:
            _logger.debug(f"def_datetime end: {end_datetime}")
            c.yac_cdef_datetime_instance(
                self.instance_id, cython.NULL, end_datetime.encode())

    @property
    def start_datetime(self):
        """
        @see yac_cget_start_datetime_instance (`datetime.datetime`, read-only).
        """
        start: cython.p_const_char = c.yac_cget_start_datetime_instance(
                                       self.instance_id)
        return bytes(start).decode('UTF-8')

    @property
    def end_datetime(self):
        """
        @see yac_cget_end_datetime_instance (`datetime.datetime`, read-only).
        """
        end: cython.p_const_char = c.yac_cget_end_datetime_instance(
                                     self.instance_id)
        return bytes(end).decode('UTF-8')

    def sync_def(self):
        """
        @see yac_csync_def_instance
        """
        _logger.debug("sync_def")
        c.yac_csync_def_instance(self.instance_id)

    def sync_def_comps(self, comp_names: list):
        """
        @see yac_csync_def_comps_instance
        """
        _logger.debug(f"sync_def_comps: comp_names={comp_names}")
        cptr = [n.encode() for n in comp_names]
        comp_names_c_ptr: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(len(comp_names) * cython.sizeof(cython.p_const_char)))
        for i in range(len(comp_names)):
            comp_names_c_ptr[i] = cptr[i]
        c.yac_csync_def_comps_instance(
          self.instance_id, comp_names_c_ptr, len(comp_names))
        free(comp_names_c_ptr)

    def def_couple(self,
                   src_comp: str, src_grid: str, src_field,
                   tgt_comp: str, tgt_grid: str, tgt_field,
                   coupling_timestep: str, timeunit: TimeUnit,
                   time_reduction: Reduction,
                   interp_stack, src_lag=0, tgt_lag=0,
                   weight_file=None,
                   weight_file_on_existing: WeightFileOnExisting =
                        WeightFileOnExisting.OVERWRITE,
                   mapping_on_source=1,
                   scale_factor=1.0, scale_summand=0.0,
                   src_masks_names=None, tgt_mask_name=None,
                   yaxt_exchanger_name=None,
                   collection_selection=None,
                   use_raw_exchange=False):
        """
        @see yac_cdef_couple_instance
        """
        weight_file_ptr: cython.p_char
        if weight_file is None:
            weight_file_ptr = cython.NULL
        else:
            weight_file_bytes = weight_file.encode()
            weight_file_ptr = weight_file_bytes
        src_mask_names_ptr: cython.pointer[cython.p_const_char] = cython.NULL
        couple_config_id = cython.declare(cython.int)
        collection_selection_view: cython.const[cython.int][::1]
        c.yac_cget_ext_couple_config(cython.address(couple_config_id))
        c.yac_cset_ext_couple_config_weight_file(
            couple_config_id, weight_file_ptr)
        c.yac_cset_ext_couple_config_weight_file_on_existing(
            couple_config_id,
            WeightFileOnExisting(weight_file_on_existing).value)
        c.yac_cset_ext_couple_config_mapping_side(
            couple_config_id, mapping_on_source)
        c.yac_cset_ext_couple_config_scale_factor(couple_config_id, scale_factor)
        c.yac_cset_ext_couple_config_scale_summand(
            couple_config_id, scale_summand)
        if src_masks_names is not None:
            if type(src_masks_names) is str:
                src_masks_names = [src_masks_names]
            src_masks_enc = [s.encode() for s in src_masks_names]
            src_mask_names_ptr = cython.cast(
                cython.pointer[cython.p_const_char],
                malloc(len(src_masks_enc) * cython.sizeof(cython.p_char)))
            for i in range(len(src_masks_enc)):
                src_mask_names_ptr[i] = src_masks_enc[i]
            c.yac_cset_ext_couple_config_src_mask_names(
                couple_config_id, len(src_masks_enc), src_mask_names_ptr)
            free(src_mask_names_ptr)
        if tgt_mask_name is not None:
            c.yac_cset_ext_couple_config_tgt_mask_name(
              couple_config_id, tgt_mask_name.encode())
        if yaxt_exchanger_name is not None:
            c.yac_cset_ext_couple_config_yaxt_exchanger_name(
              couple_config_id, yaxt_exchanger_name.encode())
        if collection_selection is not None:
            collection_selection_view = _np.ascontiguousarray(collection_selection, dtype=_np.intc)
            c.yac_cset_ext_couple_config_collection_selection(
                couple_config_id,
                len(collection_selection),
                cython.address(collection_selection_view[0]))
        c.yac_cset_ext_couple_config_use_raw_exchange(
          couple_config_id, 1 if use_raw_exchange else 0)
        _logger.debug(f"def_couple {(src_comp.encode(), src_grid.encode(), src_field.encode())}, {(tgt_comp.encode(), tgt_grid.encode(), tgt_field.encode())}")
        c.yac_cdef_couple_custom_instance(
            self.instance_id, src_comp.encode(), src_grid.encode(),
            src_field.encode(), tgt_comp.encode(), tgt_grid.encode(),
            tgt_field.encode(), coupling_timestep.encode(),
            TimeUnit(timeunit).value, Reduction(time_reduction).value,
            interp_stack.interp_stack_id, src_lag, tgt_lag, couple_config_id)
        c.yac_cfree_ext_couple_config(couple_config_id)

    def enddef(self):
        """
        @see yac_cenddef_instance
        """
        _logger.debug("enddef")
        c.yac_cenddef_instance(self.instance_id)

    def get_component(self, comp_name: str):
        """
        @see yac_cget_comp_id_instance
        """
        comp_id = c.yac_cget_comp_id_instance(
            self.instance_id, comp_name.encode())
        return Component(comp_id)

    def get_grid(self, grid_name: str):
        """
        @see yac_cget_grid_id
        """
        return Grid(c.yac_cget_grid_id(grid_name.encode()))

    @property
    def component_names(self):
        """
        @see yac_cget_comp_names
        """
        nbr_components: cython.int = c.yac_cget_nbr_comps_instance(
                                       self.instance_id)
        ret: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(nbr_components * cython.sizeof(cython.p_const_char)))
        c.yac_cget_comp_names_instance(self.instance_id, nbr_components, ret)
        comp_list = [bytes(ret[i]).decode('UTF-8') for i in range(nbr_components)]
        free(ret)
        return comp_list

    @property
    def grid_names(self):
        """
        @see yac_cget_grid_names
        """
        nbr_grids: cython.int = c.yac_cget_nbr_grids_instance(self.instance_id)
        ret: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(nbr_grids * cython.sizeof(cython.p_const_char)))
        c.yac_cget_grid_names_instance(self.instance_id, nbr_grids, ret)
        grid_list = [bytes(ret[i]).decode('UTF-8') for i in range(nbr_grids)]
        free(ret)
        return grid_list

    def get_comp_grid_names(self, comp_name):
        """
        @see yac_cget_comp_grid_names
        """
        nbr_grids: cython.int = c.yac_cget_comp_nbr_grids_instance(
                                  self.instance_id, comp_name.encode())
        ret: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(nbr_grids * cython.sizeof(cython.p_const_char)))
        c.yac_cget_comp_grid_names_instance(
          self.instance_id, comp_name.encode(), nbr_grids, ret)
        grid_list = [bytes(ret[i]).decode('UTF-8') for i in range(nbr_grids)]
        free(ret)
        return grid_list

    def get_field_names(self, comp_name: str, grid_name: str):
        """
        @see yac_cget_field_names
        """
        nbr_fields: cython.int = c.yac_cget_nbr_fields_instance(
            self.instance_id, comp_name.encode(), grid_name.encode())
        ret: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(nbr_fields * cython.sizeof(cython.p_const_char)))
        c.yac_cget_field_names_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            nbr_fields, ret)
        field_list = [bytes(ret[i]).decode('UTF-8') for i in range(nbr_fields)]
        free(ret)
        return field_list

    def get_field_is_defined(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_is_defined
        """
        return c.yac_cget_field_is_defined_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode()) != 0

    def get_field_id(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_id
        """
        return c.yac_cget_field_id_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())

    def get_field(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_id
        """
        field_id = c.yac_cget_field_id_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())
        return Field(field_id)

    def get_field_timestep(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_timestep
        """
        timestep: cython.p_const_char = c.yac_cget_field_timestep_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())
        return bytes(timestep).decode('UTF-8') if timestep != cython.NULL else None

    def get_field_role(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_role
        """
        role = c.yac_cget_field_role_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())
        return ExchangeType(role)

    def get_field_source(self, comp_name: str, grid_name: str,
                         field_name: str):
        src_comp = cython.declare(cython.p_const_char)
        src_grid = cython.declare(cython.p_const_char)
        src_field = cython.declare(cython.p_const_char)
        c.yac_cget_field_source_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode(), cython.address(src_comp),
            cython.address(src_grid), cython.address(src_field))
        return (bytes(src_comp).decode("UTF-8"),
                bytes(src_grid).decode("UTF-8"),
                bytes(src_field).decode("UTF-8"))

    def get_field_collection_size(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_collection_size

        @retval int  the collection size, if defined for this field
        @retval None if no collection size is defined for this field
        """
        collection_size: cython.int = c.yac_cget_field_collection_size_instance(
                                                       self.instance_id,
                                                       comp_name.encode(),
                                                       grid_name.encode(),
                                                       field_name.encode())
        return None if collection_size == -1 else collection_size

    def get_field_frac_mask_fallback_value(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_frac_mask_fallback_value
        """
        return c.yac_cget_field_frac_mask_fallback_value_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())

    def enable_field_frac_mask(self, comp_name: str, grid_name: str, field_name: str,
                               frac_mask_fallback_value: _np.float64):
        """
        @see yac_cenable_field_frac_mask
        """
        _logger.debug(f"enable_field_frac_mask {(comp_name, grid_name, field_name)})")
        c.yac_cenable_field_frac_mask_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode(), frac_mask_fallback_value)

    def def_component_metadata(self, comp_name: str, metadata: bytes):
        """
        @see yac_cdef_component_metadata
        """
        _logger.debug(f"def_component_metadata comp_name={comp_name}")
        c.yac_cdef_component_metadata_instance(
            self.instance_id, comp_name.encode(), metadata)

    def def_grid_metadata(self, grid_name: str, metadata: bytes):
        """
        @see yac_cdef_grid_metadata
        """
        _logger.debug(f"def_grid_metadata grid_name={grid_name}")
        c.yac_cdef_grid_metadata_instance(
            self.instance_id, grid_name.encode(), metadata)

    def def_field_metadata(self, comp_name: str, grid_name: str,
                           field_name: str, metadata: bytes):
        """
        @see yac_cdef_field_metadata
        """
        _logger.debug("def_field_metadata (comp_name, grid_name, field_name)="
                      f"{(comp_name, grid_name, field_name)}")
        c.yac_cdef_field_metadata_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode(), metadata)

    def get_component_metadata(self, comp_name: str):
        """
        @see yac_cget_component_metadata
        """
        metadata: cython.p_const_char = c.yac_cget_component_metadata_instance(
            self.instance_id, comp_name.encode())
        return bytes(metadata).decode('UTF-8') if metadata != cython.NULL else None

    def get_grid_metadata(self, grid_name: str):
        """
        @see yac_cget_grid_metadata
        """
        metadata: cython.p_const_char = c.yac_cget_grid_metadata_instance(
            self.instance_id, grid_name.encode())
        return bytes(metadata).decode('UTF-8') if metadata != cython.NULL else None

    def get_field_metadata(self, comp_name: str, grid_name: str, field_name: str):
        """
        @see yac_cget_field_metadata
        """
        metadata: cython.p_const_char = c.yac_cget_field_metadata_instance(
            self.instance_id, comp_name.encode(), grid_name.encode(),
            field_name.encode())
        return bytes(metadata).decode('UTF-8') if metadata != cython.NULL else None

    def get_comps_comm(self, comp_names):
        """
        @see yac_cget_comps_comm
        """
        from mpi4py import MPI
        comm = cython.declare(c.MPI_Comm)
        cptr = [n.encode() for n in comp_names]
        comp_names_c_ptr: cython.pointer[cython.p_const_char] = cython.cast(
            cython.pointer[cython.p_const_char],
            malloc(len(comp_names) * cython.sizeof(cython.p_const_char)))
        for i in range(len(comp_names)):
            comp_names_c_ptr[i] = cptr[i]
        c.yac_cget_comps_comm_instance(
            self.instance_id, comp_names_c_ptr, len(comp_names),
            cython.address(comm))
        free(comp_names_c_ptr)
        # convert to mpi4py communicator
        return MPI.Comm.f2py(c.MPI_Comm_c2f(comm))

    def read_config_yaml(self, yaml_file: str):
        """
        @see yac_cread_config_yaml_instance
        """
        _logger.debug(f"read_config_yaml yaml_file={yaml_file}")
        c.yac_cread_config_yaml_instance(self.instance_id, yaml_file.encode())

    def set_config_output_file(self, filename: str,
                               fileformat: ConfigOutputFormat,
                               sync_location: ConfigOutputSyncLoc,
                               include_definitions: bool = False):
        """
        @see yac_cset_config_output_file_instance
        """
        c.yac_cset_config_output_file_instance(
            self.instance_id, filename.encode(), fileformat.value,
            sync_location.value, 1 if include_definitions else 0)

    def set_grid_output_file(self, gridname: str, filename: str):
        """
        @see yac_cset_grid_output_file_instance
        """
        c.yac_cset_grid_output_file_instance(
            self.instance_id, gridname.encode(), filename.encode())

    def set_grids_output_file(self, filename: str):
        """
        @see yac_cset_grids_output_file_instance
        """
        c.yac_cset_grids_output_file_instance(self.instance_id, filename.encode())

    def set_coordinates_check(self, check_coordinates: bool):
        """
        @see yac_cset_coordinates_check_instance
        """
        c.yac_cset_coordinates_check_instance(
            self.instance_id, 1 if check_coordinates else 0)

    def set_coordinates_mismatch_is_fatal(self, mismatch_is_fatal: bool):
        """
        @see yac_cset_coordinates_mismatch_is_fatal_instance
        """
        c.yac_cset_coordinates_mismatch_is_fatal_instance(
            self.instance_id, 1 if mismatch_is_fatal else 0)


class Component:
    """
    Stores the component_id and provides further functionality
    """
    def __init__(self, comp_id):
        self.comp_id = comp_id

    @property
    def comp_comm(self):
        """
        @see yac_cget_comp_comm (`MPI.Comm`, read-only)
        """
        from mpi4py import MPI
        comm = cython.declare(c.MPI_Comm)
        c.yac_cget_comp_comm(self.comp_id, cython.address(comm))
        # convert to mpi4py communicator
        return MPI.Comm.f2py(c.MPI_Comm_c2f(comm))

    @property
    def size(self):
        """
        number of processes in this component
        """
        size = cython.declare(cython.int)
        c.yac_cget_comp_size_c2py(self.comp_id, cython.address(size))
        return size

    @property
    def rank(self):
        """
        process index in the component
        """
        rank = cython.declare(cython.int)
        c.yac_cget_comp_rank_c2py(self.comp_id, cython.address(rank))
        return rank


class Mask:
    """
    Stores the mask_id
    """
    def __init__(self, mask_id):
        self.mask_id = mask_id


class Grid:
    """
    Stores the grid_id and provides further functionality

    Base class for Reg2dGrid and UnstructuredGrid
    """
    def __init__(self, grid_id):
        _logger.debug(f"grid_id={grid_id}")
        self.grid_id = grid_id

    def set_global_index(self, global_index, location: Location):
        """
        Set global indices for grid points using yac_int type.
        Accepts integer arrays and automatically converts to the appropriate type.

        @see yac_cset_global_index_yac_int
        @see yac_cset_global_index
        """
        # Declare all cdef variables at function start
        yac_int_size: cython.size_t
        expected_size: cython.size_t
        global_index_view32: cython.const[cython.int][::1]
        global_index_view64: cython.const[cython.longlong][::1]

        global_index_arr = _np.asarray(global_index)

        # Check expected size
        expected_size = c.yac_cget_grid_size(location.value, self.grid_id)
        assert cython.cast(cython.size_t, len(global_index_arr)) == expected_size, \
            f"Wrong number of indices provided: expected {expected_size}, got {len(global_index_arr)}"

        # Convert to appropriate dtype based on yac_int size
        # yac_int can be int (4 bytes), long (4 or 8 bytes), or long long (8 bytes)
        yac_int_size = cython.sizeof(c.yac_int)

        if yac_int_size == 4:
            # yac_int is 32-bit
            global_index_view32 = _np.ascontiguousarray(
                global_index_arr, dtype=_np.int32)
            _logger.debug(f"set_global_index grid_id={self.grid_id} (yac_int: 32-bit)")
            c.yac_cset_global_index_yac_int(
                cython.cast(
                    cython.pointer[c.yac_int],
                    cython.address(global_index_view32[0])),
                location.value, self.grid_id)
        elif yac_int_size == 8:
            # yac_int is 64-bit
            global_index_view64 = _np.ascontiguousarray(
                global_index_arr, dtype=_np.int64)
            _logger.debug(f"set_global_index grid_id={self.grid_id} (yac_int: 64-bit)")
            c.yac_cset_global_index_yac_int(
                cython.cast(
                    cython.pointer[c.yac_int],
                    cython.address(global_index_view64[0])),
                location.value, self.grid_id)
        else:
            raise RuntimeError(f"Unsupported yac_int size: {yac_int_size} bytes")

    def get_points(self,
                   location: Location,
                   point_name: str):
        """
        @see yac_cget_points_id
        """
        points_id = c.yac_cget_points_id(
            self.grid_id, location.value, point_name.encode())
        return Points(points_id)

    def get_mask(self,
                 location: Location,
                 mask_name: str):
        """
        @see yac_cget_mask_id
        """
        mask_id = c.yac_cget_mask_id(
            self.grid_id, location.value, mask_name.encode())
        return Mask(mask_id)

    @property
    def nbr_cells(self):
        """
        @see yac_cget_grid_size (`int`, read-only)
        """
        return c.yac_cget_grid_size(Location.CELL.value, self.grid_id)

    @property
    def nbr_corners(self):
        """
        @see yac_cget_grid_size (`int`, read-only)
        """
        return c.yac_cget_grid_size(Location.CORNER.value, self.grid_id)

    @property
    def nbr_edges(self):
        """
        @see yac_cget_grid_size (`int`, read-only)
        """
        return c.yac_cget_grid_size(Location.EDGE.value, self.grid_id)

    def set_core_mask(self, is_core, location: Location):
        """
        @see yac_cset_core_mask
        """
        len_is_core: cython.size_t = len(is_core)
        assert(len_is_core == c.yac_cget_grid_size(location.value, self.grid_id))
        np_mask: cython.const[cython.int][::1] = _np.ascontiguousarray(is_core, dtype=_np.intc)
        _logger.debug(f"set_core_mask grid_id={self.grid_id}")
        c.yac_cset_core_mask(
          cython.address(np_mask[0]), location.value, self.grid_id)

    def def_mask(self, location: Location,
                 is_valid, name=None):
        len_is_valid: cython.int = len(is_valid)
        np_mask: cython.const[cython.int][::1] = _np.ascontiguousarray(is_valid, dtype=_np.int32)
        mask_id = cython.declare(cython.int)
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        _logger.debug(f"def_mask_named grid_id={self.grid_id}, name={name}")
        c.yac_cdef_mask_named(
            self.grid_id, len_is_valid, location.value,
            cython.address(np_mask[0]), c_name, cython.address(mask_id))
        return Mask(mask_id)

    def compute_grid_cell_areas(
        self, cell_areas: _npt.NDArray[_np.float64] | None = None):
        """
        @see yac_ccompute_grid_cell_areas
        """
        if cell_areas is None:
            cell_areas = _np.full(self.nbr_cells, _np.nan, dtype=_np.double)
        cell_areas = _np.ascontiguousarray(cell_areas, dtype=_np.double)
        if cell_areas.size != self.nbr_cells:
            raise ValueError(
                f"cell_areas has {cell_areas.size} elements, but the grid has "
                f"{self.nbr_cells} cells")
        np_cell_areas: cython.double[::1] = cell_areas
        c.yac_ccompute_grid_cell_areas(
          self.grid_id, cython.address(np_cell_areas[0]))
        return cell_areas


class Points:
    """
    Stores the points_id and provides further functionality
    """
    def __init__(self, points_id):
        self.points_id = points_id

    @property
    def size(self):
        """
        @see yac_cget_points_size (`int`, read-only)
        """
        return c.yac_cget_points_size(self.points_id)

    def set_mask(self, is_valid):
        """
        @see yac_cset_mask
        """
        len_is_valid: cython.size_t = len(is_valid)
        assert len_is_valid == self.size
        np_mask: cython.const[cython.int][::1] = _np.ascontiguousarray(is_valid, dtype=_np.intc)
        _logger.debug(f"set_mask points_id={self.points_id}")
        c.yac_cset_mask(cython.address(np_mask[0]), self.points_id)


class Reg2dGrid(Grid):
    """
    A stuctured 2d Grid
    """
    def __init__(self, grid_name: str, x_vertices, y_vertices,
                 cyclic=[False, False], north_pole=None):
        """
        @see yac_cdef_grid_reg2d
        """
        grid_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        cyclic_view: cython.int[2] = cyclic
        n_p: cython.const[cython.double][::1]
        self.north_pole = north_pole
        if north_pole is None:
            _logger.debug(f"def_grid_reg2d grid_name={grid_name}")
            c.yac_cdef_grid_reg2d(
                grid_name.encode(), [len(x), len(y)], cyclic_view,
                cython.cast(cython.p_double, cython.address(x[0])),
                cython.cast(cython.p_double, cython.address(y[0])),
                cython.address(grid_id))
        else:
            n_p = _np.ascontiguousarray(north_pole, dtype=_np.double)
            _logger.debug(f"def_grid_reg2d_rot grid_name={grid_name}")
            c.yac_cdef_grid_reg2d_rot(
                grid_name.encode(), [len(x), len(y)], cyclic_view,
                cython.cast(cython.p_double, cython.address(x[0])),
                cython.cast(cython.p_double, cython.address(y[0])), n_p[0],
                n_p[1], cython.address(grid_id))
        super().__init__(grid_id)

    def def_points(self, location: Location,
                   x_vertices, y_vertices, name=None):
        """
        @see yac_cdef_points_reg2d_named
        """
        points_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        n_p: cython.const[cython.double][::1]
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        if self.north_pole is None:
            _logger.debug(f"def_points_reg2d_named grid_id={self.grid_id}, name={name}")
            c.yac_cdef_points_reg2d_named(
                self.grid_id, [len(x), len(y)], location.value,
                cython.address(x[0]), cython.address(y[0]), c_name,
                cython.address(points_id))
        else:
            n_p = _np.ascontiguousarray(self.north_pole, dtype=_np.double)
            _logger.debug(f"def_points_reg2d_rot_named grid_id={self.grid_id}, name={name}")
            c.yac_cdef_points_reg2d_rot_named(
                self.grid_id, [len(x), len(y)], location.value,
                cython.address(x[0]), cython.address(y[0]), n_p[0], n_p[1],
                c_name, cython.address(points_id))
        _logger.debug(f"points_id={points_id}")
        return Points(points_id)

    def def_points_unstruct(self, location: Location,
                   x_vertices, y_vertices, name=None):
        """
        @see yac_cdef_points_unstruct_named
        """
        assert len(x_vertices) == len(y_vertices)
        points_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        _logger.debug(f"def_points_unstruct_named grid_id={self.grid_id}, name={name}")
        c.yac_cdef_points_unstruct_named(
            self.grid_id, len(x), location.value, cython.address(x[0]),
            cython.address(y[0]), c_name, cython.address(points_id))
        _logger.debug(f"points_id={points_id}")
        return Points(points_id)


class Curve2dGrid(Grid):
    """
    A curvilinear stuctured 2d Grid
    """
    def __init__(self, grid_name: str, x_vertices, y_vertices,
                 cyclic=[False, False]):
        """
        @see yac_cdef_grid_curve2d
        """
        grid_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices.flatten(), dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices.flatten(), dtype=_np.double)
        cyclic_view: cython.int[2] = cyclic
        _logger.debug(f"def_grid_curve2d grid_name={grid_name}")
        c.yac_cdef_grid_curve2d(
            grid_name.encode(),
            [_np.shape(x_vertices)[1], _np.shape(y_vertices)[0]], cyclic_view,
            cython.cast(cython.p_double, cython.address(x[0])),
            cython.cast(cython.p_double, cython.address(y[0])),
            cython.address(grid_id))
        super().__init__(grid_id)

    def def_points(self, location: Location,
                   x_vertices, y_vertices, name=None):
        """
        @see yac_cdef_points_curve2d_named
        """
        assert x_vertices.shape == y_vertices.shape
        points_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices.flatten(), dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices.flatten(), dtype=_np.double)
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        _logger.debug(f"def_points_curve2d_named grid_id={self.grid_id}, name={name}")
        c.yac_cdef_points_curve2d_named(
            self.grid_id,
            [_np.shape(x_vertices)[1], _np.shape(x_vertices)[0]],
            location.value, cython.address(x[0]), cython.address(y[0]),
            c_name, cython.address(points_id))
        _logger.debug(f"points_id={points_id}")
        return Points(points_id)

    def def_points_unstruct(self, location: Location,
                   x_vertices, y_vertices, name=None):
        """
        @see yac_cdef_points_unstruct_named
        """
        assert len(x_vertices) == len(y_vertices)
        points_id = cython.declare(cython.int)
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        _logger.debug(f"def_points_unstruct_named grid_id={self.grid_id}, name={name}")
        c.yac_cdef_points_unstruct_named(
            self.grid_id, len(x), location.value, cython.address(x[0]),
            cython.address(y[0]), c_name, cython.address(points_id))
        _logger.debug(f"points_id={points_id}")
        return Points(points_id)


class _UnstructuredGridBase(Grid):
    def __init__(self, grid_id):
        super().__init__(grid_id)

    def def_points(self, location: Location,
                   x_points, y_points, name=None):
        """
        @see yac_cdef_points_unstruct_named
        """
        points_id = cython.declare(cython.int)
        x_points_view: cython.const[cython.double][::1] = _np.ascontiguousarray(x_points, dtype=_np.double)
        y_points_view: cython.const[cython.double][::1] = _np.ascontiguousarray(y_points, dtype=_np.double)
        c_name: cython.p_char = cython.NULL
        if name is not None:
            name_enc = name.encode()
            c_name = name_enc
        _logger.debug(f"yac_cdef_points_unstruct_named grid_id={self.grid_id}, name={name}")
        c.yac_cdef_points_unstruct_named(
            self.grid_id, len(x_points_view), location.value,
            cython.address(x_points_view[0]), cython.address(y_points_view[0]),
            c_name, cython.address(points_id))
        _logger.debug(f"points_id={points_id}")
        return Points(points_id)


class UnstructuredGrid(_UnstructuredGridBase):
    """
    An unstuctured 2d Grid
    """
    def __init__(self, grid_name: str, num_vertices_per_cell,
                 x_vertices, y_vertices, cell_to_vertex, use_ll_edges=False):
        """
        @see yac_cdef_grid_unstruct and @see yac_cdef_grid_unstruct_ll
        """
        grid_id = cython.declare(cython.int)
        num_vertices_per_cell_view: cython.const[cython.int][::1] = _np.ascontiguousarray(num_vertices_per_cell, dtype=_np.intc)
        x_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        cell_to_vertex_view: cython.const[cython.int][::1] = _np.ascontiguousarray(cell_to_vertex, dtype=_np.intc)
        assert len(num_vertices_per_cell_view) > 0, \
            "UnstrucuredGrid needs at least one cell. Use CloudGrid if you dont need to define cells."
        if not use_ll_edges:
            _logger.debug(f"def_grid_unstruct grid_name={grid_name}")
            c.yac_cdef_grid_unstruct(
                grid_name.encode(), len(x_vertices_view),
                len(num_vertices_per_cell_view),
                cython.cast(cython.p_int, cython.address(num_vertices_per_cell_view[0])),
                cython.cast(cython.p_double, cython.address(x_vertices_view[0])),
                cython.cast(cython.p_double, cython.address(y_vertices_view[0])),
                cython.cast(cython.p_int, cython.address(cell_to_vertex_view[0])),
                cython.address(grid_id))
        else:
            _logger.debug(f"def_grid_unstruct_ll grid_name={grid_name}")
            c.yac_cdef_grid_unstruct_ll(
                grid_name.encode(), len(x_vertices_view),
                len(num_vertices_per_cell_view),
                cython.cast(cython.p_int, cython.address(num_vertices_per_cell_view[0])),
                cython.cast(cython.p_double, cython.address(x_vertices_view[0])),
                cython.cast(cython.p_double, cython.address(y_vertices_view[0])),
                cython.cast(cython.p_int, cython.address(cell_to_vertex_view[0])),
                cython.address(grid_id))
        super().__init__(grid_id)


class CloudGrid(_UnstructuredGridBase):
    """
    @see yac_cdef_grid_cloud
    """
    def __init__(self, grid_name: str, x_vertices, y_vertices):
        grid_id = cython.declare(cython.int)
        x_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        _logger.debug(f"def_grid_cloud grid_name={grid_name}")
        c.yac_cdef_grid_cloud(
            grid_name.encode(), len(x_vertices_view),
            cython.cast(cython.p_double, cython.address(x_vertices_view[0])),
            cython.cast(cython.p_double, cython.address(y_vertices_view[0])),
            cython.address(grid_id))
        super().__init__(grid_id)

    def def_points(self, x_points, y_points, name=None):
        return super().def_points(Location.CORNER, x_points, y_points, name)


class UnstructuredGridEdge(_UnstructuredGridBase):
    def __init__(self, grid_name: str, num_edges_per_cell,
                 x_vertices, y_vertices, cell_to_edge, edge_to_vertex,
                 use_ll_edges=False):
        grid_id = cython.declare(cython.int)
        num_edges_per_cell_view: cython.const[cython.int][::1] = _np.ascontiguousarray(num_edges_per_cell, dtype=_np.intc)
        x_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        y_vertices_view: cython.const[cython.double][::1] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        cell_to_edge_view: cython.const[cython.int][::1] = _np.ascontiguousarray(cell_to_edge, dtype=_np.intc)
        edge_to_vertex_view: cython.const[cython.int][:, ::1] = _np.ascontiguousarray(edge_to_vertex, dtype=_np.intc)
        assert edge_to_vertex_view.shape[1] == 2, \
            "dimension 1 of edge_to_vertex must be 2"
        assert len(num_edges_per_cell_view) > 0, \
            "UnstrucuredGridEdge needs at least one cell. Use CloudGrid if you dont need to define cells."
        if not use_ll_edges:
            _logger.debug(f"def_grid_unstruct_edge grid_name={grid_name}")
            c.yac_cdef_grid_unstruct_edge(
                grid_name.encode(), len(x_vertices_view),
                len(num_edges_per_cell_view), edge_to_vertex_view.shape[0],
                cython.cast(cython.p_int, cython.address(num_edges_per_cell_view[0])),
                cython.cast(cython.p_double, cython.address(x_vertices_view[0])),
                cython.cast(cython.p_double, cython.address(y_vertices_view[0])),
                cython.cast(cython.p_int, cython.address(cell_to_edge_view[0])),
                cython.cast(cython.p_int, cython.address(edge_to_vertex_view[0, 0])),
                cython.address(grid_id))
        else:
            _logger.debug(f"def_grid_unstruct_edge_ll grid_name={grid_name}")
            c.yac_cdef_grid_unstruct_edge_ll(
                grid_name.encode(), len(x_vertices_view),
                len(num_edges_per_cell_view), edge_to_vertex_view.shape[0],
                cython.cast(cython.p_int, cython.address(num_edges_per_cell_view[0])),
                cython.cast(cython.p_double, cython.address(x_vertices_view[0])),
                cython.cast(cython.p_double, cython.address(y_vertices_view[0])),
                cython.cast(cython.p_int, cython.address(cell_to_edge_view[0])),
                cython.cast(cython.p_int, cython.address(edge_to_vertex_view[0, 0])),
                cython.address(grid_id))
        super().__init__(grid_id)


class Field:
    """
    Store the field_id
    """
    def __init__(self, field_id, size=None):
        self.field_id = field_id
        self._size = size

    @classmethod
    def create(cls, field_name: str, comp: Component, points, collection_size,
               timestep: str, timeunit: TimeUnit, masks=None):
        """
        @see yac_cdef_field
        """
        from collections.abc import Iterable
        field_id = cython.declare(cython.int)
        if not isinstance(points, Iterable):
            points = [points]
        point_ids_array: cython.const[cython.int][:] = _np.array([p.points_id for p in points], dtype=_np.intc)
        size = sum(p.size for p in points)
        mask_ids_array: cython.const[cython.int][:]
        if masks is None:
            _logger.debug(f"def_field field_name={field_name}, comp_id={comp.comp_id}, point_ids={[p.points_id for p in points]}")
            c.yac_cdef_field(
                field_name.encode(), comp.comp_id,
                cython.address(point_ids_array[0]), len(point_ids_array),
                collection_size, timestep.encode(), TimeUnit(timeunit).value,
                cython.address(field_id))
        else:
            if not isinstance(masks, Iterable):
                masks = [masks]
            mask_ids_array = _np.array([m.mask_id for m in masks], dtype=_np.intc)
            _logger.debug(f"def_field_mask field_name={field_name}, comp_id={comp.comp_id}, point_ids={[p.points_id for p in points]}")
            c.yac_cdef_field_mask(
                field_name.encode(), comp.comp_id,
                cython.address(point_ids_array[0]),
                cython.address(mask_ids_array[0]), len(point_ids_array),
                collection_size, timestep.encode(), TimeUnit(timeunit).value,
                cython.address(field_id))
        _logger.debug(f"field_id={field_id}")
        return Field(field_id, size)

    def test(self):
        """
        @see yac_ctest

        """
        flag = cython.declare(cython.int)
        _logger.debug(f"test field_id={self.field_id}")
        c.yac_ctest(self.field_id, cython.address(flag))
        _logger.debug(f"flag={flag}")
        return flag

    def wait(self):
        """
        @see yac_cwait

        """
        field_id: cython.int = self.field_id
        _logger.debug(f"wait field_id={field_id}")
        with cython.nogil:
            c.yac_cwait(field_id)

    @coroutine
    def wait_coro(self):
        """
        Coroutine. Blocks until the communication is completed.
        """
        while self.test() == 0:
            yield

    @cython.boundscheck(False)
    def get(self, buf: _npt.NDArray[_np.float64] | None = None, asyn=False):
        """
        @see yac_cget_ and variants

        @param[out] buf    receive buffer, if `None` a numpy array of correct size is allocated
        @param[in] asyn    if True the call returns immediately and must be completed
                           with `test` or `wait`

        @returns a tuple `(data, action)`. If no data is to be received
                (i.e. `action` is `Action.NONE` or `Action.OUT_OF_BOUND`),
                `update` is called instead and `data` is `None`.
        """
        info = cython.declare(cython.int)
        ierror = cython.declare(cython.int)
        action = self.action
        if action.update_only:
            self.update()
            return None, action
        if buf is None:
            buf = _np.full(
                (self.collection_size, self.size), _np.nan, dtype=_np.double)
        buf = _np.ascontiguousarray(buf.reshape(self.collection_size, self.size), dtype=_np.double)
        if buf.base is None:
            _logger.warning("get: non-contiguous buffer passed to get. Reallocated memory.")
        buf_view: cython.double[:, ::1] = buf
        field_id: cython.int = self.field_id
        collection_size: cython.int = self.collection_size
        if asyn:
            _logger.debug(f"get_async_ field_id={self.field_id}")
            c.yac_cget_async_(
                field_id, collection_size, cython.address(buf_view[0, 0]),
                cython.address(info), cython.address(ierror))
        else:
            _logger.debug(f"get_ field_id={self.field_id}")
            with cython.nogil:
                c.yac_cget_(
                    field_id, collection_size, cython.address(buf_view[0, 0]),
                    cython.address(info), cython.address(ierror))
        if ierror != 0:
            raise RuntimeError("yac_cget returned error number " + str(ierror))
        _logger.debug(f"info={info}")
        return buf, Action(info)

    async def get_coro(self, buf=None):
        """
        Coroutine. Executes a get operation.

        @see yac_cget_async_

        @param[out] buf    receive buffer, if `None` a numpy array of correct size is allocated
        """
        buf, info = self.get(buf, asyn=True)
        await self.wait_coro()
        return buf, info

    @cython.boundscheck(False)
    def get_raw(self, buf, frac_mask=None, asyn=False):
        """
        @see yac_cget_raw_ and variants

        @param[inout] buf       receive buffer, if `None` a numpy array of correct size is allocated
        @param[inout] frac_mask receive buffer for frac_mask, if `None` a numpy array of correct size is allocated
        @param[in] asyn       if True the call returns immediately and must be completed
                              with `test` or `wait`

        @returns a tuple `(data, frac_mask, action)`. If no data is to be
                received (i.e. `action` is `Action.NONE` or
                `Action.OUT_OF_BOUND`), `update` is called instead and
                `data` and `frac_mask` are `None`.
        """
        info = cython.declare(cython.int)
        ierror = cython.declare(cython.int)
        action = self.action
        if action.update_only:
            self.update()
            return None, None, action
        buf = _np.ascontiguousarray(buf.reshape(self.collection_size, -1), dtype=_np.double)
        if buf.base is None:
            _logger.warning("get: non-contiguous buffer passed to get_raw. Reallocated memory.")
        buf_view: cython.double[:, ::1] = buf
        if frac_mask is not None:
            frac_mask = _np.ascontiguousarray(frac_mask.reshape(self.collection_size, -1), dtype=_np.double)
        if frac_mask is not None and frac_mask.base is None:
            _logger.warning("get: non-contiguous frac_mask buffer passed to get_raw. Reallocated memory.")
        frac_mask_view: cython.double[:, ::1] = frac_mask
        field_id: cython.int = self.field_id
        collection_size: cython.int = self.collection_size
        c.yac_ccheck_src_field_buffer_size(
            field_id, collection_size, buf.shape[1])
        if frac_mask is not None:
            c.yac_ccheck_src_field_buffer_size(
                field_id, collection_size, frac_mask.shape[1])
        if asyn:
            if frac_mask is not None:
                _logger.debug(f"get_raw_frac_async_ field_id={self.field_id}")
                c.yac_cget_raw_frac_async_(
                    field_id, collection_size, cython.address(buf_view[0, 0]),
                    cython.address(frac_mask_view[0, 0]), cython.address(info),
                    cython.address(ierror))
            else:
                _logger.debug(f"get_raw_async_ field_id={self.field_id}")
                c.yac_cget_raw_async_(
                    field_id, collection_size, cython.address(buf_view[0, 0]),
                    cython.address(info), cython.address(ierror))
        else:
            if frac_mask is not None:
                _logger.debug(f"get_raw_frac_ field_id={self.field_id}")
                with cython.nogil:
                    c.yac_cget_raw_frac_(
                        field_id, collection_size,
                        cython.address(buf_view[0, 0]),
                        cython.address(frac_mask_view[0, 0]),
                        cython.address(info), cython.address(ierror))
            else:
                _logger.debug(f"get_raw_ field_id={self.field_id}")
                with cython.nogil:
                    c.yac_cget_raw_(
                        field_id, collection_size,
                        cython.address(buf_view[0, 0]), cython.address(info),
                        cython.address(ierror))
        if ierror != 0:
            raise RuntimeError("yac_cget returned error number " + str(ierror))
        _logger.debug(f"info={info}")
        return buf, frac_mask, Action(info)

    @cython.boundscheck(False)
    def put(self, buf, frac_mask=None):
        """
        @see yac_cput_
        """
        info = cython.declare(cython.int)
        ierror = cython.declare(cython.int)
        buf_view: cython.const[cython.double][:, :, ::1] = _np.ascontiguousarray(buf.reshape(-1, self.collection_size, self.size), dtype=_np.double)
        frac_mask_view: cython.const[cython.double][:, :, ::1]
        field_id: cython.int = self.field_id
        collection_size: cython.int = self.collection_size
        if frac_mask is not None:
            frac_mask_view = _np.ascontiguousarray(
                frac_mask.reshape(-1, self.collection_size, self.size), dtype=_np.double)
            _logger.debug(f"put_frac_ field_id={self.field_id}")
            with cython.nogil:
                c.yac_cput_frac_(
                    field_id, collection_size,
                    cython.cast(cython.p_double, cython.address(buf_view[0, 0, 0])),
                    cython.cast(cython.p_double, cython.address(frac_mask_view[0, 0, 0])),
                    cython.address(info), cython.address(ierror))
        else:
            _logger.debug(f"put_ field_id={self.field_id}")
            with cython.nogil:
                c.yac_cput_(
                    field_id, collection_size,
                    cython.cast(cython.p_double, cython.address(buf_view[0, 0, 0])),
                    cython.address(info), cython.address(ierror))
        if ierror != 0:
            raise RuntimeError("yac_cput returned error number " + str(ierror))
        _logger.debug(f"info={info}")
        return Action(info)

    async def put_coro(self, buf, frac_mask=None):
        """
        Coroutine. Executes a put operation.

        @see yac_cput_
        """
        await self.wait_coro()
        return self.put(buf, frac_mask)

    def update(self):
        """
        @see yac_cupdate
        """
        _logger.debug(f"update field_id={self.field_id}")
        c.yac_cupdate(self.field_id)

    @classmethod
    @cython.boundscheck(False)
    def exchange(
        cls, send_field, recv_field, send_buf,
        recv_buf: _npt.NDArray[_np.float64] | None = None,
        send_frac_mask=None):
        """
        @see yac_cexchange_frac_

        @returns a tuple `(data, send_info, recv_info)`. If no data is to be
                received on the recv side (i.e. `recv_info` is
                `Action.NONE` or `Action.OUT_OF_BOUND`), the send side is
                handled via `put`, `update` is called on the recv side and
                `data` is `None`.
        """
        assert send_field.collection_size == recv_field.collection_size, "exchange can only be used with fields of the same collection_size"
        collection_size: cython.int = send_field.collection_size
        send_info = cython.declare(cython.int)
        recv_info = cython.declare(cython.int)
        ierror = cython.declare(cython.int)
        recv_action = recv_field.action
        if recv_action.update_only:
            recv_field.update()
            send_action = send_field.put(send_buf, send_frac_mask)
            return None, send_action, recv_action
        send_buf_view: cython.const[cython.double][:, :, ::1] = _np.ascontiguousarray(send_buf.reshape(-1, collection_size, send_field.size), dtype=_np.double)
        frac_mask_view: cython.const[cython.double][:, :, ::1]
        if recv_buf is None:
            recv_buf = _np.full(
                (collection_size, recv_field.size), _np.nan, dtype=_np.double)
        recv_buf = _np.ascontiguousarray(recv_buf.reshape(collection_size, recv_field.size), dtype=_np.double)
        recv_buf_view: cython.double[:, ::1] = recv_buf
        send_field_id: cython.int = send_field.field_id
        recv_field_id: cython.int = recv_field.field_id
        if send_frac_mask is None:
            _logger.debug(f"exchange_ with send_field.field_id={send_field.field_id} and recv_field.field_id={recv_field.field_id}")
            with cython.nogil:
                c.yac_cexchange_(
                    send_field_id, recv_field_id, collection_size,
                    cython.cast(cython.p_double, cython.address(send_buf_view[0, 0, 0])),
                    cython.cast(cython.p_double, cython.address(recv_buf_view[0, 0])),
                    cython.address(send_info), cython.address(recv_info),
                    cython.address(ierror))
        else:
            _logger.debug(f"exchange_frac_ with send_field.field_id={send_field.field_id} and recv_field.field_id={recv_field.field_id}")
            frac_mask_view = _np.ascontiguousarray(
                send_frac_mask.reshape(-1, collection_size, send_field.size), dtype=_np.double)
            with cython.nogil:
                c.yac_cexchange_frac_(
                    send_field_id, recv_field_id, collection_size,
                    cython.cast(cython.p_double, cython.address(send_buf_view[0, 0, 0])),
                    cython.cast(cython.p_double, cython.address(frac_mask_view[0, 0, 0])),
                    cython.cast(cython.p_double, cython.address(recv_buf_view[0, 0])),
                    cython.address(send_info), cython.address(recv_info),
                    cython.address(ierror))
        if ierror != 0:
            raise RuntimeError("yac_cexchange_frac_ returned error number " + str(ierror))

        return recv_buf, Action(send_info), Action(recv_info)

    @property
    def name(self):
        """
        @see yac_cget_field_name_from_field_id
        """
        field_name: cython.p_const_char = c.yac_cget_field_name_from_field_id(
                                            self.field_id)
        return bytes(field_name).decode('UTF-8')

    @property
    def grid_name(self):
        """
        @see yac_cget_grid_name_from_field_id
        """
        grid_name: cython.p_const_char = c.yac_cget_grid_name_from_field_id(
                                           self.field_id)
        return bytes(grid_name).decode('UTF-8')

    @property
    def component_name(self):
        """
        @see yac_cget_component_name_from_field_id
        """
        component_name: cython.p_const_char = c.yac_cget_component_name_from_field_id(
                                                self.field_id)
        return bytes(component_name).decode('UTF-8')

    @property
    def role(self):
        """
        @see yac_cget_role_from_field_id
        """
        return ExchangeType(c.yac_cget_role_from_field_id(self.field_id))

    @property
    def timestep(self):
        """
        @see yac_cget_timestep_from_field_id
        """
        timestep: cython.p_const_char = c.yac_cget_timestep_from_field_id(
                                          self.field_id)
        return bytes(timestep).decode('UTF-8') if timestep != cython.NULL else None

    @property
    def collection_size(self):
        """
        @see yac_cget_collection_size_from_field_id
        """
        return c.yac_cget_collection_size_from_field_id(self.field_id)

    @property
    def size(self):
        """
        The size of the corresponding points object
        """
        if self._size is None:
            raise RuntimeError(
                f"The size of field '{self.name}' is unknown. It is only "
                "recorded by Field.create; for a field obtained otherwise "
                "(e.g. YAC.get_field) pass it explicitly, as in "
                "Field(field_id, size=points.size).")
        return self._size

    @property
    def datetime(self):
        """
        @see yac_cget_field_datetime
        """
        dt: cython.p_const_char = c.yac_cget_field_datetime(self.field_id)
        return bytes(dt).decode('UTF-8') if dt != cython.NULL else None

    @property
    def action(self):
        """
        @see yac_cget_action

        Can be checked before calling `get`/`get_raw` to determine whether
        the next call will actually receive data. If it is `Action.NONE` or
        `Action.OUT_OF_BOUND`, `get`/`get_raw` will return `None` instead of
        data and `update` can be called instead.
        """
        action = cython.declare(cython.int)
        c.yac_cget_action(self.field_id, cython.address(action))
        return Action(action)

    def get_raw_interp_weights_data(self):
        """
        @see yac_cget_raw_interp_weights_data

        Returns a dictionary with the corresponding values
        """
        frac_mask_fallback_value = cython.declare(cython.double)
        scaling_factor = cython.declare(cython.double)
        scaling_summand = cython.declare(cython.double)
        num_fixed_values = cython.declare(cython.size_t)
        fixed_values = cython.declare(cython.p_double)
        num_tgt_per_fixed_value = cython.declare(cython.p_size_t)
        tgt_idx_fixed = cython.declare(cython.p_size_t)
        num_wgt_tgt = cython.declare(cython.size_t)
        wgt_tgt_idx = cython.declare(cython.p_size_t)
        num_src_per_tgt = cython.declare(cython.p_size_t)
        weights = cython.declare(cython.p_double)
        src_field_idx = cython.declare(cython.p_size_t)
        src_idx = cython.declare(cython.p_size_t)
        num_src_fields = cython.declare(cython.size_t)
        src_field_buffer_sizes = cython.declare(cython.p_size_t)
        c.yac_cget_raw_interp_weights_data(
            self.field_id, cython.address(frac_mask_fallback_value),
            cython.address(scaling_factor), cython.address(scaling_summand),
            cython.address(num_fixed_values), cython.address(fixed_values),
            cython.address(num_tgt_per_fixed_value),
            cython.address(tgt_idx_fixed), cython.address(num_wgt_tgt),
            cython.address(wgt_tgt_idx), cython.address(num_src_per_tgt),
            cython.address(weights), cython.address(src_field_idx),
            cython.address(src_idx), cython.address(num_src_fields),
            cython.address(src_field_buffer_sizes))

        result = RawInterpWeights(
            frac_mask_fallback_value=frac_mask_fallback_value,
            scaling_factor=scaling_factor,
            scaling_summand=scaling_summand)

        size_t_dtype = _size_t_dtype()

        if num_fixed_values > 0:
            result.fixed_values = _copy_c_buffer(
                cython.cast(cython.p_char, fixed_values), num_fixed_values, _np.double)
            result.num_tgt_per_fixed_value = _copy_c_buffer(
                cython.cast(cython.p_char, num_tgt_per_fixed_value), num_fixed_values, size_t_dtype)
            tgt_idx_fixed_size = _np.sum(result.num_tgt_per_fixed_value)
            result.tgt_idx_fixed = _copy_c_buffer(
                cython.cast(cython.p_char, tgt_idx_fixed), tgt_idx_fixed_size, size_t_dtype)

        if num_wgt_tgt > 0:
            result.wgt_tgt_idx = _copy_c_buffer(
                cython.cast(cython.p_char, wgt_tgt_idx), num_wgt_tgt, size_t_dtype)
            result.num_src_per_tgt = _copy_c_buffer(
                cython.cast(cython.p_char, num_src_per_tgt), num_wgt_tgt, size_t_dtype)
            num_weights = _np.sum(result.num_src_per_tgt)
            result.weights = _copy_c_buffer(
                cython.cast(cython.p_char, weights), num_weights, _np.double)
            result.src_field_idx = _copy_c_buffer(
                cython.cast(cython.p_char, src_field_idx), num_weights, size_t_dtype)
            result.src_idx = _copy_c_buffer(
                cython.cast(cython.p_char, src_idx), num_weights, size_t_dtype)

        if num_src_fields > 0:
            result.src_field_buffer_sizes = _copy_c_buffer(
                cython.cast(cython.p_char, src_field_buffer_sizes), num_src_fields, size_t_dtype)

        free(fixed_values)
        free(num_tgt_per_fixed_value)
        free(tgt_idx_fixed)
        free(wgt_tgt_idx)
        free(num_src_per_tgt)
        free(weights)
        free(src_field_idx)
        free(src_idx)
        free(src_field_buffer_sizes)
        return result

    def get_raw_interp_weights_data_csr(self):
        """
        @see yac_cget_raw_interp_weights_data

        Returns a dictionary with the corresponding values
        """
        frac_mask_fallback_value = cython.declare(cython.double)
        scaling_factor = cython.declare(cython.double)
        scaling_summand = cython.declare(cython.double)
        num_fixed_values = cython.declare(cython.size_t)
        fixed_values = cython.declare(cython.p_double)
        num_tgt_per_fixed_value = cython.declare(cython.p_size_t)
        tgt_idx_fixed = cython.declare(cython.p_size_t)
        src_indptr = cython.declare(cython.p_size_t)
        weights = cython.declare(cython.p_double)
        src_field_idx = cython.declare(cython.p_size_t)
        src_idx = cython.declare(cython.p_size_t)
        num_src_fields = cython.declare(cython.size_t)
        src_field_buffer_sizes = cython.declare(cython.p_size_t)
        c.yac_cget_raw_interp_weights_data_csr(
            self.field_id, cython.address(frac_mask_fallback_value),
            cython.address(scaling_factor), cython.address(scaling_summand),
            cython.address(num_fixed_values), cython.address(fixed_values),
            cython.address(num_tgt_per_fixed_value),
            cython.address(tgt_idx_fixed), cython.address(src_indptr),
            cython.address(weights), cython.address(src_field_idx),
            cython.address(src_idx), cython.address(num_src_fields),
            cython.address(src_field_buffer_sizes))

        result = RawInterpWeightsCSR(
            frac_mask_fallback_value=frac_mask_fallback_value,
            scaling_factor=scaling_factor,
            scaling_summand=scaling_summand)

        size_t_dtype = _size_t_dtype()

        if num_fixed_values > 0:
            result.fixed_values = _copy_c_buffer(
                cython.cast(cython.p_char, fixed_values), num_fixed_values, _np.double)
            result.num_tgt_per_fixed_value = _copy_c_buffer(
                cython.cast(cython.p_char, num_tgt_per_fixed_value), num_fixed_values, size_t_dtype)
            tgt_idx_fixed_size = _np.sum(result.num_tgt_per_fixed_value)
            result.tgt_idx_fixed = _copy_c_buffer(
                cython.cast(cython.p_char, tgt_idx_fixed), tgt_idx_fixed_size, size_t_dtype)

        result.src_indptr = _copy_c_buffer(
            cython.cast(cython.p_char, src_indptr), self.size + 1, size_t_dtype)
        num_weights = result.src_indptr[-1]
        result.weights = _copy_c_buffer(
            cython.cast(cython.p_char, weights), num_weights, _np.double)
        result.src_field_idx = _copy_c_buffer(
            cython.cast(cython.p_char, src_field_idx), num_weights, size_t_dtype)
        result.src_idx = _copy_c_buffer(
            cython.cast(cython.p_char, src_idx), num_weights, size_t_dtype)

        if num_src_fields > 0:
            result.src_field_buffer_sizes = _copy_c_buffer(
                cython.cast(cython.p_char, src_field_buffer_sizes), num_src_fields, size_t_dtype)

        free(fixed_values)
        free(num_tgt_per_fixed_value)
        free(tgt_idx_fixed)
        free(src_indptr)
        free(weights)
        free(src_field_idx)
        free(src_idx)
        free(src_field_buffer_sizes)
        return result


@dataclass
class RawInterpWeights:
    frac_mask_fallback_value: float
    scaling_factor: float
    scaling_summand: float
    fixed_values: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.float64))
    num_tgt_per_fixed_value: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    tgt_idx_fixed: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    wgt_tgt_idx: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    num_src_per_tgt: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    weights: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.float64))
    src_field_idx: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    src_idx: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    src_field_buffer_sizes: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))


@dataclass
class RawInterpWeightsCSR:
    frac_mask_fallback_value: float
    scaling_factor: float
    scaling_summand: float
    fixed_values: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.float64))
    num_tgt_per_fixed_value: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    tgt_idx_fixed: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    src_indptr: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    weights: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.float64))
    src_field_idx: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    src_idx: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))
    src_field_buffer_sizes: _np.ndarray = field(default_factory=lambda: _np.empty(shape=[0], dtype=_np.uintp))


class InterpolationStack:
    def __init__(self):
        """
        @see yac_cget_interp_stack_config
        """
        interp_stack_config_id = cython.declare(cython.int)
        _logger.debug("get_interp_stack_config")
        c.yac_cget_interp_stack_config(cython.address(interp_stack_config_id))
        _logger.debug(f"interp_stack_config_id={interp_stack_config_id}")
        self.interp_stack_id = interp_stack_config_id

    @classmethod
    def from_string_yaml(cls, interp_stack_string: str):
        interp_stack = cls.__new__(cls)
        interp_stack_config_id = cython.declare(cython.int)
        _logger.debug(f"get_interp_stack_config_from_string_yaml: interp_stack_string={interp_stack_string}")
        c.yac_cget_interp_stack_config_from_string_yaml(
            interp_stack_string.encode(),
            cython.address(interp_stack_config_id))
        _logger.debug(f"interp_stack_config_id_from_string_yaml={interp_stack_config_id}")
        interp_stack.interp_stack_id = interp_stack_config_id
        return interp_stack

    @classmethod
    def from_string_json(cls, interp_stack_string: str):
        interp_stack = cls.__new__(cls)
        interp_stack_config_id = cython.declare(cython.int)
        _logger.debug(f"get_interp_stack_config_from_string_json: interp_stack_string={interp_stack_string}")
        c.yac_cget_interp_stack_config_from_string_json(
            interp_stack_string.encode(),
            cython.address(interp_stack_config_id))
        _logger.debug(f"interp_stack_config_id_from_string_json={interp_stack_config_id}")
        interp_stack.interp_stack_id = interp_stack_config_id
        return interp_stack

    def add_average(self,
                    reduction_type: AverageReductionType = AverageReductionType.AVG_ARITHMETIC,
                    partial_coverage: bool = False):
        """
        @see yac_cadd_interp_stack_config_average
        """
        _logger.debug(f"add_interp_stack_config_average interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_average(
            self.interp_stack_id, AverageReductionType(reduction_type).value,
            partial_coverage)

    def add_ncc(self,
                reduction_type: NCCReductionType = NCCReductionType.AVG,
                partial_coverage: bool = False):
        """
        @see yac_cadd_interp_stack_config_ncc
        """
        _logger.debug(f"add_interp_stack_config_ncc interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_ncc(
            self.interp_stack_id, NCCReductionType(reduction_type).value,
            partial_coverage)

    def add_nnn(self,
                reduction_type: NNNReductionType = NNNReductionType.AVG,
                n: int = 1,
                max_search_distance: _np.float64 = 0.0,
                scale: _np.float64 = 1.0):
        """
        @see yac_cadd_interp_stack_config_nnn
        """
        _logger.debug(f"add_interp_stack_config_nnn interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_nnn(
            self.interp_stack_id, NNNReductionType(reduction_type).value, n,
            max_search_distance, scale)

    def add_dnn(self,
                reduction_type: DNNReductionType = DNNReductionType.DIST,
                search_distance_type: DNNSearchDistanceType = DNNSearchDistanceType.CELL_AREA,
                search_distance: _np.float64 = 1.0,
                scale: _np.float64 = 0.0):
        """
        @see yac_cadd_interp_stack_config_dnn
        """
        _logger.debug(f"add_interp_stack_config_dnn interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_dnn(
            self.interp_stack_id, DNNReductionType(reduction_type).value,
            DNNSearchDistanceType(search_distance_type).value, search_distance,
            scale)

    def add_rbf(self,
                n: int = 9,
                max_search_distance: _np.float64 = 0.0,
                scale: _np.float64 = 1.487973e+01):
        """
        @see yac_cadd_interp_stack_config_rbf
        """
        _logger.debug(f"add_interp_stack_config_rbf interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_rbf(
            self.interp_stack_id, n, max_search_distance, scale)

    def add_conservative(self,
                         order: int = 1,
                         enforced_conserv: bool = False,
                         partial_coverage: bool = False,
                         normalisation: ConservNormalizationType = ConservNormalizationType.DESTAREA):
        """
        @see yac_cadd_interp_stack_config_conservative
        """
        _logger.debug(f"add_interp_stack_config_conservative interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_conservative(
            self.interp_stack_id, order, enforced_conserv, partial_coverage,
            ConservNormalizationType(normalisation).value)

    def add_spmap(self,
                  spread_distance: _np.float64 = 0.0,
                  max_search_distance: _np.float64 = 0.0,
                  weight_type: SPMAPWeightType = SPMAPWeightType.AVG,
                  scale_type: SPMAPScaleType = SPMAPScaleType.NONE,
                  src_sphere_radius: _np.float64 = 1.0,
                  src_filename: str = None,
                  src_varname: str = None,
                  src_min_global_id: int = 0,
                  tgt_sphere_radius: _np.float64 = 1.0,
                  tgt_filename: str = None,
                  tgt_varname: str = None,
                  tgt_min_global_id: int = 0):
        """
        @see yac_cadd_interp_stack_config_spmap
        """
        _logger.debug(f"add_interp_stack_config_spmap interp_stack_id={self.interp_stack_id}")
        src_filename_ptr: cython.p_char
        if src_filename is None:
            src_filename_ptr = cython.NULL
        else:
            src_filename_bytes = src_filename.encode()
            src_filename_ptr = src_filename_bytes
        src_varname_ptr: cython.p_char
        if src_varname is None:
            src_varname_ptr = cython.NULL
        else:
            src_varname_bytes = src_varname.encode()
            src_varname_ptr = src_varname_bytes
        tgt_filename_ptr: cython.p_char
        if tgt_filename is None:
            tgt_filename_ptr = cython.NULL
        else:
            tgt_filename_bytes = tgt_filename.encode()
            tgt_filename_ptr = tgt_filename_bytes
        tgt_varname_ptr: cython.p_char
        if tgt_varname is None:
            tgt_varname_ptr = cython.NULL
        else:
            tgt_varname_bytes = tgt_varname.encode()
            tgt_varname_ptr = tgt_varname_bytes
        c.yac_cadd_interp_stack_config_spmap(
            self.interp_stack_id, spread_distance, max_search_distance,
            SPMAPWeightType(weight_type).value,
            SPMAPScaleType(scale_type).value, src_sphere_radius,
            src_filename_ptr, src_varname_ptr, src_min_global_id,
            tgt_sphere_radius, tgt_filename_ptr, tgt_varname_ptr,
            tgt_min_global_id)

    def add_hcsbb(self):
        """
        @see yac_cadd_interp_stack_config_hcsbb
        """
        _logger.debug(f"add_interp_stack_config_hcsbb interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_hcsbb(self.interp_stack_id)

    def add_user_file(self,
                      filename: str,
                      on_missing_file: UserFileOnMissingFile = UserFileOnMissingFile.ERROR,
                      on_success: UserFileOnSuccess = UserFileOnSuccess.CONT):
        """
        @see yac_cadd_interp_stack_config_user_file
        """
        _logger.debug(f"add_interp_stack_config_user_file interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_user_file_2(
            self.interp_stack_id,
            filename.encode(),
            UserFileOnMissingFile(on_missing_file).value,
            UserFileOnSuccess(on_success).value)

    def add_fixed(self, value: _np.float64 = _np.finfo(_np.double).max):
        """
        @see yac_cadd_interp_stack_config_fixed
        """
        _logger.debug(f"add_interp_stack_config_fixed interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_fixed(self.interp_stack_id, value)

    def add_check(self,
                  constructor_key: str,
                  do_search_key: str):
        """
        @see yac_cadd_interp_stack_config_check
        """
        _logger.debug(f"add_interp_stack_config_check interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_check(
            self.interp_stack_id, constructor_key.encode(),
            do_search_key.encode())

    def add_creep(self,
                  creep_distance: int = -1):
        """
        @see yac_cadd_interp_stack_config_creep
        """
        _logger.debug(f"add_interp_stack_config_creep interp_stack_id={self.interp_stack_id}")
        c.yac_cadd_interp_stack_config_creep(self.interp_stack_id, creep_distance)

    def __del__(self):
        """
        @see yac_cfree_interp_stack_config
        """
        _logger.debug(f"free_interp_stack_config interp_stack_id={self.interp_stack_id}")
        c.yac_cfree_interp_stack_config(self.interp_stack_id)


def version():
    """
    @see yac_cget_version
    """
    return bytes(c.yac_cget_version()).decode('UTF-8')


def mpi_handshake_group_name():
    """
    @see yac_cget_mpi_handshake_group_name
    """
    return bytes(c.yac_cget_mpi_handshake_group_name()).decode('UTF-8')


def _python_stack(limit=None):
    """
    Returns the stack of the Python caller, innermost frame last, or an empty
    stack if there is no Python caller, as in sys.excepthook.

    A function compiled by Cython has no frame of its own: the innermost
    frame is the one of its caller.
    """
    try:
        return traceback.extract_stack(sys._getframe(), limit=limit)
    except (
        ValueError,  # Python <= 3.14: no frame
        AttributeError,  # Python >= 3.15: a frame without code
    ):
        return traceback.StackSummary()


def abort(error):
    """
    @see yac_abort_with_handler

    Ends the run because of the exception `error` through the current abort
    handler, and does not return. Reports the type and text of `error` at the
    file and line where it was raised, or at the caller if it was not raised.
    Prints neither the traceback of `error` nor the stack of the caller:
    reporting is up to the caller.

    To end the run, raise an exception: inside `with YAC()`, or uncaught, it
    ends the run in the same way and the traceback is printed. Use this
    function in code that has handled the exception itself and must still end
    the run.
    """
    _abort(type(error), error, error.__traceback__)


def _exception_message(typ: type[BaseException],
                       value: BaseException | None) -> str:
    """
    Returns the type and text of an exception, as in the last line of its
    traceback, or only the type if `value` is `None`.
    """
    if value is None:
        return typ.__name__
    try:
        text = str(value)
    except Exception:
        text = "<exception str() failed>"
    return f"{typ.__name__}: {text}"


def _exception_origin(tb: TracebackType | None) -> tuple[str, int]:
    """
    Returns the file and line where an exception was raised, or those of the
    caller if `tb` is `None`.
    """
    if tb is None:
        # The caller; there is none when Python calls sys.excepthook.
        stack = _python_stack(limit=1)
        origin = stack[-1] if stack else None
    else:
        origin = traceback.extract_tb(tb)[-1]
    if origin is None:
        return "<unknown>", 0
    return origin.filename, origin.lineno or 0


def _abort(typ: type[BaseException], value: BaseException | None,
           tb: TracebackType | None):
    """
    Ends the run like abort, for an exception given as in sys.excepthook.

    @param[in] typ    type of the exception
    @param[in] value  the exception, or `None`; then only `typ` is reported
    @param[in] tb     traceback of the exception, or `None`; then the
                      exception is reported at the caller
    """
    message = _exception_message(typ, value)
    source, line = _exception_origin(tb)
    # The handler that the bindings install prints the Python stack for
    # errors detected in C; for an exception, the handler it replaced is used.
    handler = cython.declare(c.yac_abort_func)
    handler = c.yac_get_abort_handler()
    if handler == yac_python_abort:
        handler = _prev_abort_func
    # Skipping yac_python_abort also skips its flush.
    _flush_python_streams()
    # The run must end even if the report cannot be encoded as it is.
    c.yac_abort_with_handler(
        handler,
        message.encode(errors="backslashreplace"),
        source.encode(errors="backslashreplace"), line)


if c.Py_AtExit(c.yac_cfinalize) < 0:
    print(
        b"WARNING: %s\n",
        b"could not register yac_cfinalize with Py_AtExit()",
    )

_prev_abort_func = cython.declare(c.yac_abort_func)
_prev_abort_func = c.yac_get_abort_handler()


def _flush_python_streams():
    """
    Flushes sys.stdout and sys.stderr. An abort ends the process without
    flushing them, so that buffered output would be lost.
    """
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.flush()
        except Exception:
            pass  # a missing or closed stream must not stop the abort


@cython.cfunc
@cython.with_gil
@cython.exceptval(check=False)
def yac_python_abort(
    comm: c.MPI_Comm,
    msg: cython.p_const_char, source: cython.p_const_char,
    line: cython.int) -> cython.void:
    # Prints the Python stack that led to an error detected in C. Exceptions
    # in Python must not end the run through this handler; _abort skips it.
    traceback.print_list(_python_stack())
    _flush_python_streams()
    _prev_abort_func(comm, msg, source, line)


c.yac_set_abort_handler(yac_python_abort)


# The hooks installed before the bindings, which report the exception
_prev_excepthook = sys.excepthook
_prev_threading_excepthook = threading.excepthook


def _yac_excepthook(typ: type[BaseException], value: BaseException,
                    tb: TracebackType | None):
    try:
        _prev_excepthook(typ, value, tb)
    finally:
        _abort(typ, value, tb)


sys.excepthook = _yac_excepthook


def _yac_threading_excepthook(args: threading.ExceptHookArgs):
    try:
        _prev_threading_excepthook(args)
    finally:
        # sys.exit in a thread ends only that thread: no abort needed.
        if not issubclass(args.exc_type, SystemExit):
            _abort(args.exc_type, args.exc_value, args.exc_traceback)


threading.excepthook = _yac_threading_excepthook
