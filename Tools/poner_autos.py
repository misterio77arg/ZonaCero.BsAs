"""Cambió los autos hechos con cajas por los modelos de Content/Items/vehiculos.

Arma el material M_Vehiculo, le pone el modelo a BP_Auto, crea BP_AutoLargo y reparte los dos en el mapa del centro.
Si BP_Auto ya tiene un modelo no toca nada: después se edita a mano en Unreal. Se corre después de crear_centro.py:
    UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo> -AllowCommandletRendering
"""
import math
import unreal

lib = unreal.EditorAssetLibrary
materiales = unreal.MaterialEditingLibrary
piezas = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
datos = unreal.SubobjectDataBlueprintFunctionLibrary
actores = unreal.EditorLevelLibrary
MODELOS = "/Game/Items/vehiculos/"
MAPA = "/Game/Maps/Centro"
# Cuánto se agranda cada modelo (vienen de 1 metro de largo).
ESCALA = {"Auto_0001": 6.0, "Auto_0002": 4.25}
COLORES, DATOS, RELIEVE = "DiffuseColorMap", "OrmMap", "NormalMap"


def crear_material():
    ruta = "/Game/Materials/M_Vehiculo"
    if lib.does_asset_exist(ruta):
        return lib.load_asset(ruta)
    material = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Vehiculo", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    # De los dos lados: los modelos tienen huecos por donde se ve la chapa de adentro.
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_nanite", True)
    tipos, salidas = unreal.MaterialSamplerType, unreal.MaterialProperty
    # En OrmMap: rojo = sombra de los rincones, verde = rugosidad, azul = metal.
    for y, nombre, imagen, tipo, conexiones in (
            (0, COLORES, "texture_0", tipos.SAMPLERTYPE_COLOR, (("RGB", salidas.MP_BASE_COLOR),)),
            (300, DATOS, "texture_2", tipos.SAMPLERTYPE_MASKS, (("R", salidas.MP_AMBIENT_OCCLUSION), ("G", salidas.MP_ROUGHNESS), ("B", salidas.MP_METALLIC))),
            (600, RELIEVE, "texture_1", tipos.SAMPLERTYPE_NORMAL, (("RGB", salidas.MP_NORMAL),))):
        nodo = materiales.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -500, y)
        nodo.set_editor_property("parameter_name", nombre)
        nodo.set_editor_property("texture", lib.load_asset(MODELOS + "Auto_0002/" + imagen))
        nodo.set_editor_property("sampler_type", tipo)
        for canal, salida in conexiones:
            if not materiales.connect_material_property(nodo, canal, salida):
                raise RuntimeError("M_Vehiculo: no se pudo conectar %s %s" % (nombre, canal))
    materiales.recompile_material(material)
    lib.save_loaded_asset(material)
    return material


def preparar_datos(modelo):
    """texture_2 no es una imagen para mirar, son números: sin sRGB."""
    textura = lib.load_asset(MODELOS + modelo + "/texture_2")
    textura.set_editor_property("srgb", False)
    textura.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(textura)


def conectar(modelo, material):
    copia = lib.load_asset(MODELOS + modelo + "/Material")
    materiales.set_material_instance_parent(copia, material)
    for nombre, imagen in ((COLORES, "texture_0"), (DATOS, "texture_2"), (RELIEVE, "texture_1")):
        materiales.set_material_instance_texture_parameter_value(copia, nombre, lib.load_asset(MODELOS + modelo + "/" + imagen))
    materiales.update_material_instance(copia)
    lib.save_loaded_asset(copia)


def partes(bp):
    """Los componentes del Blueprint: (manija, objeto)."""
    vistas = []
    for manija in piezas.k2_gather_subobject_data_for_blueprint(bp):
        objeto = datos.get_object_for_blueprint(datos.get_data(manija), bp)
        if isinstance(objeto, unreal.StaticMeshComponent) and objeto not in [o for _, o in vistas]:
            vistas.append((manija, objeto))
    return vistas


def poner_modelo(parte, modelo):
    malla, escala = lib.load_asset(MODELOS + modelo + "/" + modelo), ESCALA[modelo]
    parte.set_editor_property("static_mesh", malla)
    # El frente del modelo mira a -Y y su centro está a media altura: así queda mirando a +X y apoyado en el piso.
    parte.set_editor_property("relative_rotation", unreal.Rotator(roll=0, pitch=0, yaw=90))
    parte.set_editor_property("relative_scale3d", unreal.Vector(escala, escala, escala))
    parte.set_editor_property("relative_location", unreal.Vector(0, 0, -malla.get_bounding_box().min.z * escala))


def armar_blueprints():
    corto = lib.load_asset("/Game/Blueprints/Mapa/BP_Auto")
    raiz = piezas.k2_gather_subobject_data_for_blueprint(corto)[1]
    piezas.delete_subobjects(piezas.k2_gather_subobject_data_for_blueprint(corto)[0], [m for m, _ in partes(corto)], corto)
    manija, error = piezas.add_new_subobject(unreal.AddNewSubobjectParams(
        parent_handle=raiz, new_class=unreal.StaticMeshComponent, blueprint_context=corto))
    modelo = datos.get_object(datos.get_data(manija))
    if modelo is None:
        raise RuntimeError("BP_Auto: %s" % error)
    piezas.rename_subobject(manija, unreal.Text("Modelo"))
    modelo.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    poner_modelo(modelo, "Auto_0002")
    unreal.BlueprintEditorLibrary.compile_blueprint(corto)
    lib.save_loaded_asset(corto)

    fabrica = unreal.BlueprintFactory()
    fabrica.set_editor_property("parent_class", corto.generated_class())
    largo = unreal.AssetToolsHelpers.get_asset_tools().create_asset("BP_AutoLargo", "/Game/Blueprints/Mapa", unreal.Blueprint, fabrica)
    (_, heredado), = partes(largo)
    poner_modelo(heredado, "Auto_0001")
    unreal.BlueprintEditorLibrary.compile_blueprint(largo)
    lib.save_loaded_asset(largo)
    return corto, largo


# --- Reparto en el mapa ---

def huella(x, y, yaw, largo, ancho):
    c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    return [(x + a * largo / 2 * c - b * ancho / 2 * s, y + a * largo / 2 * s + b * ancho / 2 * c) for a, b in ((1, 1), (1, -1), (-1, -1), (-1, 1))]


def se_tocan(p, q):
    for figura in (p, q):
        for i in range(4):
            (x1, y1), (x2, y2) = figura[i], figura[(i + 1) % 4]
            eje = (y1 - y2, x2 - x1)
            a = [x * eje[0] + y * eje[1] for x, y in p]
            b = [x * eje[0] + y * eje[1] for x, y in q]
            if max(a) <= min(b) or max(b) <= min(a):
                return False
    return True


def medidas(modelo):
    caja, e = lib.load_asset(MODELOS + modelo + "/" + modelo).get_bounding_box(), ESCALA[modelo]
    t = caja.max - caja.min
    return t.y * e, t.x * e, t.z * e  # largo, ancho y alto


def ocupa(actor, modelo):
    largo, ancho, alto = medidas(modelo)
    lugar, giro = actor.get_actor_location(), actor.get_actor_rotation()
    # De costado, lo que apoya es el alto.
    return huella(lugar.x, lugar.y, giro.yaw, largo, alto if abs(abs(giro.roll) - 90) < 1 else ancho)


def repartir(corto, largo):
    unreal.EditorLoadingAndSavingUtils.load_map(MAPA)
    todos = actores.get_all_level_actors()
    autos = sorted((a for a in todos if a.get_class() == corto.generated_class()), key=lambda a: a.get_actor_label())
    fijos = []
    for a in todos:
        nombre = a.get_class().get_name()
        if a.get_actor_label() in ESCALA:
            fijos.append(ocupa(a, a.get_actor_label()))
        elif nombre == "BP_Colectivo_C":
            p = a.get_actor_location()
            fijos.append(huella(p.x, p.y, a.get_actor_rotation().yaw, 1050, 250))
        elif isinstance(a, unreal.LootContainer):
            p = a.get_actor_location()
            fijos.append(huella(p.x, p.y, 0, 90, 90))
    lugares = {a: ocupa(a, "Auto_0002") for a in autos}
    elegidos = []
    for i, a in enumerate(autos):
        nombre = a.get_actor_label()
        prueba = ocupa(a, "Auto_0001")
        otros = fijos + [h for b, h in lugares.items() if b != a]
        if i % 2 == 0 and not nombre.startswith("Salida") and not any(se_tocan(prueba, o) for o in otros):
            lugares[a] = prueba
            elegidos.append(a)
        elif any(se_tocan(lugares[a], o) for o in otros):
            unreal.log_warning("ZC revisar: %s toca otra cosa" % nombre)
    for a in autos:
        modelo = "Auto_0001" if a in elegidos else "Auto_0002"
        _, ancho, alto = medidas(modelo)
        lugar, giro, nombre, carpeta = a.get_actor_location(), a.get_actor_rotation(), a.get_actor_label(), a.get_folder_path()
        if abs(abs(giro.roll) - 180) < 1:
            lugar.z = alto
        elif abs(abs(giro.roll) - 90) < 1:
            lugar.z = ancho / 2
        if a in elegidos:
            actores.destroy_actor(a)
            a = actores.spawn_actor_from_class(largo.generated_class(), lugar, giro)
            a.set_actor_label(nombre)
            a.set_folder_path(carpeta)
        else:
            a.set_actor_location(lugar, False, False)
    for a in todos:
        if a not in autos and a.get_actor_label() in ESCALA:  # los dos puestos a mano: solo se apoyan en la calle
            lugar = a.get_actor_location()
            lugar.z = -a.static_mesh_component.static_mesh.get_bounding_box().min.z * a.get_actor_scale3d().z
            a.set_actor_location(lugar, False, False)
    # La malla de navegación vacía no se tiene que guardar (ver guardar() en crear_centro.py).
    for a in actores.get_all_level_actors():
        if isinstance(a, unreal.RecastNavMesh):
            actores.destroy_actor(a)
    unreal.EditorLoadingAndSavingUtils.save_current_level()
    unreal.log_warning("ZC autos: %d largos y %d cortos" % (len(elegidos), len(autos) - len(elegidos)))


if len(partes(lib.load_asset("/Game/Blueprints/Mapa/BP_Auto"))) == 1:
    unreal.log_warning("ZC autos: BP_Auto ya tiene modelo, no se toca nada")
else:
    for m in ESCALA:
        preparar_datos(m)
    base = crear_material()
    for m in ESCALA:
        conectar(m, base)
    repartir(*armar_blueprints())
