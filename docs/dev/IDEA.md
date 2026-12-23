# xdump: idea

Status: idea validated on 2026-12-23, no code. `(assumed)` = decided by the writer, not yet confirmed.

## Goal
Turn a personal post-install script into a guided tool for a new Linux machine.
Choose, preview, apply and revert. The setup lives in a profile you edit, export and sync.

## Users
You first; then anyone who reinstalls Linux and wants their setup back without learning a configuration language.

## Starting point
The `dump` script (bash + fzf menu, `dnf` / `apt` / `pacman`) is the model for the experience.
It has a menu, a state per entry, live output and a restore for risky changes. Its categories:

| Category | Examples |
| -------- | -------- |
| Dotfiles | shell, editor, terminal multiplexer, git ignore, fetch tool |
| Packages and apps | developer tools, GPU drivers, containers, Flatpak apps, own package repository |
| Security | USB key login, lock and power-off rules, intruder pictures |
| Boot | GRUB, Plymouth, boot order |
| Services and extras | workflow server, AI tools, git setup and clones, Wayland desktop |

xdump is a new tool: it takes the dotfiles and similar content of `dump` as its example profile, after removing
anything personal. `dump` itself is not changed.

## What exists

| Tool | Strength | Missing |
| ---- | -------- | ------- |
| chezmoi, yadm | dotfiles, templates, git | no packages or system settings, no GUI |
| Ansible, Nix Home Manager | complete, reproducible | a language to learn |
| Distro post-install menus | one click | fixed choices, not your setup |

Gap: your own setup, edited without code, with state and revert. No templating race with chezmoi.

## Profile
```text
my-setup/
  xdump.toml             profile, order, distro conditions
  modules/<name>/
    module.toml          packages per distro, files, settings, services
    apply.sh revert.sh status.sh     only when TOML is not enough
  files/                 dotfiles
```
Every module offers: status (set / partly / not), plan (every command, before anything), apply, revert, and says if
it needs root.

## Features

| Feature | Milestone |
| ------- | --------- |
| Engine, TOML modules, packages and Flatpak, dotfiles with diff and backup, TTY | M1 |
| Plan (dry run), revert, custom bash modules, review of imported scripts | M1 |
| Export / import of a profile as one file | M2 |
| Capture of the current machine into a profile | M2 |
| Git / GitHub or folder sync | M3 |
| Qt window with no-code editing | M3 |
| Desktop settings (GNOME / dconf, shortcuts, theme) | M4 |
| System settings (boot, udev, login) with their own safeguards | M5 |

## Platforms

| Distribution family | Version 1 |
| ------------------- | :-------: |
| fedora-like (`dnf`) | yes |
| debian-like (`apt`) | yes |
| arch-like (`pacman`) | yes |
| Windows, macOS, Android | no |

Front-ends: TTY and Qt, no APK; a local web page later `(assumed)`.
Code stays portable; Windows and other systems are not planned.

## Architecture
```text
include/xdump/ and src/xdump/
  core/        profile/, module/, plan/, state/
  distro/      fedora/, debian/, arch/
  actions/     packages/, files/, dconf/, services/, script/
  safety/      backup/, revert/, trust/, secrets/
  capture/
  sync/        folder/, git/, bundle/
  helper/      the only code that runs as root
  ui/{gui,tty}/
profiles/example/
tests/         containers of the 3 families
```
Reused: libx (ui, term widgets, app, privileged helper); xsuite installs the xsuite apps, xdump calls it instead of
repeating it `(assumed)`.

## Git sync
Commit automatic; push only after your confirmation, with a secret scan and a public-remote warning.

## Security
- A profile can run anything: treat an imported one as a program. First load lists scripts and root actions; the
  approved content is hashed; a change asks again.
- The interface never runs as root. A small helper runs one shown action through `sudo` / `pkexec`.
- Capture excludes keys, tokens, `.env`, browser and password-manager data by default; secrets never exported in
  clear.
- Boot and login changes: backup, revert module mandatory, typed confirmation; a mistake there can lock you out.

## Risks

| Risk | Answer |
| ---- | ------ |
| Package names differ per distro | mapping table, missing ones reported and skipped |
| Revert is never perfect (packages, scripts) | say what will not be undone, in the plan |
| Big scope (system settings) | last milestone |
| A personal value leaking into a public profile | capture filters and scan |

## Decisions

| Round | Decision |
| ----- | -------- |
| 1 | Name `xdump`; TOML + bash; fedora / debian / arch only; no APK |
| 1 | Packages, dotfiles, capture, desktop and system settings, export / import, git sync, GUI |
| 1 | Commit auto, push confirmed; no link with `dump` beyond an example profile |

## Open points
- A PyPI / AUR tool also named `xdump` (database copy): a package name clash on AUR.
- Sharing modules between users (a module repository): parked.
