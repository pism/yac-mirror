#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Ends the run through yac.abort_message; test_abort_message.sh checks the
# exit status and the message. With the argument "explicit", the call names
# its own source and line instead of the caller.

import sys
import yac

yac.YAC()
if sys.argv[1:] == ["explicit"]:
    yac.abort_message("abort with explicit location", "source.F90", 42)
yac.abort_message("abort with caller location")
