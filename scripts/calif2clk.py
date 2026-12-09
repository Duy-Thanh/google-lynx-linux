#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""
Generate draft upstream-style Samsung CCF tables from downstream CAL-IF data.

Input:  <calif>/<soc>/cmucal-sfr.c and cmucal-node.c (Google/Samsung CAL-IF)
Output: per CMU, C fragments in the style of drivers/clk/samsung/clk-gs101.c:
        register offset defines, *_clk_regs[], PNAME() lists, PLL/MUX/DIV/GATE
        tables, plus a dt-bindings ID list.

The output is a DRAFT for review: names are mechanical, cross-CMU parents are
left as plain strings, and nothing here is copied verbatim into mainline.

Usage:
  calif2clk.py <calif-soc-dir> --cmu TOP [--cmu PERIC0 ...] [--prefix gs201]
  calif2clk.py <calif-soc-dir> --list
"""
import argparse
import re
import sys
from collections import OrderedDict
from pathlib import Path

ARGS = r"\(([^;]*?)\)\s*,"


def split_args(s):
    return [a.strip() for a in s.split(",") if a.strip()]


def parse_sfr(path):
    text = path.read_text(errors="replace")
    blocks = OrderedDict()
    for m in re.finditer(r"SFR_BLOCK\(\s*(\w+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\)", text):
        blocks[m.group(1)] = int(m.group(2), 16)
    regs = {}
    for m in re.finditer(r"\bSFR\(\s*(\w+)\s*,\s*(0x[0-9a-fA-F]+|\d+)\s*,\s*(\w+)\s*\)", text):
        regs[m.group(1)] = (int(m.group(2), 0), m.group(3))
    fields = {}
    for m in re.finditer(r"SFR_ACCESS\(\s*(\w+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\w+)\s*\)", text):
        fields[m.group(1)] = (int(m.group(2)), int(m.group(3)), m.group(4))
    return blocks, regs, fields


def parse_node(path):
    text = path.read_text(errors="replace")
    parents = {}
    for m in re.finditer(r"enum\s+clk_id\s+(\w+)\[\]\s*=\s*\{([^}]*)\}", text):
        parents[m.group(1)] = split_args(m.group(2))
    nodes = {"PLL": [], "MUX": [], "DIV": [], "GATE": [], "FIXEDRATE": [], "FIXEDFACTOR": []}
    for kind, macro in (("PLL", "CLK_PLL"), ("MUX", "CLK_MUX"), ("DIV", "CLK_DIV"),
                        ("GATE", "CLK_GATE"), ("FIXEDRATE", "FIXEDRATE"),
                        ("FIXEDFACTOR", "FIXEDFACTOR")):
        for m in re.finditer(r"^\s*" + macro + ARGS, text, re.M):
            nodes[kind].append(split_args(m.group(1)))
    return parents, nodes


class Soc:
    def __init__(self, d):
        self.blocks, self.regs, self.fields = parse_sfr(d / "cmucal-sfr.c")
        self.parents, self.nodes = parse_node(d / "cmucal-node.c")
        self.fixed = {n[0]: n for n in self.nodes["FIXEDRATE"]}

    def field(self, name):
        """field -> (reg, offset, block, shift, width) or None"""
        f = self.fields.get(name)
        if not f:
            return None
        shift, width, reg = f
        off, blk = self.regs[reg]
        return reg, off, blk, shift, width


def cname(calid):
    """Mechanical clock name: CAL id -> lower-case CCF name."""
    n = calid.lower()
    if calid.startswith("OSCCLK"):
        return "oscclk"
    for pre, new in (("mux_", "mout_"), ("div_", "dout_"), ("gate_", "gout_")):
        if n.startswith(pre):
            return new + n[len(pre):]
    if calid.startswith("PLL_") and not re.search(r"_DIV\d+$", calid):
        return "fout_" + n[4:] + "_pll"
    return n


def bind_id(prefix, calid):
    n = cname(calid).upper()
    return "CLK_" + n


def collect(soc, cmu):
    """Return clocks belonging to one CMU block, keyed by kind."""
    out = {"PLL": [], "MUX": [], "DIV": [], "GATE": []}
    used_regs = set()
    warn = []

    for a in soc.nodes["PLL"]:
        typ, cid, pid, lock, _en, _st, p = a[:7]
        fl, fp = soc.field(lock), soc.field(p)
        if not fl or not fp or fl[2] != cmu:
            continue
        out["PLL"].append(dict(type=typ.lower(), id=cid,
                               parent=pid, lock=fl[0], con=fp[0]))
        used_regs.update([fl[0], fp[0]])
        # PLL output mux (PLL_CON0 bit 4: oscclk / PLL), not listed as CLK_MUX in CAL-IF
        sel = soc.field("PLL_CON0_" + cid + "_MUX_SEL")
        if sel and sel[2] == cmu:
            out["MUX"].append(dict(id="MUX_" + cid, reg=sel[0], shift=sel[3],
                                   width=sel[4], parents=[pid, cid]))
            used_regs.add(sel[0])

    for kind in ("MUX", "DIV", "GATE"):
        for a in soc.nodes[kind]:
            cid, src, o = a[0], a[1], a[2]
            if o == "EMPTY_CAL_ID":
                continue  # e.g. CLKOUT muxes without a CMU register
            f = soc.field(o)
            if not f:
                warn.append(f"{kind} {cid}: field {o} not found")
                continue
            reg, _off, blk, shift, width = f
            if blk != cmu:
                continue
            ent = dict(id=cid, reg=reg, shift=shift, width=width)
            if kind == "MUX":
                ent["parents"] = soc.parents.get(src)
                if ent["parents"] is None:
                    warn.append(f"MUX {cid}: parent list {src} not found")
                    ent["parents"] = []
            else:
                ent["parent"] = src
            out[kind].append(ent)
            used_regs.add(reg)
    return out, used_regs, warn


def emit(soc, cmu, prefix):
    clocks, used, warn = collect(soc, cmu)
    base = soc.blocks[cmu]
    short = cmu.replace("CMU_", "").lower()
    L = []
    w = L.append

    w(f"/* ---- {cmu} " + "-" * max(4, 66 - len(cmu)) + " */\n")
    w(f"/* Register Offset definitions for {cmu} (0x{base:08x}) */")
    regs = sorted(used, key=lambda r: soc.regs[r][0])
    width = max((len(r) for r in regs), default=8) + 8
    for r in regs:
        w(f"#define {r.ljust(width)}0x{soc.regs[r][0]:04x}")
    w("")
    w(f"static const unsigned long {short}_clk_regs[] __initconst = {{")
    for r in regs:
        w(f"\t{r},")
    w("};\n")

    if clocks["PLL"]:
        w(f"static const struct samsung_pll_clock {short}_pll_clks[] __initconst = {{")
        for p in clocks["PLL"]:
            w(f"\tPLL({p['type']}, {bind_id(prefix, p['id'])}, \"{cname(p['id'])}\", \"{cname(p['parent'])}\",")
            w(f"\t    {p['lock']}, {p['con']},")
            w("\t    NULL),")
        w("};\n")

    if clocks["MUX"]:
        w(f"/* List of parent clocks for Muxes in {cmu} */")
        for m in clocks["MUX"]:
            names = ", ".join(f"\"{cname(x)}\"" for x in m["parents"])
            w(f"PNAME({cname(m['id'])}_p) = {{ {names} }};")
        w("")
        w(f"static const struct samsung_mux_clock {short}_mux_clks[] __initconst = {{")
        for m in clocks["MUX"]:
            w(f"\tMUX({bind_id(prefix, m['id'])}, \"{cname(m['id'])}\", {cname(m['id'])}_p,")
            w(f"\t    {m['reg']}, {m['shift']}, {m['width']}),")
        w("};\n")

    if clocks["DIV"]:
        w(f"static const struct samsung_div_clock {short}_div_clks[] __initconst = {{")
        for d in clocks["DIV"]:
            w(f"\tDIV({bind_id(prefix, d['id'])}, \"{cname(d['id'])}\", \"{cname(d['parent'])}\",")
            w(f"\t    {d['reg']}, {d['shift']}, {d['width']}),")
        w("};\n")

    if clocks["GATE"]:
        w(f"static const struct samsung_gate_clock {short}_gate_clks[] __initconst = {{")
        for g in clocks["GATE"]:
            w(f"\tGATE({bind_id(prefix, g['id'])}, \"{cname(g['id'])}\", \"{cname(g['parent'])}\",")
            w(f"\t     {g['reg']}, {g['shift']}, 0, 0),")
        w("};\n")

    ids = [bind_id(prefix, c["id"]) for k in ("PLL", "MUX", "DIV", "GATE") for c in clocks[k]]
    w(f"/* dt-bindings: {cmu} */")
    for i, cid in enumerate(ids, 1):
        w(f"#define {cid.ljust(55)} {i}")
    w("")

    summary = {k: len(v) for k, v in clocks.items()}
    return "\n".join(L), summary, warn


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("socdir", type=Path, help="CAL-IF SoC dir, e.g. .../cal-if/gs201")
    ap.add_argument("--cmu", action="append", default=[], help="CMU name, e.g. TOP or CMU_TOP")
    ap.add_argument("--prefix", default="gs201")
    ap.add_argument("--list", action="store_true", help="list CMU blocks and clock counts")
    a = ap.parse_args()

    soc = Soc(a.socdir)
    if a.list:
        for blk, base in soc.blocks.items():
            c, _, _ = collect(soc, blk)
            print(f"{blk:14} 0x{base:08x}  pll={len(c['PLL']):3} mux={len(c['MUX']):3} "
                  f"div={len(c['DIV']):3} gate={len(c['GATE']):4}")
        return 0

    for cmu in a.cmu:
        cmu = cmu if cmu.startswith("CMU_") else "CMU_" + cmu.upper()
        if cmu not in soc.blocks:
            print(f"unknown CMU {cmu}", file=sys.stderr)
            return 1
        text, summary, warn = emit(soc, cmu, a.prefix)
        print(text)
        print(f"{cmu}: {summary}", file=sys.stderr)
        for line in warn[:20]:
            print(f"warning: {line}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())