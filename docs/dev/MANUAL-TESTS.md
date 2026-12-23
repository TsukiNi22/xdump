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
