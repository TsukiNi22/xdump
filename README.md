# xdump

Rebuilds your Linux setup (packages, dotfiles, services, desktop, boot, login) from one editable profile.

> [!IMPORTANT]
> Linux only: it restores GRUB, PAM, udev, systemd, GNOME settings and distribution packages. No Windows version.

### Table of Contents
 - [Features](#features)
 - [Dependencies](#dependencies)
 - [Packages](#packages)
 - [Quick Setup 1 (All)](#quick-setup---1-all)
 - [Quick Setup 2 (Limited)](#quick-setup---2-limited)
 - [Usage](#usage)
 - [Profile](#profile)
 - [Unit tests](#unit-tests)
 - [Documentation](#documentation)
 - [License](#license)

## Features
- **Profile:** TOML for the basics, bash for the rest.
- **Safe:** plan before anything, backup and revert, approval of imported profiles.
- **Desktop:** theme, settings and keyboard shortcuts of GNOME.
- **Boot and login:** boot menu, screen and order, udev, PAM, all revertible.
- **Portable:** export to one file, capture a machine into a profile, secrets left out.
- **Everywhere:** fedora, debian and arch like systems.
- **Synced:** a git repository or a folder, nothing pushed without your yes.
- **Terminal and window:** commands, a menu, and editing without writing TOML.

## Dependencies
> [!CAUTION]
> This project's license does not apply to the content of the dependencies used by `xdump`.

| Name + Link | Status | Last Update |
| ----------- | ------ | ----------- |
| [libutils](https://github.com/TsukiNi22/libutils) | ![](https://github.com/TsukiNi22/libutils/actions/workflows/dispatch.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libutils) |
| [libx](https://github.com/TsukiNi22/libx) | ![](https://github.com/TsukiNi22/libx/actions/workflows/ci.yml/badge.svg) | ![](https://img.shields.io/github/last-commit/TsukiNi22/libx) |

Build requirements (only needed for the [Quick Setup 1](#quick-setup---1-all)):

| Name | Version | Fedora (`dnf`) | Debian/Ubuntu (`apt`) |
| ---- | ------- | -------------- | --------------------- |
| CMake | 3.20 | `cmake` | `cmake` |
| Clang | C++20 | `clang` | `clang` |
| libutils | 5.0 | `libutils` | `libutils` |
| libx | 0.8 | `libx libx-ui-dev` | `libx libx-ui-dev` |
| Qt (window, off with `-DXDUMP_GUI=OFF`) | 6.5 | `qt6-qtbase-devel` | `qt6-base-dev` |
| JSON and TOML headers | - | `json-devel tomlplusplus-devel` | `nlohmann-json3-dev libtomlplusplus-dev` |

At run time: `git`, `curl` and `bash`. Skipped with a notice when missing:
- **Desktop:** `gsettings` / `dconf`.
- **Boot:** `plymouth-set-default-theme`, `efibootmgr`.

## Packages
> [!NOTE]
> `xdump-pre` is the pre-release.

| File Name | Content |
| --------- | ------- |
| `xdump` | the program, its window and the example profile |

## Quick Setup - 1 (all)
> Setup into `/usr/local`

### Clone the repository
```bash
git clone https://github.com/TsukiNi22/xdump.git
cd xdump
```

### Build and install
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Optimized
cmake --build build --parallel 2
sudo cmake --install build
```

## Quick Setup - 2 (limited)
> Package repository of the releases (Fedora, Debian / Ubuntu, Arch)

```bash
curl -fsSL https://raw.githubusercontent.com/TsukiNi22/xdump/main/setup.sh | bash -s -- --install
```

Without `--install` the repository is only registered; `--pre` takes the pre-release package, `--no-sudo` runs as root.

## Usage
| Command | What it does |
| ------- | ------------ |
| `xdump` | Menu: check modules, see the plan, apply, revert |
| `xdump --gui` | Window: the same, plus editing and sync |
| `xdump status` | State of every module |
| `xdump plan [module...]` | What apply would do, nothing is run |
| `xdump trust` | Shows scripts and root actions, then approves |
| `xdump apply [module...]` | Sets the modules |
| `xdump revert [module...]` | Undoes what xdump changed |
| `xdump profile [folder]` | Shows or chooses the profile |
| `xdump capture <folder> [path...]` | New profile from this machine and given paths |
| `xdump export <file>` | Writes the profile as one file |
| `xdump import <file> <folder>` | Unpacks such a file into an empty folder |
| `xdump sync [push\|pull\|off]` | Sync state, sends or takes the profile |
| `xdump sync git <url>` | Keeps the profile in a git repository |
| `xdump sync folder <path>` | Keeps a profile copy in a folder |

The profile comes from `--profile`, then `XDUMP_PROFILE`, then the chosen one, then the current folder.

`apply` without a name leaves out optional, boot, udev and login modules.

Their plan asks for the name of this computer:
- typed, or given with `--confirm <host>`;
- never replaced by `--yes`.

> [!CAUTION]
> A profile runs commands and scripts, some as root. Approve it like you would a program.

### Sync
- **Git:** automatic commit, push after your yes.
  - A secret found stops it.
  - A public GitHub repository is asked about, even with `--yes`.
- **Folder:** only the changes since the last sync go over.
  - A file changed on both sides stops everything.
  - Choose with `--keep local` or `--keep remote`.

### Window
The `Editor` page:
- creates and removes modules, a removed one is kept aside;
- fills packages, flatpaks, services, needs, theme, settings and shortcuts;
- takes files from your home into the profile.

An edited profile is approved again before it applies.

## Profile
```text
my-setup/
├── xdump.toml                 # name, modules in order
├── modules/<name>/module.toml # packages, flatpak, files, services, desktop, boot, login
│                  apply.sh    # only when TOML is not enough (revert.sh, status.sh)
└── files/                     # dotfiles
```

```toml
[theme]
color-scheme = "prefer-dark"

[[settings]]
schema = "org.gnome.desktop.interface"
key = "clock-show-weekday"
value = true

[[shortcuts]]
name = "Terminal"
binding = "<Super>Return"
command = "ptyxis --new-window"
```

### Boot, udev and login
```toml
[grub]                  # /etc/default/grub, then the menu is regenerated
GRUB_TIMEOUT = 3

[plymouth]              # boot screen, the initramfs is rebuilt
theme = "spinner"

[boot]                  # EFI boot order, labels as efibootmgr shows them
order = ["Linux", "Windows Boot Manager"]

[[pam]]                 # one line added to /etc/pam.d/sudo
service = "sudo"
control = "sufficient"  # or "optional"
module = "pam_u2f.so"
arguments = ["cue"]

[[files]]               # a udev rule, the rules are reloaded
source = "files/udev/70-example.rules"
target = "/etc/udev/rules.d/70-example.rules"
```

| Safeguard | What it does |
| --------- | ------------ |
| Named only | Never part of an `apply` without names |
| Confirmation | Computer name asked, apply and revert |
| Backup | System file copied before writing |
| Revert | Undoes xdump changes, keeps later ones |
| Script | `apply.sh` refused without `revert.sh` |
| PAM | `sufficient` / `optional`, no `pam_permit.so`, no link |

> [!CAUTION]
> A mistake at boot or login can lock you out: try it in a VM first.

Keep a root shell open until a new login rule was tried.

See [profiles/example](profiles/example).

> [!IMPORTANT]
> The secret filters are a safety net, not a proof: read a captured profile before sharing it.

## Unit tests
```bash
make tests
```

[tests/vm](tests/vm) holds the boot, udev and login scripts.
They refuse to run outside a throwaway virtual machine.

## Documentation
- [HTML documentation](https://tsukini22.github.io/xdump/docs/)
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)
- [Manual tests](docs/dev/MANUAL-TESTS.md)

## License
[MIT](LICENSE)
