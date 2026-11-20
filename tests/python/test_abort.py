#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Ends the run in the way the argument names; test_abort.sh checks the exit
# status and the output:
#   (none)     yac.abort with an exception that was not raised
#   raised     yac.abort with a raised exception
#   quiet      yac.abort with a raised exception, without its traceback
#   uncaught   an uncaught exception
#   with       an exception inside `with yac.YAC()`
#   with_exit  sys.exit(0) inside `with yac.YAC()`: no abort
#   with_end   a normal end of `with yac.YAC()`: no abort

import sys
import yac


def fail(text):
    raise ValueError(text)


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
if mode in ("raised", "quiet"):
    try:
        fail(f"{mode} exception")
    except ValueError as error:
        yac.abort(error, print_traceback=(mode == "raised"))
if mode == "uncaught":
    fail("uncaught exception")
yac.abort(RuntimeError("exception not raised"))
