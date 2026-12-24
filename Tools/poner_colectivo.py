"""Importó el modelo del colectivo y se lo puso a BP_Colectivo, en lugar de las cajas: cambian todos los del centro.

Si BP_Colectivo ya tiene este modelo (o uno puesto a mano), no toca nada: después se edita a mano en Unreal.
Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo> -AllowCommandletRendering
"""
import unreal

lib = unreal.EditorAssetLibrary
materiales = unreal.MaterialEditingLibrary
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
piezas = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
datos = unreal.SubobjectDataBlueprintFunctionLibrary
# Bus98_v2.fbx (en su tamaño real), Color.jpg (la imagen original, para lo que casi no se ve) y las de Lados_ y Techo_, repintadas.
ORIGEN = "D:/Code/AssetsAplicados/3d/Vehiculos/3D/Bus98/"
CARPETA = "/Game/Items/vehiculos/Bus98"


def poner(objeto, **valores):
    for clave, valor in valores.items():
        objeto.set_editor_property(clave, valor)


def importar(archivo, nombre, opciones=None):
    ruta = CARPETA + "/" + nombre
    if not lib.does_asset_exist(ruta):
        tarea = unreal.AssetImportTask()
        poner(tarea, filename=ORIGEN + archivo, destination_path=CARPETA, destination_name=nombre,
              automated=True, save=False, replace_existing=False)
        if opciones:
            poner(tarea, options=opciones)
        herramientas.import_asset_tasks([tarea])
    asset = lib.load_asset(ruta)
    if asset is None:
        raise RuntimeError("No se importó " + ruta)
    return asset


def crear_material(color):
    """Para modelos que traen una sola imagen, la de color."""
    ruta = "/Game/Materials/M_SoloColor"
    if lib.does_asset_exist(ruta):
        return lib.load_asset(ruta)
    m = herramientas.create_asset("M_SoloColor", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    poner(m, used_with_nanite=True)
    salidas = unreal.MaterialProperty

    def nodo(clase, x, y, **valores):
        n = materiales.create_material_expression(m, clase, x, y)
        poner(n, **valores)
        return n
    imagen = nodo(unreal.MaterialExpressionTextureSampleParameter2D, -800, 0, parameter_name="Color", texture=color)
    tinte = nodo(unreal.MaterialExpressionVectorParameter, -800, 300, parameter_name="Tinte", default_value=unreal.LinearColor(1, 1, 1, 1))
    por = nodo(unreal.MaterialExpressionMultiply, -400, 0)
    rugoso = nodo(unreal.MaterialExpressionScalarParameter, -400, 300, parameter_name="Rugosidad", default_value=0.6)
    bien = materiales.connect_material_expressions(imagen, "RGB", por, "A") and materiales.connect_material_expressions(tinte, "", por, "B") \
        and materiales.connect_material_property(por, "", salidas.MP_BASE_COLOR) and materiales.connect_material_property(rugoso, "", salidas.MP_ROUGHNESS)
    if not bien:
        raise RuntimeError("M_SoloColor: no se pudo conectar")
    materiales.recompile_material(m)
    lib.save_loaded_asset(m)
    return m


def instancia(nombre, padre, color, rugosidad):
    ruta = CARPETA + "/" + nombre
    if not lib.does_asset_exist(ruta):
        copia = herramientas.create_asset(nombre, CARPETA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        materiales.set_material_instance_parent(copia, padre)
        materiales.set_material_instance_texture_parameter_value(copia, "Color", color)
        materiales.set_material_instance_scalar_parameter_value(copia, "Rugosidad", rugosidad)
        materiales.update_material_instance(copia)
        lib.save_loaded_asset(copia)
    return lib.load_asset(ruta)


def pintura(parte):
    """Color, brillo y relieve de una parte repintada, con el mismo material que los autos."""
    ruta = CARPETA + "/MI_Bus98_" + parte
    if lib.does_asset_exist(ruta):
        return lib.load_asset(ruta)
    tipos = unreal.TextureCompressionSettings
    copia = herramientas.create_asset("MI_Bus98_" + parte, CARPETA, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    materiales.set_material_instance_parent(copia, lib.load_asset("/Game/Materials/M_Vehiculo"))
    for nombre, parametro, valores in (("Color", "DiffuseColorMap", {}), ("Datos", "OrmMap", dict(srgb=False, compression_settings=tipos.TC_MASKS)),
                                       ("Relieve", "NormalMap", dict(srgb=False, compression_settings=tipos.TC_NORMALMAP, flip_green_channel=True))):
        textura = importar("%s_%s.png" % (parte, nombre), "T_Bus98_%s_%s" % (parte, nombre))
        poner(textura, **valores)
        lib.save_loaded_asset(textura)
        materiales.set_material_instance_texture_parameter_value(copia, parametro, textura)
    materiales.update_material_instance(copia)
    lib.save_loaded_asset(copia)
    return copia


def importar_modelo():
    color = importar("Color.jpg", "T_Bus98_Color")
    lib.save_loaded_asset(color)
    padre = crear_material(color)
    ropa = {"Resto": instancia("MI_Bus98", padre, color, 0.7), "Lados": pintura("Lados"), "Techo": pintura("Techo")}
    opciones = unreal.FbxImportUI()
    poner(opciones, import_mesh=True, import_as_skeletal=False, import_animations=False, import_materials=False, import_textures=False,
          mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH)
    poner(opciones.get_editor_property("static_mesh_import_data"), combine_meshes=True, auto_generate_collision=False,
          generate_lightmap_u_vs=False, normal_import_method=unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    malla = importar("Bus98_v2.fbx", "SM_Bus98_v2", opciones)
    partes = [p.copy() for p in malla.get_editor_property("static_materials")]
    for p in partes:
        poner(p, material_interface=ropa[str(p.get_editor_property("material_slot_name"))])
    ajustes = malla.get_editor_property("nanite_settings").copy()
    poner(ajustes, enabled=True)
    poner(malla, static_materials=partes, nanite_settings=ajustes)
    # Dos cajas para chocar, sin los espejos: abajo y a la altura de las ventanillas. Sin esto se atraviesa.
    cajas = []
    for ancho, atras, adelante, piso, techo in ((276, 510, -510, 0, 160), (264, 502, -498, 160, 315)):
        caja = unreal.KBoxElem()
        poner(caja, center=unreal.Vector(0, (atras + adelante) / 2, (piso + techo) / 2), x=ancho, y=atras - adelante, z=techo - piso)
        cajas.append(caja)
    cuerpo = malla.get_editor_property("body_setup")
    formas = cuerpo.get_editor_property("agg_geom").copy()
    poner(formas, box_elems=cajas, convex_elems=[])
    poner(cuerpo, agg_geom=formas)
    lib.save_loaded_asset(malla)
    return malla


bp = lib.load_asset("/Game/Blueprints/Mapa/BP_Colectivo")
manijas = piezas.k2_gather_subobject_data_for_blueprint(bp)
cajas = {}
for manija in manijas:
    objeto = datos.get_object_for_blueprint(datos.get_data(manija), bp)
    if isinstance(objeto, unreal.StaticMeshComponent):
        cajas[objeto.get_name()] = manija
if len(cajas) == 1:
    # La primera versión, sin repintar, se cambia por esta.
    puesto = [o for o in (datos.get_object_for_blueprint(datos.get_data(m), bp) for m in manijas) if isinstance(o, unreal.StaticMeshComponent)][0]
    if puesto.static_mesh and puesto.static_mesh.get_name() == "SM_Bus98":
        poner(puesto, static_mesh=importar_modelo())
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        lib.save_loaded_asset(bp)
        unreal.log_warning("ZC colectivo repintado")
    else:
        unreal.log_warning("ZC colectivo: BP_Colectivo ya tiene modelo, no se toca nada")
else:
    malla = importar_modelo()
    piezas.delete_subobjects(manijas[0], list(cajas.values()), bp)
    raiz = piezas.k2_gather_subobject_data_for_blueprint(bp)[1]
    manija, error = piezas.add_new_subobject(unreal.AddNewSubobjectParams(
        parent_handle=raiz, new_class=unreal.StaticMeshComponent, blueprint_context=bp))
    modelo = datos.get_object(datos.get_data(manija))
    if modelo is None:
        raise RuntimeError("BP_Colectivo: %s" % error)
    piezas.rename_subobject(manija, unreal.Text("Modelo"))
    # El frente del modelo mira a -Y: girado queda mirando a +X.
    poner(modelo, mobility=unreal.ComponentMobility.STATIC, static_mesh=malla, relative_rotation=unreal.Rotator(roll=0, pitch=0, yaw=90))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    lib.save_loaded_asset(bp)
    caja = malla.get_bounding_box()
    unreal.log_warning("ZC colectivo listo: %s a %s, ranuras %d" % (caja.min, caja.max, len(malla.get_editor_property("static_materials"))))
