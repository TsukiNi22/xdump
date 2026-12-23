#!/usr/bin/env bash
# Applies the example profile in a fresh container of each family, then reverts it.
# Needs podman (or docker) and the packages of xdump (rpm, deb, pkg.tar.zst). Nothing of this computer is changed.
#
#   tests/container/run.sh <folder of the packages> [fedora|debian|arch ...]

set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
packages="$(cd "${1:?usage: run.sh <folder of the packages> [families...]}" && pwd)"
shift
families=("$@")
[[ ${#families[@]} -gt 0 ]] || families=(fedora debian arch)
engine="$(command -v podman || command -v docker)" || { echo "error: podman or docker needed" >&2; exit 1; }

declare -A images=(
    [fedora]="registry.fedoraproject.org/fedora:latest"
    [debian]="docker.io/library/debian:stable"
    [arch]="docker.io/library/archlinux:latest"
)
declare -A install=(
    [fedora]="dnf install -y /packages/*.rpm"
    [debian]="apt-get update && apt-get install -y /packages/*.deb"
    [arch]="pacman -Syu --noconfirm && pacman -U --noconfirm /packages/*.pkg.tar.zst"
)

failed=0
for family in "${families[@]}"; do
    echo "== ${family}"
    "${engine}" run --rm \
        -v "${packages}:/packages:ro,Z" \
        -v "${root}/profiles/example:/opt/profile:ro,Z" \
        "${images[${family}]}" bash -c "
            set -e
            ${install[${family}]}
            xdump --profile /opt/profile trust --yes
            xdump --profile /opt/profile apply --yes
            xdump --profile /opt/profile status
            test -f ~/.zshrc
            xdump --profile /opt/profile revert --yes
            test ! -e ~/.zshrc
            echo 'ok: ${family}'
        " || { echo "failed: ${family}" >&2; failed=1; }
done
exit "${failed}"
