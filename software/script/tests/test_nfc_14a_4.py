#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Run host tests against the production ISO 14443-4 C module."""

import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


TESTS = Path(__file__).resolve().parent / "nfc_14a_4"
ROOT = TESTS.parents[3]
GROUPS = ("frame", "chaining")


def run(group, source_root, sanitize=False):
    firmware = source_root / "firmware"
    app = firmware / "application" / "src"
    rf = app / "rfid"
    hf = rf / "nfctag" / "hf"
    sources = [hf / "nfc_14a_4.c", rf / "crc_utils.c", TESTS / "support.c", TESTS / f"{group}.c"]

    with tempfile.TemporaryDirectory(prefix="nfc-14a-4-") as work:
        stubs = Path(work)
        (stubs / "app_util.h").write_text('#define STATIC_ASSERT(expr) _Static_assert(expr, #expr)\n')
        (stubs / "fds.h").write_text("")
        (stubs / "nrf_log.h").write_text("#define NRF_LOG_INFO(...) ((void)0)\n"
                                        "#define NRF_LOG_ERROR(...) ((void)0)\n")
        exe = stubs / "test"
        includes = [stubs, hf, rf / "nfctag", rf, app / "utils", firmware / "common"]
        command = shlex.split(os.environ.get("CC", "cc")) + [
            "-std=c11", "-fshort-enums", "-Wall", "-Werror",
        ]
        if sanitize:
            command += ["-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        command += [f"-I{directory}" for directory in includes]
        command += [str(source) for source in sources] + ["-o", str(exe)]
        subprocess.run(command, check=True)
        subprocess.run([exe], check=True, cwd=stubs)


def test_frame():
    run("frame", ROOT)


def test_chaining():
    run("chaining", ROOT)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source-root", type=Path, default=ROOT,
                        help="build the production sources from a different checkout")
    parser.add_argument("--group", choices=("all", *GROUPS), default="all")
    parser.add_argument("--sanitize", action="store_true", help="enable address and undefined-behavior sanitizers")
    args = parser.parse_args()
    for group in GROUPS if args.group == "all" else (args.group,):
        run(group, args.source_root.resolve(), args.sanitize)
