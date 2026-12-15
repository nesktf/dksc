#!/usr/bin/env python3
import argparse
import pathlib
import subprocess
import sys

STAGE_DIRECTORIES = {
    "vertex": "vert",
    "tess_control": "tess_ctrl",
    "tess_eval": "tess_eval",
    "geometry": "geom",
    "fragment": "frag",
    "compute": "comp",
}

def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--uam", required=True, help="path to the reference uam executable")
    parser.add_argument(
        "--fixtures",
        default=str(pathlib.Path(__file__).resolve().parent),
        help="fixture directory (default: the directory containing this script)",
    )
    args = parser.parse_args()

    root = pathlib.Path(args.fixtures).resolve()
    uam = pathlib.Path(args.uam).resolve()
    generated = 0

    for directory, uam_stage in STAGE_DIRECTORIES.items():
        stage_dir = root / directory
        for source in sorted(stage_dir.glob("*.glsl")):
            output = source.with_suffix(".dksh")
            command = [str(uam), f"--stage={uam_stage}", "-o", str(output), str(source)]
            print(" ".join(command))
            subprocess.run(command, check=True)
            generated += 1

    print(f"generated {generated} fixtures")
    return 0


if __name__ == "__main__":
    sys.exit(main())
