# SPDX-FileCopyrightText: The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

icon_grids = \
        icon_grid_0030_R02B03_G.nc \
        icon_grid_0036_R02B04_O.nc \
        icon_grid_0043_R02B04_G.nc
TEST_DATA_URL = http://icon-downloads.mpimet.mpg.de/grids/public/mpim

check-local: $(icon_grids)

$(icon_grids):
	echo "Fetching grid files..."
	$(CURL) -sL "$(TEST_DATA_URL)/`echo $@ | cut -c 11-14`/$@" -o $@

distclean-local:
	rm -f $(icon_grids)

EXTRA_DIST = \
        GR30_lsm.nc
