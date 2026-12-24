#!/usr/bin/env bash
set -euo pipefail

# The udev module of xdump in a VM: the rule is written and loaded, then removed.
# See common.sh for the usage.

# shellcheck source=tests/vm/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

rule=/etc/udev/rules.d/70-xdump-example.rules

apply_test() {
    [[ ! -e "${rule}" ]] || fail "${rule} exists already"
    apply_module usb-rule
    cmp -- "${rule}" "${profile}/files/udev/70-xdump-example.rules" || fail "the rule is not written"
}

revert_test() {
    revert_module usb-rule
    [[ ! -e "${rule}" ]] || fail "the rule is still there"
}

run_test "$@"
