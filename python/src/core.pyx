# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import numpy as _np
from enum import Enum
from libc.stdint cimport SIZE_MAX

cdef import from "<mpi.h>" nogil:
  ctypedef struct _mpi_comm_t
  ctypedef _mpi_comm_t* MPI_Comm
  MPI_Comm MPI_COMM_WORLD

cdef extern from "yac_types.h":
    ctypedef int yac_int;  ### using int here is ok. In the C-File the actual typedef is used

cdef extern from "location.h":
    enum yac_location:
        YAC_LOC_CELL
        YAC_LOC_CORNER
        YAC_LOC_EDGE
        YAC_LOC_UNDEFINED

class Location(Enum):
    CELL = yac_location.YAC_LOC_CELL
    CORNER = yac_location.YAC_LOC_CORNER
    EDGE = yac_location.YAC_LOC_EDGE
    UNDEFINED = yac_location.YAC_LOC_UNDEFINED

cdef extern from "interp_method_nnn.h":
    enum yac_interp_nnn_weight_type:
        YAC_INTERP_NNN_AVG #< average of n source points
        YAC_INTERP_NNN_DIST #< distance weighted average of n source points
        YAC_INTERP_NNN_GAUSS #< distance with Gauss weights of n source points
        YAC_INTERP_NNN_RBF #< radial basis functions
        YAC_INTERP_NNN_ZERO #< all weights are set to zero

class NNNWeightType(Enum):
    AVG = yac_interp_nnn_weight_type.YAC_INTERP_NNN_AVG
    DIST = yac_interp_nnn_weight_type.YAC_INTERP_NNN_DIST
    GAUSS = yac_interp_nnn_weight_type.YAC_INTERP_NNN_GAUSS
    RBF = yac_interp_nnn_weight_type.YAC_INTERP_NNN_RBF
    ZERO = yac_interp_nnn_weight_type.YAC_INTERP_NNN_ZERO

cdef extern from "basic_grid.h":
    struct yac_basic_grid:
        pass
    struct yac_interp_field:
        yac_location location
        size_t coordinates_idx
        size_t masks_idx
    yac_basic_grid * yac_basic_grid_reg_2d_new(
        const char * name, size_t nbr_vertices[2], int cyclic[2],
        double *lon_vertices, double *lat_vertices)
    void yac_basic_grid_to_file_parallel(
        yac_basic_grid * grid,
        const char * filename,
        MPI_Comm comm)
    void yac_basic_grid_delete(yac_basic_grid * grid);

cdef extern from "read_scrip_grid.h":
    yac_basic_grid * yac_read_scrip_basic_grid(
        const char * grid_filename, const char * mask_filename,
        const char * grid_name, int valid_mask_value, const char * name,
        int use_ll_edges, size_t * cell_coord_idx,
        size_t ** duplicated_cell_idx, yac_int ** orig_cell_global_ids,
        size_t * nbr_duplicated_cells);

cdef extern from "dist_grid.h":
    struct yac_dist_grid_pair:
        pass
    yac_dist_grid_pair * yac_dist_grid_pair_new(
        yac_basic_grid * grid_a, yac_basic_grid * grid_b,
        MPI_Comm comm);
    void yac_dist_grid_pair_delete(yac_dist_grid_pair * grid_pair);

cdef extern from "interp_grid.h":
    struct yac_interp_grid:
        pass
    yac_interp_grid * yac_interp_grid_new(
        yac_dist_grid_pair * grid_pair,
        const char * src_grid_name, const char * tgt_grid_name,
        size_t num_src_fields, const yac_interp_field * src_fields,
        const yac_interp_field tgt_field);
    void yac_interp_grid_delete(yac_interp_grid * interp_grid);

cdef extern from "interp_method.h":
    struct interp_method:
        pass
    yac_interp_weights * yac_interp_method_do_search(
        interp_method ** method, yac_interp_grid * grid);
    void yac_interp_method_delete(interp_method ** method);

cdef extern from "interp_stack_config.h":
    struct yac_interp_stack_config:
        pass
    struct yac_interp_method:
        pass
    yac_interp_stack_config * yac_interp_stack_config_new();
    void yac_interp_stack_config_delete(
        yac_interp_stack_config * interp_stack_config);
    void yac_interp_stack_config_add_nnn(
        yac_interp_stack_config * interp_stack_config,
        yac_interp_nnn_weight_type type, size_t n,
        double max_search_distance, double scale);
    interp_method ** yac_interp_stack_config_generate(
        yac_interp_stack_config * interp_stack);

cdef extern from "interp_weights.h":
    struct yac_interp_weights:
        pass
    enum yac_weight_file_on_existing:
        YAC_WEIGHT_FILE_ERROR
        YAC_WEIGHT_FILE_KEEP
        YAC_WEIGHT_FILE_OVERWRITE
        YAC_WEIGHT_FILE_UNDEFINED
    void yac_interp_weights_write_to_file(
        yac_interp_weights * weights, const char * filename,
        const char * src_grid_name, const char * tgt_grid_name,
        size_t src_grid_size, size_t tgt_grid_size,
        yac_weight_file_on_existing on_existing);

class WeightFileOnExisting(Enum):
    ERROR = yac_weight_file_on_existing.YAC_WEIGHT_FILE_ERROR
    KEEP = yac_weight_file_on_existing.YAC_WEIGHT_FILE_KEEP
    OVERWRITE = yac_weight_file_on_existing.YAC_WEIGHT_FILE_OVERWRITE
    UNDEFINED = yac_weight_file_on_existing.YAC_WEIGHT_FILE_UNDEFINED

cdef extern from "yac_mpi.h":
   void yac_yaxt_init(MPI_Comm comm);

yac_yaxt_init(MPI_COMM_WORLD); # TODO: make the comm configurable

cdef class BasicGrid:
    cdef yac_basic_grid* _ptr;

    def __init__(self, yac_basic_grid_ptr):
        raise TypeError("This class cannot be instantiated directly.")

    def __dealloc__(self):
        yac_basic_grid_delete(self._ptr)

    @staticmethod
    cdef BasicGrid from_ptr(yac_basic_grid* basic_grid_ptr):
        cdef BasicGrid basic_grid = BasicGrid.__new__(BasicGrid)
        basic_grid._ptr = basic_grid_ptr
        return basic_grid

    def to_file(self, filename):
        yac_basic_grid_to_file_parallel(self._ptr,
                                        filename.encode(),
                                        MPI_COMM_WORLD);

    @classmethod
    def read_scrip(cls,
                   grid_filename,
                   mask_filename,
                   grid_name,
                   name,
                   valid_mask_value = 1,
                   use_ll_edges = False,
                   ):
        cdef size_t cell_coord_idx;
        cdef size_t* duplicated_cell_idx;
        cdef yac_int* orig_cell_global_ids;
        cdef size_t nbr_duplicated_cells;
        cdef yac_basic_grid * yac_basic_grid;
        yac_basic_grid = yac_read_scrip_basic_grid(
            grid_filename.encode(),
            mask_filename.encode(),
            grid_name.encode(),
            valid_mask_value,
            name.encode(),
            use_ll_edges,
            &cell_coord_idx,
            &duplicated_cell_idx,
            &orig_cell_global_ids,
            &nbr_duplicated_cells);
        return BasicGrid.from_ptr(yac_basic_grid)

    @classmethod
    def reg_2d_new(self, name, lon_vertices, lat_vertices, cyclic = [False, False]):
        cdef const double[::1] x = _np.ascontiguousarray(lon_vertices, dtype=_np.double)
        cdef const double[::1] y = _np.ascontiguousarray(lat_vertices, dtype=_np.double)
        cdef int[2] cyclic_view = cyclic
        yac_basic_grid = yac_basic_grid_reg_2d_new(
            name.encode(), [len(x), len(y)], cyclic_view,
            <double*>&x[0], <double*>&y[0])
        return BasicGrid.from_ptr(yac_basic_grid)

cdef class InterpField:
    cdef yac_interp_field _interp_field;

    def __init__(self,
                 location,
                 coordinates_idx,
                 masks_idx = SIZE_MAX):
        self._interp_field.location = location.value
        self._interp_field.coordinates_idx = SIZE_MAX#coordinates_idx
        self._interp_field.masks_idx = SIZE_MAX#masks_idx

cdef class DistGridPair:
    cdef yac_dist_grid_pair* _ptr

    def __init__(self, grid_a : BasicGrid, grid_b : BasicGrid):
        self._ptr = yac_dist_grid_pair_new(
            grid_a._ptr, grid_b._ptr,
            MPI_COMM_WORLD);

    def __del__(self):
        yac_dist_grid_pair_delete(self._ptr);

cdef class InterpGrid:
    cdef yac_interp_grid* _ptr
    def __init__(self,
                 grid_pair : DistGridPair,
                 src_grid_name : str,
                 tgt_grid_name : str,
                 src_fields : InterpField,  # TODO: support multiple src_fields
                 tgt_field : InterpField):
        self._ptr = yac_interp_grid_new(grid_pair._ptr,
            src_grid_name.encode(), tgt_grid_name.encode(),
            1, &src_fields._interp_field,
            tgt_field._interp_field);

    def __del__(self):
        yac_interp_grid_delete(self._ptr)

cdef class InterpStackConfig:
    cdef yac_interp_stack_config* _ptr
    def __init__(self):
        self._ptr = yac_interp_stack_config_new()

    def __del__(self):
        yac_interp_stack_config_delete(self._ptr);

    def add(self, method, *args, **kwargs):
        globals()["yac_interp_stack_config_add_"+method](*args, **kwargs)

    def add_nnn(self,
                n : int = 1,
                nnn_type : NNNWeightType = NNNWeightType.AVG,
                max_search_distance: float = 0.0 ,
                scale : float = 1.0,
                ):
        yac_interp_stack_config_add_nnn(
            self._ptr, nnn_type.value, n, max_search_distance, scale);

cdef class InterpStack:
    cdef interp_method ** _ptr;

    def __init__(self, config : InterpStackConfig):
        self._ptr = yac_interp_stack_config_generate(config._ptr);

    def __del__(self):
        yac_interp_method_delete(self._ptr)

cdef class InterpWeights:
    cdef yac_interp_weights* _ptr;
    def __init__(self):
        raise TypeError("This class cannot be instantiated directly.")

    @staticmethod
    cdef InterpWeights from_ptr(yac_interp_weights* interp_weights_ptr):
        cdef InterpWeights interp_weights = InterpWeights.__new__(InterpWeights)
        interp_weights._ptr = interp_weights_ptr
        return interp_weights

    def write_to_file(self,
                      filename,
                      src_grid_name,
                      tgt_grid_name,
                      src_grid_size,
                      tgt_grid_size,
                      on_existing = WeightFileOnExisting.ERROR
                      ):
        yac_interp_weights_write_to_file(
            self._ptr,
            filename.encode(),
            src_grid_name.encode(),
            tgt_grid_name.encode(),
            src_grid_size, tgt_grid_size,
            on_existing.value);

def do_search(interp_stack : InterpStack, interp_grid : InterpGrid):
    cdef yac_interp_weights * w = yac_interp_method_do_search(
        interp_stack._ptr, interp_grid._ptr);
    return InterpWeights.from_ptr(w)

class Interpolation:
    def __init__(self):
        pass

    def apply(self, src_data, tgt_data):
        pass
