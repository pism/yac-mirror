// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#include "yac_config.h"
#include "core_version.h"

static char * yac_core_version="v" YAC_CORE_VERSION;

char * yac_get_core_version ( void ) {
  return yac_core_version;
}
