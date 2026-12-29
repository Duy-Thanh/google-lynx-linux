# ACPM rate/voltage table (read only): fvmap.sh IDX
B=$((0x18531000)); r() { v=$(/lynx/rd32 $(printf %x $(($B+$1)))); echo $((${v##*= })); }
h=$((24*$1)); w0=$(r $h); w5=$(r $((h+20))); n=$(((w0>>8)&255)); o=$((w5&65535))
[ $1 = 9999 ] && exit; echo "idx $1 levels $n table +$o (raw $(printf '%08x %08x' $w0 $w5))"
[ $n -gt 0 ] && [ $n -lt 40 ] && [ $o -lt 28000 ] && for i in $(seq 0 $((n-1))); do echo "  $(($(r $((o+8*i)))/1000)) MHz  $(r $((o+8*i+4))) uV"; done
