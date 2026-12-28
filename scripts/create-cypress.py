"""Author the second map once in Unreal. Never overwrite a designer's level."""
import random
import unreal as ue

levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
path = "/Game/Lot17/Maps/CypressPoint"
assert not ue.EditorAssetLibrary.does_asset_exist(path)
assert levels.new_level(path)
rng = random.Random(1705)


def spawn(cls, label, pos, folder="Environment", yaw=0, pitch=0):
    a = actors.spawn_actor_from_class(cls, ue.Vector(*pos), ue.Rotator(0, pitch, yaw))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    return a


def place(label, pos, size, material=None, mesh=None, yaw=0):
    a = spawn(ue.StaticMeshActor, label, pos, "Grove" if mesh else "Site", yaw)
    sm = a.static_mesh_component
    asset = "/Game/Lot17/Scenery/SM_" + mesh if mesh else "/Engine/BasicShapes/Cube"
    sm.set_static_mesh(ue.load_asset(asset))
    a.set_actor_scale3d(ue.Vector(*(s/100 for s in size)))
    if material:
        sm.set_material(0, ue.load_asset("/Game/Lot17/Materials/MI_" + material))
    if mesh:
        sm.set_collision_enabled(ue.CollisionEnabled.NO_COLLISION)
        if mesh == "Shoreline":
            sm.set_cast_shadow(False)
    return a


sun = spawn(ue.DirectionalLight, "Late sun", (0, 0, 700), yaw=48, pitch=-35)
light = sun.get_component_by_class(ue.DirectionalLightComponent)
light.set_mobility(ue.ComponentMobility.MOVABLE)
light.set_intensity(6.8)
light.set_light_color(ue.LinearColor(1, .84, .67, 1))
light.set_editor_property("atmosphere_sun_light", True)
light.set_editor_property("light_source_angle", 1.6)
spawn(ue.SkyAtmosphere, "Sky", (0, 0, 0))
spawn(ue.VolumetricCloud, "Summer clouds", (0, 0, 0))
sky = spawn(ue.SkyLight, "Skylight", (0, 0, 450)).get_component_by_class(ue.SkyLightComponent)
sky.set_mobility(ue.ComponentMobility.MOVABLE)
sky.set_intensity(1.4)
sky.set_editor_property("real_time_capture", True)
fog = spawn(ue.ExponentialHeightFog, "Lake haze", (0, 0, -150))
fog.get_component_by_class(ue.ExponentialHeightFogComponent).set_editor_property("fog_density", .013)
volume = spawn(ue.PostProcessVolume, "Afternoon", (0, 0, 100))
volume.set_editor_property("unbound", True)
settings = volume.get_editor_property("settings")
for key, val in (("auto_exposure_bias", -.2), ("motion_blur_amount", .08)):
    settings.set_editor_property("override_" + key, True)
    settings.set_editor_property(key, val)
volume.set_editor_property("settings", settings)
spawn(ue.PlayerStart, "Cypress Point", (-108, 368, 102), "Start", yaw=28)
camera = spawn(ue.CameraActor, "Corner", (-135, -125, 378), "Cameras", yaw=45, pitch=-10)
camera.set_editor_property("tags", ["Corner"])
place("Lot", (-5950, 0, -38), (16000, 26000, 76), "Ground")
place("Lake", (13500, 0, -90), (23000, 55000, 112), "Lake")
place("Ripples", (0, 0, 0), (100,)*3, mesh="Ripples")
place("Shore", (21000, 0, -40), (3200, 48000, 93), "Ground")
for pos, size in [((-100, 500, 0), (490, 2210, 3)), ((1070, -245, 0), (1850, 510, 3))]:
    place("Lane", pos, size, "Roof")
for pos, size in [((2044, 900, 95), (12, 3500, 200)), ((-510, 900, 95), (12, 3500, 200)),
                  ((770, -620, 95), (2600, 12, 200)), ((770, 2240, 95), (2600, 12, 200))]:
    a = place("Boundary", pos, size)
    a.set_actor_hidden_in_game(True)
    a.static_mesh_component.set_visibility(False)
    a.static_mesh_component.set_cast_shadow(False)
    a.static_mesh_component.set_collision_profile_name("InvisibleWall")
# A real screen behind the oak garden interrupts the long sight lines.
for i in range(12):
    x = -280 + 190*i
    place("Cedar fence", (x, 1940, 103), (190, 7, 206), "Pine")
    place("Fence post", (x-95, 1934, 111), (13, 13, 222), "Rafter")
    place("Cap", (x, 1940, 207), (190, 14, 6), "Rafter")
for i in range(47):
    place("Far shore", (20100+rng.randrange(850), -20100+i*875, -15),
          (165, 165, rng.randrange(125, 235)), mesh="Shoreline", yaw=rng.randrange(360))
for i in range(12):
    for x, y in [(-1660, -3400+i*640), (-3650+i*565, 3080), (-3650+i*565, -1840)]:
        place("Hammock", (x, y, -32), (135, 140, rng.randrange(96, 174)),
              mesh="Shoreline", yaw=rng.randrange(360))
for x, y, size in [(580, 2200, 145), (1840, 2480, 118), (-810, 1620, 138), (-910, -710, 117)]:
    place("Oak", (x, y, 0), (size,)*3, mesh="LiveOak", yaw=rng.randrange(360))
for x, y, size in [(1860, 148, 108), (1960, 287, 84), (1910, 1620, 112), (104, 1770, 106),
                   (-590, 230, 135), (1640, -750, 136), (1850, -840, 95), (390, -840, 92)]:
    place("Palm", (x, y, 0), (size,)*3, mesh="CabbagePalm", yaw=rng.randrange(360))
for i in range(21):
    y = -900+i*182
    place("Bank", (2030, y, -4), (22, 75, rng.randrange(52, 98)), mesh="Reeds")
    for x, y in [(rng.randrange(50, 1960), rng.randrange(1710, 1910)),
                 (rng.randrange(400, 1930), rng.randrange(-920, -620))]:
        place("Fan", (x, y, 0), (78,)*3, mesh="Palmettos", yaw=rng.randrange(360))
for i in range(96):
    x, y = rng.randrange(180, 2000), rng.randrange(64, 1880)
    if 300 < x < 1640 and 335 < y < 1640:
        continue
    place("Grass", (x, y, 0), (86, 86, rng.randrange(42, 88)), mesh="WildGrass")
assert levels.save_current_level()
ue.log("Cypress Point saved")
