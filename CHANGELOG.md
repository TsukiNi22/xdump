# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

| Scope | Content |
| ----- | ------- |
| `In Progress` | Work that hasn't been completed yet (typically listed under [pre-release]) |
| `Added`       | New features, files, or sections introduced in this release |
| `Removed`     | Existing features, files, or sections that have been deleted |
| `Changed`     | Existing features or sections that were modified (behavior, structure, or content) |
| `Fixed`       | Bugs or issues that have been resolved |

---

## [pre-release]

## [v1.1.0] - 2026-12-25

### Added
- Boot modules: `[grub]` variables, `[plymouth]` theme and `[boot]` EFI order, each with its revert
- Login modules: `[[pam]]` lines, `sufficient` or `optional` only, linked services left alone
- udev modules: rules given as `[[files]]` are reloaded, and reloaded again after a revert
- Safeguards of these modules: applied by name only, name of the computer typed, backup, `apply.sh` refused without `revert.sh`
- Example modules `boot-menu`, `security-key` and `usb-rule`, and their tests for a throwaway virtual machine

### Changed
- libx 0.8 is required to build; the CI uses its workflows `v0.8.0`, which sign the RPM of a release when the GPG secrets are set
- `setup.sh` is the shared one of libx, with `--pre` for the pre-release package
- An error which stops the application is told as `xdump: message: detail`
- Each package is built in its own distribution (Fedora, Debian 13, Arch) and installed in a clean container before it is published

### Fixed
- The DEB package starts on Debian 13 (it was built against the newer libraries of Fedora)
- The Arch package holds the files of the application (it was empty)
- The boot menu is made again on Debian, where `update-grub` is not in the `PATH` of a user
- A package, flatpak or service listed by several modules is recorded for each, and a revert removes it only with its last applied owner
- A shortcut which failed to be made is not added to the list of shortcuts
- A setting, file, boot variable or PAM line written by several modules keeps the value from before the first one, whatever the order of the reverts, and the plan tells the conflict
- A system file is written from what is on disk when the step runs, never from the pending edit of a step which failed
- A module whose boot menu, initramfs, udev reload, unit or script failed is partly set: applying or reverting it again finishes the work

## [1.0.0]

### Added
- Desktop modules (GNOME): `[theme]`, `[[settings]]` (gsettings or dconf) and `[[shortcuts]]`, each with its revert; shown in the plan and before approval
- Capture of the theme, the common desktop preferences and the custom shortcuts, secrets left out
- Editor of the window: theme, settings and shortcuts
- Packages (RPM, DEB, Arch), `setup.sh`, `xsuite.toml`, CI and HTML documentation

## [0.3.0]

### Added
- `sync`: the profile kept in a git repository (commit automatic, push after confirmation, secret scan, public repository warning) or in a folder (conflicts never overwritten)
- Window (Qt 6, `--gui`): modules with their plan, apply and revert, sync, theme and language
- Editing without TOML: modules created, changed and removed, files of the home added

## [0.2.0]

### Added
- `export` and `import`: a profile as one file, secrets and links left out, checked before anything is written
- `capture`: a new profile from the packages, flatpaks, user services and known dotfiles of a machine
- Secret filters: keys, tokens, passwords, `.env`, browser and password manager data

## [0.1.0]

### Added
- Engine: status, plan, apply and revert, with a journal of what was really changed
- Modules in TOML (packages, flatpaks, files, services) and custom bash modules
- Package managers of fedora, debian and arch like systems, missing packages reported and skipped
- Dotfiles copied or linked, with differences shown and backups restored by the revert
- Approval of a profile, asked again when it changes; typed confirmation for risky targets
- Command line (`status`, `plan`, `apply`, `revert`, `trust`, `profile`) and terminal menu
- Example profile and container test script
