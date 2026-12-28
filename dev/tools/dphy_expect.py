#!/usr/bin/env python3
"""Step 4.3c1: compute the DSIM0 + D-PHY registers the way downstream
cal_9845/dsim_reg.c does and compare them with what ABL left. Read only.
  dphy_expect.py --print      only the expected values
  dphy_expect.py              read the phone (mainline running, display on)
"""
import os, re, subprocess, sys
H = os.path.expanduser('~')
SRC = open(H + '/lynx-ws/kernel/downstream/private/google-modules/display/samsung/cal_9845/dsim_reg.c').read()
HS, ESC, P, M, S, K, LANES, HZ = 1102, 20, 2, 0xb3, 2, 0x5cab, 4, 60
W, HT, SLICE_W, SLICES = 1080, 2400, 540, 2

word = HS // 16
div = word // ESC
if word // div > ESC:
    div += 1
esc = word // div
bdphy = [int(x, 16) for x in re.findall(r'0x\w+', re.search(r'b_dphyctl\[14\] = \{(.*?)\};', SRC, re.S).group(1))][esc - 7]
tab = [tuple(map(int, r.split(','))) for r in re.findall(r'\{(\d+(?:, *\d+){9})\}', SRC)]
row = min((r for r in tab if r[0] >= HS), key=lambda r: r[0])
_, ckp, ckz, ckpost, cktr, hsp, hsz, hstr, lpx, hsx = row
def arr(n):
    b = re.sub(r'/\*.*?\*/', '', re.search(n + r'\[\] = \{(.*?)\};', SRC, re.S).group(1), flags=re.S)
    return [int(x, 16) for x in re.findall(r'0x\w+', b)]
wclk = HS * 1000000 // 16
maxt = 10**9 * 100 // (HZ * 101) - 1000 * 1000
mint = (HT * W // 3 * 3 + HT * 7) * 10**9 // (2 * LANES * wclk)
under = -(-((maxt - mint) * wclk // 10**9) // 100)

E = []   # (address, mask, value, name)
def e(b, o, v, n, m=0xffffffff): E.append((b + o, m, v, n))
D, B, Y = 0x1c2c0000, 0x1c2e0000, 0x1c2e0100
e(D, 0x20, 1 << 26 | 1 << 25 | 1 << 20 | 1 << 17 | 1 << 16 | 0x1f << 8 | div, 'CLK_CTRL')
e(D, 0x24, 0, 'DESKEW_CTRL en', 1 << 15)
e(D, 0x28, 0xffffff, 'TIMEOUT')
e(D, 0x2c, 0xa << 21, 'ESCMODE')
e(D, 0x30, HT, 'NUM_OF_TRANSFER')
e(D, 0x34, under, 'UNDERRUN_CTRL')
e(D, 0x38, W // 3, 'THRESHOLD')
e(D, 0x3c, HT << 16 | W // 3, 'RESOL')
e(D, 0x4c, 1 << 19 | 0x3e << 9 | 1 << 7 | (LANES - 1) << 5 | 0x1f, 'CONFIG')
e(D, 0x64, 1, 'SFR_CTRL shadow', 1)
e(D, 0x74, 1 << 3 | SLICES, 'CPRS_CTRL')
e(D, 0x78, SLICE_W << 16 | SLICE_W, 'SLICE01')
e(D, 0x80, 0, 'CMD_CONFIG go', 1 << 16)
e(D, 0x84, W * 2 // 100, 'CMD_TE_CTRL0')
e(D, 0x88, HS * 95 * 100 // HZ // 16 << 16 | HS * 110 * 100 // HZ // 16, 'CMD_TE_CTRL1')
for i, v in enumerate(arr('DSIM_PHY_BIAS_CON_VAL')): e(B, 4 * i, v, 'BIAS_CON%d' % i)
pll = arr('DSIM_PHY_PLL_CON_VAL')
pll[0] = 1 << 12 | S << 8 | P; pll[1] = K; pll[2] = M
pll[6] = pll[6] & ~0xf00 | 3 << 8; pll[7] = 500 * P
for i, v in enumerate(pll): e(Y, 4 * i, v, 'PLL_CON%d' % i)
e(Y, 0x40, 1, 'PLL_STAT0 lock', 1)
e(Y, 0x200, 3, 'MC_GNR_CON0', 3)
e(Y, 0x204, arr('DSIM_PHY_MC_GNR_CON_VAL')[1], 'MC_GNR_CON1')
for i in (0, 1): e(Y, 0x208 + 4 * i, arr('DSIM_PHY_MC_ANA_CON_VAL')[i], 'MC_ANA_CON%d' % i)
t0 = 1 << 12 | lpx << 4
for i, v in enumerate((t0, ckz << 8 | ckp, hsx << 8 | cktr, ckpost, bdphy)): e(Y, 0x230 + 4 * i, v, 'MC_TIME_CON%d' % i)
e(Y, 0x250, 0, 'MC_DESKEW_CON0')
for l in range(LANES):
    b = Y + 0x100 * l
    e(b, 0x300, 3, 'MD%d_GNR_CON0' % l, 3)
    e(b, 0x304, arr('DSIM_PHY_MD_GNR_CON_VAL')[1], 'MD%d_GNR_CON1' % l)
    for i, v in enumerate(arr('DSIM_PHY_MD_ANA_CON_VAL')): e(b, 0x308 + 4 * i, v, 'MD%d_ANA_CON%d' % (l, i))
    for i, v in enumerate((t0, hsz << 8 | hsp, hsx << 8 | hstr, 0x30, bdphy)): e(b, 0x330 + 4 * i, v, 'MD%d_TIME_CON%d' % (l, i))

# only ranges the downstream device tree gives to DSIM0 and its PHY
assert all(D <= a < D + 0x300 or B <= a < B + 0x100 or Y <= a < Y + 0x700 for a, *_ in E)
if '--print' in sys.argv:
    print('word %d esc %d div %d timing row %s underrun %d' % (word, esc, div, row, under))
    for a, m, v, n in E: print('%08x %-16s %08x mask %08x' % (a, n, v, m))
    sys.exit()

got = {}
regs = [a for a, *_ in E]
for i in range(0, len(regs), 8):
    cmd = 'for r in %s; do /lynx/rd32 $r; done' % ' '.join('%x' % r for r in regs[i:i + 8])
    out = subprocess.run([H + '/lynx-ws/lx', 'sh', cmd, '2'], capture_output=True, text=True, cwd=H + '/lynx-ws').stdout
    got.update((int(a, 16), int(v, 16)) for a, v in re.findall(r'0x([0-9a-f]{8}) = 0x([0-9a-f]{8})', out))
same = 0
for a, m, v, n in E:
    g = got.get(a)
    if g is None: print('%08x %-16s NOT READ' % (a, n))
    elif g & m == v & m: same += 1
    else: print('%08x %-16s ABL %08x  computed %08x  diff %08x' % (a, n, g, v, (g ^ v) & m))
print('%d of %d registers match' % (same, len(E)))
