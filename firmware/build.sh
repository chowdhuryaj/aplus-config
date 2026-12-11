#!/bin/sh
# Build the custom A+ firmware into firmware/aplus-viam.uf2.
# Usage: firmware/build.sh <ploopyco/qmk_firmware checkout, branch ploopyco/a+ (built and tested at ed6bc423)>
set -eu
QMK=$(cd "$1" && pwd)
HERE=$(cd "$(dirname "$0")" && pwd)
PLODAH_MODULES=c5e18e69e94e81c460d5f3acfd22fedc52975c56
DRASHNA_MODULES=ac529c8fe24cb66403fdf0b4a308910c705cc64c

fetch() { # dir url commit
    [ -d "$QMK/$1/.git" ] || git clone -q "$2" "$QMK/$1" # an empty submodule dir is fine
    git -C "$QMK/$1" fetch -q origin "$3" 2>/dev/null || true
    git -C "$QMK/$1" checkout -q "$3"
}
fetch modules/plodah https://github.com/plodah/qmk_modules.git $PLODAH_MODULES
fetch modules/drashna https://github.com/drashna/qmk_modules.git $DRASHNA_MODULES

mkdir -p "$QMK/keyboards/ploopyco/aplus_viam" "$QMK/users/viam"
cp -R "$HERE/keyboards/ploopyco/aplus_viam/." "$QMK/keyboards/ploopyco/aplus_viam/"
cp -R "$HERE/users/viam/." "$QMK/users/viam/"
cd "$QMK"
qmk compile -kb ploopyco/aplus_viam -km viam
cp ploopyco_aplus_viam_viam.uf2 "$HERE/aplus-viam.uf2"
echo "built $HERE/aplus-viam.uf2"
