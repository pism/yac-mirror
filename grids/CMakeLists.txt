# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set(TEST_DATA_URL "http://icon-downloads.mpimet.mpg.de/grids/public/mpim")

file(
  DOWNLOAD
  "${TEST_DATA_URL}/0030/icon_grid_0030_R02B03_G.nc"
  "${CMAKE_CURRENT_BINARY_DIR}/icon_grid_0030_R02B03_G.nc"
  SHOW_PROGRESS
  EXPECTED_MD5 840412912b4ac8504f6238b9e747b78e
)
file(
  DOWNLOAD
  "${TEST_DATA_URL}/0036/icon_grid_0036_R02B04_O.nc"
  "${CMAKE_CURRENT_BINARY_DIR}/icon_grid_0036_R02B04_O.nc"
  SHOW_PROGRESS
  EXPECTED_MD5 58dda5c56ea536ba2254fb9ea74631e4
)
file(
  DOWNLOAD
  "${TEST_DATA_URL}/0043/icon_grid_0043_R02B04_G.nc"
  "${CMAKE_CURRENT_BINARY_DIR}/icon_grid_0043_R02B04_G.nc"
  SHOW_PROGRESS
  EXPECTED_MD5 ab7a4421217fb7751241fedfcd16c533
)
