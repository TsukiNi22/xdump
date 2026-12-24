# Manual tests

What the unit tests can't check: a real terminal, a real password prompt, real package managers.

## Containers
- [ ] `tests/container/run.sh <folder of the packages>`: the example profile applies and reverts on fedora, debian and arch

## Capture
- [ ] `xdump capture <folder>` on a used machine: no key, token nor browser data in the folder
- [ ] Apply that profile in a fresh VM: packages, flatpaks, dotfiles and user services are back

## Terminal
- [ ] `xdump` in `profiles/example`: check modules, `p`, `t`, `a`, then `r`; narrow the terminal under 70 columns
- [ ] Apply a module with packages in a real session: the password prompt names the command, a refused password stops the run

## Window
- [ ] `xdump --gui --profile profiles/example`: the three pages in light and dark, English and French, window narrowed to half a screen
- [ ] Editor: create a module, add a package and a file of the home, save, plan it, remove it
- [ ] Modules: apply then revert a module with packages, the password window shows the command

## Sync
- [ ] `xdump sync git <private repository>` then `push` and `pull` on a second machine; a public repository asks again

## Desktop (GNOME, in a VM)
- [ ] `apply desktop` of the example: dark theme, weekday in the clock, `Super+Return` opens a terminal; the shortcuts that were there still work
- [ ] `revert desktop`: theme, clock and shortcut list back to what they were
- [ ] `capture` on a tweaked desktop, then apply in a fresh VM: same theme, preferences and shortcuts
- [ ] The same profile in a session without GNOME: the module is skipped, nothing else fails

## Boot, udev and login (in a VM with a snapshot)
A commit with `[vm]` runs these and the containers in the CI (`tests/vm/host.sh`, which also runs on a computer with KVM). What is left by hand: the screen of the boot, a touch of a real key.
- [ ] `XDUMP_VM=throwaway tests/vm/boot.sh apply` on fedora, debian and arch (EFI VM), reboot: the menu shows, the boot screen theme is the new one; then `boot.sh revert` and reboot
- [ ] `XDUMP_VM=throwaway tests/vm/udev.sh`: the rule is written, loaded and removed
- [ ] `XDUMP_VM=throwaway tests/vm/login.sh`, a root shell open aside: `sudo` still asks and works before and after; with an enrolled key, a touch is enough
- [ ] Window and menu: a boot, udev or login plan asks for the name of the computer, a wrong one does nothing

## Packages
- [ ] Packages built by the CI install on fedora, debian and arch; the window starts from the menu of the desktop
- [ ] `setup.sh --install` on a fresh machine
