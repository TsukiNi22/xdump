# Manual tests

What no machine proves: a real terminal, a real password prompt, a real screen, a real key.
The CI installs each package in a clean container; a commit with `[vm]` also applies and reverts the example in containers and runs the boot, udev and login modules in virtual machines (`tests/vm/host.sh`, also on a computer with KVM).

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

## Boot, udev and login (in a VM with a snapshot, never on a used computer)
- [ ] After `boot.sh apply` and a reboot: the menu shows and the boot screen theme is the new one, on the screen of the VM
- [ ] `tests/vm/login.sh` with an enrolled key, a root shell open aside: a touch is enough
- [ ] Window and menu: a boot, udev or login plan asks for the name of the computer, a wrong one does nothing

## Release
- [ ] The window starts from the menu of the desktop once a package of the release is installed
- [ ] `setup.sh --install` on a fresh machine
