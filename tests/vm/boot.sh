#!/usr/bin/env bash
set -euo pipefail

# Boot settings of xdump in a VM: boot menu, boot screen and, on an EFI system, the boot order.
# See common.sh for the usage. After `apply`, reboot: the menu shows for three seconds.

# shellcheck source=tests/vm/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

# The full path: /usr/sbin is not in the PATH of a Debian user
theme_tool=/usr/sbin/plymouth-set-default-theme

order() {
    efibootmgr | sed -n 's/^BootOrder: //p'
}

apply_test() {
    sudo cp -- /etc/default/grub "${work}/grub.before"
    "${theme_tool}" > "${work}/theme.before" 2> /dev/null || true

    # The last entry of the firmware goes first
    if command -v efibootmgr > /dev/null && efibootmgr > /dev/null 2>&1; then
        order > "${work}/order.before"
        label="$(efibootmgr | sed -n 's/^Boot[0-9A-F]\{4\}\*\? *\([^\t]*\).*/\1/p' | tail -n 1)"
        printf '\n[boot]\norder = ["%s"]\n' "${label}" >> "${profile}/modules/boot-menu/module.toml"
        xd trust --yes
    else
        rm -f -- "${work}/order.before"
    fi

    apply_module boot-menu
    grep -qx 'GRUB_TIMEOUT="3"' /etc/default/grub || fail "the variable is not written"
    [[ ! -f "${work}/order.before" || "$(order)" != "$(cat "${work}/order.before")" ]] ||
        echo "note: the boot order was already the wanted one"
}

revert_test() {
    revert_module boot-menu
    cmp -- /etc/default/grub "${work}/grub.before" || fail "the boot menu settings are not back"
    [[ "$("${theme_tool}" 2> /dev/null || true)" == "$(cat "${work}/theme.before")" ]] ||
        fail "the boot screen theme is not back"
    [[ ! -f "${work}/order.before" || "$(order)" == "$(cat "${work}/order.before")" ]] || fail "the boot order is not back"
}

run_test "$@"
