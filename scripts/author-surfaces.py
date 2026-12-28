"""Build the surface library in Unreal Editor. See docs/M6.md for inputs and map locks."""
from pathlib import Path
import unreal as u

root = "/Game/Lot17/Surfaces"
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
edit = u.MaterialEditingLibrary
saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "M6" / "Scans"


def import_scans():
    jobs = []
    for path in sorted(saved.glob("T_*")):
        if lib.does_asset_exist(root + "/" + path.stem):
            continue
        job = u.AssetImportTask()
        job.set_editor_properties(dict(automated=True, save=True, filename=str(path), destination_path=root))
        jobs.append(job)
    if jobs:
        tools.import_asset_tasks(jobs)
    for path in saved.glob("T_*_N.jpg"):
        tex = lib.load_asset(root + "/" + path.stem)
        tex.set_editor_properties(dict(srgb=False, compression_settings=u.TextureCompressionSettings.TC_NORMALMAP))
        lib.save_loaded_asset(tex)


def new_pin(cls, **kwargs):
    data = cls()
    data.set_editor_properties(kwargs)
    return data


def material(name, signals, scans, code, masked=False):
    path = root + "/" + name
    existing = lib.does_asset_exist(path)
    m = lib.load_asset(path) if existing else tools.create_asset(name, root, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("two_sided", masked or "Tint" in signals)
    # Runtime constructors can already reference these nodes during a commandlet.
    # Keep live connections and only refresh our own shader code on a second pass.
    if existing:
        custom = edit.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
        assert custom.get_editor_property("description") == name, path
    else:
        custom = edit.create_material_expression(m, u.MaterialExpressionCustom, -420, 0)
    types = u.CustomMaterialOutputType
    outputs = {"Relief": (types.CMOT_FLOAT3, "NORMAL"), "Matte": (types.CMOT_FLOAT1, "ROUGHNESS")}
    if name == "M_Workshop":
        outputs["Glow"] = (types.CMOT_FLOAT3, "EMISSIVE_COLOR")
    if masked:
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
        outputs["Cutout"] = (types.CMOT_FLOAT1, "OPACITY_MASK")
    if not existing:
        wire_inputs(m, custom, signals, scans)
    custom.set_editor_properties(dict(description=name, code=code, output_type=types.CMOT_FLOAT3,
        additional_outputs=[new_pin(u.CustomOutput, output_name=k, output_type=v[0]) for k,v in outputs.items()]))
    assert edit.connect_material_property(custom, "", u.MaterialProperty.MP_BASE_COLOR)
    for key, (_, prop) in outputs.items():
        assert edit.connect_material_property(custom, key, getattr(u.MaterialProperty, "MP_"+prop)), key
    assert lib.save_loaded_asset(m, False)
    u.log("M6 " + name)


def wire_inputs(m, custom, signals, scans):
    args = {}
    def node(cls):
        return edit.create_material_expression(m, cls, -860, 170*len(args))
    for key in signals:
        if key.startswith("UV"):
            expr = node(u.MaterialExpressionTextureCoordinate)
            expr.set_editor_property("coordinate_index", int(key[2:]))
        elif key in ("Tint", "Polish"):
            expr = node(u.MaterialExpressionVertexColor)
        elif key == "Paint":
            expr = node(u.MaterialExpressionVectorParameter)
            expr.set_editor_properties(dict(parameter_name="Color", default_value=u.LinearColor(.65, .56, .42, 1)))
        else:
            expr = node(dict(Pos=u.MaterialExpressionWorldPosition, Clock=u.MaterialExpressionTime,
                             Axis=u.MaterialExpressionVertexNormalWS)[key])
        args[key] = (expr, "A" if key=="Polish" else "")
    for key, asset in scans.items():
        expr = node(u.MaterialExpressionTextureObject)
        tex = lib.load_asset(root + "/T_" + asset)
        assert tex, asset
        expr.set_editor_property("texture", tex)
        if asset.endswith("_N"):
            expr.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        args[key] = (expr, "")
    custom.set_editor_property("inputs",[new_pin(u.CustomInput, input_name=k) for k in args])
    for key, (expr, port) in args.items():
        assert edit.connect_material_expressions(expr, port, custom, key), key


import_scans()
grass = dict(Sod="grass_ground", Blade="grass_ground_N")
material("M_Pasture", ["Pos"], grass, """
float2 p = Pos.xy / 250;
float3 turf = Texture2DSample(Sod,SodSampler,p).rgb;
float broad = Texture2DSample(Sod,SodSampler,p*.235).g;
float2 n = Texture2DSample(Blade,BladeSampler,p).rg*2-1;
Relief = normalize(float3(n*.53,1));
Matte = .89;
return turf*float3(.53,1.05,.64)*(.66+2.9*broad);
""")

concrete = dict(Stone="brushed_concrete", Pits="brushed_concrete_N")
earth = dict(Fill="grass_path_3", Gravel="grass_path_3_N")
material("M_Earth", ["UV0", "Tint"], earth, """
float3 dirt = Texture2DSample(Fill,FillSampler,UV0).rgb;
float micro = Texture2DSample(Fill,FillSampler,UV0*.29).g;
float2 n = Texture2DSample(Gravel,GravelSampler,UV0).rg*2-1;
Relief = normalize(float3(n*.68,1));
Matte = .86;
// Fade the rectangular practice grid into the verge over a broken 60 cm band.
float2 edge = min(UV0,float2(8.1,5.4)-UV0);
float coverage = smoothstep(.015,.27,min(edge.x,edge.y)+dirt.g*.29+micro*.54-.137);
float3 grass = float3(.092,.126,.037)*(.44+3.1*dirt.g);
return lerp(grass,Tint*float3(.46,.62,.79)*dirt*(2.9+micro*7),coverage);
""")
material("M_Lane", ["Pos"], earth, """
float2 p = Pos.xy/168;
float value = Texture2DSample(Fill,FillSampler,p).g;
Relief = normalize(float3((Texture2DSample(Gravel,GravelSampler,p).rg-.5)*.82,1));
Matte = .79;
return value * float3(.41,.44,.48);
""")
material("M_CypressWater", ["Pos","Clock"], earth, """
float2 p = Pos.xy/float2(640,340);
float2 n = Texture2DSample(Gravel,GravelSampler,p+Clock*float2(.012,.029)).rg*2-1;
float2 b = Texture2DSample(Gravel,GravelSampler,p.yx*1.7-Clock*float2(.049,.023)).rg*2-1;
Relief = normalize(float3(n*.21+b*.12,1));
Matte = .135;
float shallows = saturate((2780-Pos.x)*.00165);
return lerp(float3(.008,.046,.067),float3(.026,.116,.098),shallows);
""")
material("M_Shingles", ["Pos"], dict(Tile="grey_roof_01", Ridges="grey_roof_01_N"), """
float2 p = float2(Pos.y,abs(Pos.x+455))/620;
Relief = normalize(float3((Texture2DSample(Ridges,RidgesSampler,p).rg-.5)*1.4,1));
Matte = .79;
return Texture2DSample(Tile,TileSampler,p).rgb*float3(1.3,1.13,.92);
""")

# Project on the dominant world plane so stretched cubes keep the same texel scale.
project = """
float3 axis = abs(Axis);
float2 p = (axis.z > .65) ? Pos.xy : (axis.x > axis.y ? Pos.yz : Pos.xz);
"""
material("M_Render", ["Pos","Axis","Paint"], concrete, project+"""
float2 st = p/96;
float grain = Texture2DSample(Stone,StoneSampler,st).g;
Relief = normalize(float3((Texture2DSample(Pits,PitsSampler,st).rg-.5)*1.24,1));
Matte = .82;
return Paint.rgb*(.75+grain*1.48)*lerp(.66,1,saturate((Pos.z-10)*.017));
""")
material("M_Cedar", ["Pos","Axis"], dict(Oak="oak_wood_planks", Grain="oak_wood_planks_N"), project+"""
float2 st = p/127;
Relief = normalize(float3((Texture2DSample(Grain,GrainSampler,st).rg-.5)*2,1));
Matte = .76;
return Texture2DSample(Oak,OakSampler,st).rgb*float3(.84,.88,.85);
""")
material("M_Walk", ["Pos"], concrete, """
float2 p = Pos.xy/234;
Relief = normalize(float3((Texture2DSample(Pits,PitsSampler,p).rg-.5)*1.25,1));
Matte = .77;
return .14+Texture2DSample(Stone,StoneSampler,p).rgb*1.38;
""")

# UV0 and UV1 are signed face coordinates and half extents in centimeters.
# UV2 selects the surface from Ranch::Surface and offsets each piece of timber.
material("M_Workshop", ["UV0","UV1","UV2","Tint","Polish"],
                dict(**concrete, **grass, Oak="oak_wood_planks", Grain="oak_wood_planks_N", Veneer="plywood"), """
float3 col = Tint.rgb;
float2 uv = UV0 + float2(UV2.y, UV2.y*.37);
float2 gap = UV1-abs(UV0);
float2 bevel = saturate(1-gap/.28) * sign(UV0) * step(.5, UV1);
float kind = UV2.x;
float2 grainUV = uv/120;
float2 slabUV = uv/245;
float2 n = 0;
Matte = Polish;
Glow = 0;
if (kind > 4.5) {
    Glow = Tint.rgb*1.48;
} else if (kind > 3.5) {
    col = Texture2DSample(Sod,SodSampler,slabUV).rgb * float3(.45,1.26,.61) * (Tint.g*2.32);
    n = (Texture2DSample(Blade,BladeSampler,slabUV).rg-.5)*.73;
    bevel = 0;
} else if (kind > 2.5) {
    float3 fleck = Texture2DSample(Stone,StoneSampler,slabUV).rgb;
    col *= .31+fleck*3.35;
    n = (Texture2DSample(Pits,PitsSampler,slabUV).rg-.5)*1.38;
    Matte = .72+fleck.g*.45;
} else if (kind > 1.5) {
    float3 oak = Texture2DSample(Oak,OakSampler,grainUV).rgb;
    col = lerp(Tint.rgb,oak,.82)*.83;
    n = (Texture2DSample(Grain,GrainSampler,grainUV).rg-.5)*2.2;
    Matte = .48 + oak.g*.61;
} else if (kind > .5) {
    float value = Texture2DSample(Veneer,VeneerSampler,uv/66).g;
    col *= .53+value*3.62;
    n = (Texture2DSample(Grain,GrainSampler,grainUV).rg-.5)*1.42;
    Matte = saturate(Polish+.12-value);
} else {
    float value = Texture2DSample(Stone,StoneSampler,uv/93).g;
    col *= .89+value*.63;
    n = (Texture2DSample(Pits,PitsSampler,uv/93).rg-.5)*.28;
    Matte = saturate(Polish+.09-value*.71);
}
Relief = normalize(float3(bevel*.75+n,1));
return col;
""")
material("M_Equipment", ["UV0","UV1","Tint","Polish"], concrete, """
float2 p = UV0/80;
float2 gap = UV1-abs(UV0);
float2 bevel = saturate(1-gap/.42) * sign(UV0) * step(.5, UV1);
float grain = Texture2DSample(Stone,StoneSampler,p).g;
float wear = smoothstep(.12,.29,grain)*saturate(1-min(gap.x,gap.y)/1.3)*step(1,min(UV1.x,UV1.y));
Relief = normalize(float3(bevel*.92+(Texture2DSample(Pits,PitsSampler,p).rg-.5)*.35,1));
Matte = clamp(Polish+.19-grain,.18,.91);
return lerp(Tint.rgb*(.76+grain*1.32),float3(.24,.21,.17),wear*.83);
""")
material("M_LeafSpray", ["UV0","Tint"], dict(Leaf="twigs_diff",MaskTex="twigs_alpha"), """
Cutout = Texture2DSample(MaskTex,MaskTexSampler,UV0).r - .02;
Matte = .74;
Relief = float3(0,0,1);
return Texture2DSample(Leaf,LeafSampler,UV0).rgb * Tint.rgb * float3(1.8,1.39,.58);
""", True)
