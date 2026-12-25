#!/usr/bin/env bash
# The VM tests on a machine with KVM: a cloud image of a family is booted, the packages are installed in it, the udev,
# login and boot tests run, with a restart after each change of the boot. Nothing of the host is changed.
#
#   tests/vm/host.sh fedora|debian|arch <folder of the packages>
#
# Needs qemu-system-x86_64, qemu-img, cloud-localds, ssh, curl, jq and the OVMF firmware.

set -euo pipefail

family="${1:?usage: host.sh fedora|debian|arch <folder of the packages>}"
packages="$(cd "${2:?folder of the packages}" && pwd)"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
firmware="${XDUMP_OVMF:-/usr/share/OVMF}"
port="${XDUMP_VM_PORT:-2222}"
mkdir -p "${HOME}/.cache"
work="$(mktemp -d "${HOME}/.cache/xdump-host.XXXXXX")"

fail() {
    echo "failed: $*" >&2
    exit 1
}

# Only the machine this script started is stopped
cleanup() {
    local code=$?
    if [[ -f "${work}/qemu.pid" ]]; then kill "$(cat "${work}/qemu.pid")" 2> /dev/null || true; fi
    if [[ ${code} -ne 0 && -f "${work}/serial.log" ]]; then tail -n 150 "${work}/serial.log" >&2; fi
    rm -rf -- "${work}"
}
trap cleanup EXIT

# The image of the family, checked against the sum its distribution publishes
image() {
    local url sum tool=sha256sum
    case "${family}" in
        fedora)
            read -r url sum < <(curl -fsSL https://fedoraproject.org/releases.json | jq -r '
                [.[] | select(.variant == "Cloud" and .arch == "x86_64" and (.link | test("Cloud-Base-Generic.*qcow2$"))
                and (.version | test("^[0-9]+$")))] | max_by(.version | tonumber) | "\(.link) \(.sha256)"')
            ;;
        debian)
            url="https://cloud.debian.org/images/cloud/trixie/latest/debian-13-generic-amd64.qcow2"
            sum="$(curl -fsSL "${url%/*}/SHA512SUMS" | awk -v name="${url##*/}" '$2 == name {print $1}')"
            tool=sha512sum
            ;;
        arch)
            url="https://geo.mirror.pkgbuild.com/images/latest/Arch-Linux-x86_64-cloudimg.qcow2"
            sum="$(curl -fsSL "${url}.SHA256" | awk '{print $1}')"
            ;;
        *) fail "unknown family: ${family}" ;;
    esac
    [[ -n "${url}" && -n "${sum}" ]] || fail "no image of ${family}"
    echo "image: ${url}"
    curl -fsSL --retry 3 -o "${work}/disk.qcow2" "${url}"
    echo "${sum}  ${work}/disk.qcow2" | "${tool}" --check --quiet || fail "the image does not match its sum"
    qemu-img resize -q "${work}/disk.qcow2" 20G
}

# `tester` runs the tests without a password, `asked` proves the password still opens sudo
seed() {
    password="$(head -c 18 /dev/urandom | base64 | tr -d '/+=')"
    ssh-keygen -q -t ed25519 -N '' -f "${work}/key"
    cat > "${work}/user-data" << EOF
#cloud-config
users:
  - name: tester
    shell: /bin/bash
    sudo: ALL=(ALL) NOPASSWD:ALL
    ssh_authorized_keys: ['$(cat "${work}/key.pub")']
  - name: asked
    shell: /bin/bash
    sudo: ALL=(ALL) ALL
    lock_passwd: false
    plain_text_passwd: '${password}'
EOF
    cloud-localds "${work}/seed.iso" "${work}/user-data"
}

boot() {
    cp "${firmware}/OVMF_VARS_4M.fd" "${work}/vars.fd"
    qemu-system-x86_64 -enable-kvm -cpu host -machine q35 -smp 2 -m 4096 -display none -daemonize \
        -pidfile "${work}/qemu.pid" -serial "file:${work}/serial.log" \
        -drive "if=pflash,format=raw,readonly=on,file=${firmware}/OVMF_CODE_4M.fd" \
        -drive "if=pflash,format=raw,file=${work}/vars.fd" \
        -drive "if=virtio,file=${work}/disk.qcow2" -drive "if=virtio,format=raw,file=${work}/seed.iso" \
        -nic "user,model=virtio-net-pci,hostfwd=tcp:127.0.0.1:${port}-:22"
}

# A session which stopped answering (a restart) is dropped
options=(-o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR -o ConnectTimeout=5
    -o ServerAliveInterval=10 -o ServerAliveCountMax=3)

vm() {
    ssh -i "${work}/key" -p "${port}" "${options[@]}" tester@127.0.0.1 "$@"
}

# With a terminal, as for a user at a shell: xdump asks for the password there
terminal() {
    ssh -tt -i "${work}/key" -p "${port}" "${options[@]}" tester@127.0.0.1 "$@"
}

boot_id() {
    timeout 30 ssh -i "${work}/key" -p "${port}" "${options[@]}" tester@127.0.0.1 cat /proc/sys/kernel/random/boot_id 2> /dev/null
}

# Waits for a boot other than `$1`
wait_vm() {
    local id end=$((SECONDS + 420))
    while ((SECONDS < end)); do
        if id="$(boot_id)" && [[ "${id}" != "$1" ]]; then return 0; fi
        sleep 5
    done
    fail "the machine does not answer"
}

restart() {
    local before
    before="$(boot_id)"
    vm sudo systemctl reboot || true
    wait_vm "${before}"
    echo "restarted"
}

install_packages() {
    scp -q -i "${work}/key" -P "${port}" "${options[@]}" -r "${packages}" tester@127.0.0.1:packages
    tar -C "${root}" -cf - tests/vm profiles | vm 'mkdir -p src && tar -C src -xf -'
    case "${family}" in
        fedora) vm 'sudo dnf install -y plymouth plymouth-theme-spinner efibootmgr ./packages/*.rpm' ;;
        debian) vm 'sudo apt-get update -q && sudo DEBIAN_FRONTEND=noninteractive apt-get install -y plymouth plymouth-themes efibootmgr ./packages/*.deb' ;;
        arch) vm 'sudo pacman -Syu --noconfirm plymouth efibootmgr && sudo pacman -U --noconfirm ./packages/*.pkg.tar.zst' ;;
    esac
}

# sudo of a user who is asked: the rules of PAM are only run for one
check_password() {
    printf '%s\n' "${password}" | vm "sudo -u asked sh -c 'sudo -S -k -p \"\" true'" || fail "the password does not open sudo ($1)"
    echo "sudo asks and works ($1)"
}

image
seed
boot
wait_vm ""
vm 'sudo cloud-init status --wait' || true
install_packages
restart # a new kernel or a new initramfs may have come with the packages

terminal 'XDUMP_VM=throwaway src/tests/vm/udev.sh'
check_password "before the login module"
terminal 'XDUMP_VM=throwaway src/tests/vm/login.sh apply'
check_password "with the login module"
terminal 'XDUMP_VM=throwaway src/tests/vm/login.sh revert'
check_password "after the revert"
terminal 'XDUMP_VM=throwaway src/tests/vm/boot.sh apply'
restart
terminal 'XDUMP_VM=throwaway src/tests/vm/boot.sh revert'
restart
echo "ok: ${family}"
