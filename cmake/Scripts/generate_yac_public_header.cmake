# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# This script is executed by CMake (via -P) to generate an aggregated public
# header file. It receives three variables: OUTPUT_FILE     – full path to the
# final header file HEADER_FILES    – a semicolon‑separated list of header files
# to include HEADER_GUARD    – the header guard name (e.g., YAC_CORE_H)
# EXTRA_INCLUDES  – (optional) additional #include lines to add after the guard

# Create a temporary file first; we will rename it at the end.
set(tmp "${OUTPUT_FILE}.tmp")

# Write the boilerplate.
file(WRITE "${tmp}" "// Copyright (c) 2024 The YAC Authors\n")
file(APPEND "${tmp}" "//\n")
# REUSE-IgnoreStart
file(APPEND "${tmp}" "// SPDX-License-Identifier: BSD-3-Clause\n\n")
# REUSE-IgnoreEnd
file(APPEND "${tmp}" "#ifndef ${HEADER_GUARD}\n")
file(APPEND "${tmp}" "#define ${HEADER_GUARD}\n\n")

# Add any extra includes if provided
if(DEFINED EXTRA_INCLUDES AND NOT "${EXTRA_INCLUDES}" STREQUAL "")
  file(APPEND "${tmp}" "${EXTRA_INCLUDES}\n\n")
endif()

# Iterate over all header files.
foreach(f IN LISTS HEADER_FILES)
  # Add a comment with the original file name.
  file(APPEND "${tmp}" "// ${f}\n")

  # Read the whole file.
  file(READ "${f}" file_content)

  # Extract content between PUBLIC HEADER START and STOP markers using CMake
  # string operations. We need to preserve the exact content including newlines.

  # Find the start and stop markers
  string(FIND "${file_content}" "// YAC PUBLIC HEADER START\n" start_pos)
  string(FIND "${file_content}" "// YAC PUBLIC HEADER STOP" stop_pos)

  if(start_pos GREATER -1 AND stop_pos GREATER -1)
    # Calculate the position after the start marker (including its newline)
    string(LENGTH "// YAC PUBLIC HEADER START\n" start_marker_len)
    math(EXPR content_start "${start_pos} + ${start_marker_len}")

    # Calculate the length of content to extract
    math(EXPR content_length "${stop_pos} - ${content_start}")

    # Extract the content
    string(
      SUBSTRING "${file_content}"
                ${content_start}
                ${content_length}
                filtered_content
    )

    # Append the filtered content and a blank line.
    file(APPEND "${tmp}" "${filtered_content}\n")
  else()
    message(FATAL_ERROR "Cannot find PUBLIC HEADER markers in file ${f}")
  endif()
endforeach()

# Footer.
file(APPEND "${tmp}" "#endif // ${HEADER_GUARD}\n")

# Move the temporary file to the final location.
file(RENAME "${tmp}" "${OUTPUT_FILE}")
