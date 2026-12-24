"""Importó el modelo del zombie común y se lo puso a BP_Zombie. El corredor y el gordo quedaron con el maniquí.

El modelo usa el esqueleto de los maniquíes, así que le sirven sus animaciones. Si BP_Zombie ya no usa el maniquí, no toca nada.
Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo> -AllowCommandletRendering
"""
import os

import unreal

lib = unreal.EditorAssetLibrary
materiales = unreal.MaterialEditingLibrary
mallas = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
ORIGEN = "D:/Code/AssetsAplicados/3d/Personajes/Zombie_01"  # Zombie_01.fbx, Color.png, Relieve.png y Sombra.png
CARPETA = "/Game/Characters/Zombies/Zombie_01"
MANNY = "/Game/Characters/Mannequins"


def poner(objeto, **valores):
    for clave, valor in valores.items():
        objeto.set_editor_property(clave, valor)


def importar(archivo, nombre, opciones=None):
    ruta = CARPETA + "/" + nombre
    if not lib.does_asset_exist(ruta):
        tarea = unreal.AssetImportTask()
        poner(tarea, filename=os.path.join(ORIGEN, archivo), destination_path=CARPETA, destination_name=nombre,
              automated=True, save=False, replace_existing=False)
        if opciones:
            poner(tarea, options=opciones)
        herramientas.import_asset_tasks([tarea])
    asset = lib.load_asset(ruta)
    if asset is None:
        raise RuntimeError("No se importó " + ruta)
    return asset


def crear_material():
    """Vale para cualquier personaje: cada uno es una instancia con sus tres texturas."""
    ruta = "/Game/Materials/M_Personaje"
    if lib.does_asset_exist(ruta):
        return lib.load_asset(ruta)
    m = herramientas.create_asset("M_Personaje", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    poner(m, used_with_skeletal_mesh=True)
    tipos, salidas = unreal.MaterialSamplerType, unreal.MaterialProperty

    def nodo(clase, x, y, **valores):
        n = materiales.create_material_expression(m, clase, x, y)
        poner(n, **valores)
        return n

    def unir(a, salida, b, entrada):
        if not materiales.connect_material_expressions(a, salida, b, entrada):
            raise RuntimeError("M_Personaje: no se pudo conectar " + entrada)

    def imagen(nombre, y, tipo):
        return nodo(unreal.MaterialExpressionTextureSampleParameter2D, -900, y, parameter_name=nombre,
                    texture=lib.load_asset(CARPETA + "/T_Zombie_01_" + nombre), sampler_type=tipo)
    color = imagen("Color", 0, tipos.SAMPLERTYPE_COLOR)
    relieve = imagen("Relieve", 700, tipos.SAMPLERTYPE_NORMAL)
    sombra = imagen("Sombra", 1000, tipos.SAMPLERTYPE_MASKS)
    tinte = nodo(unreal.MaterialExpressionVectorParameter, -900, 250, parameter_name="Tinte", default_value=unreal.LinearColor(1, 1, 1, 1))
    por = nodo(unreal.MaterialExpressionMultiply, -500, 0)
    unir(color, "RGB", por, "A")
    unir(tinte, "", por, "B")
    # La sangre y la carne brillan un poco más que la ropa: son lo más rojo de la imagen.
    seco = nodo(unreal.MaterialExpressionScalarParameter, -900, 450, parameter_name="Rugosidad", default_value=0.85)
    mojado = nodo(unreal.MaterialExpressionScalarParameter, -900, 550, parameter_name="RugosidadSangre", default_value=0.45)
    rugoso = nodo(unreal.MaterialExpressionCustom, -500, 400, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                  description="Rugosidad",
                  code="return lerp(Seco, Mojado, saturate((C.r - max(C.g, C.b)) / max(C.r, 0.01) * 1.6 - 0.35));")
    entradas = []
    for nombre in ("C", "Seco", "Mojado"):
        e = unreal.CustomInput()
        poner(e, input_name=nombre)
        entradas.append(e)
    poner(rugoso, inputs=entradas)
    unir(color, "RGB", rugoso, "C")
    unir(seco, "", rugoso, "Seco")
    unir(mojado, "", rugoso, "Mojado")
    for n, canal, salida in ((por, "", salidas.MP_BASE_COLOR), (rugoso, "", salidas.MP_ROUGHNESS),
                             (relieve, "RGB", salidas.MP_NORMAL), (sombra, "R", salidas.MP_AMBIENT_OCCLUSION)):
        if not materiales.connect_material_property(n, canal, salida):
            raise RuntimeError("M_Personaje: no se pudo conectar la salida")
    materiales.recompile_material(m)
    lib.save_loaded_asset(m)
    return m


def importar_modelo():
    compresion = unreal.TextureCompressionSettings
    for nombre, valores in (("Color", {}), ("Relieve", dict(srgb=False, compression_settings=compresion.TC_NORMALMAP, flip_green_channel=True)),
                            ("Sombra", dict(srgb=False, compression_settings=compresion.TC_MASKS))):
        textura = importar(nombre + ".png", "T_Zombie_01_" + nombre)
        poner(textura, lod_group=unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if nombre == "Relieve" else unreal.TextureGroup.TEXTUREGROUP_CHARACTER, **valores)
        lib.save_loaded_asset(textura)

    ruta = CARPETA + "/MI_Zombie_01"
    if not lib.does_asset_exist(ruta):
        copia = herramientas.create_asset("MI_Zombie_01", CARPETA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        materiales.set_material_instance_parent(copia, crear_material())
        for nombre in ("Color", "Relieve", "Sombra"):
            materiales.set_material_instance_texture_parameter_value(copia, nombre, lib.load_asset(CARPETA + "/T_Zombie_01_" + nombre))
        # Más oscuro que la imagen original: de cerca, la linterna lo dejaba blanco.
        materiales.set_material_instance_vector_parameter_value(copia, "Tinte", unreal.LinearColor(0.35, 0.35, 0.35, 1))
        materiales.update_material_instance(copia)
        lib.save_loaded_asset(copia)

    opciones = unreal.FbxImportUI()
    poner(opciones, import_mesh=True, import_as_skeletal=True, import_animations=False, import_materials=False, import_textures=False,
          create_physics_asset=False, mesh_type_to_import=unreal.FBXImportType.FBXIT_SKELETAL_MESH,
          skeleton=lib.load_asset(MANNY + "/Meshes/SK_Mannequin"), physics_asset=lib.load_asset(MANNY + "/Rigs/PA_Mannequin"))
    poner(opciones.get_editor_property("skeletal_mesh_import_data"), update_skeleton_reference_pose=False, use_t0_as_ref_pose=False,
          normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    malla = importar("Zombie_01.fbx", "SK_Zombie_01", opciones)
    piel = [parte.copy() for parte in malla.get_editor_property("materials")]
    for parte in piel:
        poner(parte, material_interface=lib.load_asset(ruta))
    poner(malla, materials=piel, physics_asset=lib.load_asset(MANNY + "/Rigs/PA_Mannequin"))
    # Versiones más simples para cuando está lejos: cada una con la mitad de triángulos que la anterior.
    if mallas.get_lod_count(malla) == 1 and not mallas.regenerate_lod(malla, 4, False, False):
        raise RuntimeError("No se pudieron crear las versiones de lejos")
    lib.save_loaded_asset(malla)
    return malla


def cuerpo(nombre):
    return unreal.get_default_object(lib.load_blueprint_class("/Game/Blueprints/" + nombre)).get_editor_property("mesh")


maniqui = lib.load_asset(MANNY + "/Meshes/SKM_Manny_Simple")
if cuerpo("BP_Zombie").get_editor_property("skeletal_mesh_asset") != maniqui:
    unreal.log_warning("ZC zombie: BP_Zombie ya tiene modelo, no se toca nada")
else:
    modelo = importar_modelo()
    hijos = {n: list(cuerpo(n).get_editor_property("override_materials")) for n in ("BP_Corredor", "BP_Gordo")}
    poner(cuerpo("BP_Zombie"), skeletal_mesh_asset=modelo, override_materials=[])
    lib.save_asset("/Game/Blueprints/BP_Zombie", False)
    # Los otros dos heredan del común: el maniquí y su ropa quedan puestos en cada uno.
    for n, ropa in hijos.items():
        poner(cuerpo(n), skeletal_mesh_asset=maniqui, override_materials=ropa)
        lib.save_asset("/Game/Blueprints/" + n, False)
    unreal.log_warning("ZC zombie listo: %d versiones, %s vértices" % (mallas.get_lod_count(modelo), [mallas.get_num_verts(modelo, i) for i in range(mallas.get_lod_count(modelo))]))
