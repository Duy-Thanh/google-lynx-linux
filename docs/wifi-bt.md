# Wi-Fi and Bluetooth - PCIe link up 2026-12-29 (W1 done)

The chip is Qualcomm WCN6740 = QCA6490 (PCI 17cb:1103), not Broadcom. Mainline calls it
WCN6855: `ath11k_pci` for Wi-Fi, `hci_qca` for Bluetooth. Both are already built as modules.

Sources: downstream `gs201-lynx-wlan.dtsi`, `gs201-lynx-bluetooth.dtsi`, `gs201-pcie.dtsi`,
`gs201-common.dtsi`, `pci/controller/dwc-whi/pcie-exynos-{rc,gs201-rc-cal}.c`, `wlan/wcn6740/cnss2`.
Careful: `pci/controller/dwc/` next to it is for a later SoC and differs (resets, lock checks,
PHY bits). `devices/google/gs201/BUILD.bazel` names `dwc-whi`.

## Hardware
| Item | Value |
|---|---|
| Host | PCIe channel 1 in HSI2, 1 lane, Gen2, DesignWare |
| Registers | elbi 14520000, udbg 14560000, phy 14550000, pcs 14540000, dbi 14800000, IA 14500000, sysreg 14420000 |
| Windows | config 60FFE000 + 0x2000, memory 60000000 + 0xFF0000 |
| Interrupts (GIC SPI) | 428 controller, 429-433 separate MSI (not used for Wi-Fi) |
| PHY isolation | PMU 0x3ec4 |
| PHY supplies | 0.85 V S2MPG13 LDO3, 1.8 V S2MPG13 LDO18 |
| Pins (gph2, pinctrl 14440000) | 0 PERST, 1 CLKREQ, 4 WLAN_EN, 5 0.95 V buck enable |
| Host wake | gpa6-1 Wi-Fi, gpa6-6 BT |
| BT | UART 181B0000 (APM USI1, SPI 69), BT_EN gpp16-2, BT wake gpp16-3 |
| IOMMU | SysMMU 145C0000 (SPI 446), S2MPU 145E0000 |

gph2-5 feeds both Wi-Fi and BT, so one driver has to own it (pwrseq-qcom-wcn).

## What mainline has
| Part | State |
|---|---|
| ath11k, hci_qca, pwrseq-qcom-wcn | support WCN6855 |
| pinctrl gph2, CMU_HSI2 PCIe clocks | our tree has them; DTS node of the pinctrl missing |
| PCIe controller | `pci-exynos.c` knows only exynos5433, other register layout -> new variant |
| PCIe PHY | none for gs101/gs201 -> new; the downstream table is about 200 writes |

Two web searches found no gs101 PCIe series on lore.

## Firmware
In the factory `vendor.img` (/vendor/firmware), extracted to `build/b1/wlan/fw`. Do not commit.
| File | Use |
|---|---|
| amss20.bin (WLAN.HSP.2.0.c12), m3.bin, regdb.bin | Wi-Fi firmware of Android |
| bdwlan.elf, bdwlang.elf | board data (calibration) of this phone type -> ath11k `board.bin` |
| hpbtfw21.tlv, hpnv21.bin, hpnv21g.bin | BT, same names as in `btqca.c` |

linux-firmware ships WLAN.HSP.1.1 for WCN6855. Which one works with ath11k here is open;
the board data must come from the phone. When to use the "g" files is open too.

## Risks
- HSI2 also holds UFS, which has our root file system. A wrong write there can stop UFS:
  do the first link tests with the NFS root.
- PCIe registers hang the bus without clocks, PHY isolation off and supplies on.
- ath11k wants 32 MSI vectors, or 1 as fallback. Buffers must be reachable by the device.
- S2MPU: UFS works through HSI2 today; whether PCIe traffic passes is not known.
- S2MPG13 LDO3 (0.85 V) and LDO18 (1.8 V) are on since the bootloader; always-on in our DTS.

## Steps
1. W1 PHY + controller driver, pinctrl and PCIe nodes, chip power. Goal: link up, 17cb:1103 seen.
2. W2 ath11k with firmware and board data. Goal: scan.
3. W3 connect, throughput, 15 min soak.
4. W4 Bluetooth over UART.
5. W5 power saving: L1 substates, host wake, link off when unused.

## W1 (2026-12-29): PCIe link, done
- `drivers/phy/samsung/phy-gs201-pcie.c`, `google,gs201-pcie-phy`: supplies, PMU isolation,
  clocks, PMA/PCS setup, PLL lock. Checked on the PC against the downstream function with fake
  registers: the same 169 writes in the same order.
- `drivers/pci/controller/dwc/pcie-gs201.c`, `google,gs201-pcie`: DesignWare glue. One
  interrupt for link events and MSIs. `dw_handle_msi_irq()` is exported for it.
- DTS: pinctrl_hsi2, pcie_1_phy, pcie_1 with the Wi-Fi chip, qcom,wcn6855-pmu for WLAN_EN,
  the 0.95 V buck as a fixed regulator. The soc node maps 0x60000000 + 16 MiB.
- Left out on purpose: ASPM (hidden, L1.2 needs the "IA" block to restore the CDR), the link
  retries of downstream, SysMMU, separate MSI lines, suspend.
- Open: the sources of the 1.8/1.3/1.9 V rails of the chip (placeholder regulator in the DTS).
- Images: boot-221-pcie.img, vkb-224-pcie.img, modules in build/b1/w1 and /root/wifi. All are loaded
  by hand, so a normal boot does not touch PCIe.
- Load order: pwrseq-qcom-wcn, pci-pwrctrl-pwrseq, phy-gs201-pcie, pcie-gs201.

### Results
- Link up at 5.0 GT/s x1 at every load: 10 of 10 with the NFS root, 30 of 30 with the root on
  UFS (`dev/tools/pcie-reload.sh`), UFS reads fine in between, 200 MB written and verified.
- Root port 144d:a5a5, chip 17cb:1103, BAR 0 = 2 MiB at 0x60000000. PLL and offset calibration
  without warnings.
- First version hung the CPU (APC Watchdog, twice): it wrote to the ELBI registers while the
  PHY was still isolated (PMU 0x3ec4 = 0). ELBI and DBI answer only after phy_power_on().
  Found with a printk before every step and a loop that writes dmesg to NFS.
- Harmless: "of_irq_parse_pci: failed" for the root port, there is no INTx map in the DTS.
- Not taken over from downstream: clearing bit 28 of CMU_HSI2 0x800 (automatic gating of
  OSCCLK). Keep it in mind if the link gets unstable or for L1.2.
- #221 is needed for the modules (exports dw_handle_msi_irq); boot_b still has #220.

## W2 (2026-12-29): ath11k loaded, boot ROM of the chip refuses the firmware, solved by A3 below

- Kernel #221, modules in build/b1/w2 and /root/wifi/w2. Needs
  `echo -n /newroot/lib/firmware > /sys/module/firmware_class/parameters/path` first.
- Works: ath11k_pci probes (wcn6855 hw2.1), 32 MSI vectors, BAR, DMA from RAM.
- Fails: "MHI did not load image over BHI", -110 after 20 s. BHI_STATUS stays 0.
- The boot ROM stops at 0xef0a0002 (TCSR_PBL_LOGGING 0x01b000f8), log at 0x01403da0:
  pbl_auth.c line 178. A junk image stops elsewhere (0xef128100), so the chip reads the RAM.
- Reason: WLAN_SECURE_BOOTN (0x01e22b24) reads 0x11111111, already right after WLAN_EN, and the
  ROM then wants a signature. Neither linux-firmware nor the Android amss20.bin is signed. The
  raw OEM fuse row and the key hash are 0. On Android others read 0x0 there.
- Same stall on another Pixel 7a: github.com/derekross/omamobile/issues/36 and
  omarchy-mobile PR 88. There Wi-Fi worked on 2026-12-12 with AoC started (Trusty, GSA, AoC)
  before WLAN_EN. No control test and no reason given.
- Idea, not verified: the AoC firmware has a UART to the Wi-Fi chip (UART_MAP_WIFI). Without
  AoC nobody drives that pin when the chip samples its straps.
- Ruled out here: S2MPU, SysMMU, HSI2 clocks, flow control credits, bus master, cold power
  cycle, global reset, BT_EN, 0 to 500 ms between the 0.95 V buck and WLAN_EN, firmware version.
- The secure boot check is not to be bypassed or written to; the goal is the power-up state of
  Android.
- Tools: dev/tools/chipdump.c (chip memory through the BAR 0 window), dev/tools/gpio.c. Never
  commit dumps: they hold the boot ROM and the serial number.
- Board data for later: bdwlang.elf if chip_id & 0x10, else bdwlan.elf, installed as board.bin.

## A1-A3 (2026-12-30): AoC first, then Wi-Fi scans

The WCN6855 boot ROM accepts the firmware once the AoC runs before WLAN power
(found by the omamobile project, linux-omamobile commit 7ac3b99; why is unknown).

- Kernel #223: Trusty, GSA and AoC drivers as modules (kernel/drivers/trusty,
  kernel/drivers/soc/google; DEV import, ALSA left out), DTS nodes, lynx.config,
  plus a DEV export of kthread_set_per_cpu (dev patch).
- Load order: trusty-core, trusty-log, trusty-ipc, trusty-virtio, gsa,
  gs201-aoc-sysmmu, mailbox-wc, aoc_core; then
  `echo aoc.bin > /sys/bus/platform/devices/181d0000.aoc/firmware`
  (82 services, firmware 14022723-polygon; touch still works).
- Only then: pwrseq-qcom-wcn, pci-pwrctrl-pwrseq, phy-gs201-pcie, pcie-gs201,
  the ath11k modules.
- Firmware from the factory vendor image (not committed): amss20.bin as
  amss.bin, m3.bin, regdb.bin, bdwlang.elf as board.bin (chip_id 0x12).
- Result: wlan0 up, scan finds networks on 2.4 and 5 GHz.

## W3 (2026-12-30): connect and soak, done

- wpa_supplicant 2.12 (Alpine apks installed by hand), WPA2, 5 GHz 80 MHz,
  -47 dBm, DHCP. PC to phone 145 Mbit/s in a single short test.
- Internet needed the USB default route removed first
  (`ip route del default via 10.15.19.1 dev usb0`); it wins over wlan0.
  Runtime only.
- Soak 15 min: 79 downloads of 100 MiB from the PC, 89-176 Mbit/s, 0% ping
  loss, no kernel errors, AoC 82 services, 43-44 C.
- `ip link set wlan0 down/up`: 20 of 20 reconnect, no crash.

## Known issue: firmware crash on driver removal

10 of 10 `rmmod ath11k_pci`: `firmware crashed: MHI_CB_EE_RDDM` about 0.1 s
after the driver sends QMI "wlan mode off" (inferred from the timeout stamp),
then `failed to wait wlan mode request (mode 4): -110` after 10 s. The module
still unloads, and the next insmod boots the chip and connects (10 of 10).
Seen first with the wrong board file, but it happens with the right one too.
Cause unknown (stock firmware). Not worked around. Suspend not tested.

## Autostart (2026-12-30, kernel #224)

`/lynx/init` runs `/etc/lynx/boot.sh` of the UFS root in the background (off with
`lynx.noauto` or `/etc/lynx/noauto`): GPU, AoC and its firmware, PCIe and ath11k,
the real MAC from the DT, wpa_supplicant and udhcpc (needs /root/wpa.conf). The
USB default route has metric 1000, so Wi-Fi wins. Install: dev/tools/boot-modules.sh
KSRC OUT DEST, copy DEST to /lib/lynx-modules/224/ and dev/rootfs/etc to the root.
3 of 3 temporary boots connected 13-14 s after start; reg.sh fine.

## Left

A real init system, W4 Bluetooth, W5 power saving.

## W4 (2026-12-30): Bluetooth

DTB `vkb-224-bt` (first try): `hci0` appears, setup times out, UART rx stays 0
although BT_EN is high. Cause: the USI had no `samsung,clkreq-on`, so UART RX
got no IP clock (USI_OPTION = 0x1). Writing 0x2 at run time made the chip answer:
version read, firmware and NVM download, soc logging off and HCI_RESET all pass.
The same setting is in omamobile's working lynx port.

`vkb-225-btclk` FLASHED (clkreq-on in the DT, 7 ms ramp): rx works from boot.

The silence after HCI_RESET was the firmware: the `hpbtfw21.tlv` / `hpnv21g.bin`
from the factory vendor.img. With the `linux-firmware` files the setup completes
(BTFW.HSP.2.1.0-00680, hci0 present, Wi-Fi off). Use the linux-firmware files.
The stock ones are saved on the phone in /root/bt-stockfw.

### BT and Wi-Fi exclude each other (2026-12-30, solved, see below)

| Chip powered on | BT setup | WLAN boot |
| --- | --- | --- |
| AoC not running | ok | fails (boot ROM, W2; `mhi -110` when BT was first) |
| AoC running | patch download times out | ok |

- AoC alone is enough to break BT: no PCIe, WLAN_EN low. wlan0 down or ath11k
  removed changes nothing. Turning UART auto flow control off changes nothing;
  the chip itself stops (our CTS goes high).
- BT first, then AoC: BT stays alive (polled over the HCI user channel), but
  the WLAN side then does not boot.
- boot.sh: load() now skips modules that are already loaded (it used to abort).

Second round (04:00-04:30), the BT core boots in another mode when the AoC runs:

- Version read works in both modes. With the AoC on, the chip answers no HCI
  command at all (even with 0 bytes) and stays at 115200 after the baud rate
  command, so at 3 Mbaud it looks dead.
- At 115200 it takes the whole patch: every segment gets `04 0e 06 01 00 fc 00
  1e 03` (AoC off: no answer per segment, as the file asks) and the last one the
  event `04 ff 05 00 00 00 13 01`. The NVM goes the same way. btqca stops at the
  extra byte ("TLV response size mismatch"). After patch + NVM, HCI_RESET still
  gets no answer. Same with the vendor and the linux-firmware patch.
- Of all AP GPIO banks only gpa3-3 (our CTS, the chip's RTS) changes when the
  AoC starts: weakly pulled high while the chip is off. A pull-down there does
  not help, so it is a symptom. BT_WAKE (gpp16-3) high does not help.
- Android's HAL uses the normal order (version, baud, patch, NVM, reset), so on
  Android the BT core boots in the normal mode although the AoC runs. btpower
  keeps the 0.95 V buck on; hci_qca drops it. In an old Android log WLAN_EN is
  first raised at 11.66 s, before the AoC comes online at 13.60 s.

### Cause and fix: AoC board id

The AoC node had no `google,board-id`/`google,board-rev`, so the firmware got
0x20202 ("Assuming R4/O6 board configuration" in dmesg), a Pixel 6 board, and
not the 0x30501 / 0x10000 that the stock DTB gives (`aoc-board-id`, "L10").
Tested with an aoc_core.ko that has the right id as its default: BT setup at
3 Mbaud and Wi-Fi work together, stock hci_qca/btqca, no other change. Which pad
the wrong id breaks was not looked up.

Ruled out on the way: 0.95 V buck kept on from before the AoC start plus a
WLAN_EN pulse, as Android does (BT still failed with the wrong id).

DTB `vkb-226-aocid` has the ids: FLASHED. Normal boot with the stock modules: GPU,
AoC (82 services), Wi-Fi and BT setup all fine, no timeout or crash. Touch with
the new AoC board id works too (no errors in the log).

### BlueZ and autostart (2026-12-30)

- Alpine `bluez` + `bluez-btmgmt` 5.88 (installed over Wi-Fi with apk).
- The controller comes up unconfigured. boot.sh sets the address of
  /chosen/config/bt_addr with `btmgmt public-addr`, then starts dbus and bluetoothd.
- 20 s scan with Wi-Fi connected: 43 devices, no error.
- Autostart: 3 of 3 normal boots with Wi-Fi, GPU and Bluetooth (powered, br/edr +
  le), no timeout. /run is on the disk, a stale dbus.pid had stopped dbus once.
- Left (TODO.md): pairing, soak, kernel options.
- A new rootfs needs: the two packages, linux-firmware hpbtfw21.tlv + hpnv21g.bin
  in /lib/firmware/qca, modules from dev/tools/boot-modules.sh.

### Kernel #225: Bluetooth options (2026-12-30)

BT_LE, BT_RFCOMM (+ TTY), BT_BNEP, UHID, INPUT_UINPUT and AF_ALG hash/skcipher on
in configs/lynx.config; rfcomm, bnep, hidp loaded by boot.sh (not needed for BT to
start, #224 has no rfcomm/bnep). 3 of 3 temporary boots: Wi-Fi, BT, GPU fine, scan
42 devices, reg.sh fine. FLASHED to boot_b. Modules in /lib/lynx-modules/225.
First normal boot of #225: Wi-Fi joined only at 21.6 s (usually ~10.6 s) and got its
address about 20 s later, because udhcpc had started before the link was up. boot.sh now
waits for the link and retries every 3 s. After that 3 of 3 normal boots with an address
at ~12 s, and 6 of 6 with time marks: wpa_supplicant 6.0 s, joined 10.7 s (one scan is
about 4.6 s), address by ~12 s, "done" always after "associated". The slow join has not come
back in 9 boots. It would fit one missed scan and a second one; not proven.
