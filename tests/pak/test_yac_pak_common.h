// Copyright (c) 2026 The YAC Authors
//
// SPDX-License-Identifier: BSD-3-Clause

#ifndef TEST_YAC_PAK_COMMON_H
#define TEST_YAC_PAK_COMMON_H

void utest_clear_trace_env(void);
int utest_count_data_lines(char const *path);
int utest_file_contains(char const *path, char const *needle);

#endif /* TEST_YAC_PAK_COMMON_H */
