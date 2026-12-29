# charge limits by temperature, tested by shifting TOff of the gauge (128 = 1 C)
exec > /var/tmp/chgt.log 2>&1
mount -t debugfs d /sys/kernel/debug 2>/dev/null
G=$(ls -d /sys/class/power_supply/max170*); C=/sys/class/power_supply/max77759-charger; R=/sys/kernel/debug/regmap/0-0066-charger/registers
TO=0x1eba; restore() { i2cset -f -y 0 0x36 0x2d $TO w; }; trap restore EXIT INT TERM HUP
s() { echo "$1: temp=$(cat $G/temp) mode=$(grep '^b9:' $R | cut -c5-6) cc=$(cat $C/constant_charge_current_max) fv=$(cat $C/constant_charge_voltage_max) health=$(cat $C/health) status=$(cat $C/status) online=$(cat $C/online) Ibat=$(cat $G/current_now)"; }
uname -v; s start; REAL=$(cat $G/temp); echo "real $REAL"
for t in 100 210 230 300 430 450 500 445 435 410 390 -30 10 25; do
  v=$(( (TO + (t-REAL)*128/10) & 0xffff )); i2cset -f -y 0 0x36 0x2d $(printf 0x%04x $v) w; sleep 13; s "fake $t"
done
restore; sleep 13; s "restored"; echo "TOff $(i2cget -f -y 0 0x36 0x2d w)"
echo "no sensor:"; echo 0-0036 > /sys/bus/i2c/drivers/max17042/unbind; sleep 13; echo "mode=$(grep '^b9:' $R | cut -c5-6) health=$(cat $C/health) status=$(cat $C/status)"
echo 0-0036 > /sys/bus/i2c/drivers/max17042/bind; sleep 14; G=$(ls -d /sys/class/power_supply/max170*); s "sensor back"
dmesg | grep -iE "battery temperature|max77759-charger|Oops:|BUG:|WARNING: d" | cut -c1-120; echo CHGTEND
