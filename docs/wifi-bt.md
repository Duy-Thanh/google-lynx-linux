# Wi-Fi and Bluetooth - survey 2026-12-29 (source only, nothing run)

The chip is Qualcomm WCN6740 = QCA6490 (PCI 17cb:1103), not Broadcom. Mainline calls it
WCN6855: `ath11k_pci` for Wi-Fi, `hci_qca` for Bluetooth. Both are already built as modules.

Sources: downstream `gs201-lynx-wlan.dtsi`, `gs201-lynx-bluetooth.dtsi`, `gs201-pcie.dtsi`,
`gs201-common.dtsi`, `pci/controller/dwc/pcie-exynos-{rc,gs201-rc-cal}.c`, `wlan/wcn6740/cnss2`.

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

A web search found no gs101 PCIe series. The local lore index has no PCIe mails, so check
lore again before writing.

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
- S2MPG13 LDO3/LDO18 are only read by our driver so far. Check that they are on.

## Steps
1. W1 PHY + controller driver, pinctrl and PCIe nodes, chip power. Goal: link up, 17cb:1103 seen.
2. W2 ath11k with firmware and board data. Goal: scan.
3. W3 connect, throughput, 15 min soak.
4. W4 Bluetooth over UART.
5. W5 power saving: L1 substates, host wake, link off when unused.
