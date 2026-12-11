#!/usr/bin/env python3

import hashlib
import os
import sys
import zipfile

MOD_DIR = "XC2-30FPS-CLEAN"
RELEASE_NAME = "XC2-DynFPS-CLEAN-30FPS-2.1.0"

DEPLOY_DIR = "deploy"
SUBSDK9_PATH = os.path.join(DEPLOY_DIR, "subsdk9")
NPDM_PATH = "main.npdm"
ZIP_PATH = os.path.join(DEPLOY_DIR, RELEASE_NAME + ".zip")


def main():
    for path in (SUBSDK9_PATH, NPDM_PATH):
        if not os.path.isfile(path) or os.path.getsize(path) == 0:
            print("Missing build output: {}".format(path), file=sys.stderr)
            return 1

    # Emulators treat each subdirectory of load/<title id>/ as one mod, and the
    # mod directory itself must contain exefs/ directly.
    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.write(NPDM_PATH, "{}/exefs/main.npdm".format(MOD_DIR))
        archive.write(SUBSDK9_PATH, "{}/exefs/subsdk9".format(MOD_DIR))

    with open(ZIP_PATH, "rb") as release:
        digest = hashlib.sha256(release.read()).hexdigest()

    print("Created {}".format(ZIP_PATH))
    print("SHA256 {}".format(digest))
    return 0


if __name__ == "__main__":
    sys.exit(main())
