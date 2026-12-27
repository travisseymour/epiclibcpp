#!/usr/bin/env -S uv run --python 3.14
# /// script
# requires-python = ">=3.14"
# dependencies = []
# ///

"""Build local wheels for epiclibcpp for all supported Python versions."""

import glob
import os
import shutil
import subprocess
import sys
from pathlib import Path

SUPPORTED_VERSIONS = ["3.11", "3.12", "3.13", "3.14", "3.15"]


def main():
    script_dir = Path(__file__).resolve().parent
    os.chdir(script_dir)

    print("=== Building wheels for all supported Python versions ===\n")

    # Clean previous builds
    for d in ("dist", "build"):
        if Path(d).is_dir():
            shutil.rmtree(d)
    for egg in glob.glob("*.egg-info"):
        shutil.rmtree(egg)

    # Ensure dist directory exists
    Path("dist").mkdir(exist_ok=True)

    results = {}

    for version in SUPPORTED_VERSIONS:
        print(f"\n{'=' * 50}")
        print(f"Building wheel for Python {version}")
        print("=" * 50)

        # Clean build directory between versions
        if Path("build").is_dir():
            shutil.rmtree("build")

        result = subprocess.run(
            ["uv", "build", "--wheel", "--python", version, "--out-dir", "dist"],
            check=False,
        )

        if result.returncode == 0:
            results[version] = "success"
            print(f"✓ Python {version} wheel built successfully")
        else:
            results[version] = "failed"
            print(f"✗ Python {version} wheel build FAILED")

    # Summary
    print(f"\n{'=' * 50}")
    print("BUILD SUMMARY")
    print("=" * 50)

    successes = [v for v, r in results.items() if r == "success"]
    failures = [v for v, r in results.items() if r == "failed"]

    if successes:
        print(f"Succeeded: {', '.join(successes)}")
    if failures:
        print(f"Failed: {', '.join(failures)}")

    wheels = sorted(glob.glob("dist/*.whl"))
    if wheels:
        print(f"\nWheel(s) created in dist/ ({len(wheels)} total):")
        for whl in wheels:
            size = os.path.getsize(whl)
            print(f"  {Path(whl).name}  ({size:,} bytes)")

    print("\nTo test a local build, run:")
    print("  ./run_tests/run_test_from_local_build.py")

    if failures:
        sys.exit(1)


if __name__ == "__main__":
    main()
