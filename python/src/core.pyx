# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import numpy as _np
from libc.stdint cimport SIZE_MAX
from cython cimport view
from libc.stdlib cimport malloc, free


cdef import from "<mpi.h>" nogil:
  ctypedef struct _mpi_comm_t
  ctypedef _mpi_comm_t* MPI_Comm
  MPI_Comm MPI_COMM_WORLD

cdef extern from "yac_types.h":
    ctypedef int yac_int;  ### using int here is ok. In the C-File the actual typedef is used

cdef extern from "location.h":
    cpdef enum yac_location:
        YAC_LOC_CELL
        YAC_LOC_CORNER
        YAC_LOC_EDGE
        YAC_LOC_UNDEFINED

cdef extern from "interp_method_nnn.h":
    cpdef enum yac_interp_nnn_weight_type:
        YAC_INTERP_NNN_AVG #< average of n source points
        YAC_INTERP_NNN_DIST #< distance weighted average of n source points
        YAC_INTERP_NNN_GAUSS #< distance with Gauss weights of n source points
        YAC_INTERP_NNN_RBF #< radial basis functions
        YAC_INTERP_NNN_ZERO #< all weights are set to zero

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
    const char * yac_basic_grid_get_name(yac_basic_grid * grid);
    size_t yac_basic_grid_get_data_size(yac_basic_grid * grid, yac_location location);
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

cdef extern from "interpolation.h":
    struct yac_interpolation:
        pass
    const double YAC_FRAC_MASK_UNDEF;
    void yac_interpolation_execute_frac(
        yac_interpolation * interp, double *** src_fields,
        double *** src_frac_masks, double ** tgt_field);

cdef extern from "interp_weights.h":
    struct yac_interp_weights:
        pass

    cpdef enum yac_weight_file_on_existing:
        YAC_WEIGHT_FILE_ERROR
        YAC_WEIGHT_FILE_KEEP
        YAC_WEIGHT_FILE_OVERWRITE
        YAC_WEIGHT_FILE_UNDEFINED

    cpdef enum yac_interp_weights_reorder_type:
        YAC_MAPPING_ON_SRC
        YAC_MAPPING_ON_TGT

    void yac_interp_weights_write_to_file(
        yac_interp_weights * weights, const char * filename,
        const char * src_grid_name, const char * tgt_grid_name,
        size_t src_grid_size, size_t tgt_grid_size,
        yac_weight_file_on_existing on_existing);

    yac_interpolation * yac_interp_weights_get_interpolation(
        yac_interp_weights * weights,
        yac_interp_weights_reorder_type reorder,
        size_t collection_size, double frac_mask_fallback_value,
        double scaling_factor, double scaling_summand,
        const char * yaxt_exchanger_name);


cdef extern from "yac_mpi.h":
   void yac_yaxt_init(MPI_Comm comm);


### Initialization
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

    @property
    def name(self):
        cdef const char * _name = yac_basic_grid_get_name(self._ptr);
        return bytes.decode(_name)

    def get_size(self, location : yac_location):
        return yac_basic_grid_get_data_size(self._ptr, location);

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

    @property
    def location(self):
        return self._interp_field.location

cdef class DistGridPair:
    cdef yac_dist_grid_pair* _ptr
    cdef BasicGrid _grid_a
    cdef BasicGrid _grid_b

    def __init__(self, grid_a : BasicGrid, grid_b : BasicGrid):
        self._ptr = yac_dist_grid_pair_new(
            grid_a._ptr, grid_b._ptr,
            MPI_COMM_WORLD);
        self._grid_a = grid_a
        self._grid_b = grid_b

    def __del__(self):
        yac_dist_grid_pair_delete(self._ptr);

cdef class InterpGrid:
    cdef yac_interp_grid* _ptr
    cdef InterpField _src_field
    cdef InterpField _tgt_field
    cdef BasicGrid _src_grid
    cdef BasicGrid _tgt_grid

    def __init__(self,
                 grid_pair : DistGridPair,
                 src_grid_name : str,
                 tgt_grid_name : str,
                 src_field : InterpField,  # TODO: support multiple src_fields
                 tgt_field : InterpField):
        self._ptr = yac_interp_grid_new(grid_pair._ptr,
            src_grid_name.encode(), tgt_grid_name.encode(),
            1, &src_field._interp_field,
            tgt_field._interp_field);
        self._src_field = src_field
        self._tgt_field = tgt_field
        if src_grid_name == grid_pair._grid_a.name and tgt_grid_name == grid_pair._grid_b.name:
            self._src_grid = grid_pair._grid_a
            self._tgt_grid = grid_pair._grid_b
        elif tgt_grid_name == grid_pair._grid_a.name and src_grid_name == grid_pair._grid_b.name:
            self._src_grid = grid_pair._grid_b
            self._tgt_grid = grid_pair._grid_a
        else:
            raise RuntimeError("Invalid grid name combination.")

    def __del__(self):
        yac_interp_grid_delete(self._ptr)

cdef class InterpolationStack:
    cdef yac_interp_stack_config* _ptr
    def __init__(self):
        self._ptr = yac_interp_stack_config_new()

    def __del__(self):
        yac_interp_stack_config_delete(self._ptr);

    def add_nnn(self,
                n : int = 1,
                nnn_type : yac_interp_nnn_weight_type = YAC_INTERP_NNN_AVG,
                max_search_distance: float = 0.0 ,
                scale : float = 1.0,
                ):
        yac_interp_stack_config_add_nnn(
            self._ptr, nnn_type, n, max_search_distance, scale);

cdef class InterpWeights:
    cdef yac_interp_weights* _ptr;
    cdef InterpGrid _interp_grid;

    def __init__(self):
        raise TypeError("This class cannot be instantiated directly.")

    @staticmethod
    cdef InterpWeights from_ptr(yac_interp_weights* interp_weights_ptr, interp_grid):
        cdef InterpWeights interp_weights = InterpWeights.__new__(InterpWeights)
        interp_weights._ptr = interp_weights_ptr
        interp_weights._interp_grid = interp_grid
        return interp_weights

    def write_to_file(self,
                      filename,
                      on_existing = YAC_WEIGHT_FILE_ERROR
                      ):
        src_loc = self._interp_grid._src_field.location
        num_src_points = self._interp_grid._src_grid.get_size(src_loc)
        tgt_loc = self._interp_grid._tgt_field.location
        num_tgt_points = self._interp_grid._tgt_grid.get_size(tgt_loc)
        yac_interp_weights_write_to_file(
            self._ptr,
            filename.encode(),
            self._interp_grid._src_grid.name.encode(),
            self._interp_grid._tgt_grid.name.encode(),
            num_src_points,
            num_tgt_points,
            on_existing.value);

    def get_interpolation(self,
                          reorder : yac_interp_weights_reorder_type = YAC_MAPPING_ON_SRC,
                          collection_size : int = 1,
                          frac_mask_fallback_value : float = YAC_FRAC_MASK_UNDEF,
                          scaling_factor : float = 1.0,
                          scaling_summand : float = 0.0,
                          yaxt_exchanger_name : str | None = None):
        cdef const char* _yaxt_exchanger_name = NULL
        if yaxt_exchanger_name is not None:
            yaxt_exchanger_name_bytes = yaxt_exchanger_name.encode()
            _yaxt_exchanger_name = yaxt_exchanger_name_bytes
        cdef yac_interpolation * interp_ptr = yac_interp_weights_get_interpolation(
            self._ptr, reorder, collection_size, frac_mask_fallback_value,
            scaling_factor, scaling_summand, _yaxt_exchanger_name);
        return Interpolation.from_ptr(interp_ptr, self._interp_grid, collection_size)

def do_search(interpolation_stack : InterpolationStack, interp_grid : InterpGrid):
    cdef interp_method** interpstack = yac_interp_stack_config_generate(interpolation_stack._ptr)
    cdef yac_interp_weights * w = yac_interp_method_do_search(
        interpstack, interp_grid._ptr);
    return InterpWeights.from_ptr(w, interp_grid)


cdef void* fill_pointer_array(array):
    cdef double[::1] view1d
    print(array.shape)
    if len(array.shape) == 1:
        view1d = array
        return &view1d[0]
    cdef void** ptr = <void**> malloc(array.shape[0] * sizeof(ptr[0]))
    cdef int i
    for i in range(array.shape[0]):
        slic = array[i, ...]
        assert slic.base is not None
        ptr[i] = fill_pointer_array(slic)
    return ptr


cdef void free_pointer_array(void* ptr, shape):
    cdef int i
    if len(shape) > 1:
        for i in range(shape[0]):
            free_pointer_array((<void**>ptr)[i], shape[1:])
        free(ptr)


cdef class Interpolation:
    cdef yac_interpolation* _ptr;
    cdef InterpGrid _interp_grid;
    cdef int _collection_size;

    def __init__(self):
        raise TypeError("This class cannot be instantiated directly.")

    @staticmethod
    cdef Interpolation from_ptr(yac_interpolation* interpolation_ptr, interp_grid, collection_size):
        cdef Interpolation interp = Interpolation.__new__(Interpolation)
        interp._ptr = interpolation_ptr
        interp._interp_grid = interp_grid
        interp._collection_size = collection_size
        return interp

    def __call__(self, *, src = None, tgt = None, frac_mask = None):
        cdef double*** _src = <double***>NULL
        cdef double*** _frac_masks = <double***>NULL
        cdef double** _tgt = NULL
        if src is not None:
            src_loc = self._interp_grid._src_field.location
            num_src_points = self._interp_grid._src_grid.get_size(src_loc)
            src = src.reshape((-1, self._collection_size, num_src_points))
            _src = <double***>fill_pointer_array(src)
        if frac_mask is not None:
            src_loc = self._interp_grid._src_field.location
            num_src_points = self._interp_grid._src_grid.get_size(src_loc)
            frac_mask = frac_mask.reshape((-1, self._collection_size, num_src_points))
            _frac_masks = <double***>fill_pointer_array(frac_mask)

        tgt_loc = self._interp_grid._tgt_field.location
        num_tgt_points = self._interp_grid._tgt_grid.get_size(tgt_loc)
        if tgt is None and num_tgt_points > 0:
            tgt = _np.empty((self._collection_size, num_tgt_points), dtype=_np.double)
        if tgt is not None:
            tgt = tgt.reshape(self._collection_size, num_tgt_points)
            _tgt = <double**>fill_pointer_array(tgt)
        yac_interpolation_execute_frac(
            self._ptr, _src, _frac_masks, _tgt);
        if src is not None:
            free_pointer_array(_src, src.shape)
        if frac_mask is not None:
            free_pointer_array(_frac_masks, frac_mask.shape)
        if tgt is not None:
            free_pointer_array(_tgt, tgt.shape)
        return tgt
