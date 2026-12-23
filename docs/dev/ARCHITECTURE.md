# Architecture

Rules: [common architecture of xsuite](https://github.com/TsukiNi22/libx/blob/main/docs/dev/ARCHITECTURE.md).

```text
xdump/
├── include/xdump/ · src/xdump/ · tests/
│   ├── core/                 no interface
│   │   ├── profile/          manifest, modules, order
│   │   ├── plan/             dry run, state, apply, revert
│   │   ├── action/           packages, files, desktop settings, services, script, boot, udev, PAM
│   │   ├── safety/           backup, trust, secret filters
│   │   ├── capture/          profile from the current machine
│   │   └── sync/             bundle, folder, git
│   ├── platform/linux/       fedora/, debian/, arch/
│   ├── helper/               the only code that runs as root
│   └── ui/
│       ├── tty/
│       └── gui/              Qt, no-code editing
├── tests/vm/                 boot, udev and login, in a throwaway VM
└── profiles/example/         example profile
```

| Replaced by libx | In xdump |
| ---------------- | -------- |
| `app/privilege` | base of `helper/` |
| `term` | TUI, live output of a module |
| `ui`, `design/` | Qt theme and texts |
| `app`, `suite` | settings, logs, packaging |

## Records and shared targets

| Rule | Where |
| ---- | ----- |
| Every module records what it needs, even when another one already did it | `core/action/claims` |
| The value from before xdump is the one of the first record; a revert with owners left applied only undoes what it wrote over them | `core/action/claims` |
| A step which edits a shared file or list reads it again when it runs | `Step::prepare` |
| A record is `unfinished` until the step which completes it succeeds: the module is partly set | `Step::recordedFirst`, `Step::completes`, `Journal::unfinished` |
