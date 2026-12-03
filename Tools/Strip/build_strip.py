# Builds /Game/BanditBaller/Maps/L_Strip_Graybox (Prompt 67). Units: metres in the layout, cm in Unreal.
# Run in the editor after strip_assets.py: py "<abs path>/Tools/Strip/build_strip.py". It makes a new map (the open map is
# dropped unsaved), places everything, checks gaps between solid things (0.7-1.2 m is forbidden), picks the 52 event spots
# and saves. Then run RebuildNavigation (not right after stopping PIE: the build is locked then) and save the level again.
import unreal, math

MAP = '/Game/BanditBaller/Maps/L_Strip_Graybox'
CITY = '/Game/Art/Placeholders/City/'
MATS = '/Game/Art/Placeholders/Materials/Strip/'
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
sds = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
SDL = unreal.SubobjectDataBlueprintFunctionLibrary
LOG = []
def log(s): LOG.append(s); unreal.log('STRIP: ' + s)

_mesh = {}
def mesh(n):
    if n not in _mesh: _mesh[n] = unreal.load_asset(CITY + n)
    return _mesh[n]
_mat = {}
def mat(n):
    if n not in _mat: _mat[n] = unreal.load_asset(MATS + n)
    return _mat[n]

# the disc decal has no collision and the plaza material
disc = mesh('SM_StripDisc')
unreal.EditorStaticMeshLibrary.remove_collisions(disc)
disc.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
disc.set_material(0, mat('MI_Strip_Plaza'))
unreal.EditorAssetLibrary.save_loaded_asset(disc)

world = unreal.EditorLoadingAndSavingUtils.new_blank_map(False)

def V(x, y, z=0.0): return unreal.Vector(x * 100.0, y * 100.0, z * 100.0)
def R(yaw=0.0, pitch=0.0, roll=0.0): return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)

OBST = []    # ground obstacles (world AABB in metres): (x0, x1, y0, y1, name), for gaps and event spots
SPOTBLOCK = []  # extra areas event spots avoid (no collision), e.g. under the observation wheel
def obst(x0, x1, y0, y1, name):
    OBST.append((min(x0, x1), max(x0, x1), min(y0, y1), max(y0, y1), name))

def nav_flags(comp, filled=True):
    comp.set_editor_property('rasterize_as_filled_convex_volume', filled)
    comp.set_editor_property('fill_collision_underneath_for_navmesh', filled)

def no_collision(comp):
    comp.set_collision_profile_name('NoCollision')
    comp.set_editor_property('can_ever_affect_navigation', False)

def override(comp, mats):
    for slot, m in mats.items():
        i = comp.get_material_index(slot)
        if i >= 0: comp.set_material(i, mat(m))

def sma(meshname, loc, rot=None, scale=(1, 1, 1), folder='Strip', label=None, mats=None, collide=True, filled=True, tags=None, shadow=True):
    a = eas.spawn_actor_from_object(mesh(meshname), loc, rot or R())
    a.set_actor_scale3d(unreal.Vector(*scale))
    a.set_folder_path(folder)
    if label: a.set_actor_label(label)
    c = a.static_mesh_component
    if mats: override(c, mats)
    if collide: nav_flags(c, filled)
    else: no_collision(c)
    c.set_cast_shadow(shadow)
    if tags: a.set_editor_property('tags', [unreal.Name(t) for t in tags])
    return a

GROUPS = {}
def group(label, folder):
    if label not in GROUPS:
        a = eas.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
        a.set_actor_label(label); a.set_folder_path(folder)
        GROUPS[label] = {'actor': a, 'comps': {}}
    return GROUPS[label]

def ism(grp, key, meshname, mats=None, collide=True, filled=True, shadow=True):
    g = GROUPS[grp]
    if key in g['comps']: return g['comps'][key]
    hs = sds.k2_gather_subobject_data_for_instance(g['actor'])
    h, fail = sds.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=hs[0], new_class=unreal.InstancedStaticMeshComponent))
    c = SDL.get_object(SDL.get_data(h))
    c.set_static_mesh(mesh(meshname))
    if mats: override(c, mats)
    if collide: nav_flags(c, filled)
    else: no_collision(c)
    c.set_cast_shadow(shadow)
    g['comps'][key] = c
    return c

PENDING = {}
def inst(grp, key, meshname, loc, rot=None, scale=(1, 1, 1), mats=None, collide=True, filled=True, shadow=True):
    c = ism(grp, key, meshname, mats, collide, filled, shadow)
    PENDING.setdefault(id(c), (c, []))[1].append(unreal.Transform(loc, rot or R(), unreal.Vector(*scale)))

def flush_instances():
    for c, ts in PENDING.values():
        c.add_instances(ts, False, True)

# ---------------------------------------------------------------------------------------------------------------
# Ground, plaza, boulevards
# ---------------------------------------------------------------------------------------------------------------
H = 200.0
sma('SM_StripTile', V(0, 0, 0), scale=(400, 400, 1), folder='Strip/Ground', label='Ground', mats={'Ground': 'MI_Strip_Asphalt'}, filled=False, shadow=False)
group('Decals', 'Strip/Ground')
def decal(key, matname, x0, x1, y0, y1, z=0.0):
    inst('Decals', key, 'SM_StripDecal', V((x0 + x1) / 2, (y0 + y1) / 2, z), scale=(x1 - x0, y1 - y0, 1), mats={'Ground': matname}, collide=False, shadow=False)
# boulevard pavements (4 m each side of a 16 m roadway; 24 m in all)
for s in (1, -1):
    decal('pave', 'MI_Strip_Pavement', -H, H, s * 8, s * 12)
    decal('pave', 'MI_Strip_Pavement', s * 8, s * 12, -H, H)
# centre dashes on the boulevards (outside the plaza)
for t in range(36, 200, 8):
    for s in (1, -1):
        decal('lane', 'MI_Strip_LaneWhite', s * t, s * (t + 4), -0.15, 0.15, 0.006)
        decal('lane', 'MI_Strip_LaneWhite', -0.15, 0.15, s * t, s * (t + 4), 0.006)
# plaza: a 70 m round floor, the wheel set into it, the hub
inst('Decals', 'plaza', 'SM_StripDisc', V(0, 0, 0.012), scale=(35, 35, 1), mats={'Ground': 'MI_Strip_Plaza'}, collide=False, shadow=False)
sma('SM_RouletteWheel', V(0, 0, 0.012), folder='Strip/Plaza', label='RouletteWheel', filled=False, shadow=False)
sma('SM_RouletteHub', V(0, 0, 0.04), folder='Strip/Plaza', label='RouletteHub', filled=True)
group('PlazaProps', 'Strip/Plaza')
for ang in (30, 60, 120, 150, 210, 240, 300, 330):
    x = 32 * math.cos(math.radians(ang)); y = 32 * math.sin(math.radians(ang))
    inst('PlazaProps', 'palm', 'SM_PalmTrunk', V(x, y), mats=None)
    inst('PlazaProps', 'fronds', 'SM_PalmFronds', V(x, y), rot=R(yaw=ang * 3), collide=False)
    obst(x - 0.32, x + 0.32, y - 0.32, y + 0.32, 'plaza palm')

# ---------------------------------------------------------------------------------------------------------------
# Quarters
# ---------------------------------------------------------------------------------------------------------------
QUARTERS = [('Diamonds', 1, 1), ('Hearts', 1, -1), ('Clubs', -1, 1), ('Spades', -1, -1)]
SUIT = {'Diamonds': 'SM_Suit_Diamond', 'Hearts': 'SM_Suit_Heart', 'Clubs': 'SM_Suit_Club', 'Spades': 'SM_Suit_Spade'}
MESHDIM = {'SM_StripLowrise_1S': (14, 20, 4.5), 'SM_StripLowrise_2S': (14, 25, 8.0), 'SM_StripMotel': (12, 40, 7.5), 'SM_StripChapel': (20, 14, 5.5),
           'SM_StripDeck': (30, 20, 11.0), 'SM_StripTower_A': (34, 34, 124), 'SM_StripTower_B': (30, 44, 118), 'SM_StripTower_C': (28, 28, 162)}
SLOPE = math.tan(math.radians(28.0))
ROOFS = []

def Q(qd): return qd['name']
def W(qd, a, b, z=0.0): return V(qd['sx'] * a, qd['sy'] * b, z)
def wdir(qd, f):
    return {'-a': (-qd['sx'], 0), '+a': (qd['sx'], 0), '-b': (0, -qd['sy']), '+b': (0, qd['sy'])}[f]
def yaw_of(d): return math.degrees(math.atan2(d[1], d[0]))
def lobst(qd, a0, a1, b0, b1, name):
    obst(qd['sx'] * a0, qd['sx'] * a1, qd['sy'] * b0, qd['sy'] * b1, name)

def building(qd, meshname, a0, a1, b0, b1, face, low=True, mats=None, label=''):
    dx, dy, h = MESHDIM[meshname]
    depth, width = ((a1 - a0), (b1 - b0)) if face in ('-a', '+a') else ((b1 - b0), (a1 - a0))
    d = wdir(qd, face)
    m = {'Body': 'MI_Strip_%s_Body' % Q(qd), 'Trim': 'MI_Strip_%s_Trim' % Q(qd), 'Neon': 'MI_Strip_%s_Neon' % Q(qd)}
    if mats: m.update(mats)
    a = sma(meshname, W(qd, (a0 + a1) / 2, (b0 + b1) / 2), R(yaw=yaw_of(d)), scale=(depth / dx, width / dy, 1), folder='Strip/%s/Buildings' % Q(qd),
            label='%s_%s' % (Q(qd), label or meshname[3:]), mats=m, tags=(['StripLowRoof', Q(qd)] if low else [Q(qd)]))
    lobst(qd, a0, a1, b0, b1, label or meshname)
    if low: ROOFS.append((a, h))
    return a, h

def ramp(qd, a0, a1, b0, b1, side, pos, h, label=''):
    # a ramp 4 m wide on the building's side, its top flush with the roof edge, running out perpendicular
    L = h / SLOPE
    if side in ('+a', '-a'):
        edge = a1 if side == '+a' else a0; out = 1 if side == '+a' else -1
        la, lb = edge + out * L, pos
        lobst(qd, edge, edge + out * L, pos - 2, pos + 2, 'ramp ' + label)
    else:
        edge = b1 if side == '+b' else b0; out = 1 if side == '+b' else -1
        la, lb = pos, edge + out * L
        lobst(qd, pos - 2, pos + 2, edge, edge + out * L, 'ramp ' + label)
    d = wdir(qd, side); inward = (-d[0], -d[1])
    sma('SM_StripRamp', W(qd, la, lb), R(yaw=yaw_of(inward)), scale=(L, 4.0, h), folder='Strip/%s/Buildings' % Q(qd), label='%s_Ramp_%s' % (Q(qd), label),
        mats={'Neon': 'MI_Strip_%s_Neon' % Q(qd)})

def front_dressing(qd, a0, a1, b0, b1, face, big=True):
    # canopy, sign band, blade signs and a big suit symbol on a tower's front (no collision)
    d = wdir(qd, face); yaw = yaw_of(d)
    if face in ('-a', '+a'):
        fa = a0 if face == '-a' else a1; fb = (b0 + b1) / 2; along = (0, qd['sy']); width = b1 - b0
        fx, fy = qd['sx'] * fa, qd['sy'] * fb
    else:
        fb = b0 if face == '-b' else b1; fa = (a0 + a1) / 2; along = (qd['sx'], 0); width = a1 - a0
        fx, fy = qd['sx'] * fa, qd['sy'] * fb
    grp = '%s_Signs' % Q(qd); group(grp, 'Strip/%s/Signs' % Q(qd))
    neon = {'Neon': 'MI_Strip_%s_Neon' % Q(qd), 'Body': 'MI_Strip_%s_Trim' % Q(qd)}
    off = 0.15
    inst(grp, 'canopy', 'SM_StripCanopy', V(fx + d[0] * off, fy + d[1] * off, 5.0), R(yaw=yaw), mats=neon, collide=False)
    inst(grp, 'band', 'SM_StripSignBand', V(fx + d[0] * off, fy + d[1] * off, 9.2), R(yaw=yaw), mats=neon, collide=False, shadow=False)
    for s in (1, -1):
        k = s * (width / 2 - 3)
        bx, by = fx + d[0] * off + along[0] * k, fy + d[1] * off + along[1] * k
        inst(grp, 'blade', 'SM_StripBladeSign', V(bx, by, 12), R(yaw=yaw), mats=neon, collide=False, shadow=False)
        for side in (1, -1):   # suit symbol on both faces of the blade, standing up
            n = (along[0] * side, along[1] * side)
            rot = unreal.MathLibrary.make_rot_from_xz(unreal.Vector(0, 0, 1), unreal.Vector(n[0], n[1], 0))
            inst(grp, 'bladesuit', SUIT[Q(qd)], V(bx + d[0] * 1.5 + n[0] * 0.36, by + d[1] * 1.5 + n[1] * 0.36, 26.2), rot, scale=(2.6, 2.6, 1),
                 mats={'Neon': 'MI_Strip_%s_Neon' % Q(qd)}, collide=False, shadow=False)
    if big:
        rot = unreal.MathLibrary.make_rot_from_xz(unreal.Vector(0, 0, 1), unreal.Vector(d[0], d[1], 0))
        inst(grp, 'facesuit', SUIT[Q(qd)], V(fx + d[0] * 0.3, fy + d[1] * 0.3, 18), rot, scale=(12, 12, 1), mats={'Neon': 'MI_Strip_%s_Neon' % Q(qd)},
             collide=False, shadow=False)

def tower(qd, meshname, a0, a1, b0, b1, face, label):
    dx, dy, h = MESHDIM[meshname]
    depth, width = ((a1 - a0), (b1 - b0)) if face in ('-a', '+a') else ((b1 - b0), (a1 - a0))
    d = wdir(qd, face)
    a = sma(meshname, W(qd, (a0 + a1) / 2, (b0 + b1) / 2), R(yaw=yaw_of(d)), scale=(depth / dx, width / dy, 1), folder='Strip/%s/Towers' % Q(qd),
            label='%s_%s' % (Q(qd), label), mats={'Body': 'MI_Strip_%s_Body' % Q(qd), 'Trim': 'MI_Strip_%s_Trim' % Q(qd), 'Neon': 'MI_Strip_%s_Neon' % Q(qd)},
            tags=['StripTower', Q(qd)])
    lobst(qd, a0, a1, b0, b1, label)
    front_dressing(qd, a0, a1, b0, b1, face)
    return a

def prop(qd, key, meshname, a, b, along='a', mats=None, half=(0, 0), extra=None, label='prop'):
    # an instanced street prop; along = the local axis its length (mesh X) runs on
    grp = '%s_Props' % Q(qd); group(grp, 'Strip/%s/Props' % Q(qd))
    d = wdir(qd, '+a' if along == 'a' else '+b')
    inst(grp, key, meshname, W(qd, a, b), R(yaw=yaw_of(d)), mats=mats)
    if extra: inst(grp, key + '_x', extra, W(qd, a, b), R(yaw=yaw_of(d)), collide=False)
    ha, hb = (half[0], half[1]) if along == 'a' else (half[1], half[0])
    if ha > 0: lobst(qd, a - ha, a + ha, b - hb, b + hb, label)

CAR = {'limo': ('SM_Limousine', (4.05, 1.05)), 'taxi': ('SM_Taxi', (2.4, 1.0)), 'suv': ('SM_SecuritySUV', (2.55, 1.1))}
def car(qd, kind, a, b, along):
    m, half = CAR[kind]; prop(qd, kind, m, a, b, along, half=half, label=kind)
def palm(qd, a, b): prop(qd, 'palm', 'SM_PalmTrunk', a, b, half=(0.33, 0.33), extra='SM_PalmFronds', label='palm')
def planter(qd, a, b, along): prop(qd, 'planter', 'SM_Planter', a, b, along, half=(2.0, 0.7), label='planter')
def booth(qd, a, b): prop(qd, 'booth', 'SM_TicketBooth', a, b, 'a', half=(1.16, 1.11), label='booth')
def fountain(qd, a, b): prop(qd, 'fountain', 'SM_Fountain', a, b, 'a', half=(4.5, 4.5), label='fountain')
def ground(qd, key, matname, a0, a1, b0, b1, z=0.0):
    decal(key, matname, qd['sx'] * a0, qd['sx'] * a1, qd['sy'] * b0, qd['sy'] * b1, z)
def symbol(qd, a, b, size, along='a'):
    grp = '%s_Props' % Q(qd); group(grp, 'Strip/%s/Props' % Q(qd))
    d = wdir(qd, '+a' if along == 'a' else '+b')
    inst(grp, 'sym', SUIT[Q(qd)], W(qd, a, b, 0.03), R(yaw=yaw_of(d)), scale=(size, size, 1), mats={'Neon': 'MI_Strip_%s_Symbol' % Q(qd)}, collide=False, shadow=False)

# low building helper: building + its ramp, in one call
def low(qd, meshname, a0, a1, b0, b1, face, rside, rpos, label, mats=None):
    a, h = building(qd, meshname, a0, a1, b0, b1, face, mats=mats, label=label)
    ramp(qd, a0, a1, b0, b1, rside, rpos, h, label)
    return a

LANDMARKS = {}
for (name, sx, sy) in QUARTERS:
    qd = {'name': name, 'sx': sx, 'sy': sy}
    # block ground (pavement colour) for every block; streets stay asphalt
    for (a0, a1) in ((12, 76), (90, 146), (160, 186)):
        for (b0, b1) in ((12, 76), (90, 146), (160, 186)):
            ground(qd, 'block', 'MI_Strip_Pavement', a0, a1, b0, b1)
    # side-street centre dashes
    for c in (83, 153):
        for t in range(16, 196, 8):
            ground(qd, 'lane', 'MI_Strip_LaneWhite', c - 0.12, c + 0.12, t, t + 4, 0.006)
            ground(qd, 'lane', 'MI_Strip_LaneWhite', t, t + 4, c - 0.12, c + 0.12, 0.006)

    # --- B11: the corner tower by the plaza (Diamonds: Tower C, the tallest, with THE HOUSE ALWAYS WINS) ---
    tower(qd, 'SM_StripTower_C' if name == 'Diamonds' else 'SM_StripTower_A', 38, 72, 38, 72, '-a', 'CornerTower')
    # --- B12: a hotel slab facing the E-W boulevard; car park behind ---
    tower(qd, 'SM_StripTower_B', 30, 60, 96, 140, '-a', 'HotelEW')
    ground(qd, 'carpark', 'MI_Strip_CarPark', 62, 76, 90, 146, 0.004)
    # --- B21: a hotel slab facing the N-S boulevard; car park behind ---
    tower(qd, 'SM_StripTower_B', 96, 140, 30, 60, '-b', 'HotelNS')
    ground(qd, 'carpark', 'MI_Strip_CarPark', 90, 146, 62, 76, 0.004)
    for b in (98, 114, 130): car(qd, ['taxi', 'limo', 'suv'][(b // 16) % 3], 69, b, 'a')
    for a in (100, 118, 136): car(qd, ['suv', 'taxi', 'limo'][(a // 18) % 3], a, 69, 'b')

    # forecourts
    if name == 'Diamonds':
        fountain(qd, 22, 118); fountain(qd, 118, 22); fountain(qd, 25, 55)
        car(qd, 'limo', 22, 102, 'b'); car(qd, 'limo', 102, 22, 'a')
    elif name == 'Hearts':
        for b in (104, 132): planter(qd, 22, b, 'a')
        for a in (104, 132): planter(qd, a, 22, 'b')
        booth(qd, 25, 60); car(qd, 'limo', 22, 118, 'b'); car(qd, 'taxi', 118, 22, 'a')
    elif name == 'Clubs':
        booth(qd, 22, 110); booth(qd, 22, 126); booth(qd, 110, 22); booth(qd, 126, 22)
        planter(qd, 25, 50, 'b'); car(qd, 'taxi', 18, 140, 'b')
    else:
        planter(qd, 22, 104, 'a'); planter(qd, 22, 132, 'a'); booth(qd, 25, 60)
        car(qd, 'taxi', 22, 118, 'b'); car(qd, 'suv', 128, 22, 'a')
    symbol(qd, 28, 28, 6); symbol(qd, 20, 80, 3); symbol(qd, 80, 20, 3)
    for t in (100, 154): symbol(qd, t, 10, 3); symbol(qd, 10, t, 3)

    # boulevard pavements: palms and planters on this quarter's side, cars on its lanes
    for t in (44, 64, 104, 124, 140, 170, 182):
        palm(qd, t, 10); palm(qd, 10, t)
    for t in (54, 114, 132):
        planter(qd, t, 10, 'a'); planter(qd, 10, t, 'b')
    car(qd, 'taxi', 60, 4, 'a'); car(qd, 'limo', 128, 4, 'a'); car(qd, 'suv', 176, 4, 'a')
    car(qd, 'suv', 4, 56, 'b'); car(qd, 'taxi', 4, 120, 'b'); car(qd, 'limo', 4, 172, 'b')
    car(qd, 'taxi', 83 + 3, 120, 'b'); car(qd, 'suv', 120, 83 - 3, 'a')

    # --- B13 and B31: the blocks at the far ends of the boulevards ---
    if name == 'Hearts':
        # the observation wheel stands by the E-W boulevard (landmark); legs collide, the wheel doesn't
        wa, wb = 44, 173
        a = sma('SM_ObsWheelLegs', W(qd, wa, wb), R(), folder='Strip/Hearts/Landmark', label='Hearts_ObservationWheelLegs', filled=False,
                tags=['Landmark', 'Landmark_Hearts'])
        sma('SM_ObsWheel', W(qd, wa, wb), R(), folder='Strip/Hearts/Landmark', label='Hearts_ObservationWheel', collide=False, tags=['Landmark', 'Landmark_Hearts'])
        for fa in (wa - 14, wa + 14):
            for fb in (wb - 7.5, wb + 7.5):
                lobst(qd, fa - 1.5, fa + 1.5, fb - 1.5, fb + 1.5, 'wheel footing')
        xs_ = sorted((qd['sx'] * (wa - 30), qd['sx'] * (wa + 30))); ys_ = sorted((qd['sy'] * (wb - 9), qd['sy'] * (wb + 9))); SPOTBLOCK.append((xs_[0], xs_[1], ys_[0], ys_[1]))
        LANDMARKS['Hearts'] = a
    else:
        low(qd, 'SM_StripLowrise_1S', 16, 30, 163, 183, '-a', '+a', 167, 'B13a')
        low(qd, 'SM_StripLowrise_2S', 52, 72, 163, 183, '+a', '-a', 179, 'B13b')
        ground(qd, 'carpark', 'MI_Strip_CarPark', 30, 52, 160, 186, 0.004)
        car(qd, 'taxi', 44, 172, 'a')
    low(qd, 'SM_StripLowrise_1S', 163, 183, 16, 30, '-b', '+b', 167, 'B31a')
    low(qd, 'SM_StripLowrise_2S', 163, 183, 52, 72, '+b', '-b', 179, 'B31b')
    ground(qd, 'carpark', 'MI_Strip_CarPark', 160, 186, 30, 52, 0.004)
    car(qd, 'suv', 172, 44, 'b')

    # --- B22: the back block (rows of small buildings, a car park in the middle) ---
    ground(qd, 'carpark', 'MI_Strip_CarPark', 104, 132, 90, 146, 0.004)
    if name == 'Spades':
        low(qd, 'SM_StripLowrise_1S', 90, 104, 92, 114, '-a', '+a', 96, 'PawnShop')
        low(qd, 'SM_StripLowrise_1S', 90, 104, 120, 144, '-a', '+a', 138, 'Liquor')
        low(qd, 'SM_StripMotel', 134, 146, 98, 140, '+a', '-a', 102, 'Motel')
        for (ca, cb) in ((112, 112), (112, 124), (125, 116), (125, 132), (124, 142)): car(qd, ['taxi', 'suv', 'limo'][(ca + cb) % 3], ca, cb, 'a')
        booth(qd, 108, 103)
    else:
        if name == 'Hearts':
            c1 = low(qd, 'SM_StripChapel', 90, 104, 92, 114, '-a', '+a', 96, 'ChapelA')
            c2 = low(qd, 'SM_StripChapel', 132, 146, 118, 144, '+a', '-a', 126, 'ChapelB')
            for (ea, eb) in ((90 + 1.5, 103), (146 - 1.5, 131)):   # steeples on the chapel roofs' front edges
                sma('SM_StripChapelSteeple', W(qd, ea, eb, 5.5), R(yaw=yaw_of(wdir(qd, '-a' if ea < 120 else '+a'))), folder='Strip/Hearts/Buildings',
                    label='Hearts_Steeple', mats={'Body': 'MI_Strip_Hearts_Body', 'Neon': 'MI_Strip_Hearts_Neon'})
        else:
            low(qd, 'SM_StripLowrise_1S', 90, 104, 92, 114, '-a', '+a', 96, 'R1a')
            low(qd, 'SM_StripLowrise_1S', 132, 146, 118, 144, '+a', '-a', 126, 'R2b')
        low(qd, 'SM_StripLowrise_2S', 90, 104, 120, 144, '-a', '+a', 138, 'R1b')
        low(qd, 'SM_StripLowrise_2S', 132, 146, 92, 112, '+a', '-a', 102, 'R2a')
        car(qd, 'taxi', 118, 112, 'a'); car(qd, 'limo', 110, 128, 'a')

    # --- B23 / B32: a car park deck (Clubs, Spades) or a two-storey block, ramp into the lot ---
    if name in ('Clubs', 'Spades'):
        low(qd, 'SM_StripDeck', 94, 124, 164, 184, '-a', '+a', 168, 'DeckB23')
        low(qd, 'SM_StripDeck', 164, 184, 94, 124, '-b', '+b', 168, 'DeckB32')
    else:
        low(qd, 'SM_StripLowrise_2S', 96, 120, 163, 183, '-b', '+a', 167, 'B23')
        low(qd, 'SM_StripLowrise_2S', 163, 183, 96, 120, '-a', '+b', 167, 'B32')
    ground(qd, 'carpark', 'MI_Strip_CarPark', 124, 146, 160, 186, 0.004); ground(qd, 'carpark', 'MI_Strip_CarPark', 160, 186, 124, 146, 0.004)
    # --- B33: an open lot in the corner ---
    ground(qd, 'carpark', 'MI_Strip_CarPark', 160, 186, 160, 186, 0.004)
    booth(qd, 166, 166); car(qd, 'suv', 176, 176, 'a'); car(qd, 'taxi', 176, 168, 'b') if name == 'Spades' else None

# landmarks on the towers and in the forecourts (no collision above the ceiling)
qd = {'name': 'Diamonds', 'sx': 1, 'sy': 1}
LANDMARKS['Diamonds'] = sma('SM_LandmarkDiamond', W(qd, 118, 45, 118.0), R(yaw=11.25), scale=(1.6, 1.6, 1.6), folder='Strip/Diamonds/Landmark', label='Diamonds_GiantDiamond',
                            collide=False, tags=['Landmark', 'Landmark_Diamonds'])
sma('SM_HouseSign', W(qd, 38 - 0.35, 55, 66.0), R(yaw=180), scale=(1, 0.95, 0.95), folder='Strip/Plaza', label='HouseSign', collide=False, shadow=False, tags=['HouseSign'])
qd = {'name': 'Clubs', 'sx': -1, 'sy': 1}
LANDMARKS['Clubs'] = sma('SM_LandmarkDie', W(qd, 45, 104, 118.0), R(yaw=20), scale=(2, 2, 2), folder='Strip/Clubs/Landmark', label='Clubs_Die1', collide=False,
                         mats={'Body': 'MI_Strip_DieWhite'}, tags=['Landmark', 'Landmark_Clubs'])
sma('SM_LandmarkDie', W(qd, 44, 128, 118.0 + 7.08), R(yaw=-15, roll=45), scale=(2, 2, 2), folder='Strip/Clubs/Landmark', label='Clubs_Die2', collide=False,
    mats={'Body': 'MI_Strip_DieWhite'}, tags=['Landmark', 'Landmark_Clubs'])
qd = {'name': 'Spades', 'sx': -1, 'sy': -1}
LANDMARKS['Spades'] = sma('SM_MotelSignPole', W(qd, 104, 18), R(), folder='Strip/Spades/Landmark', label='Spades_MotelSignPole', tags=['Landmark', 'Landmark_Spades'])
sma('SM_MotelSignBoard', W(qd, 104, 18), R(), folder='Strip/Spades/Landmark', label='Spades_MotelSignBoard', collide=False, tags=['Landmark', 'Landmark_Spades'])
lobst(qd, 104 - 1.2, 104 + 1.2, 18 - 1.2, 18 + 1.2, 'motel sign pole')

flush_instances()

# ---------------------------------------------------------------------------------------------------------------
# Boundary, start, spawns, lighting, NavMesh
# ---------------------------------------------------------------------------------------------------------------
b = eas.spawn_actor_from_class(unreal.GSMapBoundary, unreal.Vector(0, 0, 0))
b.set_actor_label('MapBoundary'); b.set_folder_path('Strip/Gameplay')
b.set_editor_property('play_area_size', unreal.Vector2D(40000, 40000)); b.set_editor_property('ceiling_height', 10000)
ps = eas.spawn_actor_from_class(unreal.PlayerStart, V(-25, 0, 1.0), R(yaw=0))
ps.set_actor_label('PlayerStart'); ps.set_folder_path('Strip/Gameplay')
for (name, sx, sy) in QUARTERS:
    for (a, bb) in ((193, 40), (40, 193), (193, 130), (130, 193)):
        t = eas.spawn_actor_from_class(unreal.TargetPoint, V(sx * a, sy * bb, 0.5))
        t.set_actor_label('EnemySpawn_%s' % name); t.set_folder_path('Strip/Gameplay'); t.set_editor_property('tags', [unreal.Name('EnemySpawn')])
# the bounds reach above the tallest tower (162 m): Recast builds a floor inside a tall closed mesh that the bounds clip
nav = eas.spawn_actor_from_class(unreal.NavMeshBoundsVolume, V(0, 0, 82.5))
nav.set_actor_scale3d(unreal.Vector(201, 201, 87.5)); nav.set_actor_label('NavMeshBounds'); nav.set_folder_path('Strip/Gameplay')

moon_dir = unreal.Vector(-0.40, 0.30, 0.866)   # towards the moon (south-east, 60 degrees up)
light = eas.spawn_actor_from_class(unreal.DirectionalLight, V(0, 0, 60), unreal.MathLibrary.make_rot_from_x(unreal.Vector(-moon_dir.x, -moon_dir.y, -moon_dir.z)))
light.set_actor_label('Moon'); light.set_folder_path('Strip/Lighting')
lc = light.get_component_by_class(unreal.DirectionalLightComponent)
lc.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
lc.set_editor_property('intensity', 3.5)
lc.set_editor_property('forward_shading_priority', 1)
lc.set_editor_property('light_color', unreal.Color(r=168, g=190, b=255, a=255))
lc.set_editor_property('atmosphere_sun_light', False)
# a soft fill from the other side, no shadows: the moon stays the one shadow-casting light
fill = eas.spawn_actor_from_class(unreal.DirectionalLight, V(0, 0, 70), unreal.MathLibrary.make_rot_from_x(unreal.Vector(-0.55, -0.6, -0.58)))
fill.set_actor_label('MoonFill'); fill.set_folder_path('Strip/Lighting')
fc_ = fill.get_component_by_class(unreal.DirectionalLightComponent)
fc_.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE); fc_.set_editor_property('cast_shadows', False)
fc_.set_editor_property('intensity', 1.6); fc_.set_editor_property('light_color', unreal.Color(r=150, g=135, b=255, a=255))
fc_.set_editor_property('atmosphere_sun_light', False); fc_.set_editor_property('specular_scale', 0.3); fc_.set_editor_property('forward_shading_priority', 0)
sky = eas.spawn_actor_from_class(unreal.SkyLight, V(0, 0, 20))
sky.set_actor_label('SkyLight'); sky.set_folder_path('Strip/Lighting')
sc = sky.get_component_by_class(unreal.SkyLightComponent)
sc.set_editor_property('mobility', unreal.ComponentMobility.MOVABLE)
sc.set_editor_property('real_time_capture', True)
sc.set_editor_property('intensity', 3.0)
sc.set_editor_property('light_color', unreal.Color(r=150, g=160, b=255, a=255))
dome = sma('SM_StripSkyDome', V(0, 0, 0), scale=(3000, 3000, 3000), folder='Strip/Lighting', label='SkyDome', collide=False, shadow=False, mats={'Sky': 'M_StripNightSky'})
moonpos = unreal.Vector(moon_dir.x * 250000, moon_dir.y * 250000, moon_dir.z * 250000)
sma('SM_StripMoon', moonpos, scale=(6000, 6000, 6000), folder='Strip/Lighting', label='MoonDisc', collide=False, shadow=False, mats={'Moon': 'MI_Strip_Moon'})
fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, V(0, 0, 0))
fog.set_actor_label('HeightFog'); fog.set_folder_path('Strip/Lighting')
fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
fc.set_editor_property('fog_density', 0.012); fc.set_editor_property('fog_height_falloff', 0.08)
fc.set_editor_property('fog_inscattering_luminance', unreal.LinearColor(0.03, 0.022, 0.06, 1))
fc.set_editor_property('fog_cutoff_distance', 200000.0); fc.set_editor_property('start_distance', 4000.0)
pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, V(0, 0, 0))
pp.set_actor_label('NightPostProcess'); pp.set_folder_path('Strip/Lighting')
pp.set_editor_property('unbound', True)
s = pp.get_editor_property('settings')
s.set_editor_property('override_auto_exposure_method', True); s.set_editor_property('auto_exposure_method', unreal.AutoExposureMethod.AEM_MANUAL)
s.set_editor_property('override_auto_exposure_apply_physical_camera_exposure', True); s.set_editor_property('auto_exposure_apply_physical_camera_exposure', False)
s.set_editor_property('override_auto_exposure_bias', True); s.set_editor_property('auto_exposure_bias', -1.6)
s.set_editor_property('override_bloom_intensity', True); s.set_editor_property('bloom_intensity', 1.4)
s.set_editor_property('override_bloom_threshold', True); s.set_editor_property('bloom_threshold', 1.0)
pp.set_editor_property('settings', s)
ws = world.get_world_settings()
ws.set_editor_property('kill_z', -5000.0)

# ---------------------------------------------------------------------------------------------------------------
# Checks: gaps between solid things (0.7-1.2 m is forbidden), then event spots
# ---------------------------------------------------------------------------------------------------------------
def gap(p, q):
    dx = max(q[0] - p[1], p[0] - q[1], 0.0); dy = max(q[2] - p[3], p[2] - q[3], 0.0)
    return math.hypot(dx, dy) if (dx > 0 and dy > 0) else max(dx, dy)
bad = []
for i in range(len(OBST)):
    for j in range(i + 1, len(OBST)):
        g = gap(OBST[i], OBST[j])
        if 0.7 < g < 1.2: bad.append('%s/%s %.2f m at (%.0f, %.0f)' % (OBST[i][4], OBST[j][4], g, OBST[i][0], OBST[i][2]))
for o in OBST:
    for e in (H - o[1], o[0] + H, H - o[3], o[2] + H):
        if 0.7 < e < 1.2: bad.append('%s near the boundary %.2f m' % (o[4], e))
log('obstacles %d, gaps 0.7-1.2 m: %d %s' % (len(OBST), len(bad), '; '.join(bad[:20])))

def clear_of(x, y, r):
    for o in OBST:
        dx = max(o[0] - x, x - o[1], 0.0); dy = max(o[2] - y, y - o[3], 0.0)
        if math.hypot(dx, dy) < r: return False
    for o in SPOTBLOCK:
        if o[0] - r < x < o[1] + r and o[2] - r < y < o[3] + r: return False
    return abs(x) < H - 4 and abs(y) < H - 4
spots = []
def pick(cands, n, mind=25.0):
    chosen = []
    while len(chosen) < n and cands:
        best = None; bestd = -1
        for c in cands:
            d = min([math.hypot(c[0] - s[0], c[1] - s[1]) for s in spots + chosen] or [1e9])
            if d > bestd: best, bestd = c, d
        if bestd < mind: break
        chosen.append(best); cands.remove(best)
    return chosen
# plaza first: 4 spots on the ring between the wheel and the plaza edge
plaza = [(26 * math.cos(math.radians(a)), 26 * math.sin(math.radians(a))) for a in (45, 135, 225, 315)]
plaza = [p for p in plaza if clear_of(p[0], p[1], 3.2)]
spots += plaza
qspots = {}
for (name, sx, sy) in QUARTERS:
    cands = []
    for a in range(4, 196, 3):
        for bb in range(4, 196, 3):
            x, y = sx * a, sy * bb
            if math.hypot(x, y) < 40: continue
            if clear_of(x, y, 3.3): cands.append((x, y))
    ch = pick(cands, 12)
    qspots[name] = ch; spots += ch
    log('%s: %d candidates, %d spots' % (name, len(cands), len(ch)))
ENUM = {'Plaza': unreal.GSQuarter.PLAZA, 'Diamonds': unreal.GSQuarter.DIAMONDS, 'Hearts': unreal.GSQuarter.HEARTS, 'Clubs': unreal.GSQuarter.CLUBS, 'Spades': unreal.GSQuarter.SPADES}
def place_spot(qname, p, i):
    a = eas.spawn_actor_from_class(unreal.GSEventSpot, V(p[0], p[1], 0.0))
    a.set_editor_property('quarter', ENUM[qname]); a.set_actor_label('EventSpot_%s_%02d' % (qname, i)); a.set_folder_path('Strip/EventSpots')
for i, p in enumerate(plaza): place_spot('Plaza', p, i)
for name, ps_ in qspots.items():
    for i, p in enumerate(ps_): place_spot(name, p, i)
mind = min(math.hypot(a[0] - c[0], a[1] - c[1]) for i, a in enumerate(spots) for c in spots[i + 1:])
log('event spots %d, closest pair %.1f m' % (len(spots), mind))
log('low roofs %d' % len(ROOFS))

ok = unreal.EditorLoadingAndSavingUtils.save_map(world, MAP)
log('saved %s: %s' % (MAP, ok))
