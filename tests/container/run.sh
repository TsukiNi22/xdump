#!/usr/bin/env bash
# In a fresh container of each family: applies the example profile, captures the result, reverts it and runs
# the desktop module (desktop.sh). A second container applies the capture (capture.sh).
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
# The schemas, dconf and a session bus
declare -A desktop=(
    [fedora]="dnf install -y gsettings-desktop-schemas gnome-settings-daemon dconf dbus-daemon"
    [debian]="apt-get install -y gsettings-desktop-schemas gnome-settings-daemon dconf-gsettings-backend dbus-daemon libglib2.0-bin"
    [arch]="pacman -S --noconfirm gsettings-desktop-schemas gnome-settings-daemon dconf dbus"
)

# A fresh container of the family `$1` with the package installed, then the commands of `$2`
in_container() {
    "${engine}" run --rm \
        -v "${packages}:/packages:ro,z" \
        -v "${root}/profiles/example:/opt/profile:ro,z" \
        -v "${root}/tests/container:/opt/tests:ro,z" \
        -v "${captured}:/captured:z" \
        "${images[$1]}" bash -c "
            set -e
            ${install[$1]}
            $2
        "
}

failed=0
for family in "${families[@]}"; do
    echo "== ${family}"
    captured="$(mktemp -d)"
    if in_container "${family}" "
        xdump --profile /opt/profile trust --yes
        xdump --profile /opt/profile apply --yes
        xdump --profile /opt/profile status
        test -f ~/.zshrc
        bash /opt/tests/capture.sh take
        xdump --profile /opt/profile revert --yes
        test ! -e ~/.zshrc
        ${desktop[${family}]}
        bash /opt/tests/desktop.sh
    " && in_container "${family}" "bash /opt/tests/capture.sh apply"; then
        echo "ok: ${family}"
    else
        echo "failed: ${family}" >&2
        failed=1
    fi
    rm -rf -- "${captured}" || true
done
exit "${failed}"
