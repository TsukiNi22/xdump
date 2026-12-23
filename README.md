# xdump

Rebuilds your Linux setup: packages, dotfiles and services, from one editable profile.

## Features
- **Profile:** TOML for the basics, bash for the rest
- **Safe:** plan before anything, backup and revert, approval of imported profiles
- **Portable:** export to one file, capture a machine into a profile, secrets left out
- **Everywhere:** fedora, debian and arch like systems
- **Terminal:** commands and a menu

## Quick Setup
Needs CMake, clang, [libutils](https://github.com/TsukiNi22/libutils) 5 and [libx](https://github.com/TsukiNi22/libx) 0.6.

```bash
make
./xdump --profile profiles/example
```

## Usage
| Command | What it does |
| ------- | ------------ |
| `xdump` | Menu: check modules, see the plan, apply, revert |
| `xdump status` | State of every module |
| `xdump plan [module...]` | What apply would do, nothing is run |
| `xdump trust` | Shows the scripts and root actions, then approves the profile |
| `xdump apply [module...]` | Sets the modules |
| `xdump revert [module...]` | Undoes what xdump changed |
| `xdump profile [folder]` | Shows or chooses the profile |
| `xdump capture <folder> [path...]` | A new profile from this machine, plus the paths given |
| `xdump export <file>` | Writes the profile as one file |
| `xdump import <file> <folder>` | Unpacks such a file into an empty folder |

The profile comes from `--profile`, then `XDUMP_PROFILE`, then the chosen one, then the current folder.

> [!CAUTION]
> A profile runs commands and scripts, some as root. Approve it like you would a program.

## Profile
```text
my-setup/
├── xdump.toml                 # name, modules in order
├── modules/<name>/module.toml # packages, flatpak, files, services
│                  apply.sh    # only when TOML is not enough (revert.sh, status.sh)
└── files/                     # dotfiles
```

See [profiles/example](profiles/example).

> [!IMPORTANT]
> The secret filters are a safety net, not a proof: read a captured profile before sharing it.

## Unit tests
```bash
make tests
```

## Documentation
- [Idea](docs/dev/IDEA.md)
- [Architecture](docs/dev/ARCHITECTURE.md)
- [Roadmap](docs/dev/ROADMAP.md)
- [Manual tests](docs/dev/MANUAL-TESTS.md)

## License
[MIT](LICENSE)
