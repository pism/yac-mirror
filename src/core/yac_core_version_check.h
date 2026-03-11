#ifndef YAC_CORE_VERSION_CHECK_H
#define YAC_CORE_VERSION_CHECK_H

#include "yac_config.h"

#define YAC_CORE_VERSION_GREATER_EQUAL(major, minor, patch) ( \
    (YAC_CORE_VERSION_MAJOR > major) \
    || ( \
      (YAC_CORE_VERSION_MAJOR == major) && \
      (YAC_CORE_VERSION_MINOR > minor) \
    ) \
    || ( \
      (YAC_CORE_VERSION_MAJOR == major) && \
      (YAC_CORE_VERSION_MINOR == minor) && \
      (YAC_CORE_VERSION_PATCH >= patch) \
    ) \
)

#endif
