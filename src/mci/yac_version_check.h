#ifndef YAC_VERSION_CHECK_H
#define YAC_VERSION_CHECK_H

#include "yac_config.h"

#define YAC_VERSION_GREATER_EQUAL(major, minor, patch) ( \
    (YAC_VERSION_MAJOR > major) \
    || ( \
      (YAC_VERSION_MAJOR == major) && \
      (YAC_VERSION_MINOR > minor) \
    ) \
    || ( \
      (YAC_VERSION_MAJOR == major) && \
      (YAC_VERSION_MINOR == minor) && \
      (YAC_VERSION_PATCH >= patch) \
    ) \
)

#endif
