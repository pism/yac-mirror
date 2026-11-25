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
#   with_exit_text  sys.exit("") inside `with yac.YAC()`: status 1, abort
#   with_end     a normal end of `with yac.YAC()`: no abort
#   thread_no_value  threading.excepthook without an exception value
#   bad_text     an uncaught exception whose text cannot be encoded
#   bad_str      an uncaught exception whose str() raises
#   hook_no_tb   sys.excepthook without a traceback and without a Python
#                caller
#   prev_hook    an uncaught exception with sys.excepthook set before
#                importing yac
#   prev_thread_hook  the same in a thread with threading.excepthook

import atexit
import sys
import threading

mode = sys.argv[1] if len(sys.argv) > 1 else None

if mode == "prev_hook":
    sys.excepthook = lambda *_: print("previous hook", file=sys.stderr)
if mode == "prev_thread_hook":
    threading.excepthook = lambda _: print("previous hook", file=sys.stderr)

import yac  # noqa: E402


def fail(text):
    raise ValueError(text)


if mode == "with":
    with yac.YAC():
        raise ValueError("exception in with")
if mode == "with_exit":
    with yac.YAC():
        sys.exit(0)
if mode == "with_exit_text":
    with yac.YAC():
        sys.exit("")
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
if mode in ("uncaught", "prev_hook"):
    fail("uncaught exception")
if mode in ("thread", "prev_thread_hook"):
    thread = threading.Thread(target=fail, args=("exception in thread",))
    thread.start()
    thread.join()
if mode == "thread_exit":
    thread = threading.Thread(target=sys.exit, args=(0,))
    thread.start()
    thread.join()
    sys.exit(0)
if mode == "thread_no_value":
    threading.excepthook(threading.ExceptHookArgs(
        (ValueError, None, None, threading.current_thread())))
if mode == "bad_text":
    raise ValueError("text with \udcff")
if mode == "bad_str":
    class BadStr(Exception):
        def __str__(self):
            raise RuntimeError("no text")
    raise BadStr()
if mode == "hook_no_tb":
    # atexit calls the hook from C, as Python calls sys.excepthook.
    atexit.register(
        sys.excepthook, ValueError, ValueError("hook without traceback"),
        None)
    sys.exit(0)
yac.abort(RuntimeError("exception not raised"))
