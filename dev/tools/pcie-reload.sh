# reload test: link up, chip seen, UFS still readable
exec > /var/tmp/w1e.log 2>&1
uname -v; cd /var/tmp/w1; lsmod | grep -q "^pcie_gs201" && rmmod pcie-gs201; lsmod | grep -q "^phy_gs201" && rmmod phy-gs201-pcie
insmod pwrseq-qcom-wcn.ko 2>/dev/null; insmod pci-pwrctrl-pwrseq.ko 2>/dev/null; insmod phy-gs201-pcie.ko; ok=0; u=0; dmesg | wc -l > /tmp/n; T=$(cut -d' ' -f1 /proc/uptime)
for i in $(seq ${1:-10}); do
  echo "load $i"; sync; insmod pcie-gs201.ko; r=$?
  d=/sys/bus/pci/devices/0000:01:00.0; [ "$(cat $d/vendor 2>/dev/null)$(cat $d/device 2>/dev/null)" = 0x17cb0x1103 ] && [ "$(cat $d/current_link_speed)" = "5.0 GT/s PCIe" ] && ok=$((ok+1)) || echo "  bad rc=$r"
  [ $i = 1 ] && { hexdump -C $d/config | head -2; cat $d/enable; }
  dd if=/dev/sda of=/dev/null bs=1M count=32 iflag=direct 2>/dev/null && u=$((u+1))
  [ $i -lt ${1:-10} ] && { rmmod pcie-gs201 || echo "  rmmod failed"; sleep 0.3; }; sync
done; echo "link ok $ok ufs ok $u"; dmesg | tail -n +$(($(cat /tmp/n)+1)) | grep -iE "error|fail|warn|timeout|down|lock|calib|BUG|Oops|unhandled" | cut -c1-140 | sort -k3 | uniq -c -f2 | head -12
grep -E "gs201-pcie|14800000" /proc/interrupts | awk '{print $1,$2,$NF}'; echo W1EEND
