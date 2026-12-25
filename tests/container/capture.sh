#!/usr/bin/env bash
# A capture carried to another container of the same family, run by run.sh inside them.
# `take` plants invented secrets and captures: none may end up in the profile.
# `apply` sets the captured profile up in a fresh container: packages and dotfiles are back.

set -euo pipefail

profile=/captured/profile

fail() {
    echo "failed: $*" >&2
    exit 1
}

take() {
    local marker=xdump-planted-value
    mkdir -p ~/.ssh ~/.config/gh ~/.config/chromium/Default
    # Put together here: no line of this file looks like a key or a token
    printf -- '-----BEGIN OPENSSH %s KEY-----\n%s\n' PRIVATE "${marker}" > ~/.ssh/id_ed25519
    printf 'machine example.org login tester %s %s\n' password "${marker}" > ~/.netrc
    printf 'oauth_%s: %s\n' token "${marker}" > ~/.config/gh/hosts.yml
    printf '%s\n' "${marker}" > ~/.config/chromium/Default/Cookies
    printf 'export FORGE=ghp%s%s\n' _ "${marker//-/_}" >> ~/.bashrc

    xdump capture "${profile}" ~/.ssh ~/.netrc ~/.config/gh ~/.config/chromium

    grep -rqE "${marker}|${marker//-/_}" "${profile}" && fail "a secret is in the captured profile"
    [[ -f "${profile}/files/.zshrc" ]] || fail "the shell file is not captured"
    cp ~/.zshrc /captured/zshrc
}

apply() {
    xdump --profile "${profile}" trust --yes
    xdump --profile "${profile}" apply --yes
    command -v rg > /dev/null || fail "the packages of the capture are not installed"
    [[ "$(cat ~/.zshrc)" == "$(cat /captured/zshrc)" ]] || fail "the dotfiles of the capture are not back"
}

case "${1:-}" in
    take) take ;;
    apply) apply ;;
    *) fail "usage: capture.sh take|apply" ;;
esac
