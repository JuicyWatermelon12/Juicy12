# Prompt 67: the Strip's material instances, night-sky material and per-mesh collision / default slot materials.
# Run in the editor (BanditBallerTools.console_command): py "<abs path>/Tools/Strip/strip_assets.py"
# Needs the meshes imported to /Game/Art/Placeholders/City/ (from Art/Export/City/*.fbx, made in Art/Blender/Strip.blend).
import unreal
AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
SML = unreal.EditorStaticMeshLibrary
CITY = '/Game/Art/Placeholders/City/'
MATS = '/Game/Art/Placeholders/Materials/Strip/'
PARENT = unreal.load_asset('/Game/Art/Placeholders/Materials/M_LowPoly')

def mi(name, color, rough=0.75, metal=0.0, emis=None, strength=0.0):
    path = MATS + name
    m = unreal.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(name, MATS[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(m, PARENT)
    MEL.set_material_instance_vector_parameter_value(m, 'Color', unreal.LinearColor(color[0], color[1], color[2], 1))
    MEL.set_material_instance_scalar_parameter_value(m, 'Roughness', rough)
    MEL.set_material_instance_scalar_parameter_value(m, 'Metallic', metal)
    e = emis if emis is not None else (0, 0, 0)
    MEL.set_material_instance_vector_parameter_value(m, 'EmissiveColor', unreal.LinearColor(e[0], e[1], e[2], 1))
    MEL.set_material_instance_scalar_parameter_value(m, 'EmissiveStrength', strength)
    EAL.save_loaded_asset(m)
    return m

M = {}
def add(name, *a, **k): M[name] = mi(name, *a, **k)
# ground
add('MI_Strip_Asphalt', (0.16, 0.16, 0.176), 0.9)
add('MI_Strip_Pavement', (0.30, 0.288, 0.279), 0.85)
add('MI_Strip_Plaza', (0.36, 0.338, 0.306), 0.8)
add('MI_Strip_CarPark', (0.22, 0.22, 0.24), 0.9)
add('MI_Strip_LaneWhite', (0.75, 0.75, 0.7), 0.7)
# quarters: body, trim, neon (signs), symbol (pavement, dimmer)
Q = {
 'Diamonds': ((0.62, 0.58, 0.50), (0.32, 0.30, 0.27), (0.85, 0.95, 1.0)),
 'Hearts':   ((0.55, 0.36, 0.38), (0.30, 0.18, 0.20), (1.0, 0.22, 0.02)),
 'Clubs':    ((0.22, 0.24, 0.32), (0.10, 0.10, 0.15), (0.50, 0.15, 1.0)),
 'Spades':   ((0.38, 0.29, 0.21), (0.18, 0.14, 0.10), (0.0, 0.78, 1.0)),
}
NEON = {'Diamonds': (4.0, 2.5), 'Hearts': (3.5, 2.0), 'Clubs': (3.0, 1.6), 'Spades': (5.0, 2.5)}   # sign, pavement symbol
for q, (body, trim, neon) in Q.items():
    add('MI_Strip_%s_Body' % q, body, 0.8)
    add('MI_Strip_%s_Trim' % q, trim, 0.7)
    add('MI_Strip_%s_Neon' % q, neon, 0.4, 0.0, neon, NEON[q][0])
    add('MI_Strip_%s_Symbol' % q, neon, 0.6, 0.0, neon, NEON[q][1])
# shared
add('MI_Strip_Glass', (0.03, 0.04, 0.06), 0.15, 0.6)
add('MI_Strip_Window', (0.9, 0.72, 0.45), 0.6, 0.0, (1.0, 0.75, 0.45), 0.6)
add('MI_Strip_Dark', (0.02, 0.02, 0.022), 0.6)
add('MI_Strip_HouseRed', (1.0, 0.03, 0.02), 0.4, 0.0, (1.0, 0.03, 0.02), 8.0)
add('MI_Strip_Stone', (0.45, 0.43, 0.40), 0.85)
add('MI_Strip_Foliage', (0.05, 0.20, 0.06), 0.8)
add('MI_Strip_Bark', (0.25, 0.17, 0.10), 0.9)
add('MI_Strip_Water', (0.10, 0.22, 0.30), 0.1, 0.0, (0.1, 0.25, 0.35), 0.6)
add('MI_Strip_Gold', (0.80, 0.55, 0.15), 0.35, 1.0)
add('MI_Strip_WheelRed', (0.45, 0.02, 0.02), 0.5)
add('MI_Strip_WheelBlack', (0.025, 0.025, 0.025), 0.5)
add('MI_Strip_WheelGreen', (0.02, 0.35, 0.08), 0.5)
add('MI_Strip_WheelNumber', (0.9, 0.9, 0.85), 0.5, 0.0, (0.9, 0.9, 0.85), 1.0)
add('MI_Strip_Wood', (0.22, 0.10, 0.04), 0.6)
add('MI_Strip_LimoPaint', (0.02, 0.02, 0.025), 0.3, 0.7)
add('MI_Strip_TaxiPaint', (0.85, 0.55, 0.02), 0.4, 0.2)
add('MI_Strip_SUVPaint', (0.015, 0.015, 0.015), 0.35, 0.4)
add('MI_Strip_Chrome', (0.8, 0.8, 0.8), 0.2, 1.0)
add('MI_Strip_Tyre', (0.015, 0.015, 0.015), 0.9)
add('MI_Strip_Headlight', (1.0, 1.0, 0.9), 0.3, 0.0, (1.0, 1.0, 0.9), 8.0)
add('MI_Strip_TailLight', (1.0, 0.03, 0.02), 0.3, 0.0, (1.0, 0.03, 0.02), 6.0)
add('MI_Strip_TaxiSign', (1.0, 0.85, 0.4), 0.3, 0.0, (1.0, 0.85, 0.4), 6.0)
add('MI_Strip_DiamondGlass', (0.7, 0.85, 1.0), 0.1, 0.3, (0.5, 0.75, 1.0), 4.0)
add('MI_Strip_DieWhite', (0.85, 0.85, 0.82), 0.5, 0.0, (0.9, 0.9, 0.88), 0.5)
add('MI_Strip_WheelFrame', (0.7, 0.7, 0.72), 0.5)
add('MI_Strip_Rust', (0.30, 0.12, 0.06), 0.9)
add('MI_Strip_Moon', (0.9, 0.9, 0.8), 0.9, 0.0, (0.9, 0.92, 1.0), 6.0)

# night sky (unlit gradient)
SKY = MATS + 'M_StripNightSky'
if not EAL.does_asset_exist(SKY):
    sky = AT.create_asset('M_StripNightSky', MATS[:-1], unreal.Material, unreal.MaterialFactoryNew())
    sky.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT)
    sky.set_editor_property('two_sided', True)
    sky.set_editor_property('is_sky', True)   # the sky light's real-time capture needs a sky
    cam = MEL.create_material_expression(sky, unreal.MaterialExpressionCameraVectorWS, -900, 0)
    mask = MEL.create_material_expression(sky, unreal.MaterialExpressionComponentMask, -750, 0)
    mask.set_editor_property('r', False); mask.set_editor_property('g', False); mask.set_editor_property('b', True); mask.set_editor_property('a', False)
    neg = MEL.create_material_expression(sky, unreal.MaterialExpressionMultiply, -600, 0)
    neg.set_editor_property('const_b', -1.0)
    sat = MEL.create_material_expression(sky, unreal.MaterialExpressionSaturate, -480, 0)
    pw = MEL.create_material_expression(sky, unreal.MaterialExpressionPower, -360, 0)
    pw.set_editor_property('const_exponent', 0.55)
    hor = MEL.create_material_expression(sky, unreal.MaterialExpressionConstant3Vector, -360, -200)
    hor.set_editor_property('constant', unreal.LinearColor(0.055, 0.022, 0.085, 1))
    zen = MEL.create_material_expression(sky, unreal.MaterialExpressionConstant3Vector, -360, 200)
    zen.set_editor_property('constant', unreal.LinearColor(0.004, 0.006, 0.02, 1))
    lerp = MEL.create_material_expression(sky, unreal.MaterialExpressionLinearInterpolate, -200, 0)
    MEL.connect_material_expressions(cam, '', mask, '')
    MEL.connect_material_expressions(mask, '', neg, 'A')
    MEL.connect_material_expressions(neg, '', sat, '')
    MEL.connect_material_expressions(sat, '', pw, 'Base')
    MEL.connect_material_expressions(hor, '', lerp, 'A')
    MEL.connect_material_expressions(zen, '', lerp, 'B')
    MEL.connect_material_expressions(pw, '', lerp, 'Alpha')
    MEL.connect_material_property(lerp, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(sky)
    EAL.save_loaded_asset(sky)
M['M_StripNightSky'] = unreal.load_asset(SKY)

# per-mesh: collision policy and default slot materials
NONE = ['SM_StripDecal','SM_StripCanopy','SM_StripSignBand','SM_StripBladeSign','SM_Suit_Club','SM_Suit_Diamond','SM_Suit_Heart','SM_Suit_Spade',
        'SM_PalmFronds','SM_ObsWheel','SM_LandmarkDiamond','SM_LandmarkDie','SM_MotelSignBoard','SM_HouseSign','SM_StripMoon','SM_StripSkyDome']
BOX = ['SM_StripTile','SM_StripTower_A','SM_StripTower_B','SM_StripTower_C','SM_StripLowrise_1S','SM_StripLowrise_2S','SM_StripMotel','SM_StripChapel',
       'SM_StripChapelSteeple','SM_StripDeck','SM_TicketBooth','SM_Planter','SM_PalmTrunk','SM_MotelSignPole']
HULL = ['SM_StripRamp','SM_Fountain','SM_Limousine','SM_Taxi','SM_SecuritySUV','SM_RouletteWheel','SM_RouletteHub']
COMPLEX = ['SM_ObsWheelLegs']
DEF = {'Body':'MI_Strip_Diamonds_Body','Trim':'MI_Strip_Diamonds_Trim','Neon':'MI_Strip_Diamonds_Neon','Glass':'MI_Strip_Glass','Window':'MI_Strip_Window',
       'Dark':'MI_Strip_Dark','Ground':'MI_Strip_Asphalt','Stone':'MI_Strip_Stone','Foliage':'MI_Strip_Foliage','Bark':'MI_Strip_Bark','Water':'MI_Strip_Water',
       'WheelGold':'MI_Strip_Gold','Gold':'MI_Strip_Gold','WheelRed':'MI_Strip_WheelRed','WheelBlack':'MI_Strip_WheelBlack','WheelGreen':'MI_Strip_WheelGreen',
       'WheelNumber':'MI_Strip_WheelNumber','Wood':'MI_Strip_Wood','Paint':'MI_Strip_LimoPaint','Chrome':'MI_Strip_Chrome','Tyre':'MI_Strip_Tyre',
       'Light':'MI_Strip_Headlight','TailLight':'MI_Strip_TailLight','NeonAlt':'MI_Strip_HouseRed','Moon':'MI_Strip_Moon','Sky':'M_StripNightSky'}
PER = {'SM_Taxi':{'Paint':'MI_Strip_TaxiPaint','Neon':'MI_Strip_TaxiSign'},
       'SM_SecuritySUV':{'Paint':'MI_Strip_SUVPaint','Neon':'MI_Strip_HouseRed','Trim':'MI_Strip_HouseRed'},
       'SM_LandmarkDiamond':{'Glass':'MI_Strip_DiamondGlass'},
       'SM_LandmarkDie':{'Body':'MI_Strip_DieWhite'},
       'SM_ObsWheel':{'Body':'MI_Strip_WheelFrame','Trim':'MI_Strip_Dark','Neon':'MI_Strip_Hearts_Neon','Glass':'MI_Strip_Window'},
       'SM_ObsWheelLegs':{'Body':'MI_Strip_WheelFrame','Trim':'MI_Strip_Dark'},
       'SM_MotelSignPole':{'Body':'MI_Strip_Rust','Trim':'MI_Strip_Dark'},
       'SM_MotelSignBoard':{'Neon':'MI_Strip_Spades_Neon'},
       'SM_HouseSign':{'Neon':'MI_Strip_HouseRed'},
       'SM_RouletteHub':{'WheelGold':'MI_Strip_Gold'},
       'SM_Planter':{'Stone':'MI_Strip_Stone'},
       'SM_Fountain':{'Trim':'MI_Strip_Gold'},
       'SM_TicketBooth':{'Body':'MI_Strip_WheelRed','Trim':'MI_Strip_LaneWhite'},
       'SM_StripRamp':{'Trim':'MI_Strip_Dark','Neon':'MI_Strip_LaneWhite','Body':'MI_Strip_Pavement'},
       'SM_StripChapelSteeple':{'Trim':'MI_Strip_Hearts_Trim'}}
report = []
for n in NONE + BOX + HULL + COMPLEX:
    sm = unreal.load_asset(CITY + n)
    ns = sm.get_editor_property('nanite_settings'); ns.enabled = False; sm.set_editor_property('nanite_settings', ns)
    SML.remove_collisions(sm)
    bs = sm.get_editor_property('body_setup')
    if n in BOX:
        SML.add_simple_collisions(sm, unreal.ScriptCollisionShapeType.BOX)
        bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    elif n in HULL:
        SML.set_convex_decomposition_collisions(sm, 1, 32, 100000)
        bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    elif n in COMPLEX:
        bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    else:
        bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    mats = list(sm.get_editor_property('static_materials'))
    for i, s in enumerate(mats):
        slot = str(s.get_editor_property('material_slot_name'))
        key = PER.get(n, {}).get(slot) or DEF.get(slot)
        if key and key in M:
            sm.set_material(i, M[key])
    ag = bs.get_editor_property('agg_geom')
    report.append('%s box=%d convex=%d' % (n, len(ag.get_editor_property('box_elems')), len(ag.get_editor_property('convex_elems'))))
    EAL.save_loaded_asset(sm)
unreal.log('STRIP: assets done; %d MIs; %s' % (len(M), '; '.join(report)))
