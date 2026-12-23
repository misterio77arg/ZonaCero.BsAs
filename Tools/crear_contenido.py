"""Crea el contenido inicial del proyecto: controles, materiales, sonidos, Blueprints y el mapa de prueba.

Solo crea lo que falta: nunca pisa algo que ya existe, así que no toca lo que edites a mano.
Para rehacer un asset, borrarlo en el editor y volver a correr el script:
    UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=Tools/crear_contenido.py -AllowCommandletRendering

El mapa se describe con las medidas del proyecto original de Godot (metros; X derecha, Y arriba,
Z hacia atrás) y se convierte a Unreal (centímetros; X adelante, Y derecha, Z arriba).
"""
import math
import os
import unreal

AUDIO = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "Audio")
MANNY = "/Game/Characters/Mannequins"
tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.EditorAssetLibrary
materials = unreal.MaterialEditingLibrary


def crear(path, clase, factory, preparar=None):
    """Devuelve el asset; si no existía, lo crea, lo prepara y lo guarda."""
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    carpeta, nombre = path.rsplit("/", 1)
    asset = tools.create_asset(nombre, carpeta, clase, factory)
    if asset is None:
        raise RuntimeError("No se pudo crear " + path)
    if preparar:
        preparar(asset)
    lib.save_loaded_asset(asset, False)
    unreal.log("ZC creado " + path)
    return asset


def poner(objeto, **valores):
    for nombre, valor in valores.items():
        objeto.set_editor_property(nombre, valor)


# --- Controles ---

def accion(nombre, tipo):
    return crear("/Game/Input/IA_" + nombre, unreal.InputAction, unreal.InputAction_Factory(),
                 lambda a: a.set_editor_property("value_type", tipo))


BOTON = unreal.InputActionValueType.BOOLEAN
EJE = unreal.InputActionValueType.AXIS1D
EJE2 = unreal.InputActionValueType.AXIS2D
acciones = {n: accion(n, t) for n, t in {
    "Mover": EJE2, "Mirar": EJE2, "Inclinarse": EJE, "Saltar": BOTON, "Correr": BOTON, "Agacharse": BOTON,
    "Atacar": BOTON, "Recargar": BOTON, "Linterna": BOTON, "Cano": BOTON, "Pistola": BOTON,
    "Interactuar": BOTON, "Inventario": BOTON}.items()}


def mapear(nombre, tecla, modificadores=()):
    clave = unreal.Key()
    clave.import_text(tecla)
    mapeo = unreal.EnhancedActionKeyMapping()
    poner(mapeo, action=acciones[nombre], key=clave, modifiers=list(modificadores))
    return mapeo


def preparar_teclas(contexto):
    def girar():
        return unreal.new_object(unreal.InputModifierSwizzleAxis, contexto)

    def invertir():
        return unreal.new_object(unreal.InputModifierNegate, contexto)

    teclas = [
        ("Mover", "W", [girar()]), ("Mover", "S", [girar(), invertir()]),
        ("Mover", "D", []), ("Mover", "A", [invertir()]),
        ("Mirar", "Mouse2D", []),
        ("Inclinarse", "E", []), ("Inclinarse", "Q", [invertir()]),
        ("Saltar", "SpaceBar", []), ("Correr", "LeftShift", []), ("Agacharse", "C", []),
        ("Atacar", "LeftMouseButton", []), ("Recargar", "R", []), ("Linterna", "T", []),
        ("Cano", "One", []), ("Pistola", "Two", []),
    ]
    datos = unreal.InputMappingContextMappingData()
    datos.set_editor_property("mappings", [mapear(*t) for t in teclas])
    contexto.set_editor_property("default_key_mappings", datos)


controles = crear("/Game/Input/IMC_ZonaCero", unreal.InputMappingContext, unreal.InputMappingContext_Factory(), preparar_teclas)


def sumar_teclas(nuevas):
    """Agrega las acciones que todavía no tienen tecla, sin tocar las demás."""
    datos = controles.get_editor_property("default_key_mappings")
    lista = list(datos.get_editor_property("mappings"))
    usadas = {m.get_editor_property("action") for m in lista}
    faltan = [mapear(n, t) for n, t in nuevas if acciones[n] not in usadas]
    if faltan:
        datos.set_editor_property("mappings", lista + faltan)
        controles.set_editor_property("default_key_mappings", datos)
        lib.save_loaded_asset(controles, False)
        unreal.log("ZC teclas agregadas: %d" % len(faltan))


sumar_teclas([("Interactuar", "F"), ("Inventario", "Tab")])


# --- Materiales ---

def preparar_base(material):
    color = materials.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    poner(color, parameter_name="Color", default_value=unreal.LinearColor(0.2, 0.2, 0.2, 1))
    materials.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for nombre, valor, destino, y in (("Rugosidad", 0.9, unreal.MaterialProperty.MP_ROUGHNESS, 250),
                                      ("Metalico", 0.0, unreal.MaterialProperty.MP_METALLIC, 350)):
        parametro = materials.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -400, y)
        poner(parametro, parameter_name=nombre, default_value=valor)
        materials.connect_material_property(parametro, "", destino)
    materials.recompile_material(material)


base = crear("/Game/Materials/M_Base", unreal.Material, unreal.MaterialFactoryNew(), preparar_base)


def lineal(r, g, b):
    return unreal.LinearColor(r ** 2.2, g ** 2.2, b ** 2.2, 1)


def color(nombre, r, g, b, rugosidad=0.9, metalico=0.0):
    def preparar(instancia):
        materials.set_material_instance_parent(instancia, base)
        materials.set_material_instance_vector_parameter_value(instancia, "Color", lineal(r, g, b))
        materials.set_material_instance_scalar_parameter_value(instancia, "Rugosidad", rugosidad)
        materials.set_material_instance_scalar_parameter_value(instancia, "Metalico", metalico)
        materials.update_material_instance(instancia)
    return crear("/Game/Materials/MI_" + nombre, unreal.MaterialInstanceConstant,
                 unreal.MaterialInstanceConstantFactoryNew(), preparar)


ASFALTO = color("Asfalto", 0.13, 0.13, 0.14)
VEREDA = color("Vereda", 0.42, 0.41, 0.39)
MURO = color("Muro", 0.5, 0.47, 0.43)
REVOQUE = color("Revoque", 0.68, 0.6, 0.45)
LADRILLO = color("Ladrillo", 0.45, 0.22, 0.16)
CELESTE = color("Celeste", 0.25, 0.42, 0.42)
CHAPA = color("Chapa", 0.35, 0.37, 0.4, 0.5)
BONDI = color("Colectivo", 0.5, 0.09, 0.07, 0.4)
BLANCO = color("Blanco", 0.65, 0.65, 0.62, 0.5)
AMARILLO = color("Amarillo", 0.7, 0.5, 0.08, 0.6)
REMIS = color("Remis", 0.08, 0.22, 0.12, 0.4)
CANO = color("Cano", 0.42, 0.4, 0.38, 0.5, 0.6)
GUANTE = color("Guante", 0.16, 0.14, 0.12)
ARMA = color("Pistola", 0.2, 0.2, 0.22, 0.45, 0.5)
MADERA = color("Madera", 0.36, 0.24, 0.13, 0.7)
HELADERA = color("Heladera", 0.6, 0.62, 0.6, 0.7)
ACERO = color("CajaFuerte", 0.16, 0.17, 0.19, 0.7)
LONA = color("Mochila", 0.2, 0.28, 0.2, 0.7)
HERRAJE = color("Herraje", 0.75, 0.62, 0.3, 0.5)


def piel(nombre, parte, r, g, b):
    origen = lib.load_asset(MANNY + "/Materials/Manny/MI_Manny_0%d_New" % parte)

    def preparar(instancia):
        materials.set_material_instance_parent(instancia, origen)
        materials.set_material_instance_vector_parameter_value(instancia, "Paint Tint", lineal(r, g, b))
        materials.set_material_instance_vector_parameter_value(instancia, "LogoTint", lineal(r, g, b))
        materials.set_material_instance_scalar_parameter_value(instancia, "EmissivePower", 0.0)
        materials.update_material_instance(instancia)
    return crear("/Game/Materials/MI_%s_%d" % (nombre, parte), unreal.MaterialInstanceConstant,
                 unreal.MaterialInstanceConstantFactoryNew(), preparar)


# --- Sonidos (provisorios, los mismos de Godot) ---

def sonido(nombre):
    path = "/Game/Audio/" + nombre
    if not lib.does_asset_exist(path):
        tarea = unreal.AssetImportTask()
        poner(tarea, filename=os.path.join(AUDIO, nombre + ".wav"), destination_path="/Game/Audio",
              destination_name=nombre, automated=True, save=True, replace_existing=False)
        tools.import_asset_tasks([tarea])
    asset = lib.load_asset(path)
    if asset is None:
        raise RuntimeError("No se importó " + path)
    return asset


PASOS = [sonido("paso_%d" % i) for i in (1, 2, 3)]
GRUNIDOS = [sonido("grunido_%d" % i) for i in (1, 2, 3)]


# --- Objetos ---

COMIDA, HERRAMIENTA, PERSONAL, VALIOSO, MUNICION = (
    (0.24, 0.4, 0.22), (0.25, 0.33, 0.45), (0.42, 0.33, 0.24), (0.5, 0.2, 0.42), (0.45, 0.36, 0.14))


def objeto(nombre, titulo, ancho, alto, valor, frecuencia, rgb, **extra):
    factory = unreal.DataAssetFactory()
    factory.set_editor_property("data_asset_class", unreal.ItemData)
    return crear("/Game/Items/DA_" + nombre, unreal.ItemData, factory, lambda o: poner(
        o, display_name=titulo, size=unreal.IntPoint(ancho, alto), value=valor, frequency=frecuencia,
        color=lineal(*rgb), **extra))


objetos = {o[0]: objeto(*o) for o in (
    ("Lata", "Lata de conserva", 1, 1, 300, 14, COMIDA),
    ("Yerba", "Yerba", 1, 1, 700, 10, COMIDA),
    ("DulceDeLeche", "Dulce de leche", 1, 1, 900, 7, COMIDA),
    ("Fernet", "Fernet", 1, 2, 2200, 5, COMIDA),
    ("Garrafa", "Garrafa", 2, 2, 4500, 3, COMIDA),
    ("Pilas", "Pilas", 1, 1, 600, 12, HERRAMIENTA),
    ("Pinza", "Pinza", 1, 2, 500, 10, HERRAMIENTA),
    ("Cable", "Rollo de cable", 2, 2, 2600, 7, HERRAMIENTA),
    ("Bateria", "Batería de auto", 2, 2, 5000, 4, HERRAMIENTA),
    ("Radio", "Radio", 2, 1, 2800, 5, HERRAMIENTA),
    ("Remedios", "Remedios", 1, 1, 1800, 6, PERSONAL),
    ("Celular", "Celular", 1, 1, 2500, 4, PERSONAL),
    ("Frazada", "Frazada", 2, 2, 900, 8, PERSONAL),
    ("MateDePlata", "Mate de plata", 1, 1, 6000, 2, VALIOSO),
    ("Reloj", "Reloj de oro", 1, 1, 9000, 1.5, VALIOSO),
    ("Dolares", "Dólares", 1, 1, 12000, 1, VALIOSO),
    ("Camiseta", "Camiseta firmada", 2, 2, 15000, 0.7, VALIOSO),
)}
objetos["Pistola"] = objeto("Pistola", "Pistola", 2, 1, 18000, 1, VALIOSO, magazine=7)
objetos["Balas"] = objeto("Balas", "Balas", 1, 1, 300, 3, MUNICION, max_stack=20, found_min=2, found_max=5)


# --- Blueprints ---

def blueprint(nombre, padre, preparar):
    path = "/Game/Blueprints/" + nombre
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", padre)

    def configurar(bp):
        preparar(unreal.get_default_object(bp.generated_class()))
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    return crear(path, unreal.Blueprint, factory, configurar).generated_class()


def preparar_jugador(j):
    poner(j, input_mapping=controles, move_action=acciones["Mover"], look_action=acciones["Mirar"],
          jump_action=acciones["Saltar"], sprint_action=acciones["Correr"], crouch_action=acciones["Agacharse"],
          lean_action=acciones["Inclinarse"], attack_action=acciones["Atacar"], reload_action=acciones["Recargar"],
          flashlight_action=acciones["Linterna"], melee_action=acciones["Cano"], firearm_action=acciones["Pistola"],
          step_sounds=PASOS, hurt_sound=sonido("jugador_herido"))
    partes = {c.get_name(): c for c in j.get_components_by_class(unreal.SceneComponent)}
    poner(partes["Flashlight"], click_sound=sonido("linterna"))
    poner(partes["Melee"], swing_sound=sonido("cano_aire"), flesh_sound=sonido("golpe_cuerpo"), wall_sound=sonido("golpe_pared"))
    poner(partes["Firearm"], shot_sound=sonido("disparo"), empty_sound=sonido("gatillo"), reload_sound=sonido("recarga"))


def vestir(zombie, nombre, ropa, cuero):
    malla = zombie.get_editor_property("mesh")
    malla.set_material(0, piel(nombre, 1, *cuero))
    malla.set_material(1, piel(nombre, 2, *ropa))
    return malla


def preparar_zombie(z):
    malla = vestir(z, "Zombie", (0.3, 0.32, 0.33), (0.45, 0.52, 0.4))
    poner(malla, skeletal_mesh_asset=lib.load_asset(MANNY + "/Meshes/SKM_Manny_Simple"),
          anim_class=lib.load_blueprint_class(MANNY + "/Anims/Unarmed/ABP_Unarmed"))
    animacion = lambda p: lib.load_asset(MANNY + "/Anims/" + p)
    poner(z, attack_animations=[animacion("Unarmed/Attack/MM_Attack_01"), animacion("Unarmed/Attack/MM_Attack_02")],
          hit_animations=[animacion("Rifle/HitReact/MM_HitReact_Front_Med_01"), animacion("Rifle/HitReact/MM_HitReact_Front_Med_02")],
          groan_sounds=GRUNIDOS, step_sounds=PASOS, attack_sound=sonido("zombie_ataque"), death_sound=sonido("zombie_muerte"))


def preparar_corredor(z):
    vestir(z, "Corredor", (0.5, 0.13, 0.1), (0.58, 0.6, 0.5)).set_editor_property("relative_scale3d", unreal.Vector(0.85, 0.85, 1))
    poner(z, max_health=55, voice_pitch=1.35, wander_speed=110, investigate_speed=260, chase_speed=450, turn_speed=460,
          damage=12, attack_windup=0.35, attack_cooldown=0.7, lunge_speed=450)


def preparar_gordo(z):
    malla = vestir(z, "Gordo", (0.62, 0.6, 0.52), (0.4, 0.47, 0.38))
    poner(malla, relative_scale3d=unreal.Vector(1.4, 1.35, 1.03), relative_location=unreal.Vector(0, 0, -92.5))
    z.get_editor_property("capsule_component").set_capsule_size(42, 92.5)
    # head_height acompaña a la altura del modelo.
    poner(z, max_health=200, heavy=True, head_height=150, voice_pitch=0.65, wander_speed=60, investigate_speed=120,
          chase_speed=200, turn_speed=170, damage=45, attack_range=150, hit_range=190, attack_windup=0.8, attack_cooldown=1.2)


BP_JUGADOR = blueprint("BP_Survivor", unreal.Survivor, preparar_jugador)
BP_ZOMBIE = blueprint("BP_Zombie", unreal.Zombie, preparar_zombie)
BP_CORREDOR = blueprint("BP_Corredor", BP_ZOMBIE, preparar_corredor)
BP_GORDO = blueprint("BP_Gordo", BP_ZOMBIE, preparar_gordo)
BP_HORDA = blueprint("BP_Horda", unreal.Horde, lambda h: poner(
    h, zombie_class=BP_ZOMBIE, specials={BP_CORREDOR: 0.2, BP_GORDO: 0.08}))
BP_SALIDA = blueprint("BP_Salida", unreal.ExtractionZone, lambda s: None)
BP_TIRADO = blueprint("BP_ObjetoTirado", unreal.GroundItem, lambda t: poner(t, material=base))


def contenedor(nombre, titulo, casillas, segundos, cantidad, medida, material, loot):
    """`medida` es ancho, alto y fondo en metros, como en Godot."""
    ancho, alto, fondo = medida

    def preparar(c):
        poner(c, display_name=titulo, grid_size=unreal.IntPoint(*casillas), search_seconds=segundos,
              min_items=cantidad[0], max_items=cantidad[1], loot=[objetos[o] for o in loot.split()])
        partes = {p.get_name(): p for p in c.get_components_by_class(unreal.StaticMeshComponent)}
        poner(partes["Body"], relative_location=unreal.Vector(0, 0, alto * 50), relative_scale3d=unreal.Vector(fondo, ancho, alto))
        partes["Body"].set_material(0, material)
        poner(partes["Handle"], relative_location=unreal.Vector(fondo * 50 + 1, 0, alto * 68),
              relative_scale3d=unreal.Vector(0.03, ancho / 2, 0.04))
        partes["Handle"].set_material(0, HERRAJE)
    return blueprint(nombre, unreal.LootContainer, preparar)


CONTENEDORES_NUEVOS = not lib.does_asset_exist("/Game/Blueprints/BP_Cajon")
BP_CAJON = contenedor("BP_Cajon", "Cajón", (4, 3), 2, (1, 3), (0.95, 0.6, 0.65), MADERA,
                      "Pinza Pilas Cable Bateria Radio Garrafa Frazada Balas")
BP_HELADERA = contenedor("BP_Heladera", "Heladera", (3, 4), 2, (1, 4), (0.7, 1.7, 0.65), HELADERA,
                         "Lata Yerba DulceDeLeche Fernet Remedios")
BP_CAJA_FUERTE = contenedor("BP_CajaFuerte", "Caja fuerte", (3, 2), 5, (1, 2), (0.6, 0.7, 0.55), ACERO,
                            "Celular MateDePlata Reloj Dolares Pistola Balas")
BP_MOCHILA = contenedor("BP_Mochila", "Mochila abandonada", (3, 3), 1.5, (1, 3), (0.4, 0.5, 0.3), LONA,
                        "Lata Yerba Pilas Remedios Celular Radio Reloj Camiseta Dolares Pistola Balas")


def completar_jugador():
    """Le asigna a BP_Survivor lo que se agregó después de crearlo, si está vacío."""
    j = unreal.get_default_object(BP_JUGADOR)
    arma = next(c for c in j.get_components_by_class(unreal.FirearmComponent))
    cambios = 0
    for destino, valores in ((j, {"interact_action": acciones["Interactuar"], "inventory_action": acciones["Inventario"],
                                  "ground_item_class": BP_TIRADO}),
                             (arma, {"item": objetos["Pistola"], "ammo": objetos["Balas"]})):
        for nombre, valor in valores.items():
            if destino.get_editor_property(nombre) is None:
                destino.set_editor_property(nombre, valor)
                cambios += 1
    piezas = {c.get_name(): c for c in j.get_components_by_class(unreal.StaticMeshComponent)}
    for nombre, material in {"Pipe": CANO, "PipeHand": GUANTE, "Slide": ARMA, "Grip": ARMA, "PistolHand": GUANTE}.items():
        if not piezas[nombre].get_editor_property("override_materials"):
            piezas[nombre].set_material(0, material)
            cambios += 1
    if cambios:
        bp = lib.load_asset("/Game/Blueprints/BP_Survivor")
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        lib.save_loaded_asset(bp, False)
        unreal.log("ZC BP_Survivor completado: %d valores" % cambios)


completar_jugador()
BP_RAID = blueprint("BP_RaidGameMode", unreal.RaidGameMode, lambda r: poner(r, default_pawn_class=BP_JUGADOR))


BP_REFUGIO = blueprint("BP_ShelterGameMode", unreal.ShelterGameMode, lambda r: poner(
    r, survivor_class=BP_JUGADOR, ammo=objetos["Balas"]))


# --- Mapa de prueba ---

MAPA = "/Game/Maps/MapaPrueba"
actores = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
CUBO = lib.load_asset("/Engine/BasicShapes/Cube")


def punto(x, y, z):
    return unreal.Vector(-z * 100, x * 100, y * 100)


def agregar(clase, nombre, carpeta, posicion, rotacion=None):
    actor = actores.spawn_actor_from_class(clase, posicion, rotacion or unreal.Rotator())
    actor.set_actor_label(nombre)
    actor.set_folder_path(carpeta)
    return actor


class Grupo:
    """Piezas con un origen y un giro en común (grados, antihorario visto de arriba)."""

    def __init__(self, nombre, carpeta, x=0, y=0, z=0, giro=0):
        self.nombre, self.carpeta, self.origen, self.giro = nombre, carpeta, (x, y, z), giro

    def caja(self, nombre, centro, medida, material, inclinacion=0):
        c, s = math.cos(math.radians(self.giro)), math.sin(math.radians(self.giro))
        x, y, z = centro
        ox, oy, oz = self.origen
        actor = agregar(unreal.StaticMeshActor, (self.nombre + "_" + nombre).strip("_"), self.carpeta,
                        punto(ox + c * x + s * z, oy + y, oz - s * x + c * z),
                        unreal.Rotator(roll=0, pitch=inclinacion, yaw=-self.giro))
        actor.static_mesh_component.set_static_mesh(CUBO)
        actor.static_mesh_component.set_material(0, material)
        actor.set_actor_scale3d(unreal.Vector(medida[2], medida[0], medida[1]))
        return actor

    def pared(self, nombre, largo, alto, grosor, huecos, material, z=None, x=None):
        """Pared con huecos (centro, ancho, desde, hasta). Va a lo largo de X en `z`, o a lo largo de Z en `x`."""
        cortes = sorted({-largo / 2, largo / 2} | {c + l * a / 2 for c, a, _, _ in huecos for l in (-1, 1)})
        tramos = []
        for a, b in zip(cortes, cortes[1:]):
            medio, solidos = (a + b) / 2, [(0, alto)]
            for c, ancho, desde, hasta in huecos:
                if abs(medio - c) < ancho / 2:
                    solidos = [t for i, f in solidos for t in ((i, min(f, desde)), (max(i, hasta), f)) if t[1] - t[0] > 0.001]
            if tramos and tramos[-1][2] == solidos:
                tramos[-1][1] = b
            else:
                tramos.append([a, b, solidos])
        numero = 1
        for a, b, solidos in tramos:
            for desde, hasta in solidos:
                medio, altura = (a + b) / 2, (desde + hasta) / 2
                if x is None:
                    self.caja("%s%d" % (nombre, numero), (medio, altura, z), (b - a, hasta - desde, grosor), material)
                else:
                    self.caja("%s%d" % (nombre, numero), (x, altura, medio), (grosor, hasta - desde, b - a), material)
                numero += 1

    def edificio(self, ancho, fondo, alto, techo, material, sur=(), norte=(), oeste=(), grosor=0.2):
        """Cuatro paredes y techo. Sur es +Z y norte -Z."""
        g = grosor
        self.pared("ParedSur", ancho, techo, g, sur, material, z=fondo / 2 - g / 2)
        self.pared("ParedNorte", ancho, techo, g, norte, material, z=-fondo / 2 + g / 2)
        self.pared("ParedOeste", fondo - 2 * g, techo, g, oeste, material, x=-ancho / 2 + g / 2)
        self.pared("ParedEste", fondo - 2 * g, techo, g, (), material, x=ancho / 2 - g / 2)
        self.caja("Techo", (0, (techo + alto) / 2, 0), (ancho, alto - techo, fondo), material)


def auto(nombre, x, z, giro, material, carpeta="Mapa/Obstaculos"):
    g = Grupo(nombre, carpeta, x, 0, z, giro)
    g.caja("Base", (0, 0.6, 0), (4, 0.75, 1.7), material)
    g.caja("Cabina", (-0.2, 1.2, 0), (2.1, 0.55, 1.5), ASFALTO)


def luz(nombre, x, y, z, rgb, candelas, radio, sombras):
    actor = agregar(unreal.PointLight, nombre, "Mapa/Luces", punto(x, y, z))
    foco = actor.point_light_component
    foco.set_mobility(unreal.ComponentMobility.STATIONARY)
    poner(foco, intensity_units=unreal.LightUnits.CANDELAS, intensity=candelas, attenuation_radius=radio * 100,
          light_color=unreal.Color(r=int(rgb[0] * 255), g=int(rgb[1] * 255), b=int(rgb[2] * 255), a=255),
          cast_shadows=sombras)


def armar_mapa():
    suelo = Grupo("", "Mapa/Terreno")
    suelo.caja("Calle", (0, -0.25, 0), (60, 0.5, 40), ASFALTO)
    suelo.caja("VeredaNorte", (0, 0.04, -12), (60, 0.08, 16), VEREDA)
    suelo.caja("VeredaSur", (0, 0.04, 12), (60, 0.08, 16), VEREDA)
    limite = Grupo("Limite", "Mapa/Limites")
    limite.caja("Norte", (0, 2, -20), (60, 4, 0.4), MURO)
    limite.caja("Sur", (0, 2, 20), (60, 4, 0.4), MURO)
    limite.caja("Oeste", (-30, 2, 0), (0.4, 4, 40), MURO)
    limite.caja("Este", (30, 2, 0), (0.4, 4, 40), MURO)

    def puerta(x):
        return (x, 1.1, 0, 2.1)

    def ventana(x):
        return (x, 1.6, 1.05, 2.15)

    for nombre, x, material in (("CasaA", -20, REVOQUE), ("CasaB", -7, LADRILLO)):
        Grupo(nombre, "Mapa/Edificios/" + nombre, x, 0.08, -11).edificio(
            8, 7, 3, 2.8, material, sur=(puerta(-2), ventana(2)), norte=(puerta(2),))
    Grupo("Kiosco", "Mapa/Edificios/Kiosco", -18, 0.08, 9).edificio(
        5, 4, 2.8, 2.6, CELESTE, sur=(puerta(1.25),), norte=(puerta(-1.25), ventana(1.25)))
    Grupo("Galpon", "Mapa/Edificios/Galpon", 12, 0.08, 12).edificio(
        14, 10, 5, 4.8, CHAPA, norte=((2, 4, 0, 3.5),), oeste=((0, 1.2, 0, 1.4),))
    subida = Grupo("Subida", "Mapa/Edificios/CasaB")
    subida.caja("Rampa", (-1.9, 1.5, -11), (1.8, 0.2, 7.6), VEREDA, inclinacion=23.25)
    subida.caja("Descanso", (-1.9, 2.98, -15.1), (1.8, 0.2, 1.4), VEREDA)
    subida.caja("Pasarela", (-3.6, 2.98, -15.1), (1.6, 0.2, 1.4), VEREDA)

    bondi = Grupo("Colectivo", "Mapa/Obstaculos/Colectivo", 7, 0, 0, 62)
    ventanas = (0, 8.4, 1.45, 2.35)
    bondi.edificio(10, 2.5, 2.9, 2.675, BONDI, sur=(ventanas, (-4, 1.1, 0, 2.25)), norte=(ventanas, (2, 1.1, 0, 2.25)), grosor=0.15)
    auto("AutoA", -16, -2.6, 4, BLANCO)
    auto("AutoB", -7, 2.4, -14, CHAPA)
    auto("AutoC", 19, -1.5, 35, AMARILLO)
    cosas = Grupo("", "Mapa/Obstaculos")
    cosas.caja("Volquete", (1, 0.65, 3), (3, 1.3, 1.7), AMARILLO)
    cosas.caja("CajaA", (9, 0.58, 14), (1, 1, 1), REVOQUE)
    cosas.caja("CajaB", (15, 1.08, 14.5), (1.4, 2, 1.4), LADRILLO)
    remis = Grupo("Remis", "Mapa/Obstaculos", 28, 0, 0)
    remis.caja("Base", (0, 0.6, 0), (1.7, 0.75, 4), REMIS)
    remis.caja("Cabina", (0, 1.2, 0), (1.5, 0.55, 2.1), REMIS)

    postes = Grupo("Farol", "Mapa/Luces")
    for i, (x, lado) in enumerate(((-17, -1), (-8, 1), (6, -1), (20, 1)), 1):
        postes.caja("Poste%d" % i, (x, 2.5, 4.6 * lado), (0.14, 5, 0.14), CHAPA)
        luz("Farol_Luz%d" % i, x, 4.8, 4 * lado, (1, 0.62, 0.28), 60, 13, True)
    luz("Salida_LuzVerde", 26, 2.5, 0, (0.3, 1, 0.4), 40, 9, False)

    sol = agregar(unreal.DirectionalLight, "Atardecer", "Mapa/Ambiente", unreal.Vector(0, 0, 1500),
                  unreal.Rotator(roll=0, pitch=-14, yaw=-125))
    luz_sol = sol.get_component_by_class(unreal.DirectionalLightComponent)
    luz_sol.set_mobility(unreal.ComponentMobility.MOVABLE)
    poner(luz_sol, intensity=3.0, light_color=unreal.Color(r=255, g=214, b=186, a=255), atmosphere_sun_light=True)
    agregar(unreal.SkyAtmosphere, "Atmosfera", "Mapa/Ambiente", unreal.Vector())
    cielo = agregar(unreal.SkyLight, "LuzDelCielo", "Mapa/Ambiente", unreal.Vector(0, 0, 1500))
    luz_cielo = cielo.get_component_by_class(unreal.SkyLightComponent)
    luz_cielo.set_mobility(unreal.ComponentMobility.MOVABLE)
    poner(luz_cielo, real_time_capture=True, intensity=4.0, light_color=unreal.Color(r=190, g=205, b=255, a=255))
    niebla = agregar(unreal.ExponentialHeightFog, "Niebla", "Mapa/Ambiente", unreal.Vector(0, 0, 0))
    poner(niebla.get_component_by_class(unreal.ExponentialHeightFogComponent), fog_density=0.03)
    imagen = agregar(unreal.PostProcessVolume, "Imagen", "Mapa/Ambiente", unreal.Vector())
    imagen.set_editor_property("unbound", True)
    ajustes = imagen.get_editor_property("settings")
    poner(ajustes, override_auto_exposure_min_brightness=True, auto_exposure_min_brightness=-2.0,
          override_auto_exposure_max_brightness=True, auto_exposure_max_brightness=1.0)
    imagen.set_editor_property("settings", ajustes)

    navegacion = agregar(unreal.NavMeshBoundsVolume, "Navegacion", "Juego", unreal.Vector(0, 0, 250))
    navegacion.set_actor_scale3d(unreal.Vector(21, 31, 4))
    agregar(unreal.PlayerStart, "Inicio", "Juego", unreal.Vector(0, -2700, 95), unreal.Rotator(roll=0, pitch=0, yaw=90))
    salida = agregar(BP_SALIDA, "Salida_Remis", "Juego", punto(26, 1.5, 0))
    salida.set_editor_property("display_name", "Remís de Don Carlos")
    for nombre, x, z, cantidad in (("Esquina", 14, -12, 5), ("Galpon", 12, 12, 4), ("Kiosco", -7, 13, 3)):
        agregar(BP_HORDA, "Horda_" + nombre, "Juego", punto(x, 0.1, z)).set_editor_property("count", cantidad)


def poner_contenedores():
    for nombre, clase, x, y, z, giro in (
            ("Heladera_CasaA", BP_HELADERA, -16.65, 0.08, -11, 90), ("Mochila_CasaA", BP_MOCHILA, -23.4, 0.08, -12.8, -60),
            ("Cajon_CasaB", BP_CAJON, -10.1, 0.08, -13.8, 180), ("Heladera_CasaB", BP_HELADERA, -3.65, 0.08, -10, 90),
            ("CajaFuerte_Terraza", BP_CAJA_FUERTE, -9.5, 3.08, -8.4, 0),
            ("Cajon_Kiosco", BP_CAJON, -19.6, 0.08, 10.4, 0), ("Heladera_Kiosco", BP_HELADERA, -16.1, 0.08, 8.9, 90),
            ("Cajon_GalponA", BP_CAJON, 18.2, 0.08, 16, 90), ("Cajon_GalponB", BP_CAJON, 6, 0.08, 16.1, 0),
            ("CajaFuerte_Galpon", BP_CAJA_FUERTE, 18.4, 0.08, 9, 90),
            ("Mochila_Colectivo", BP_MOCHILA, 9.35, 0, -2.71, 62), ("Mochila_Esquina", BP_MOCHILA, 28.6, 0.08, -17.5, 45),
            ("Cajon_Esquina", BP_CAJON, 3, 0.08, -18.8, 180), ("Mochila_Fondo", BP_MOCHILA, -27.5, 0.08, 17.5, -30)):
        agregar(clase, nombre, "Contenedores", punto(x, y, z), unreal.Rotator(roll=0, pitch=0, yaw=-giro))


niveles = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not lib.does_asset_exist(MAPA):
    niveles.new_level(MAPA)
    armar_mapa()
    poner_contenedores()
    niveles.save_current_level()
    unreal.log("ZC creado " + MAPA)
elif CONTENEDORES_NUEVOS:
    # El mapa es anterior a los contenedores: se agregan una sola vez.
    niveles.load_level(MAPA)
    if not any(isinstance(a, unreal.LootContainer) for a in actores.get_all_level_actors()):
        poner_contenedores()
        # Al abrir el mapa sin ventanas aparece una malla de navegación vacía. Si se guarda, el juego
        # la usa así y los zombies no caminan; sin ella, la calcula al empezar.
        for actor in actores.get_all_level_actors():
            if isinstance(actor, unreal.RecastNavMesh):
                actores.destroy_actor(actor)
        niveles.save_current_level()
        unreal.log("ZC contenedores agregados a " + MAPA)


# --- Refugio: un mapa vacío, porque todo pasa en la pantalla ---

REFUGIO = "/Game/Maps/Refugio"
if not lib.does_asset_exist(REFUGIO):
    niveles.new_level(REFUGIO)
    mundo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    mundo.get_world_settings().set_editor_property("default_game_mode", BP_REFUGIO)
    niveles.save_current_level()
    unreal.log("ZC creado " + REFUGIO)
unreal.log("ZC contenido listo")
