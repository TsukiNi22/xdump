#!/usr/bin/env bash
set -euo pipefail

# The login module of xdump in a VM: a rule of PAM for sudo, then removed. sudo must work both times.
# See common.sh for the usage. Keep a root shell open in another terminal: it is the way back.

# shellcheck source=tests/vm/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

service=/etc/pam.d/sudo

apply_test() {
    sudo cp -- "${service}" "${work}/sudo.before"
    apply_module security-key
    grep -qx 'auth sufficient pam_u2f.so cue' "${service}" || fail "the rule is not written"
    sudo -k
    sudo true || fail "sudo does not work: restore ${work}/sudo.before from the root shell"
}

revert_test() {
    revert_module security-key
    sudo cmp -- "${service}" "${work}/sudo.before" || fail "the service is not back"
    sudo -k
    sudo true || fail "sudo does not work after the revert"
}

run_test "$@"
