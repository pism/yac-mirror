import os
from distutils.core import setup
from distutils.extension import Extension
from Cython.Build import cythonize

mpi_compile_args = os.popen("mpicc --showme:compile").read().strip().split(' ')
mpi_link_args    = os.popen("mpicc --showme:link").read().strip().split(' ')

yac_extension = Extension(
    name="yac",
    sources=["yac.pyx"],
    libraries=["yac", "yaxt_c", "lapack",  "yac_mtime", "xml2",  "netcdf"],
    library_dirs=["/home/nils/software/yac/install/lib", "/usr/include/"],
    include_dirs=["/home/nils/software/yac/install/include"],
    extra_compile_args = mpi_compile_args,
    extra_link_args    = mpi_link_args,
)
setup(
    name="yac",
    ext_modules=cythonize([yac_extension]),
    zip_safe=False,
    install_requires =["mpi4py", "numpy", "isodate"]
)
