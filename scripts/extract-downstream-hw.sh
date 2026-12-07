#!/usr/bin/env bash
# Extract hardware facts from downstream gs201/lynx DT for docs/hardware.md.
# Usage: scripts/extract-downstream-hw.sh [workdir]
set -euo pipefail

WORK="${1:-$HOME/src/lynx-downstream}"
REPO="https://android.googlesource.com/kernel/devices/google/gs201"
BRANCH="${BRANCH:-android-gs-lynx-6.1-android16}"

mkdir -p "$WORK"
cd "$WORK"

if [ ! -d gs201 ]; then
	git clone --depth 1 -b "$BRANCH" "$REPO" gs201
fi

D=gs201/dts
section() { printf '\n== %s ==\n' "$1"; }

section "branch / tree"
git -C gs201 log -1 --format='%H %cd %s'
ls "$D"

section "chosen / aliases"
grep -n -A6 -E '^\s*(chosen|aliases)\s*\{' "$D"/gs201.dtsi || true

section "cpus"
grep -n -E 'cpu@|compatible = "arm,cortex' "$D"/gs201-cpu.dtsi | head -n 40 || true

section "gic / timer"
grep -n -B1 -A3 -E 'arm,gic|arm,armv8-timer' "$D"/gs201.dtsi || true

section "uart"
grep -n -B2 -A8 -E 'uart' "$D"/gs201-usi.dtsi \
	| grep -E 'serial@|compatible|reg =|interrupts|status|uart' | head -n 60 || true

section "pinctrl banks"
grep -n -E 'pinctrl@' "$D"/gs201.dtsi "$D"/gs201-pinctrl.dtsi || true

section "cmu"
grep -n -E 'clock-controller@|cmu' "$D"/gs201.dtsi | head -n 40 || true

section "ufs / pcie / gpu"
grep -n -E 'ufs@|pcie@|mali@|gpu@|compatible' \
	"$D"/gs201-ufs.dtsi "$D"/gs201-pcie.dtsi "$D"/gs201-gpu.dtsi | head -n 40 || true

section "lynx board files"
ls "$D" | grep -i lynx || echo "no lynx-* files in dts/"

section "lynx board: touch / wlan / panel / charger / gauge"
grep -rn -E 'compatible = ' "$D" --include='*lynx*' \
	| grep -i -E 'touch|goodix|synaptics|fts|sec_ts|wlan|bcm|brcm|panel|max77|chg|gauge|fg' \
	| head -n 60 || true

section "debug console (serial_0) / chosen"
grep -n -B2 -A16 -E 'serial_0: serial@' "$D"/gs201-usi.dtsi || echo "serial_0 not in gs201-usi.dtsi"
grep -rn -A6 -E '^\s*chosen\s*\{' "$D" || true

section "gic full reg"
grep -n -A6 -E 'gic: interrupt-controller@' "$D"/gs201.dtsi || true

section "cpu core types"
grep -n -E 'compatible|capacity-dmips-mhz' "$D"/gs201-cpu.dtsi | head -n 30 || true

section "pcie endpoints"
grep -n -E 'pcie@|ep-device-type|wlan|cp|modem|num-lanes' "$D"/gs201-pcie.dtsi | head -n 30 || true

section "candidate board DT repos"
for r in lynx pantah; do
	n=$(git ls-remote --heads "https://android.googlesource.com/kernel/devices/google/$r" 2>/dev/null | grep -c lynx || true)
	printf '%s: %s\n' "$r" "${n:-0}"
done

LYNX_BRANCH="${LYNX_BRANCH:-$BRANCH}"
if [ ! -d lynx ]; then
	git clone --depth 1 -b "$LYNX_BRANCH" \
		"https://android.googlesource.com/kernel/devices/google/lynx" lynx
fi
L=lynx

section "lynx tree"
git -C "$L" log -1 --format='%H %cd %s'
find "$L" -name '*.dts*' | sort

section "debug console: serial_0 / stdout-path / bootargs"
grep -rn -B1 -A12 -E 'serial_0: serial@' "$D" "$L" | head -n 40 || true
grep -rn -E 'stdout-path|bootargs|earlycon|console=' "$D" "$L" | head -n 20 || true

section "lynx: touch / wlan / panel / charger / tcpc / gauge"
grep -rn -E 'compatible = ' "$L" --include='*.dts*' \
	| grep -i -E 'touch|goodix|synaptics|fts|sec_ts|wlan|bcm|brcm|panel|max77|chg|charger|tcpc|gauge|fg' \
	| sort -u | head -n 80 || true

section "lynx: pcie users"
grep -rn -B2 -A4 -E '&pcie_[01]' "$L" | grep -E 'pcie_|status|ep-device|wlan|cp' | head -n 30 || true

section "lynx: panel / usb-tcpc / gauge / pmic"
grep -rn -E 'compatible = |panel|i2c@|reg = ' \
	"$L"/dts/gs201-lynx-display.dtsi "$L"/dts/gs201-lynx-usb.dtsi \
	"$L"/dts/gs201-lynx-battery.dtsi "$L"/dts/gs201-lynx-pmic.dtsi \
	| grep -v -E 'regulator-fixed|thermal' | head -n 60 || true

section "framebuffer / ramoops / reserved-memory"
grep -rn -B2 -A6 -E 'ramoops|framebuffer|fb_handover|splash|cont_splash|debug_kinfo' \
	"$D"/gs201-rmem.dtsi "$D"/gs201.dtsi "$L"/dts/gs201-lynx-display.dtsi | head -n 80 || true