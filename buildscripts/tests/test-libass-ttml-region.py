#!/usr/bin/env python3
"""Render overlapping TTML regions with the libass selected by pkg-config."""

import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("font", type=Path)
    parser.add_argument("--cc", default="cc")
    args = parser.parse_args()
    flags = subprocess.check_output(["pkg-config", "--cflags", "--libs", "libass"], text=True)
    source = Path(__file__).resolve().with_name("libass-ttml-region.c")
    with tempfile.TemporaryDirectory(prefix="libass-ttml-region-") as directory:
        output = Path(directory) / ("test.exe" if os.name == "nt" else "test")
        subprocess.run([args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", str(source),
                        "-o", str(output), *shlex.split(flags)], check=True, timeout=60)
        subprocess.run([str(output), str(args.font.resolve(strict=True))], check=True, timeout=15)


if __name__ == "__main__":
    main()
