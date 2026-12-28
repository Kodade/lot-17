"""Author the canopy and dress both maps. Lock both maps before running."""
import math
import random
import unreal as u

folder = "/Game/Lot17/Surfaces/"
lib = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
rng = random.Random(1706)
V = u.Vector


def surface(name):
    asset = lib.load_asset(folder + "M_" + name)
    assert asset, name
    return asset


class Mesh:
    def __init__(self):
        self.v, self.t, self.c, self.uv = [], [], [], []

    def quad(self, pts, tint, uv=((0,0),(0,1),(1,1),(1,0))):
        i = len(self.v)
        self.v.extend(pts)
        self.t.extend((u.IntVector(i, i+1, i+2), u.IntVector(i, i+2, i+3)))
        self.c.extend([u.LinearColor(*tint, 1)]*4)
        self.uv.extend(u.Vector2D(*p) for p in uv)

    def save(self, name, mat):
        path = folder + name
        if lib.does_asset_exist(path):
            return lib.load_asset(path)
        mesh = u.DynamicMesh()
        data = u.GeometryScriptSimpleMeshBuffers()
        data.vertices, data.triangles, data.vertex_colors, data.uv0 = self.v, self.t, self.c, self.uv
        mesh.append_buffers_to_mesh(data)
        mesh.set_per_face_normals()
        opts = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.enable_collision = False
        obj, _ = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh, path, opts)
        obj.set_material(0, mat)
        assert lib.save_loaded_asset(obj)
        return obj


def radial(a, length, height=0):
    return V(length*math.cos(a), length*math.sin(a), height)


def oak():
    trunk, crown = Mesh(), Mesh()
    def limb(a, b, base, tip, n=7):
        axis = (b-a).normal()
        vec = axis.cross(V(0,1,0)).normal()
        side = axis.cross(vec)
        def ring(i):
            angle = i*math.tau/n
            return vec*math.sin(angle)+side*math.cos(angle)
        for i in range(n):
            v, w = ring(i), ring(i+1)
            f = rng.uniform(.065,.145)
            trunk.quad([a+v*base, b+v*tip, b+w*tip, a+w*base], (f,f*.73,f*.52))

    limb(V(0,0,-23), V(24,8,220), 65,44,14)
    for i in range(11):
        a = i*2.4
        limb(V(5,0,56), radial(a, rng.uniform(82,139), -12), 23,6)
        elbow = radial(a, rng.uniform(115,190), rng.uniform(300,390))
        limb(V(15,7,186), elbow, 30,18)
        for j in range(3):
            b = a+(j-1)*.73
            end = elbow+radial(b, rng.uniform(82,161), rng.uniform(22,118))
            limb(elbow,end,16,9)
            for k in (-1,0,1):
                tip = end+radial(b+k*.67,rng.uniform(55,154),rng.uniform(53,139))
                limb(end,tip,9,2,5)
                for s in range(4):
                    az = rng.random()*math.tau
                    twig = tip+radial(az,rng.uniform(29,104),rng.uniform(-50,59))
                    limb(tip,twig,3,.55,4)
                    for h in range(7):
                        angle = az+h*2.4
                        base = twig+radial(angle,rng.uniform(0,54),rng.uniform(-24,28))
                        length = rng.uniform(75,145)
                        width = radial(angle+math.pi/2,length*.34,rng.uniform(-26,26))
                        point = base+radial(angle,length*.81,length*rng.uniform(-.76,.7))
                        f = rng.uniform(.54,.99)
                        # Left spray on Poly Haven's Tree Small 02 leaf atlas.
                        crown.quad([base-width,base+width,point+width,point-width],
                                   (f*.86,f,f*.79), ((.49,1),(.002,1),(.002,0),(.49,0)))
    return trunk.save("SM_Limbs",lib.load_asset("/Game/Lot17/Materials/M_Grove")), crown.save("SM_Canopy",surface("LeafSpray"))



def windbreak():
    # Distant tree groups share one masked mesh. Cluster the sprays at several
    # heights to close up the horizon without duplicating the near oak branches.
    brush = Mesh()
    for i in range(14):
        hub = radial(2.4*i, rng.uniform(95,306), rng.uniform(75,351))
        for j in range(11):
            angle = j*2.4+i
            base = hub+radial(angle, rng.uniform(3,91), rng.uniform(-131,59))
            right = radial(angle+math.pi/2, rng.uniform(82,139))
            tip = base+radial(angle,rng.uniform(46,174),rng.uniform(124,262))
            f = rng.uniform(.16,.42) + .0005*base.z
            brush.quad([base-right,base+right,tip+right,tip-right],
                       (f*.78,f,f*.64), ((.49,1),(.002,1),(.002,0),(.49,0)))
    return brush.save("SM_Windbreak", surface("LeafSpray"))


def palmetto():
    bed = Mesh()
    for plant in range(9):
        base = radial(2.4*plant,rng.uniform(0,74),-3)
        for i in range(12):
            a = plant*1.67+i*2.4
            reach = rng.uniform(35,82)
            rise = rng.uniform(23,86)
            joint = base+radial(a,reach*.52,rise*.68)
            width = radial(a+math.pi/2,1.1)
            bed.quad([base-width,base+width,joint+width,joint-width],(.104,.146,.036))
            for k in range(-5,6):
                angle = a+k*.159
                mid = joint+radial(angle,reach*.44,rise*.25)
                tip = mid+radial(angle,reach*rng.uniform(.33,.59),rng.uniform(-12,18))
                edge = radial(angle+math.pi/2,reach*.038)
                f = rng.uniform(.07,.22)
                bed.quad([joint,mid+edge,tip,mid-edge],(f*.52,f,f*.19))
    return bed.save("SM_Fans",lib.load_asset("/Game/Lot17/Materials/M_Grove"))


wood, leaves = oak()
hedge, fans = windbreak(), palmetto()
common = {"MI_Ground":"Pasture","MI_Lake":"CypressWater","MI_Pine":"Cedar","MI_Rafter":"Cedar",
          "MI_Stucco":"Render","MI_Slab":"Walk"}
for level in ("LakeviewRanch","CypressPoint"):
    assert levels.load_level("/Game/Lot17/Maps/"+level)
    slots = {k:surface(v) for k,v in common.items()}
    slots["MI_Roof"] = surface("Lane" if level=="CypressPoint" else "Shingles")
    for a in actors.get_all_level_actors():
        if isinstance(a,u.StaticMeshActor):
            part = a.static_mesh_component
            mesh = part.static_mesh.get_name()
            original = part.get_material(0).get_name()
            if original in slots:
                part.set_material(0, slots[original])
            if mesh == "SM_LiveOak":
                part.set_static_mesh(wood)
                canopy = actors.spawn_actor_from_class(u.StaticMeshActor, a.get_actor_location(), a.get_actor_rotation())
                canopy.set_actor_label("Oak canopy")
                canopy.set_folder_path("Grove/Canopy")
                canopy.set_actor_scale3d(a.get_actor_scale3d())
                canopy.static_mesh_component.set_static_mesh(leaves)
                canopy.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            if mesh == "SM_Shoreline":
                part.set_static_mesh(hedge)
            if mesh == "SM_Palmettos":
                part.set_static_mesh(fans)
            if mesh in ("SM_Ripples", "SM_Shoreline", "SM_WildGrass"):
                part.set_cast_shadow(False)
            if mesh == "SM_Ripples":
                a.set_actor_hidden_in_game(True)
        if isinstance(a,u.DirectionalLight):
            sun = a.get_component_by_class(u.DirectionalLightComponent)
            sun.set_light_color(u.LinearColor(1,.888,.76,1))
            sun.set_intensity(5.6)
            sun.set_editor_properties(dict(light_source_angle=1.35,contact_shadow_length=.035))
        if isinstance(a,u.SkyLight):
            sky = a.get_component_by_class(u.SkyLightComponent)
            sky.set_editor_property("real_time_capture", False)
            sky.set_intensity(1.04)
        if isinstance(a,u.ExponentialHeightFog):
            fog = a.get_component_by_class(u.ExponentialHeightFogComponent)
            fog.set_editor_property("fog_density",.022)
        if isinstance(a,u.PostProcessVolume):
            post = a.get_editor_property("settings")
            for key,val in dict(auto_exposure_bias=-.54, motion_blur_amount=.08, bloom_intensity=.24,
                                vignette_intensity=.28, auto_exposure_speed_up=4.,auto_exposure_speed_down=2.4,
                                color_saturation=u.Vector4(.97,.97,.98,.93)).items():
                post.set_editor_property("override_"+key, True)
                post.set_editor_property(key, val)
            a.set_editor_property("settings",post)
    assert levels.save_current_level()
    u.log("M6 " + level)
