# Workspace

Every tree the port touches lives under `~/lynx-ws`:

```
~/lynx-ws/
  kernel/mainline      Linux 7.4 + dev/patches/backports (branch lynx-7.4), the tree we build;
                       upstream-bound changes live here, on top
  kernel/downstream    Google kernel checkout (whole `repo` tree) - reference only
  build/out            build output, boot-lynx.img
  tools/semcode        code search (indexer, CLI, MCP server)
  tools/mkbootimg
  tools/avbroot        signs the boot image
  tools/dtschema       Python venv with dtschema + yamllint (lx check)
  firmware/factory     factory image
  priv_keys            AVB/OTA private keys - never copy into a git tree
  repo              -> ~/google-lynx-linux, single source of truth (DTS, configs, docs, scripts, dev patch)
  lx                -> repo/scripts/lx (also in ~/.local/bin)
```

Compatibility symlinks stay at the old paths (`~/src/linux`,
`~/src/lynx-kernel`, `~/src/out-lynx`, `~/src/semcode`, `~/src/mkbootimg`,
`~/src/factory`), so older docs and tool configs keep working.

Under `kernel/downstream/private`:

| path | what |
|---|---|
| `google-modules/soc/gs` | SoC drivers (cal-if, mfd, thermal, pinctrl, ...) |
| `google-modules/display/samsung`, `display/common` | DPU/DECON, DSI, common panel code |
| `google-modules/bms` | charger, fuel gauge |
| `devices/google/gs201`, `devices/google/lynx` | SoC and board DTS; lynx panel driver (`lynx/display/panel-samsung-s6e3fc5.c`) |

Do not copy a single module out: its `.git` is a relative link into
`kernel/downstream/.repo`.

## `lx`

```
lx build                 build kernel + boot image (log: ~/build.log)
lx boot                  phone -> fastboot (serial, else adb) -> fastboot boot, wait for NCM
lx up                    build + boot
lx sh 'cmd' [secs]       run a command on the phone serial shell (/dev/ttyACM0)
lx check [-b]            check gs201-lynx.dtb against the DT bindings (-b: + changed bindings)
lx patch                 regenerate dev/patches/0001-gs201-upstream.patch and 0002-dev-debug.patch
lx grep [-m|-d|-D|-r] PAT [glob]
                         git grep in mainline (-m), the downstream paths above (-d),
                         every downstream module (-D), repo (-r) or -m -d -r (default)
lx where                 show the layout
```

Notes:

- New files in `mainline` must be `git add -N` before `lx patch`, otherwise
  they are missing from the dev patch (`lx patch` lists untracked files).
- `0001-gs201-upstream.patch` is what goes to LKML and stands on its own;
  `0002-dev-debug.patch` (progress codes, DSS, fbprobe) applies on
  top and is never sent. The split is by file (`DEV_FILES` in `scripts/lx`):
  keep debug code in those files. `lx patch` fails on debug markers in 0001.
- `gs201-lynx-dev.dts` = `gs201-lynx.dts` + lab bootargs: goes into vendor_kernel_boot (`lx dtbimg`).
- No DTB in the kernel any more: `lx boot` needs slot b active, and `lx dtbflash` after a DTS change.
  Lab-only DT goes there, `gs201-lynx.dts` stays upstream-shaped.
- `dts/`, `clk-gs201.c` and the gs201 clock dt-binding headers are synced from
  `repo/` by `build-kernel.sh`, so they are in neither patch.
- `lx` uses `/usr/bin/ping`: `/usr/local/bin/ping` is a firejail wrapper that
  fails on this host.
- `lx grep` is the fallback; code search goes through semcode first.

## Boot image signing

`lx build` signs `boot-lynx.img` with avbroot and `priv_keys/avb.key`, then
verifies it against `priv_keys/avb_pkmd.bin`; the build fails if either step
fails. `AVB_KEY= lx build` gives an unsigned image. avbtool still creates the
hash footer (partition name, size, rollback index, properties), avbroot only
adds the signature.

## semcode

Two indexes, each served by its own MCP server (Claude Desktop config
`~/.config/Claude/claude_desktop_config.json`):

| MCP server | database | git repo |
|---|---|---|
| `semcode` | `kernel/mainline/.semcode.db` | mainline |
| `semcode-ds` | `.../soc/gs/.semcode.db` | downstream `google-modules/soc/gs` |

Queries see the working tree (uncommitted edits included). Re-index after big
tree changes (rebase, new downstream drop):

```
IDX=~/lynx-ws/tools/semcode/target/release/semcode-index
cd ~/lynx-ws/kernel/mainline && $IDX -s . -d . -j 8
cd ~/lynx-ws/kernel/downstream/private/google-modules/soc/gs && $IDX -s . -d . -j 8
```

CLI check: `semcode -d . --git-repo . -q "f <function>"`. DTS files are not
indexed (C only): use `lx grep -d` for downstream DTS.

## Backports

`dev/patches/backports` holds series of other people that are on the list but not
merged yet. They are commits of the `lynx-7.4` branch (`git am` on v7.4) and are
not part of `0001-gs201-upstream.patch`:

- pmdomain: samsung: add support for Google GS101, v9 (André Draszik, 2026-12-26),
  with its bindings series. The MAINTAINERS hunks are left out.
