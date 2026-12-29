# automatic GPU scaling + 15 min heavy load; stops above 95 C (GPU) or 45 C (battery)
exec > /var/tmp/g3d.log 2>&1
. /var/tmp/g710.env; SEC=${1:-900}
rmmod panthor; sleep 1; insmod /root/gpu/panthor.ko; sleep 2
D=$(ls -d /sys/class/devfreq/*gpu*); echo auto > $D/device/power/control
for z in /sys/class/thermal/thermal_zone*; do case $(cat $z/type) in g3d-thermal) Z=$z;; max170*) B=$z;; esac; done
for c in /sys/class/thermal/cooling_device*; do case $(cat $c/type) in devfreq-*) C=$c;; esac; done
for r in /sys/class/regulator/*; do case $(cat $r/name) in buck2s) R2=$r;; buck8s) R8=$r;; esac; done
s() { echo "$1 gpu=$(($(cat $Z/temp)/1000))C batt=$(($(cat $B/temp)/1000))C freq=$(($(cat $D/cur_freq)/1000000)) cool=$(cat $C/cur_state) b8s=$(cat $R8/microvolts) b2s=$(cat $R2/microvolts)"; }
dmesg | wc -l > /tmp/n; cat $D/governor; s idle
sleep 1000 | kmscube -D /dev/dri/card0 -c 480 > /tmp/kc 2>&1 & sleep 6; s kmscube; sleep 5; killall sleep; tail -1 /tmp/kc; s idle
glburn /dev/dri/renderD129 $SEC 83f3639c > /tmp/burn & P=$!; T=0
while kill -0 $P 2>/dev/null; do
  sleep 1; T=$((T+1)); g=$(cat $Z/temp); b=$(cat $B/temp)
  [ $T -le 5 -o $((T%30)) = 0 ] && { s "t=$T"; sync; }
  if [ $g -gt 95000 -o $b -gt 45000 ]; then s "STOP too hot"; kill $P; break; fi
done
wait $P; grep fps /tmp/burn | awk 'NR%6==1'; tail -2 /tmp/burn; sleep 5; s "after"; sleep 30; s "after 30 s"
cat $D/trans_stat
echo "kernel log:"; dmesg | tail -n +$(($(cat /tmp/n)+1)) | cut -c1-150 | tail -15; echo G3DEND
