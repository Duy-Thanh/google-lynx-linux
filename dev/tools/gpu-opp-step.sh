# raise the GPU one OPP at a time; stop when a rail is below the ACPM table,
# a pixel is wrong, the kernel complains or the GPU is over 70 C
exec > /var/tmp/g3b.log 2>&1
. /var/tmp/g710.env; D=$(ls -d /sys/class/devfreq/*gpu*); echo on > $D/device/power/control
v() { for r in /sys/class/regulator/*; do [ $(cat $r/name) = $1 ] && cat $r/microvolts; done; }
stop() { echo "STOP: $1"; echo 302000000 > $D/userspace/set_freq; sleep 1; sh /var/tmp/g3st.sh; echo G3B_END; exit 1; }
chk() { a=$(v buck8s); b=$(v buck2s); T=$(cat /sys/class/thermal/thermal_zone3/temp)
  [ $a -ge $1 ] && [ $b -ge $2 ] || stop "rail low: buck8s $a < $1 or buck2s $b < $2"
  [ $T -lt 70000 ] || stop "temperature $T"; }
while read f l2 sh; do
  dmesg | wc -l > /tmp/n; echo "== $f need buck8s $l2 buck2s $sh"; sync
  echo $f > $D/userspace/set_freq || stop "set_freq"; usleep 300000; chk $l2 $sh; sh /var/tmp/g3st.sh; sync
  [ $(cat $D/cur_freq) = $f ] || stop "clock did not follow"
  gltest /dev/dri/renderD129 6000 > /tmp/g1 & for i in 1 2 3 4 5; do sleep 2; chk $l2 $sh; done; sh /var/tmp/g3st.sh; wait
  tail -1 /tmp/g1; grep -q PASS /tmp/g1 || stop gltest
  tibtest /dev/dri/renderD129 10 > /tmp/g2; tail -1 /tmp/g2; grep -q PASS /tmp/g2 || stop tibtest
  chk $l2 $sh; dmesg | tail -n +$(($(cat /tmp/n)+1)) | grep -iE "panthor|fault|error|timeout" && stop "kernel log"
done <<X
302000000 531250 518750
470000000 562500 550000
603000000 606250 575000
750000000 643750 600000
885000000 693750 631250
996000000 712500 687500
X
echo ALL_OK; echo 302000000 > $D/userspace/set_freq; sleep 1; sh /var/tmp/g3st.sh; echo G3B_END
