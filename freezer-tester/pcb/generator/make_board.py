"""Places the parts, routes the tracks (small maze router, 0.1 mm grid), pours ground, writes the board."""
import os, sys, time, math, heapq, subprocess, re
import pcbnew as k
from design import *
FP = os.environ["KICAD10_FOOTPRINT_DIR"]; OUT, NETLIST = sys.argv[1], open(sys.argv[2]).read()
mm = k.FromMM; V = lambda x, y: k.VECTOR2I(mm(x), mm(y))
b = k.NewBoard(OUT); ds = b.GetDesignSettings()
ds.m_MinClearance = mm(.15); ds.m_TrackMinWidth = mm(.2); ds.m_ViasMinSize = mm(.6); ds.m_MinThroughDrill = mm(.3); ds.m_CopperEdgeClearance = mm(.4)
nc = ds.m_NetSettings.GetDefaultNetclass(); nc.SetClearance(mm(.15)); nc.SetTrackWidth(mm(.25)); nc.SetViaDiameter(mm(.6)); nc.SetViaDrill(mm(.3))
nets = {}
def net(n):
    if n not in nets: nets[n] = k.NETINFO_ITEM(b, n); b.Add(nets[n])
    return nets[n]
nc_pins = {}
for m in re.finditer(r'\(net\s+\(code "\d+"\)\s+\(name "(unconnected[^"]*)"\).*?\(ref "(\w+)"\)\s+\(pin "(\w+)"\)', NETLIST, re.S): nc_pins[m[2], m[3]] = m[1]
pads = []   # net, ref, cx, cy, halfw, halfh, layers, th
def load(f, n):
    fp = k.FootprintLoad(f"{FP}/{f}.pretty", n); fp.SetFPID(k.LIB_ID(f, n)); return fp
for ref, (sym, val, foot, lcsc, pn, (x, y, a), _) in P.items():
    lib, n = foot.split(":"); fp = load(lib, n); fp.SetReference(ref); fp.SetValue(val)
    fp.SetPath(k.KIID_PATH("/" + uid(ref))); fp.SetPosition(V(x, y)); fp.SetOrientationDegrees(a)
    if lcsc: fp.SetField("LCSC", lcsc); fp.GetField("LCSC").SetVisible(False)
    f = fp.Reference(); f.SetTextSize(V(.8, .8)); f.SetTextThickness(mm(.15))
    if ref in ("J1", "J2", "J3"): f.SetVisible(False)
    elif ref in ("C1", "C2", "R2", "R4"): f.SetPosition(V(x - 2.9, y))
    elif x == 26: f.SetPosition(V(x + 3, y))
    b.Add(fp)
    for p in fp.Pads():
        nm = pn.get(p.GetNumber()) or nc_pins.get((ref, p.GetNumber()))
        if nm: p.SetNet(net(nm))
        bb = p.GetBoundingBox(); th = p.GetDrillSize().x > 0
        pads.append((nm, ref, k.ToMM(bb.GetCenter().x), k.ToMM(bb.GetCenter().y), k.ToMM(bb.GetWidth()) / 2, k.ToMM(bb.GetHeight()) / 2, (0, 1) if th else (0,), th))
for i, (x, y) in enumerate(HOLES):
    fp = load("MountingHole", "MountingHole_3.2mm_M3"); fp.SetReference(f"H{i+1}"); fp.SetValue("M3"); fp.Reference().SetVisible(False); fp.Value().SetVisible(False)
    fp.SetAttributes(k.FP_BOARD_ONLY | k.FP_EXCLUDE_FROM_BOM | k.FP_EXCLUDE_FROM_POS_FILES); fp.SetPosition(V(x, y)); b.Add(fp)
R = 4.0
def edge(s):
    s.SetLayer(k.Edge_Cuts); s.SetWidth(mm(.1)); b.Add(s)
for x1, y1, x2, y2 in [(R, 0, W-R, 0), (W, R, W, H-R), (W-R, H, R, H), (0, H-R, 0, R)]:
    s = k.PCB_SHAPE(b, k.SHAPE_T_SEGMENT); s.SetStart(V(x1, y1)); s.SetEnd(V(x2, y2)); edge(s)
q = R * math.sqrt(.5)
for cx, cy, sx, sy in [(R, R, -1, -1), (W-R, R, 1, -1), (W-R, H-R, 1, 1), (R, H-R, -1, 1)]:
    s = k.PCB_SHAPE(b, k.SHAPE_T_ARC); s.SetArcGeometry(V(cx + sx*R, cy), V(cx + sx*q, cy + sy*q), V(cx, cy + sy*R)); edge(s)
# ---- router ----
G = .1; NX, NY = int(W/G)+1, int(H/G)+1; CL = .2; VR = .3
tracks, vias = [], []   # (net, layer, x1,y1,x2,y2,w), (net,x,y)
def paint(m, x1, y1, x2, y2, r):   # everything within r of the segment
    L2 = (x2-x1)**2 + (y2-y1)**2
    for j in range(max(0, int((min(y1, y2)-r)/G)), min(NY, int((max(y1, y2)+r)/G)+2)):
        for i in range(max(0, int((min(x1, x2)-r)/G)), min(NX, int((max(x1, x2)+r)/G)+2)):
            X, Y = i*G, j*G; t = 0 if L2 == 0 else max(0, min(1, ((X-x1)*(x2-x1)+(Y-y1)*(y2-y1))/L2))
            if (X-x1-t*(x2-x1))**2 + (Y-y1-t*(y2-y1))**2 < r*r - 1e-6: m[j*NX+i] = 1
def rect(m, cx, cy, hw, hh, r):
    for j in range(max(0, int((cy-hh-r)/G)), min(NY, int((cy+hh+r)/G)+2)):
        for i in range(max(0, int((cx-hw-r)/G)), min(NX, int((cx+hw+r)/G)+2)):
            dx, dy = max(0, abs(i*G-cx)-hw), max(0, abs(j*G-cy)-hh)
            if (dx*dx + dy*dy < r*r - 1e-6): m[j*NX+i] = 1
frames = {}
def frame(r):    # keep off the edge and the screw heads
    if r not in frames:
        m = bytearray(NX*NY); e = r + .5
        for j in range(NY):
            for i in range(NX):
                if i*G < e or i*G > W-e or j*G < e or j*G > H-e: m[j*NX+i] = 1
        for x, y in HOLES: paint(m, x, y, x, y, 3.4 + r)
        frames[r] = m
    return bytearray(frames[r])
def maps(n, w):
    T = [frame(w/2), frame(w/2)]; VV = frame(VR)
    for (pn, ref, x, y, hw, hh, ls, th) in pads:
        if pn != n:
            for l in ls: rect(T[l], x, y, hw, hh, w/2 + CL)
            rect(VV, x, y, hw, hh, VR + CL)
        else: rect(VV, x, y, hw, hh, VR + .1)
    for (tn, l, x1, y1, x2, y2, tw) in tracks:
        if tn != n: paint(T[l], x1, y1, x2, y2, tw/2 + w/2 + CL); paint(VV, x1, y1, x2, y2, tw/2 + VR + CL)
    for (vn, x, y) in vias:
        if vn != n:
            for l in (0, 1): paint(T[l], x, y, x, y, VR + w/2 + CL)
        paint(VV, x, y, x, y, 2*VR + CL)
    return T, VV
N8 = [(1,0,1),(-1,0,1),(0,1,1),(0,-1,1),(1,1,1.42),(1,-1,1.42),(-1,1,1.42),(-1,-1,1.42)]
def search(src, goal, T, VV, stop_at_via=False):
    dist = {s: 0 for s in src}; prev = {}; h = [(0, s) for s in src]; heapq.heapify(h); done = set()
    while h:
        d, s = heapq.heappop(h)
        if s in done: continue
        done.add(s); l, i, j = s
        if (stop_at_via and l == 1) or s in goal:
            path = [s]
            while s in prev: s = prev[s]; path.append(s)
            return path[::-1]
        for dx, dy, c in N8:
            a, e = i+dx, j+dy
            if not (0 <= a < NX and 0 <= e < NY) or T[l][e*NX+a]: continue
            nd = d + c * (1.6 if l else 1); t = (l, a, e)
            if nd < dist.get(t, 1e9): dist[t] = nd; prev[t] = s; heapq.heappush(h, (nd, t))
        if not VV[j*NX+i] and not T[1-l][j*NX+i]:
            t = (1-l, i, j); nd = d + (1 if stop_at_via else 25)
            if nd < dist.get(t, 1e9): dist[t] = nd; prev[t] = s; heapq.heappush(h, (nd, t))
    return None
def commit(n, path, w):
    i = 0
    while i < len(path) - 1:
        a = path[i]; c = path[i+1]
        if a[0] != c[0]: vias.append((n, a[1]*G, a[2]*G)); i += 1; continue
        d = (c[1]-a[1], c[2]-a[2]); j = i + 1
        while j+1 < len(path) and path[j+1][0] == a[0] and (path[j+1][1]-path[j][1], path[j+1][2]-path[j][2]) == d: j += 1
        tracks.append((n, a[0], a[1]*G, a[2]*G, path[j][1]*G, path[j][2]*G, w)); i = j
def cells(p): return {(l, round(p[2]/G), round(p[3]/G)) for l in p[6]}
def route(n, w):
    T, VV = maps(n, w); ps = [p for p in pads if p[0] == n]
    for p in ps:
        if abs(p[2]/G - round(p[2]/G)) > .01 or abs(p[3]/G - round(p[3]/G)) > .01:
            tracks.append((n, 0, p[2], p[3], round(p[2]/G)*G, round(p[3]/G)*G, w))
    tree = cells(ps[0]); left = ps[1:]
    while left:
        goal = {c for p in left for c in cells(p)}; path = search(tree, goal, T, VV)
        if not path: return n
        commit(n, path, w); tree |= set(path)
        hit = next(p for p in left if path[-1] in cells(p)); tree |= cells(hit); left.remove(hit)
def ground(p):
    T, VV = maps("GND", .25); path = search(cells(p), set(), T, VV, True)
    if not path: return "GND " + p[1]
    sx, sy = round(p[2]/G)*G, round(p[3]/G)*G
    if (sx, sy) != (p[2], p[3]): tracks.append(("GND", 0, p[2], p[3], sx, sy, .25))
    commit("GND", path, .25)
gp = [p for p in pads if p[0] == "GND" and not p[7]]
WID = {"BAT_P": .4, "CTL_P": .4, "CTL_N": .4, "SIG_D": .4, "OPTO_A": .4}
order = ["SDA", "SCL", "A3", "A1", "A0", "+3V3", "A2", "OPTO_A", "SIG_D", "CTL_P", "BAT_P", "CTL_N", "FLASH"]
SEED = int(os.environ.get("ROUTE_SEED", "0"))   # a different seed tries a different routing order
if SEED: import random; random.Random(SEED).shuffle(order)
for attempt in range(2):      # a net that fails goes to the front of the queue and we start again
    tracks.clear(); vias.clear()
    bad = []
    for p in gp:             # U1's ground vias go underneath the chip, clear of its signal tracks
        if p[1] == "U1": tracks.append(("GND", 0, p[2], p[3], 16, p[3], .25)); vias.append(("GND", 16, p[3]))
    for n in order:
        t0 = time.time(); bad.append(route(n, WID.get(n, .25))); pass
    bad = [x for x in bad + [ground(p) for p in gp if p[1] != "U1"] if x]
    if not bad: break
    print("attempt", attempt + 1, "failed:", bad, flush=True)
    order = [n for n in order if n in bad] + [n for n in order if n not in bad]
_, VV = maps("GND", .25)     # extra ground stitching
for y in range(21, 84, 9):
    for x in (3, 25, 47):
        if not VV[round(y/G)*NX + round(x/G)]: vias.append(("GND", x, y))
for n, l, x1, y1, x2, y2, w in tracks:
    if (x1, y1) == (x2, y2): continue
    t = k.PCB_TRACK(b); t.SetStart(V(x1, y1)); t.SetEnd(V(x2, y2)); t.SetWidth(mm(w)); t.SetLayer([k.F_Cu, k.B_Cu][l]); t.SetNet(net(n)); b.Add(t)
for n, x, y in vias:
    v = k.PCB_VIA(b); v.SetPosition(V(x, y)); v.SetWidth(mm(2*VR)); v.SetDrill(mm(.3)); v.SetNet(net(n)); b.Add(v)
for l in (k.F_Cu, k.B_Cu):
    z = k.ZONE(b); z.SetLayer(l); z.SetNet(net("GND")); z.SetLocalClearance(mm(.25)); z.SetMinThickness(mm(.25)); z.SetThermalReliefGap(mm(.3)); z.SetThermalReliefSpokeWidth(mm(.4)); z.SetIslandRemovalMode(k.ISLAND_REMOVAL_MODE_ALWAYS)
    o = z.Outline(); o.NewOutline()
    for x, y in [(.5, .5), (W-.5, .5), (W-.5, H-.5), (.5, H-.5)]: o.Append(mm(x), mm(y))
    b.Add(z)
def text(s, x, y, size=1.0, ang=0, layer=k.F_SilkS, just=None):
    t = k.PCB_TEXT(b); t.SetText(s); t.SetPosition(V(x, y)); t.SetLayer(layer); t.SetTextSize(V(size, size)); t.SetTextThickness(mm(max(.15, size*.15))); t.SetTextAngleDegrees(ang)
    if layer == k.B_SilkS: t.SetMirrored(True)
    b.Add(t)
for s, x in [("BAT+", 10.62), ("CTL+", 14.43), ("D", 18.24), ("CTL-", 22.05), ("BAT-", 25.86)]: text(s, x, 12.0, .9)
text("PROBE", 35.5, 12.0, .9)
for i, s in enumerate(["3V3", "GND", "IO22", "IO27", "IO35"]): text(s, 19.92 + 2.54*i, 69.6, .9, 90)
text("TO DISPLAY", 25, 73.2); text("FREEZER TESTER", 25, 77); text("rev 1  2026-12", 25, 79.2, .9)
text("Fuse BAT+, BAT- and CTL+ leads: 1 A", 25, 40, .9, 0, k.B_SilkS); text("CTL- is not BAT-. Do not join them.", 25, 43, .9, 0, k.B_SilkS)
k.SaveBoard(OUT, b)   # build.sh fills the ground areas
print("unrouted:", bad, "| tracks", len(tracks), "vias", len(vias), "| back tracks mm", round(sum(math.hypot(t[4]-t[2], t[5]-t[3]) for t in tracks if t[1]), 1))
