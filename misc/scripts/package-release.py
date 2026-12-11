#!/usr/bin/env python3

import hashlib
import os
import sys
import zipfile

TITLE_ID = "0100E95004038000"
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

    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED) as archive:
        archive.write(NPDM_PATH, "{}/exefs/main.npdm".format(TITLE_ID))
        archive.write(SUBSDK9_PATH, "{}/exefs/subsdk9".format(TITLE_ID))

    with open(ZIP_PATH, "rb") as release:
        digest = hashlib.sha256(release.read()).hexdigest()

    print("Created {}".format(ZIP_PATH))
    print("SHA256 {}".format(digest))
    return 0


if __name__ == "__main__":
    sys.exit(main())
