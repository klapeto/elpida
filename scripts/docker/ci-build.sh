#!/bin/bash
#
#  Copyright (c) 2026  Ioannis Panagiotopoulos
#
#  This program is free software: you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation, either version 3 of the License, or
#  (at your option) any later version.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with this program.  If not, see <https://www.gnu.org/licenses/>.
#

# Builds the working tree for one target in the CI build image of that target, with the commands of ci/build.yml, so
# the binaries come from the same toolchain as the CI packages (docs/development/toolchain.md#building-in-the-ci-images).
# Incremental: the build directory stays between calls. Unlike scripts/gitlab-ci-local.sh (a whole CI job from a clean
# clone), it builds the checkout as it is, uncommitted changes included.
#
#   scripts/docker/ci-build.sh <target-triple|android> [extra cmake arguments...]
#
# Output: out/ci-<triple> (build directory) and out/ci-<triple>-install (installed tree, as the CI artifact).
# Environment: IMAGE_TAG (default: the tag CI gives the current branch: latest for master, staging for staging, else the
# branch's slug), IMAGE_REPOSITORY (default registry.gitlab.com/dev-hood/elpida/elpida/build-environment), JOBS.
# The image must be available locally (pulled by a CI runner on this machine or with docker pull).

set -euo pipefail

if [ $# -lt 1 ]; then
    echo "Usage: $0 <target-triple|android> [extra cmake arguments...]"
    echo "Targets: x86_64-linux-gnu i386-linux-gnu aarch64-linux-gnu arm-linux-gnueabihf riscv64-linux-gnu"
    echo "         x86_64-w64-mingw32 i386-w64-mingw32 aarch64-w64-mingw32 android"
    exit 1
fi

TARGET_TRIPLE="$1"
shift

SOURCE_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$SOURCE_DIR"

if [ -z "${IMAGE_TAG:-}" ]; then
    branch="$(git rev-parse --abbrev-ref HEAD)"
    case "$branch" in
    master) IMAGE_TAG=latest ;;
    staging) IMAGE_TAG=staging ;;
    *)
        # GitLab's CI_COMMIT_REF_SLUG: lowercase, anything but a-z0-9 becomes '-', at most 63 characters, no '-' at the
        # ends
        IMAGE_TAG="$(printf '%s' "$branch" | tr 'A-Z' 'a-z' | sed -e 's/[^a-z0-9]/-/g' | cut -c1-63 | sed -e 's/^-*//' -e 's/-*$//')"
        ;;
    esac
fi
: "${IMAGE_REPOSITORY:=registry.gitlab.com/dev-hood/elpida/elpida/build-environment}"
: "${JOBS:=$(nproc)}"
IMAGE="$IMAGE_REPOSITORY-$TARGET_TRIPLE:$IMAGE_TAG"

if ! docker image inspect "$IMAGE" > /dev/null 2>&1; then
    echo "Image $IMAGE is not available locally: docker pull it, or set IMAGE_TAG to a tag that is"
    docker images --format '  {{.Repository}}:{{.Tag}}' | grep -F "$IMAGE_REPOSITORY-$TARGET_TRIPLE:" || true
    exit 1
fi

BUILD_DIR="out/ci-$TARGET_TRIPLE"
INSTALL_DIR="out/ci-$TARGET_TRIPLE-install"
mkdir -p "$BUILD_DIR" "$INSTALL_DIR"

# zlib's CMake renames extern/zlib/zconf.h when it configures out of source; put it back afterwards so the submodule
# stays clean
zconf_was_there=0
[ -f extern/zlib/zconf.h ] && zconf_was_there=1
restore_zconf() {
    if [ "$zconf_was_there" = 1 ] && [ ! -f extern/zlib/zconf.h ]; then
        git -C extern/zlib checkout -- zconf.h
        rm -f extern/zlib/zconf.h.included
    fi
}
trap restore_zconf EXIT

echo "Building $TARGET_TRIPLE in $IMAGE -> $INSTALL_DIR"

if [ "$TARGET_TRIPLE" = "android" ]; then
    # ci/build.yml "Build (Android)". NuGet's package cache is kept in the build directory.
    docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e DOTNET_CLI_HOME=/tmp \
        -e NUGET_PACKAGES="/src/$BUILD_DIR/nuget" -v "$SOURCE_DIR":/src -w /src "$IMAGE" \
        dotnet build -c Release --artifacts-path="$BUILD_DIR" -o="$INSTALL_DIR" ./apps/Elpida.Mobile "$@"
else
    # ci/build.yml ".Build" (without the website and version variables: the defaults)
    docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -e TARGET_TRIPLE="$TARGET_TRIPLE" \
        -v "$SOURCE_DIR":/src -w /src "$IMAGE" \
        bash -c 'cmake -S . -B "$0" \
                -DCMAKE_BUILD_TYPE=Release \
                -DELPIDA_ENABLE_QT=ON \
                -DELPIDA_ENABLE_CLI=ON \
                -DCMAKE_SYSROOT=/opt/sysroots/$TARGET_TRIPLE \
                -DTARGET_PREFIX=$TARGET_TRIPLE- \
                -DCMAKE_TOOLCHAIN_FILE=./cmake-modules/llvm-cross.cmake \
                -DHOST_SYSROOT=/opt/sysroots/x86_64-linux-gnu \
                -DCMAKE_INSTALL_PREFIX="/src/$1" "${@:3}" &&
            make -C "$0" -j"$2" install' \
        "$BUILD_DIR" "$INSTALL_DIR" "$JOBS" "$@"
fi
