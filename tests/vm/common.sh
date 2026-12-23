#!/usr/bin/env bash
# Shared part of the VM tests of xdump: boot.sh, udev.sh and login.sh.
# They change the system, so they refuse to run anywhere but in a virtual machine you can lose.
#
#   XDUMP_VM=throwaway tests/vm/<test>.sh [apply|revert]
#
# Without an argument: apply, check, revert, check. With `apply`: stops there, to reboot and look.

set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
work="${HOME}/.cache/xdump-vm"
profile="${work}/profile"

fail() {
    echo "failed: $*" >&2
    exit 1
}

guard() {
    systemd-detect-virt --vm --quiet || fail "not a virtual machine, refused"
    [[ "${XDUMP_VM:-}" == "throwaway" ]] || fail "take a snapshot of the VM, then set XDUMP_VM=throwaway"
    command -v xdump > /dev/null || fail "xdump is not installed"
}

xd() {
    xdump --profile "${profile}" "$@"
}

# A copy of the example, approved
prepare() {
    rm -rf -- "${profile}"
    mkdir -p "${work}"
    cp -r -- "${root}/profiles/example" "${profile}"
    xd trust --yes
}

apply_module() {
    xd apply "$1" --yes --confirm "$(uname -n)"
    xd status
}

revert_module() {
    xd revert "$1" --yes --confirm "$(uname -n)"
    xd status
}

# Runs apply_test and revert_test of the script, according to its argument
run_test() {
    guard
    case "${1:-all}" in
        apply) prepare; apply_test ;;
        revert) revert_test ;;
        all) prepare; apply_test; revert_test ;;
        *) fail "usage: $0 [apply|revert]" ;;
    esac
    echo "ok"
}
