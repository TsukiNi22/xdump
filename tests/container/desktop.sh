#!/usr/bin/env bash
# The desktop module of the example on the settings of a GNOME without a screen, run by run.sh inside a container:
# skipped outside GNOME, applied, reverted, then captured and applied again.

set -euo pipefail

interface=org.gnome.desktop.interface
keys=org.gnome.settings-daemon.plugins.media-keys
folder=/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings
tweaked=/tmp/tweaked

fail() {
    echo "failed: $*" >&2
    exit 1
}

value() {
    gsettings get "$1" "$2"
}

shortcut() {
    value "${keys}.custom-keybinding:${folder}/$1/" "$2"
}

state() {
    value "${interface}" color-scheme
    value "${interface}" clock-show-weekday
    value "${keys}" custom-keybindings
}

outside() {
    local output
    output="$(xdump --profile /opt/profile apply desktop --yes)"
    grep -q 'not for this system' <<< "${output}" || fail "the desktop module is not skipped outside GNOME"
}

apply_and_revert() {
    local before list
    gsettings set "${keys}" custom-keybindings "['${folder}/mine/']"
    before="$(state)"
    [[ "${before}" == */mine/* ]] || fail "the settings of the session are not kept"

    xdump --profile /opt/profile apply desktop --yes
    [[ "$(value "${interface}" color-scheme)" == "'prefer-dark'" ]] || fail "no dark theme"
    [[ "$(value "${interface}" clock-show-weekday)" == "true" ]] || fail "no weekday in the clock"
    list="$(value "${keys}" custom-keybindings)"
    [[ "${list}" == */mine/* && "${list}" == */xdump-terminal/* ]] || fail "wrong shortcut list: ${list}"
    [[ "$(shortcut xdump-terminal binding)" == "'<Super>Return'" ]] || fail "wrong binding of the shortcut"

    xdump --profile /opt/profile revert desktop --yes
    [[ "$(state)" == "${before}" ]] || fail "the desktop is not back: $(state)"
}

capture_and_apply() {
    local mine="${keys}.custom-keybinding:${folder}/mine/"
    gsettings set "${mine}" name 'Mine'
    gsettings set "${mine}" binding '<Super>m'
    gsettings set "${mine}" command 'true'
    gsettings set "${interface}" color-scheme 'prefer-dark'
    gsettings set "${interface}" enable-hot-corners false
    xdump capture "${tweaked}"

    gsettings reset "${interface}" color-scheme
    gsettings reset "${interface}" enable-hot-corners
    gsettings reset "${keys}" custom-keybindings
    gsettings reset-recursively "${mine}"

    xdump --profile "${tweaked}" trust --yes
    xdump --profile "${tweaked}" apply desktop --yes
    [[ "$(value "${interface}" color-scheme)" == "'prefer-dark'" ]] || fail "the captured theme is not back"
    [[ "$(value "${interface}" enable-hot-corners)" == "false" ]] || fail "the captured preference is not back"
    [[ "$(value "${keys}" custom-keybindings)" == */xdump-mine/* ]] || fail "the captured shortcut is not listed"
    [[ "$(shortcut xdump-mine binding)" == "'<Super>m'" ]] || fail "wrong binding of the captured shortcut"
}

if [[ "${1:-}" == "session" ]]; then
    apply_and_revert
    capture_and_apply
else
    outside
    XDG_RUNTIME_DIR="$(mktemp -d)"
    export XDG_RUNTIME_DIR
    XDG_CURRENT_DESKTOP=GNOME dbus-run-session -- bash "$0" session
fi
