# G1 stability: 30 runtime suspend/resume cycles, 10 rebinds
P=/sys/bus/platform/devices/28000000.gpu/power; D=/sys/bus/platform/drivers/panthor
dmesg > /tmp/d0; n=0; b=0; s=0
for i in $(seq 30); do
  echo on > $P/control; usleep 200000; [ "$(cat $P/runtime_status)" = active ] && n=$((n+1))
  echo auto > $P/control; usleep 300000; [ "$(cat $P/runtime_status)" = suspended ] && s=$((s+1))
done
for i in $(seq 10); do
  echo 28000000.gpu > $D/unbind; usleep 200000
  echo 28000000.gpu > $D/bind && [ -e $D/28000000.gpu ] && b=$((b+1)); usleep 300000
done
echo "resume $n/30 suspend $s/30 rebind $b/10"
dmesg | tail -n +$(($(wc -l < /tmp/d0)+1)) | grep -iE "error|fail|timeout|fault|warn|oops|BUG" | grep -v "no regulator (mali)" | sort | uniq -c | head
echo G1END
