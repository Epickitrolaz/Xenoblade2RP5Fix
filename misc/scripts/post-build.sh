#!/bin/bash
set -e

OUT_NSO=${OUT}/${BINARY_NAME}
OUT_NPDM=${OUT}/main.npdm

# Clear older build.
rm -rf ${OUT}

# Create out directory.
mkdir ${OUT}

# Copy build into out
mv ${NAME}.nso ${OUT_NSO}
mv ${NAME}.npdm ${OUT_NPDM}

# Always use the main.npdm from the repo root. The one generated from the
# npdm json is missing permissions needed by the plugin (and historically had
# the wrong title id). This mirrors the note in the README.
if [ -s "${PWD}/main.npdm" ]; then
    cp "${PWD}/main.npdm" "${OUT_NPDM}"
fi

# Copy ELF to user path if defined.
if [ ! -z $ELF_EXTRACT ]; then
    cp "$NAME.elf" "$ELF_EXTRACT"
fi
