# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# This is a dummy file that makes it possible to reference python
# stuff from doxygen. The real __init__.py file is generated at
# configure time from the __init__.py.in file

raise ImportError(
    """This file is intended solely for documentation and should not be imported.
    Ensure your Python environment is properly configured.
    If you use the PYTHONPATH mechanism, it must point to the build directory of YAC."""
)
