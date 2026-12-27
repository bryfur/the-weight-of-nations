"""Dress of the armies of Japan and China, 1937 to 1941. Loaded by dress.py.

  Japan     TM-E 30-480, "Handbook on Japanese Military Forces", US War Department 1944 (lonesentry.com), and Wikipedia, "Uniforms of the Imperial Japanese Army": the tunic of 1930 of mustard wool with a
            standing collar, the one of 1938 with a turned down collar, five buttons and flapped pockets, cotton in summer; semibreeches and wound puttees held by tapes, russet ankle boots, riding boots for
            mounted men; field cap of the cloth's colour with a short peak, a leather strap and four strips against the sun behind; the helmet of 1930, a dome with a short rim, painted mustard or in a
            cover of linen; two pouches before and a larger one behind, haversack and bottle on crossed straps, bottle on the right hip; pack 13 inches square with the blanket round it like a horseshoe;
            greatcoat whose corners are buttoned back; overalls for tank crews. Officers' boots mostly black, their cloth from tan to dark green. How the tapes cross, the size of the pouches, the red band
            of the service cap in the field: from general knowledge.
  Landing parties of the navy    cut like the army's, but olive, black boots, the same helmet (search results on the Special Naval Landing Forces, Men-at-Arms 432 and dealers). Canvas gaiters: a guess.
  China     thepaper.cn 1646096 and news.qq.com 20230828A02KX700 (articles in Chinese on the soldier's load and on the colours of the uniforms), chinaww2.com on the helmet: a tunic cut like Sun Yat-sen's
            with four pockets; the Central Army yellow-green in summer since 1936, blue-grey cotton in winter; the North-west's and Shanxi's armies blue-grey all year; Guangxi as the Central Army, Guangdong
            paler, nearly khaki; Szechwan blue-grey, khaki, some dark blue; Yunnan blue-green of a French cut with the Adrian helmet. A round cap after the German ski cap. German helmets for the reorganised
            divisions and much of the Central Army until they were used up, British ones for others, very many without any. Puttees; sandals of straw for nearly all, cloth shoes in winter; hats of straw
            nearly everywhere, worn on the back when not on the head; long cartridge belts of cloth, a rice bag and a blanket over the shoulder; the great sword of the 29th Army on the back.
            Winter in the North: padded cotton, caps with ear flaps. How sandals look, the tones, officers' belts: from general knowledge.
Neither the star of Japan's army nor the sun of China's is drawn: too small to see, and so nothing marks a side but its dress."""
import math
import numpy as np
from kit import V, unit, ring, loft, path, tube, box, ribbon, srgb, TAU
from paint import C
from skel import HEAD, CHEST, SPINE, HIPS
import arms
import body as b
import gear as g
from arms import gun, bolt_rifle, top_fed, body, pipe, block, guard, sling, bipod, far, W, BLUED, PISTOL
from body import X, Y, Z, torso_w
import civil
from dress import tone, look, on, hip, bandolier, webbing, pistol_l, pistol_r, glasses, maps, tools, ystraps, pack, rolled_coat, winter, BLACK_BOOT, GERMAN
import corps
from corps import crafts, long_spade

LOOKS = {}
ON = (HEAD, HEAD, 1)


# ---- On the head ----
def type90(m, q, tint, chart='rough'):
    """Japan's helmet of 1930: a dome a little higher before than behind, a short rim that slopes. No measures found: the size is a guess."""
    def rim(a):
        f, k = max(0.0, math.cos(a)), max(0.0, -math.cos(a))
        return (0.141 if f else 0.146, 0.1155, 1.678 + 0.016 * f ** 1.4 - 0.012 * k)
    def step(a):
        return (0.1235 if math.cos(a) > 0 else 0.1265, 0.1015, 1.702)
    g.shell(m, q, tint, 1.816, rim, step, 0.64, chart=chart, **({} if chart == 'rough' else dict(kind='cloth')))


def covered90(m, q, tint):
    """The same in its cover of linen."""
    type90(m, q, tint, 'canvas')


def field_cap(m, q, tint, flap=None):
    """Japan's field cap: soft, a seam along the top, a short peak; four strips of cloth against the sun."""
    g.dome(m, q, tint, [(1.694, 0.103, 0.109, 0.084), (1.744, 0.106, 0.110, 0.085), (1.786, 0.084, 0.088, 0.062)], 1.808)
    g.peak(m, q, tint * 0.94, 1.702, 0.044, 0.018, kind='cloth')
    if q == 0:
        m.kind = 'leather'
        a = np.linspace(-1.2, 1.2, 7)
        ribbon(m, [V(0.008 + 0.107 * math.cos(t), 0.0885 * math.sin(t), 1.708) for t in a], [V(math.cos(t), math.sin(t), 0) for t in a], 0.013, C['strap'], tone('#5b3f2c'), ON, 0.002, sides=False)
    if flap is None or q > 2:
        return
    m.kind = 'cloth'
    for mid in (112, 146, -146, -112) if q < 2 else (150, -150):
        n, rows, wide = (4, 6, 19) if q == 0 else (2, 3, 19)
        P, U, w = [], [], []
        for i, t in enumerate(np.linspace(0, 1, rows)):
            for j, s in enumerate(np.linspace(-1, 1, n)):
                a, out = math.radians(mid + s * wide * (1 - 0.10 * t)), 0.004 + 0.030 * t ** 1.5 + 0.006 * math.sin(t * 4 + mid)
                P.append(V(0.008 + (0.110 + out) * math.cos(a), (0.086 + out) * math.sin(a), 1.712 - 0.175 * t))
                U.append((0.5 + 0.45 * s, 1 - t)), w.append((HEAD, CHEST, 1 - 0.35 * t))
        F = [(i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j) for i in range(rows - 1) for j in range(n - 1)]
        p, f = np.array(P), F[0]
        if np.cross(p[f[1]] - p[f[0]], p[f[2]] - p[f[0]]) @ V(p[f[0]][0], p[f[0]][1], 0) < 0:
            F = [k[::-1] for k in F]
        U = np.array(U)
        ch = C['cloth'] if q <= 1 else C['plain']
        m.add(P, ch.at(U[:, 0], U[:, 1]), F, flap, w, 60, close=False)
        m.add(p * V(0.965, 0.955, 1) + V(0.0003, 0, 0), ch.at(U[:, 0], U[:, 1]), [k[::-1] for k in F], flap * 0.7, w, 60, close=False)


def round_cap(m, q, tint):
    """China's cap: a cylinder with its flap turned up and buttoned before, and a peak, after the German ski cap."""
    g.dome(m, q, tint, [(1.694, 0.103, 0.109, 0.084), (1.742, 0.107, 0.112, 0.088), (1.783, 0.103, 0.108, 0.085), (1.789, 0.092, 0.097, 0.075)], 1.792)
    if q == 0:
        g.dome(m, q, tint * 0.94, [(1.696, 0.1085, 0.1145, 0.0895), (1.739, 0.112, 0.117, 0.0925), (1.741, 0.106, 0.111, 0.087)], 1.739)
    g.peak(m, q, tint * 0.95, 1.701, 0.052, 0.020, kind='cloth')


def padded_cap(m, q, tint, fur):
    g.ushanka(m, q, tint, fur)


def straw_hat(m, q, tint):
    """Plaited of straw, with a low crown and a broad brim that slopes."""
    def rim(a):
        return (0.225, 0.212, 1.690 + 0.004 * math.sin(3 * a))
    def step(a):
        return (0.110, 0.092, 1.728)
    g.shell(m, q, tint, 1.812, rim, step, 0.50, chart='canvas', kind='cloth', inside=False)


g.HATS.update(type90=(type90, 1.70), covered90=(covered90, 1.70), field_cap=(field_cap, 1.74), round_cap=(round_cap, 1.74), padded_cap=(padded_cap, 1.74), straw_hat=(straw_hat, 1.74))

# ---- Arms ----
JW = srgb('#7d5231')


@gun('Type38', 1.275, 0.797, 'Type 38 rifle: overall 1275 mm, barrel 797 mm (Wikipedia, Type 38 rifle)')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.945, 0.835, wood=JW, handguard=(0.22, 0.60), bolt=(0.035, 'out'), bands=(0.45, 0.72), hood=False, barrel_r=(0.014, 0.0085))


@gun('Type38Carbine', 0.966, 0.487, 'Type 38 carbine: overall 966 mm, barrel 487 mm (Wikipedia); for the cavalry')
def _(m, q):
    bolt_rifle(m, q, -0.330, 0.636, 0.545, wood=JW, handguard=(0.22, 0.42), bolt=(0.035, 'out'), bands=(0.33, 0.45), hood=False, barrel_r=(0.014, 0.0085))


@gun('Hanyang88', 1.250, 0.740, 'Hanyang 88: overall 1250 mm, barrel 740 mm (usual tables, from memory); a jacket round the barrel, a magazine that stands out below')
def _(m, q):
    bolt_rifle(m, q, -0.325, 0.925, 0.800, wood=srgb('#6e4a30'), handguard=(0.24, 0.30), bolt=(0.030, 'out'), magazine=(0.045, 0.118, -0.075), bands=(0.42, 0.72), hood=False, barrel_r=(0.0155, 0.0110))


@gun('Type96', 1.070, 0.550, 'Type 96 light machine gun: overall 1070 mm, barrel 550 mm (usual tables, from memory); a curved magazine on top', right=PISTOL)
def _(m, q):
    top_fed(m, q, -0.340, 0.730, JW, (0.019, 0.013))


@gun('Type11', 1.100, 0.443, 'Type 11 light machine gun: overall 1100 mm, barrel 443 mm (usual tables, from memory); cooling rings, a hopper for clips on the left, the butt bent to the right', right=PISTOL)
def _(m, q):
    k = 0.060
    if q >= 2:
        return far(m, q, -0.36, 0.74, JW)
    body(m, q, [(-0.360, k - 0.030, k - 0.150, 0.021), (-0.325, k - 0.024, k - 0.150, 0.022), (-0.200, k - 0.034, k - 0.085, 0.017), (-0.060, k - 0.020, k - 0.060, 0.016)], JW, 'wood', 'wood')
    body(m, q, [(-0.070, k + 0.022, k - 0.046, 0.021), (0.230, k + 0.022, k - 0.040, 0.023)], BLUED)
    pipe(m, V(0.225, 0, k), V(0.52, 0, k), 0.0215, 0.0190, 8 if q == 0 else 4)
    if q == 0:
        for x in np.linspace(0.245, 0.505, 12):
            pipe(m, V(x, 0, k), V(x + 0.007, 0, k), 0.0265, 0.0265, 8, caps=(True, True))
        guard(m, q, 0.012, 0.075, k - 0.050, k - 0.090)
        sling(m, [(-0.24, 0.022, -0.03), (0.0, 0.028, -0.03), (0.30, 0.026, 0.01)])
    pipe(m, V(0.50, 0, k), V(0.740, 0, k), 0.0110, 0.0125, 6 if q == 0 else 3)
    arms.pistol_grip(m, q, k - 0.048, JW)
    block(m, V(0.050, 0.020, k - 0.030), V(0.165, 0.092, k + 0.048), BLUED)          # the hopper
    bipod(m, q, 0.30, 0.12)


# ---- What they carry ----
def j_pouches(m, q, d):
    for s in (1, -1):
        on(lambda q, d: g.pouch(q, d['leather'], 0.125, 0.085, 0.048), s * 32, 1.040, 0.008)(m, q, d)
    on(lambda q, d: g.pouch(q, d['leather'], 0.165, 0.100, 0.062), 180, 1.040, 0.008)(m, q, d)


j_bread = on(lambda q, d: g.side_bag(q, d['canvas'], 0.27, 0.23, 0.07), 100, 1.02, 0.008, weight=hip(0))
j_bottle = on(lambda q, d: g.canteen(q, d['felt']), -104, 1.020, 0.012)
j_mask = on(lambda q, d: g.side_bag(q, d['canvas'] * 0.94, 0.21, 0.22, 0.09), 62, 1.05, 0.010)
crossed = lambda m, q, d: (webbing(1)(m, q, d), webbing(-1)(m, q, d))
J_BELT = (j_pouches, j_bread, j_bottle, crossed)
J_FIGHT = J_BELT + (rolled_coat,)               # the pack left behind, blanket and tent over the shoulder
J_MARCH = J_BELT + (pack('#857650', '#7a6d49', wide=0.33, high=0.33, deep=0.13),)
J_GUNNER = (tools, pistol_l, j_bread, j_bottle, crossed)


def katana(m, q, d):
    """The officer's sword on the left, in its scabbard."""
    if q > 1:
        return
    p = g.Mesh()
    p.kind = 'leather'
    pts = [V(0.040, -0.165, 0.080), V(0.030, 0.0, 0.0), V(0.022, 0.24, -0.165), V(0.030, 0.46, -0.390), V(0.050, 0.60, -0.560)]
    path(p, pts[1:], [(0.010, 0.017)] * 3 + [(0.008, 0.013)], 6 if q == 0 else 4, C['leather'], tone('#4a3a2a'), (HIPS, HIPS, 1), up=X)
    path(p, pts[:2], [(0.011, 0.016), (0.012, 0.017)], 6 if q == 0 else 4, C['strap'], tone('#8a7a58'), (HIPS, HIPS, 1), up=X)
    if q == 0:
        p.kind = 'steel'
        n = unit(pts[1] - pts[0])
        tube(p, pts[1] - n * 0.004, pts[1] + n * 0.004, 0.036, 0.036, 10, C['steel'], tone('#8d7a4a'), (HIPS, HIPS, 1), (True, True))
    b.hang(m, p, 96, 1.000, 0.030, 0.0, hip(0))


def cloth_belt(m, q, d):
    """The long cartridge belt of cloth, over one shoulder."""
    since = len(m.b0)
    if q > 1:
        return
    m.kind = 'gear'
    line = [b.surf(-a, z, 0.013) for a, z in ((66, 1.03), (40, 1.13), (22, 1.21), (4, 1.29), (-14, 1.36), (-30, 1.415))] + [(V(0.010, 0.094, 1.492 + b.THICK), V(0, 0.1, 1))] + [b.surf(a, z, 0.013) for a, z in ((153, 1.40), (171, 1.31), (188, 1.22), (212, 1.13), (238, 1.04))]
    line = line if q == 0 else line[::2] + line[-1:]
    ribbon(m, [p for p, _ in line], [n for _, n in line], 0.070, C['bag'], d['canvas'], torso_w(V(0, 0, 1.2)), 0.016, sides=q == 0)
    if q == 0:                                  # its pockets
        for (p, n), (p1, n1) in list(zip(line, line[1:]))[1:5] + list(zip(line, line[1:]))[7:10]:
            for t in (0.25, 0.75):
                at, up, nn = p * (1 - t) + p1 * t, unit(p1 - p), unit(n * (1 - t) + n1 * t)
                side = np.cross(nn, up)
                turn = np.stack([nn, side, up], 1)
                k = g.Mesh()
                k.kind = 'gear'
                box(k, V(0, -0.031, -0.020), V(0.024, 0.031, 0.020), C['bag'], d['canvas'], torso_w(at), taper=(0.9, 0.9), skip='b')
                m.join(k, turn, at + nn * 0.014)
    g.by_cloth(m, since)


def waist_pouches(m, q, d):
    """Pockets of cloth round the waist, five cartridges in each."""
    for a in (58, 38, 18, -18, -38, -58) if q == 0 else (40, -40):
        on(lambda q, d: g.pouch(q, d['canvas'], 0.064 if q == 0 else 0.15, 0.085, 0.034), a, 1.035, 0.008)(m, q, d)


def straw_back(m, q, d):
    """The hat hung on the back by its string."""
    if q > 2:
        return
    p = g.Mesh()
    p.kind = 'cloth'
    n = (16, 9, 5)[q]
    r = [ring(V(x, 0, z), Y, Z, k, k, n) for x, z, k in ((0.004, 0, 0.205), (0.030, 0, 0.120), (0.034, 0, 0.098), (0.078, 0, 0.074))][:1 if q == 2 else 4]
    loft(p, r, C['canvas'] if q <= 1 else C['plain'], tone('#a8905c'), (CHEST, CHEST, 1), (False, True), tips=(None, V(0.088, 0, 0)), crease=50, close=False)
    f = p.f[-1]
    P = np.concatenate(p.p)
    if np.cross(P[f[-1, 1]] - P[f[-1, 0]], P[f[-1, 2]] - P[f[-1, 0]])[0] < 0:
        p.f[-1] = f[:, ::-1]
    b.hang(m, p, 180, 1.300, 0.004, 0.0, (CHEST, CHEST, 1))


def great_sword(m, q, d):
    """The dadao across the back, its handle over the right shoulder, a ring at its end."""
    if q > 1:
        return
    p, w = g.Mesh(), (CHEST, CHEST, 1)
    p.kind = 'gear'
    # the blade in a sheath of canvas: narrow at the handle, broad before the point
    rows = [(0.10, 0.028), (-0.10, 0.036), (-0.32, 0.046), (-0.42, 0.040), (-0.47, 0.012)]
    loft(p, [ring(V(0.014, y, z), X, Y, 0.008, k, 6) for (z, k), y in zip(rows, (0, 0.002, 0.008, 0.012, 0.022))], C['canvas'], tone('#7d6a49'), w, crease=60)
    p.kind = 'leather'
    path(p, [V(0.016, 0, 0.10), V(0.016, 0, 0.29)], [0.0135, 0.0125], 6, C['strap'], tone('#8c3f36'), w)              # the handle, wound with red cloth
    p.kind = 'steel'
    if q == 0:
        t = np.arange(9) * TAU / 8
        path(p, [V(0.016, 0.024 * math.sin(a), 0.314 - 0.024 * math.cos(a)) for a in t], [0.0048] * 9, 4, C['steel'], BLUED, w)
        box(p, V(0.004, -0.034, 0.094), V(0.026, 0.034, 0.102), C['steel'], BLUED, w)
    b.hang(m, p, 180, 1.330, 0.012, 32, w)


rice_bag = lambda m, q, d: g.coat_roll(m, q, d['canvas'])
c_bread = on(lambda q, d: g.side_bag(q, d['canvas'], 0.25, 0.22, 0.06), 104, 1.01, 0.008, weight=hip(0))
c_bottle = on(lambda q, d: g.canteen(q, d['felt']), -108, 1.020, 0.012)
c_grenades = on(lambda q, d: g.side_bag(q, d['canvas'], 0.17, 0.19, 0.06), -62, 1.06, 0.010)

# ---- Japan ----
RUSSET, J_TIE = tone('#5d3f2c'), tone('#7b6e49')
JAPANESE = dict(hat=('type90', tone('#6d6242')), coat=tone('#7d7049'), upper='polish_upper', skirt='suit_skirt', collar=(tone('#7d7049'), 'cloth'), straps=None, legs=tone('#786c47'), flare=0.020, cut=dict(hem=0.755),
                boots=('wrapped', RUSSET, J_TIE), belt=(tone('#6b4a32'), '#8a7a55'), leather=tone('#6b4a32'), canvas=tone('#8a7c56'), tin=tone('#6d6242'), felt=tone('#6f5a3d'), roll=tone('#6f6343'))
J_OLD = dict(JAPANESE, coat=tone('#85744a'), collar=(tone('#85744a'), 'patches'), straps=(tone('#8a5a45'), 'cloth'), legs=tone('#80704a'))      # the mustard wool of 1930
J_COTTON = dict(JAPANESE, coat=tone('#8c805a'), collar=(tone('#8c805a'), 'cloth'), legs=tone('#877b56'), boots=('wrapped', RUSSET, tone('#857952')))
J_CAP = ('field_cap', tone('#7d7049'))
J_SUN = ('field_cap', tone('#8c805a'), tone('#928762'))
J_COVER = ('covered90', tone('#8a7d57'))
J_COAT = winter(JAPANESE, '#6e6343')
J_OFFICER = dict(JAPANESE, coat=tone('#7a7350'), legs=tone('#757049'), upper='polish_upper', collar=(tone('#7a7350'), 'patches'), boots=('tall', BLACK_BOOT, None), flare=0.034, straps=None)
J_PEAK = ('peaked_cap', tone('#7a7350'), tone('#8a4a3c'), tone('#221d1a'))
J_RIDER = dict(JAPANESE, boots=('tall', RUSSET, None), flare=0.032)
J_NAVY = dict(JAPANESE, coat=tone('#6a6b4a'), legs=tone('#666747'), collar=(tone('#6a6b4a'), 'cloth'), hat=('type90', tone('#585c44')), boots=('wrapped', BLACK_BOOT, tone('#8d8769')), leather=tone('#3b302a'), belt=(tone('#3b302a'), '#8a8a80'), canvas=tone('#7f7b5c'))
J_CREW = dict(JAPANESE, hat=('tank_helmet', tone('#7a6b48')), coat=tone('#877a53'), upper='mono_upper', skirt=None, cut={}, legs=tone('#877a53'), collar=(tone('#877a53'), 'cloth'), flare=0.0, boots=('low', RUSSET, None))
LOOKS.update(
    JapaneseRifle=[look(JAPANESE, 'Type38', J_FIGHT, None, 0, 0), look(J_OLD, 'Type38', J_MARCH, None, 1, 1), look(J_COTTON, 'Type38', J_BELT, J_COVER, 2, 2), look(JAPANESE, 'Type38', J_MARCH, J_CAP, 0, 3), look(J_COTTON, 'Type38', J_FIGHT, J_SUN, 1, 0)],
    JapaneseLmg=[look(JAPANESE, 'Type11', J_GUNNER, None, 1, 1), look(J_COTTON, 'Type96', J_GUNNER, J_COVER, 2, 2)],
    JapaneseBare=[look(JAPANESE, None, (j_pouches, j_bread, crossed), None, 0, 2), look(J_COTTON, None, (j_bottle,), J_SUN, 1, 3), look(J_OLD, None, (j_pouches,), J_CAP, 2, 0)],
    JapaneseWinter=[look(J_COAT, 'Type38', J_BELT, None, 0, 0), look(J_COAT, 'Type38', J_BELT, ('padded_cap', tone('#75694a'), tone('#6a5842')), 1, 1)],
    JapaneseOfficer=[look(J_OFFICER, None, (pistol_r, glasses, maps, bandolier(1), katana), J_CAP, 0, 0), look(J_OFFICER, None, (pistol_r, maps, katana), J_PEAK, 1, 1)],
    JapaneseLeader=[look(J_OFFICER, 'P08', (pistol_r, glasses, bandolier(1), katana), None if i else J_CAP, i, i) for i in (0, 1)],
    JapaneseRest=[look(JAPANESE, None, (), J_CAP, 0, 0), look(dict(J_COTTON, belt=None), None, (), J_SUN, 1, 1), look(dict(JAPANESE, belt=None, coat=tone('#b7ad93'), upper='mono_upper', skirt=None, cut={}, collar=(tone('#b7ad93'), 'cloth')), None, (), J_CAP, 2, 2)],
    JapaneseRiderRifle=[look(J_RIDER, 'Type38Carbine', (j_pouches, j_bottle, bandolier(1)), None, 0, 0), look(J_RIDER, 'Type38Carbine', (j_pouches, j_bread, webbing(1)), J_CAP, 1, 1)],
    JapaneseRiderLmg=[look(J_RIDER, 'Type11', (tools, j_bottle, bandolier(1)), None, 2, 2)],
    JapaneseRiderBare=[look(J_RIDER, None, (j_pouches, bandolier(1)), J_CAP, 1, 3)],
    JapaneseNavyRifle=[look(J_NAVY, 'Type38', J_BELT, None, i, i) for i in (0, 1)],
    JapaneseNavyLmg=[look(J_NAVY, 'Type11', J_GUNNER, None, 1, 2)],
    JapaneseNavyBare=[look(J_NAVY, None, (j_pouches, crossed), None, 2, 3)],
    JapaneseTanker=[look(J_CREW, None, (pistol_r,), None, 0, 0), look(J_CREW, None, (), None, 1, 1)])
LOOKS.update(crafts('Japanese', JAPANESE, J_CAP, 'Type38', (j_pouches, j_bottle)))

# ---- China ----
SANDAL, CLOTH_SHOE = tone('#9a8757'), tone('#35322f')
CHINESE = dict(hat=('stahlhelm', tone('#575d4a')), coat=tone('#7c7b53'), upper='polish_upper', skirt='suit_skirt', collar=(tone('#7c7b53'), 'cloth'), straps=None, legs=tone('#777650'), flare=0.012, cut=dict(hem=0.745),
               boots=('wrapped', SANDAL, tone('#75744f')), belt=(tone('#6a4c36'), '#85806a'), leather=tone('#6a4c36'), canvas=tone('#8d8560'), tin=tone('#5d6250'), felt=tone('#6d6a4c'), roll=tone('#7a7a5a'))
kin = lambda c, legs=None, **k: dict(CHINESE, **dict(dict(coat=tone(c), collar=(tone(c), 'cloth'), legs=tone(legs or c), boots=('wrapped', SANDAL, tone(legs or c)), roll=tone(c) * 0.95), **k))
C_BLUE = kin('#707a86', '#6b7581', canvas=tone('#7d8184'))
C_SOUTH = kin('#928660', '#8d825d')
C_YUNNAN = kin('#69786f', '#65746c')
C_SZE = kin('#77808a', '#5f6670')
C_CAP, C_BCAP = ('round_cap', tone('#7c7b53')), ('round_cap', tone('#707a86'))
C_STRAW = ('straw_hat', tone('#b09a66'))
C_ADRIAN, C_BRODIE = ('adrian', tone('#5f6b5f'), tone('#6a7468')), ('mk1', tone('#5f6148'))
C_FIGHT = (waist_pouches, c_bread, c_bottle, webbing(1))
C_LIGHT = (cloth_belt, c_bread)
C_COAT = dict(C_BLUE, coat=tone('#6a7684'), upper='quilt_upper', skirt='quilt_skirt', cut=dict(hem=0.70, thick=0.016), sleeve=1.16, collar=(tone('#6a7684'), 'cloth'), legs=tone('#667180'), boots=('wrapped', CLOTH_SHOE, tone('#667180')))
C_OFFICER = dict(CHINESE, coat=tone('#77764f'), legs=tone('#72714c'), boots=('tall', BLACK_BOOT, None), flare=0.030)
C_CREW = dict(CHINESE, hat=('beret', tone('#3a3b3a'), False), coat=tone('#5a5f66'), upper='mono_upper', skirt=None, cut={}, legs=tone('#5a5f66'), collar=(tone('#5a5f66'), 'cloth'), flare=0.0, boots=('low', CLOTH_SHOE, None))
C_FARMER = dict(CHINESE, hat=C_STRAW, coat=tone('#5c6470'), upper='blouse_upper', skirt=None, cut={}, legs=tone('#4f5661'), collar=(tone('#5c6470'), 'cloth'), flare=0.0, boots=('low', CLOTH_SHOE, None), belt=None)
C_RED = kin('#7f8184', '#7a7c80', canvas=tone('#858478'))
LOOKS.update(
    ChineseRifle=[look(CHINESE, 'Vz24', C_FIGHT, None, 0, 0), look(CHINESE, 'Vz24', C_FIGHT + (rolled_coat,), None, 1, 1), look(CHINESE, 'Hanyang88', C_LIGHT + (straw_back,), C_CAP, 0, 2), look(CHINESE, 'Vz24', C_LIGHT + (rice_bag,), C_CAP, 1, 3)],
    ChineseLmg=[look(CHINESE, 'Zb26', (tools, pistol_l, c_bread, webbing(1)), None, 1, 1), look(CHINESE, 'Zb26', (tools, c_bread, webbing(1), straw_back), C_CAP, 0, 2)],
    ChineseBare=[look(CHINESE, None, (waist_pouches, c_bread), None, 0, 2), look(CHINESE, None, (c_bread, straw_back), C_CAP, 1, 3)],
    ChineseNorthRifle=[look(C_BLUE, 'Hanyang88', (cloth_belt, great_sword), C_BCAP, 0, 0), look(C_BLUE, 'Hanyang88', (waist_pouches, great_sword, c_bread), C_BCAP, 1, 1), look(C_BLUE, 'Vz24', (cloth_belt, c_grenades, great_sword), C_BRODIE, 0, 2)],
    ChineseNorthLmg=[look(C_BLUE, 'Zb26', (tools, c_bread, great_sword), C_BCAP, 1, 3)],
    ChineseNorthBare=[look(C_BLUE, None, (cloth_belt,), C_BCAP, 0, 1), look(C_BLUE, None, (great_sword,), C_BCAP, 1, 2)],
    ChineseProvinceRifle=[look(C_SZE, 'Hanyang88', (cloth_belt, rice_bag), C_STRAW, 0, 0), look(C_SOUTH, 'Vz24', C_FIGHT, C_BRODIE, 1, 1), look(C_YUNNAN, 'Vz24', C_FIGHT, C_ADRIAN, 0, 2), look(C_SZE, 'Hanyang88', (cloth_belt, straw_back), C_BCAP, 1, 3), look(kin('#858059'), 'Hanyang88', (cloth_belt, c_bread, straw_back), C_CAP, 0, 1)],
    ChineseProvinceLmg=[look(C_SOUTH, 'Zb26', (tools, c_bread), C_BRODIE, 0, 0), look(C_SZE, 'Zb26', (tools, straw_back), C_BCAP, 1, 1)],
    ChineseProvinceBare=[look(C_SZE, None, (cloth_belt,), C_STRAW, 0, 2), look(C_SOUTH, None, (c_bread,), C_CAP, 1, 0)],
    ChineseWinter=[look(C_COAT, 'Vz24', (waist_pouches, c_bread), None, 0, 0), look(C_COAT, 'Hanyang88', (cloth_belt,), ('padded_cap', tone('#667180'), tone('#6b5b49')), 1, 1)],
    ChineseOfficer=[look(C_OFFICER, None, (pistol_r, glasses, maps, bandolier(1)), C_CAP, 0, 0), look(C_OFFICER, None, (pistol_r, maps, bandolier(1)), ('peaked_cap', tone('#77764f'), tone('#77764f'), tone('#221d1a')), 1, 1)],
    ChineseLeader=[look(C_OFFICER, 'P08', (pistol_r, glasses, maps, bandolier(1)), None if i else C_CAP, i, i) for i in (0, 1)],
    ChineseRest=[look(CHINESE, None, (), C_CAP, 0, 0), look(dict(CHINESE, belt=None), None, (), C_STRAW, 1, 1), look(dict(C_BLUE, belt=None), None, (), C_BCAP, 0, 2)],
    ChineseRiderRifle=[look(dict(C_BLUE, boots=('wrapped', CLOTH_SHOE, tone('#6b7581')), flare=0.024), 'Vz24', (cloth_belt, great_sword), C_BCAP, 0, 0), look(dict(CHINESE, boots=('tall', BLACK_BOOT, None), flare=0.028), 'Vz24', (waist_pouches, webbing(1)), None, 1, 1)],
    ChineseRiderLmg=[look(dict(CHINESE, boots=('tall', BLACK_BOOT, None), flare=0.028), 'Zb26', (tools, webbing(1)), None, 0, 2)],
    ChineseRiderBare=[look(dict(C_BLUE, boots=('wrapped', CLOTH_SHOE, tone('#6b7581')), flare=0.024), None, (cloth_belt,), C_BCAP, 1, 3)],
    ChineseTanker=[look(C_CREW, None, (pistol_r,), None, 0, 0), look(C_CREW, None, (), None, 1, 1)],
    ChineseGuerrillaRifle=[look(C_FARMER, 'Hanyang88', (cloth_belt,), None, 0, 0), look(dict(C_FARMER, coat=tone('#8a8272'), legs=tone('#54575c')), 'Vz24', (cloth_belt, great_sword), ('head_bandage', tone('#b5ad9a')), 1, 1)],
    ChineseGuerrillaBare=[look(C_FARMER, None, (straw_back,), ('head_bandage', tone('#b5ad9a')), 1, 2)],
    ChineseRedRifle=[look(C_RED, 'Hanyang88', (cloth_belt, rice_bag), ('round_cap', tone('#7f8184')), 0, 0), look(C_RED, 'Vz24', (cloth_belt, c_bread, c_grenades), ('round_cap', tone('#7f8184')), 1, 1)],
    ChineseRedLmg=[look(C_RED, 'Zb26', (tools, c_bread), ('round_cap', tone('#7f8184')), 0, 2)],
    ChineseRedBare=[look(C_RED, None, (cloth_belt,), ('round_cap', tone('#7f8184')), 1, 3)])
LOOKS.update(crafts('Chinese', CHINESE, C_CAP, 'Vz24', (waist_pouches, c_bread)))
