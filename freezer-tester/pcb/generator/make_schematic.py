import re, os, sys
from design import *
LIB = os.environ["KICAD10_SYMBOL_DIR"]
def parse(t):
    st = [[]]
    for m in re.finditer(r'"(?:\\.|[^"\\])*"|[()]|[^\s()]+', t):
        k = m.group()
        if k == "(": st.append([])
        elif k == ")": x = st.pop(); st[-1].append(x)
        else: st[-1].append(k)
    return st[0][0]
def dump(x): return x if isinstance(x, str) else "(" + " ".join(map(dump, x)) + ")"
cache = {}
def symbol(full):
    lib, name = full.split(":")
    if lib not in cache: cache[lib] = parse(open(f"{LIB}/{lib}.kicad_sym").read())
    get = lambda n: next(s for s in cache[lib] if isinstance(s, list) and s[0] == "symbol" and s[1] == f'"{n}"')
    s = get(name); ext = [e for e in s if isinstance(e, list) and e[0] == "extends"]
    if ext:
        base = ext[0][1].strip('"'); b = parse(dump(get(base)))
        mine = {e[1]: e for e in s if isinstance(e, list) and e[0] == "property"}
        s = [mine.get(e[1], e) if isinstance(e, list) and e[0] == "property" else e for e in b]
        for e in s:
            if isinstance(e, list) and e[0] == "symbol": e[1] = e[1].replace(base, name)
    s = list(s); s[1] = f'"{full}"'
    pins = {}
    def walk(e):
        if isinstance(e, list):
            if e[0] == "pin":
                at = next(i for i in e if i[0] == "at"); num = next(i for i in e if i[0] == "number")[1].strip('"')
                pins[num] = tuple(float(v) for v in at[1:4])
            else:
                for i in e: walk(i)
    walk(s)
    return s, pins
g = lambda v: round(round(v / 1.27) * 1.27, 4)
libs, body = {}, []
def wire_label(x, y, dx, dy, net, key):
    X, Y = round(x + dx * 2.54, 4), round(y + dy * 2.54, 4)
    ang, j = (0, "left") if dx > 0 else (180, "right") if dx < 0 else (90, "left") if dy < 0 else (270, "right")
    body.append(f'(wire (pts (xy {x} {y}) (xy {X} {Y})) (stroke (width 0) (type default)) (uuid "{uid("w" + key)}"))')
    body.append(f'(global_label "{net}" (shape passive) (at {X} {Y} {ang}) (effects (font (size 1.27 1.27)) (justify {j})) (uuid "{uid("l" + key)}"))')
def place(ref, lib, value, fp, lcsc, nets, sx, sy):
    s, pins = symbol(lib); libs[lib] = s
    sx, sy = g(sx), g(sy); hide = "(hide yes)"
    side = 2.54 if lib.startswith("Device") else 0
    up = max(p[1] for p in pins.values()) + 5.08
    def prop(n, v, x, y, h=""): return f'(property "{n}" "{v}" (at {x} {y} 0) {h} (effects (font (size 1.27 1.27)) (justify left)))'
    bom = "no" if ref.startswith("#") else "yes"
    ps = [prop("Reference", ref, sx + side - (14 if ref == "U1" else 0), sy - 5 if ref == "D1" else sy - 1.27 if side else sy - up - 2.54, hide if ref[0] == "#" else ""), prop("Value", value, sx + side - (22 if ref == "U1" else 0), sy - 2.8 if ref == "D1" else sy + 1.27 if side else sy - up, hide if ref[0] == "#" else ""), prop("Footprint", fp, sx, sy, hide)]
    if lcsc: ps.append(prop("LCSC", lcsc, sx, sy, hide))
    body.append(f'(symbol (lib_id "{lib}") (at {sx} {sy} 0) (unit 1) (exclude_from_sim no) (in_bom {bom}) (on_board {bom}) (dnp no) (uuid "{uid(ref)}") ' + " ".join(ps) +
      " ".join(f'(pin "{n}" (uuid "{uid(ref + n)}"))' for n in pins) + f' (instances (project "{NAME}" (path "/{uid("root")}" (reference "{ref}") (unit 1)))))')
    for n, (px, py, a) in pins.items():
        x, y = round(sx + px, 4), round(sy - py, 4)
        if n not in nets:
            body.append(f'(no_connect (at {x} {y}) (uuid "{uid("nc" + ref + n)}"))'); continue
        dx, dy = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}[int(a)]
        wire_label(x, y, dx, dy, nets[n], ref + n)
for ref, (lib, val, fp, lcsc, nets, _, (sx, sy)) in P.items(): place(ref, lib, val, fp, lcsc, nets, sx, sy)
for i, net in enumerate(["+3V3", "GND"]): place(f"#FLG0{i+1}", "power:PWR_FLAG", "PWR_FLAG", "", "", {"1": net}, 35 + i * 20, 100)
for t, x, y in [("Battery voltage (A0)", 74, 32), ("Controller supply voltage (A1)", 74, 67), ("Controller negative (A2)", 74, 102), ("Temperature probe (A3)", 74, 137), ("Fault flashes from terminal D", 156, 32), ("Analog converter, address 0x48", 156, 84), ("To the display: 3V3, GND and IO27 from CN1, IO22 and IO35 from P3", 170, 138), ("Fit a 1 A inline fuse near the clip in the BAT+, BAT- and CTL+ leads", 30, 24)]:
    body.append(f'(text "{t}" (exclude_from_sim no) (at {x} {y} 0) (effects (font (size 1.8 1.8) (bold yes)) (justify left)) (uuid "{uid("t" + t)}"))')
out = f'(kicad_sch (version 20250114) (generator "eeschema") (generator_version "9.0") (uuid "{uid("root")}") (paper "A4") (title_block (title "Freezer tester sensor board") (rev "1") (comment 1 "Danfoss 101N0210 to ESP32-2432S028R")) (lib_symbols {" ".join(dump(s) for s in libs.values())}) {" ".join(body)} (sheet_instances (path "/" (page "1"))))'
open(sys.argv[1], "w").write(out)
