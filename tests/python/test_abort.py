#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Ends the run in the way the argument names; test_abort.sh checks the exit
# status and the output:
#   (none)       yac.abort with an exception that was not raised
#   raised       yac.abort with a raised exception
#   uncaught     an uncaught exception
#   thread       an uncaught exception in a thread
#   thread_exit  sys.exit(0) in a thread: no abort
#   with         an exception inside `with yac.YAC()`
#   with_exit    sys.exit(0) inside `with yac.YAC()`: no abort
#   with_end     a normal end of `with yac.YAC()`: no abort
#   hook_no_tb   sys.excepthook without a traceback and without a Python
#                caller

import atexit
import sys
import threading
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
if mode == "raised":
    try:
        fail("raised exception")
    except ValueError as error:
        yac.abort(error)
if mode == "uncaught":
    fail("uncaught exception")
if mode == "thread":
    thread = threading.Thread(target=fail, args=("exception in thread",))
    thread.start()
    thread.join()
if mode == "thread_exit":
    thread = threading.Thread(target=sys.exit, args=(0,))
    thread.start()
    thread.join()
    sys.exit(0)
if mode == "hook_no_tb":
    # atexit calls the hook from C, as Python calls sys.excepthook.
    atexit.register(
        sys.excepthook, ValueError, ValueError("hook without traceback"),
        None)
    sys.exit(0)
yac.abort(RuntimeError("exception not raised"))
