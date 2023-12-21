# SPDX-FileCopyrightText: The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

icon_grids = \
    icon_grid_0030_R02B03_G.nc \
    icon_grid_0036_R02B04_O.nc \
    icon_grid_0043_R02B04_G.nc
TEST_DATA_URL = http://icon-downloads.mpimet.mpg.de/grids/public/mpim

all-local: @ENABLE_EXAMPLES_TRUE@ $(icon_grids)

check-local: $(icon_grids)

$(icon_grids):
	@url="$(TEST_DATA_URL)/`echo $@ | cut -c 11-14`/$@"; \
	cmd="$(CURL) -sL '$$url' -o $@"; \
	if test -n '$(AM_V_GEN)'; then \
	  echo "  FETCH   " $@; \
	else \
	  echo "$$cmd"; \
	fi; \
	eval "$$cmd"

distclean-local:
	-rm -f $(icon_grids)

EXTRA_DIST = \
    GR30_lsm.nc
