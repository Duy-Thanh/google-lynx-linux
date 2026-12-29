# G4 soak: load and idle in turns, stops above 95 C (GPU) or 45 C (battery)
exec > /var/tmp/g4h.log 2>&1
. /var/tmp/g710.env; SEC=${1:-900}; uname -v
pd() { echo "$(/lynx/rd32 18061e04 | sed 's/.*0x0000000//')$(/lynx/rd32 18062004 | sed 's/.*0x0000000//')"; }
D=$(ls -d /sys/class/devfreq/*gpu*); for z in /sys/class/thermal/thermal_zone*; do case $(cat $z/type) in g3d-thermal) Z=$z;; max170*) B=$z;; esac; done
dmesg | wc -l > /tmp/n; T0=$(cut -d. -f1 /proc/uptime); r=0; ok=0; off=0; mg=0; mb=0
while [ $(($(cut -d. -f1 /proc/uptime)-T0)) -lt $SEC ]; do
  r=$((r+1)); case $((r%4)) in 0) L=20; I=5;; 1) L=1; I=0;; 2) L=5; I=2;; 3) L=0.3; I=1;; esac
  glburn /dev/dri/renderD129 $L 83f3639c > /tmp/b & P=$!
  while kill -0 $P 2>/dev/null; do g=$(cat $Z/temp); b=$(cat $B/temp); [ $g -gt $mg ] && mg=$g; [ $b -gt $mb ] && mb=$b
    [ $g -gt 95000 -o $b -gt 45000 ] && { echo "STOP too hot $g $b"; kill $P; exit; }; sleep 0.5; done
  grep -q PASS /tmp/b && ok=$((ok+1)) || tail -1 /tmp/b
  sleep $I; w=0; while [ $w -lt 10 ]; do [ $(pd) = 00 ] && { off=$((off+1)); break; }; usleep 50000; w=$((w+1)); done
  [ $((r%10)) = 0 ] && { echo "$(($(cut -d. -f1 /proc/uptime)-T0))s rounds=$r ok=$ok off=$off maxgpu=$mg maxbatt=$mb"; sync; }
done; echo "END rounds=$r ok=$ok off=$off maxgpu=$mg maxbatt=$mb idle freq=$(cat $D/cur_freq) pd=$(pd)"
dmesg | tail -n +$(($(cat /tmp/n)+1)) | grep -iE "error|fail|timeout|timed|fault|warn|oops|BUG" | grep -v "no regulator" | head; echo G4HEND
