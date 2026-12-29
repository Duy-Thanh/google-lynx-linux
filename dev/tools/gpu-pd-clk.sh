exec > /var/tmp/g4f.log 2>&1
mount -t debugfs d /sys/kernel/debug 2>/dev/null; uname -v; sync
pd() { echo "$(/lynx/rd32 18061e04 | sed 's/.*0x0000000//')$(/lynx/rd32 18062004 | sed 's/.*0x0000000//')"; }
sh /root/gpu/load.sh; sleep 2; echo "pd $(pd)"; ok=0; bad=0
for i in $(seq 300); do
  w=0; while [ $(pd) != 00 ] && [ $w -lt 40 ]; do usleep 50000; w=$((w+1)); done; [ $w = 40 ] && bad=$((bad+1))
  cat /sys/kernel/debug/clk/clk_summary > /tmp/cs && ok=$((ok+1))
  [ $i -le 3 -o $((i%50)) = 0 ] && { echo "read $i ok=$ok notoff=$bad"; /var/tmp/acpmlog 1020 2>/dev/null | grep -E "pend_grp" | tail -4 | tr '\n' ' '; echo; sync; }
done; grep g3d /tmp/cs; dmesg | tail -4 | cut -c1-140; echo G4FEND
