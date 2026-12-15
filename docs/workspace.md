# Workspace

All trees the port touches are reachable from one directory, `~/lynx-ws`
(symlinks, nothing copied):

| link | points to | what |
|---|---|---|
| `mainline` | `~/src/linux` | Linux 7.4-rc6, the tree we build; upstream-bound changes live here |
| `repo` | `~/google-lynx-linux` | this repo, single source of truth (DTS, configs, docs, scripts, dev patch) |
| `ds-gs` | `~/src/lynx-kernel/private/google-modules/soc/gs` | downstream SoC drivers (cal-if, mfd, thermal, pinctrl, ...) — reference only |
| `ds-gs201` | `~/src/lynx-kernel/private/devices/google/gs201` | downstream gs201 DTS — reference only |
| `ds-lynx` | `~/src/lynx-kernel/private/devices/google/lynx` | downstream lynx board DTS — reference only |
| `out` | `~/src/out-lynx` | build output, `boot-lynx.img` |
| `lx` | `repo/scripts/lx` | the workflow tool below (also in `~/.local/bin`) |

## `lx`

```
lx build                 build kernel + boot image (log: ~/build.log)
lx boot                  phone -> fastboot (serial, else adb) -> fastboot boot, wait for NCM
lx up                    build + boot
lx sh 'cmd' [secs]       run a command on the phone serial shell (/dev/ttyACM0)
lx patch                 regenerate dev/patches/0001-dev-boot-instrumentation.patch
lx grep [-m|-d|-r] PAT [glob]
                         git grep in mainline (-m), downstream (-d), repo (-r) or all
lx where                 show the layout
```

Notes:

- New files in `mainline` must be `git add -N` before `lx patch`, otherwise
  they are missing from the dev patch (`lx patch` lists untracked files).
- `clk-gs201.c` and the gs201 clock dt-binding headers are synced from
  `repo/kernel/` by `build-kernel.sh`, so they are excluded from the patch.
- `lx` uses `/usr/bin/ping`: `/usr/local/bin/ping` is a firejail wrapper that
  fails on this host.
- `lx grep` is the fallback; code search goes through semcode first.

## semcode

Two indexes, each served by its own MCP server (Claude Desktop config
`~/.config/Claude/claude_desktop_config.json`):

| MCP server | database | git repo |
|---|---|---|
| `semcode` | `~/src/linux/.semcode.db` | mainline (`~/src/linux`) |
| `semcode-ds` | `ds-gs/.semcode.db` | downstream `google-modules/soc/gs` |

Queries see the working tree (uncommitted edits included). Re-index after big
tree changes (rebase, new downstream drop):

```
cd ~/src/linux && ~/src/semcode/target/release/semcode-index -s . -d . -j 8
cd ~/lynx-ws/ds-gs && ~/src/semcode/target/release/semcode-index -s . -d . -j 8
```

CLI check: `semcode -d . --git-repo . -q "f <function>"`. DTS files are not
indexed (C only): use `lx grep -d` for downstream DTS.
