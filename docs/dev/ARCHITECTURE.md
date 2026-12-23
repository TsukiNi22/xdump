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
