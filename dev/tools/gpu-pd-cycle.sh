# G4 step 4: 200 power cycles with a checked picture, limits changed while off
exec > /var/tmp/g4b.log 2>&1
. /var/tmp/g710.env; S() { echo "$*"; sync; }
pd() { echo "$(/lynx/rd32 18061e04 | sed 's/.*0x0000000//')$(/lynx/rd32 18062004 | sed 's/.*0x0000000//')"; }
P=/sys/bus/platform/devices/28000000.gpu/power; D=$(ls -d /sys/class/devfreq/*gpu*); dmesg | wc -l > /tmp/n
S "avail $(cat $D/available_frequencies)"
off=0; ok=0; T0=$(cut -d. -f1 /proc/uptime)
for i in $(seq 200); do
  for w in 1 2 3 4 5 6 7 8 9 10; do x=$(pd); [ $x = 00 ] && break; usleep 100000; done; [ $x = 00 ] && off=$((off+1))
  glburn /dev/dri/renderD129 0.3 83f3639c | grep -q PASS && ok=$((ok+1))
  [ $((i%25)) = 0 ] && S "cycle $i off=$off ok=$ok"
done; S "200 cycles: off $off picture ok $ok, $(($(cut -d. -f1 /proc/uptime)-T0)) s"
S "== limits while off"; n=0; k=0; max=$(cat $D/max_freq)
for i in $(seq 20); do for f in 302000000 471000000 848000000 996000000 $max; do
  while [ $(pd) != 00 ]; do usleep 50000; done
  echo $f > $D/max_freq; usleep 60000; [ $(pd) = 00 ] && n=$((n+1))
done; done; S "limit writes with GPU still off: $n/100"
for f in 302000000 $max; do
  sleep 1; echo $f > $D/max_freq; S "limit $f set while off, pd=$(pd) cur=$(cat $D/cur_freq)"
  glburn /dev/dri/renderD129 6 83f3639c > /tmp/b & sleep 4; S "under load cur=$(cat $D/cur_freq)"; wait; tail -1 /tmp/b
done
sleep 1; S "== on/off by hand + rebind"; sh /var/tmp/gpu1.sh; sleep 1; S "pd=$(pd)"
glburn /dev/dri/renderD129 3 83f3639c | tail -1; sleep 1
echo "log:"; dmesg | tail -n +$(($(cat /tmp/n)+1)) | grep -iE "error|fail|timeout|fault|warn|oops|BUG|g3d" | grep -v "no regulator" | head; echo G4BEND
