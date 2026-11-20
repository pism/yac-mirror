#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Ends the run in the way the argument names; test_abort_message.sh checks the
# exit status and the message:
#   (none)     yac.abort_message, reporting the caller
#   explicit   yac.abort_message, naming its own source and line
#   uncaught   an uncaught exception
#   with       an exception inside `with yac.YAC()`
#   with_exit  sys.exit(0) inside `with yac.YAC()`: no abort
#   with_end   a normal end of `with yac.YAC()`: no abort

import sys
import yac


def fail():
    raise ValueError("uncaught exception")


mode = sys.argv[1] if len(sys.argv) > 1 else None

if mode == "with":
    with yac.YAC():
        raise ValueError("exception in with")
if mode == "with_exit":
    with yac.YAC():
        sys.exit(0)
if mode == "with_end":
    with yac.YAC():
        pass
    sys.exit(0)

yac.YAC()
if mode == "explicit":
    yac.abort_message("abort with explicit location", "source.F90", 42)
if mode == "uncaught":
    fail()
yac.abort_message("abort with caller location")
