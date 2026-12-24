"""Crea el mapa del centro: el Obelisco, la 9 de Julio (norte a sur) y Corrientes (este a oeste), de noche.

Igual que crear_contenido.py, solo crea lo que falta: no pisa lo que edites a mano. Se corre así:
    UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=Tools/crear_centro.py -AllowCommandletRendering

Las piezas que se repiten (auto, colectivo, farol) son Blueprints: al cambiar una, cambia en todo el mapa.
Las posiciones están en metros, como en Godot: X es el este y Z el sur.
"""
import math
import os
import sys
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools"))
import crear_contenido as c
from crear_contenido import Grupo, agregar, color, lib, lineal, materials, niveles, poner, punto

MAPA = "/Game/Maps/Centro"
CUBO = c.CUBO
CILINDRO = lib.load_asset("/Engine/BasicShapes/Cylinder")
FIJO, MOVIL = unreal.ComponentMobility.STATIC, unreal.ComponentMobility.MOVABLE


# --- Materiales ---

def preparar_pintable(material):
    """El color sale de cada pieza (Custom Primitive Data), no del material."""
    rgb = materials.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    poner(rgb, parameter_name="Color", default_value=unreal.LinearColor(0.1, 0.1, 0.11, 1),
          use_custom_primitive_data=True, primitive_data_index=0)
    materials.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rugosidad = materials.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -400, 250)
    poner(rugosidad, parameter_name="Rugosidad", default_value=0.55)
    materials.connect_material_property(rugosidad, "", unreal.MaterialProperty.MP_ROUGHNESS)
    materials.recompile_material(material)


def preparar_brillo(material):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    rgb = materials.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -400, 0)
    poner(rgb, parameter_name="Color", default_value=unreal.LinearColor(12, 7, 3, 1))
    materials.connect_material_property(rgb, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    materials.recompile_material(material)


# Fachada: ventanas y persianas dibujadas según la posición en el mundo (en metros). Sirve en cualquier caja.
FACHADA_HLSL = """
float3 p = Lugar / 100.0;
float3 n = abs(Normal);
bool miraAvenida = n.y > n.x;
float largo = miraAvenida ? p.x : p.y;
float pared = round(miraAvenida ? p.y : p.x);
Rugosidad = 0.9;
Brillo = 0;
float3 rgb = Tinte;
if (n.z > 0.5) return rgb;
// Las cuadras empiezan a 22 m del Obelisco: contando desde ahí, ninguna ventana queda cortada entre dos edificios.
float desde = abs(largo) - 22.0;
if (p.z > 4.0)
{
    float2 q = float2(desde / 2.5, (p.z - 4.0) / 3.2);
    float2 f = frac(q);
    if (f.x > 0.2 && f.x < 0.8 && f.y > 0.28 && f.y < 0.85)
    {
        float3 h = frac(float3(floor(q) + 200.0, pared + 300.0 + sign(largo) * 50.0) * float3(0.1031, 0.1030, 0.0973));
        h += dot(h, h.yzx + 33.33);
        float dado = frac((h.x + h.y) * h.z);
        rgb = float3(0.0015, 0.002, 0.003);
        Rugosidad = 0.25;
        if (dado < Encendidas) Brillo = (dado < Encendidas * 0.75 ? float3(1.0, 0.34, 0.06) : float3(0.52, 0.69, 1.0)) * Fuerza;
    }
}
else
{
    float paño = frac(desde / 5.0);
    if (paño > 0.08 && paño < 0.92 && p.z < 2.9)
    {
        rgb = float3(0.022, 0.024, 0.027) * (frac(p.z * 6.0) > 0.5 ? 1.0 : 0.6);
        Rugosidad = 0.6;
    }
}
return rgb;
""".replace("paño", "tramo")


def preparar_fachada(material):
    def nodo(clase, y, **valores):
        expresion = materials.create_material_expression(material, clase, -700, y)
        poner(expresion, **valores)
        return expresion
    entradas = {
        "Lugar": nodo(unreal.MaterialExpressionWorldPosition, 0),
        "Normal": nodo(unreal.MaterialExpressionVertexNormalWS, 150),
        "Tinte": nodo(unreal.MaterialExpressionVectorParameter, 300, parameter_name="Color",
                      default_value=unreal.LinearColor(0.07, 0.07, 0.08, 1), use_custom_primitive_data=True, primitive_data_index=0),
        "Encendidas": nodo(unreal.MaterialExpressionScalarParameter, 500, parameter_name="VentanasEncendidas", default_value=0.05),
        "Fuerza": nodo(unreal.MaterialExpressionScalarParameter, 600, parameter_name="BrilloVentanas", default_value=1.2)}

    def salida(nombre, tipo):
        s = unreal.CustomOutput()
        poner(s, output_name=nombre, output_type=tipo)
        return s

    def entrada(nombre):
        e = unreal.CustomInput()
        e.set_editor_property("input_name", nombre)
        return e
    tipos = unreal.CustomMaterialOutputType
    codigo = materials.create_material_expression(material, unreal.MaterialExpressionCustom, -300, 0)
    poner(codigo, description="Fachada", code=FACHADA_HLSL, output_type=tipos.CMOT_FLOAT3,
          inputs=[entrada(n) for n in entradas],
          additional_outputs=[salida("Rugosidad", tipos.CMOT_FLOAT1), salida("Brillo", tipos.CMOT_FLOAT3)])
    for nombre, expresion in entradas.items():
        salida_nodo = "RGB" if nombre == "Tinte" else ""
        if not (materials.connect_material_expressions(expresion, salida_nodo, codigo, nombre)
                or materials.connect_material_expressions(expresion, "", codigo, nombre)):
            raise RuntimeError("Fachada: no se pudo conectar " + nombre)
    for nombre, propiedad in (("return", unreal.MaterialProperty.MP_BASE_COLOR), ("Rugosidad", unreal.MaterialProperty.MP_ROUGHNESS),
                              ("Brillo", unreal.MaterialProperty.MP_EMISSIVE_COLOR)):
        if not materials.connect_material_property(codigo, nombre, propiedad):
            raise RuntimeError("Fachada: no se pudo conectar la salida " + nombre)
    materials.recompile_material(material)


def preparar_cartel(prendido):
    def preparar(material):
        poner(material, blend_mode=unreal.BlendMode.BLEND_MASKED, two_sided=True)
        if prendido:
            material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        letra = materials.create_material_expression(material, unreal.MaterialExpressionFontSampleParameter, -600, 200)
        poner(letra, parameter_name="Font", font=lib.load_asset("/Engine/EngineFonts/RobotoDistanceField"), font_texture_page=0)
        # La fuente guarda la distancia al borde: 0.5 es el contorno de la letra. Se corta ahí (Opacity Mask Clip Value).
        materials.connect_material_property(letra, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        material.set_editor_property("opacity_mask_clip_value", 0.5)
        tinta = materials.create_material_expression(material, unreal.MaterialExpressionVertexColor, -600, 0)
        if prendido:
            brillo = materials.create_material_expression(material, unreal.MaterialExpressionScalarParameter, -600, -150)
            poner(brillo, parameter_name="Brillo", default_value=3.0)
            por = materials.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 0)
            materials.connect_material_expressions(tinta, "", por, "A")
            materials.connect_material_expressions(brillo, "", por, "B")
            materials.connect_material_property(por, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        else:
            materials.connect_material_property(tinta, "", unreal.MaterialProperty.MP_BASE_COLOR)
        materials.recompile_material(material)
    return preparar


PINTABLE = c.crear("/Game/Materials/M_Pintable", unreal.Material, unreal.MaterialFactoryNew(), preparar_pintable)
BRILLO = c.crear("/Game/Materials/M_Foco", unreal.Material, unreal.MaterialFactoryNew(), preparar_brillo)
FACHADA = c.crear("/Game/Materials/M_Fachada", unreal.Material, unreal.MaterialFactoryNew(), preparar_fachada)
CARTEL = c.crear("/Game/Materials/M_Cartel", unreal.Material, unreal.MaterialFactoryNew(), preparar_cartel(True))
CARTEL_APAGADO = c.crear("/Game/Materials/M_CartelApagado", unreal.Material, unreal.MaterialFactoryNew(), preparar_cartel(False))
ASFALTO = color("AsfaltoNoche", 0.12, 0.12, 0.13)
VEREDA = color("VeredaNoche", 0.33, 0.32, 0.31)
PASTO = color("Pasto", 0.12, 0.2, 0.09)
VALLA = color("Valla", 0.3, 0.27, 0.2, 0.8)
PINTURA = color("PinturaCalle", 0.6, 0.6, 0.56)
PIEDRA = color("Piedra", 0.72, 0.7, 0.66, 0.85)
VIDRIO = color("Vidrio", 0.03, 0.035, 0.045, 0.2)
GOMA = color("Goma", 0.05, 0.05, 0.05)
METAL = color("MetalOscuro", 0.12, 0.13, 0.13, 0.6)
FRANJA = color("Franja", 0.6, 0.58, 0.5, 0.6)
ROJO = color("Bondi", 0.55, 0.1, 0.08, 0.5)
PARED_LOCAL = color("ParedLocal", 0.4, 0.37, 0.33)
PARED_HOTEL = color("ParedHotel", 0.42, 0.33, 0.27)
ESCALERA = color("Escalera", 0.3, 0.3, 0.31)
MUEBLE = color("Mueble", 0.27, 0.18, 0.11)
BALDOSA = color("Baldosa", 0.3, 0.29, 0.27, 0.6)


# --- Piezas ---

def importar_obelisco():
    path = "/Game/Meshes/SM_Obelisco"
    if not lib.does_asset_exist(path):
        tarea = unreal.AssetImportTask()
        poner(tarea, filename=os.path.join(os.path.dirname(c.AUDIO), "Modelos", "obelisco.obj"),
              destination_path="/Game/Meshes", destination_name="SM_Obelisco", automated=True, save=False)
        c.tools.import_asset_tasks([tarea])
        malla = lib.load_asset(path)
        if not isinstance(malla, unreal.StaticMesh):
            raise RuntimeError("No se importó " + path)
        malla.set_material(0, PIEDRA)
        # Choca con su forma exacta: son nueve caras.
        malla.get_editor_property("body_setup").set_editor_property(
            "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        lib.save_loaded_asset(malla, False)
        unreal.log("ZC creado %s %s" % (path, malla.get_bounding_box()))
    return lib.load_asset(path)


class Pieza:
    """Arma un Blueprint sumándole componentes, como si se hiciera a mano en el editor."""

    def __init__(self, bp):
        self.bp = bp
        self.sistema = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        self.raiz = self.sistema.k2_gather_subobject_data_for_blueprint(bp)[1]
        self.objeto(self.raiz).set_editor_property("mobility", FIJO)

    def objeto(self, manija):
        biblioteca = unreal.SubobjectDataBlueprintFunctionLibrary
        return biblioteca.get_object(biblioteca.get_data(manija))

    def sumar(self, nombre, clase, **valores):
        parametros = unreal.AddNewSubobjectParams(parent_handle=self.raiz, new_class=clase, blueprint_context=self.bp)
        manija, error = self.sistema.add_new_subobject(parametros)
        parte = self.objeto(manija)
        if parte is None:
            raise RuntimeError("%s: %s" % (nombre, error))
        self.sistema.rename_subobject(manija, unreal.Text(nombre))
        poner(parte, **valores)
        return parte

    def malla(self, nombre, forma, centro, medida, material, choca=True, giro=None):
        """`centro` y `medida` en metros: ancho (X), alto (Y) y largo (Z)."""
        parte = self.sumar(nombre, unreal.StaticMeshComponent, mobility=FIJO, static_mesh=forma,
                           relative_location=punto(*centro), relative_rotation=giro or unreal.Rotator(),
                           relative_scale3d=unreal.Vector(medida[2], medida[0], medida[1]))
        parte.set_material(0, material)
        if not choca:
            parte.set_collision_profile_name("NoCollision")
        return parte

    def rueda(self, numero, x, z, radio, ancho):
        self.malla("Rueda%d" % numero, CILINDRO, (x, radio, z), (radio * 2, ancho, radio * 2), GOMA, choca=False,
                   giro=unreal.Rotator(roll=90, pitch=0, yaw=0))

    def foco(self, nombre, posicion, giro, rgb, candelas, metros, angulo, **extra):
        r, g, b = (int(v * 255) for v in rgb)
        return self.sumar(nombre, unreal.SpotLightComponent, mobility=MOVIL, relative_location=punto(*posicion),
                          relative_rotation=giro, intensity_units=unreal.LightUnits.CANDELAS, intensity=candelas,
                          attenuation_radius=metros * 100, outer_cone_angle=angulo, inner_cone_angle=angulo * 0.5,
                          light_color=unreal.Color(r=r, g=g, b=b, a=255), **extra)


def pieza(nombre, padre, armar):
    path = "/Game/Blueprints/Mapa/" + nombre
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", padre)

    def preparar(bp):
        armar(Pieza(bp))
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    return c.crear(path, unreal.Blueprint, factory, preparar).generated_class()


def armar_auto(p):
    p.malla("Base", CUBO, (0, 0.65, 0), (1.8, 0.65, 4.3), PINTABLE)
    p.malla("Vidrios", CUBO, (0, 1.2, 0.15), (1.55, 0.45, 2.2), VIDRIO)
    p.malla("Techo", CUBO, (0, 1.46, 0.15), (1.55, 0.08, 1.9), PINTABLE)
    for i, (x, z) in enumerate(((-0.82, -1.35), (0.82, -1.35), (-0.82, 1.35), (0.82, 1.35)), 1):
        p.rueda(i, x, z, 0.33, 0.22)


def armar_colectivo(p):
    p.malla("Base", CUBO, (0, 0.9, 0), (2.5, 1.2, 10.5), ROJO)
    p.malla("Ventanillas", CUBO, (0, 1.95, 0), (2.46, 0.9, 10.46), VIDRIO)
    p.malla("Techo", CUBO, (0, 2.7, 0), (2.5, 0.6, 10.5), FRANJA)
    for i, (x, z) in enumerate(((-1.15, -3.4), (1.15, -3.4), (-1.15, 3.2), (1.15, 3.2)), 1):
        p.rueda(i, x, z, 0.48, 0.3)


def armar_farol(p):
    p.malla("Palo", CILINDRO, (0, 3.75, 0), (0.16, 7.5, 0.16), METAL)
    p.malla("Brazo", CUBO, (0, 7.45, 0.9), (0.08, 0.08, 1.9), METAL, choca=False)
    p.malla("Foco", CUBO, (0, 7.37, 1.6), (0.22, 0.06, 0.6), BRILLO, choca=False).set_editor_property("component_tags", ["Foco"])
    # Sin sombras y apagándose a lo lejos: son muchos.
    p.foco("Luz", (0, 7.3, 1.6), unreal.Rotator(roll=0, pitch=-90, yaw=0), (1, 0.7, 0.4), 900, 18, 66,
           cast_shadows=False, max_draw_distance=12000, max_distance_fade_range=2000)


def armar_obelisco(p):
    p.sumar("Cuerpo", unreal.StaticMeshComponent, mobility=FIJO, static_mesh=importar_obelisco())
    for i, (x, z, yaw) in enumerate(((0, 11, 0), (11, 0, -90), (0, -11, 180), (-11, 0, 90)), 1):
        p.foco("Reflector%d" % i, (x, 0.3, z), unreal.Rotator(roll=0, pitch=56, yaw=yaw), (1, 0.9, 0.75), 3500, 90, 48,
               cast_shadows=False)


class Planta(Grupo):
    """Igual que Grupo, pero las cajas quedan adentro de un Blueprint en lugar de sueltas en el mapa."""

    def __init__(self, p, y=0, z=0):
        super().__init__("", "", 0, y, z)
        self.p = p

    def caja(self, nombre, centro, medida, material, inclinacion=0):
        """Con `inclinacion` (grados) sube hacia +X."""
        x, y, z = (a + b for a, b in zip(centro, self.origen))
        return self.p.malla(nombre, CUBO, (x, y, z), medida, material, giro=unreal.Rotator(roll=-inclinacion, pitch=0, yaw=0))

    def paredes(self, piso, ancho, fondo, alto, huecos, material, g=0.3):
        self.pared("Frente%s_" % piso, ancho, alto, g, huecos, material, z=fondo / 2 - g / 2)
        self.pared("Fondo%s_" % piso, ancho, alto, g, (), material, z=-fondo / 2 + g / 2)
        self.pared("Oeste%s_" % piso, fondo - 2 * g, alto, g, (), material, x=-ancho / 2 + g / 2)
        self.pared("Este%s_" % piso, fondo - 2 * g, alto, g, (), material, x=ancho / 2 - g / 2)

    def losa(self, nombre, ancho, fondo, desde, hasta, material, hueco=None):
        """Piso o techo entero, o con un hueco (x1, x2, z1, z2) para la escalera."""
        x1, x2, z1, z2 = hueco or (ancho / 2, ancho / 2, -fondo / 2, fondo / 2)
        tramos = ((-ancho / 2, x1, -fondo / 2, fondo / 2), (x2, ancho / 2, -fondo / 2, fondo / 2),
                  (x1, x2, -fondo / 2, z1), (x1, x2, z2, fondo / 2))
        for i, (a, b, d, e) in enumerate(tramos, 1):
            if b - a > 0.001 and e - d > 0.001:
                self.caja("%s%d" % (nombre, i), ((a + b) / 2, (desde + hasta) / 2, (d + e) / 2), (b - a, hasta - desde, e - d), material)


# En las dos piezas el origen está en la vereda, en el medio del frente; el fondo va hacia -Z.

def armar_local(p):
    l = Planta(p, z=-6)
    l.paredes("", 10, 12, 3.7, ((2.7, 1.8, 0, 2.6), (-1.9, 4, 0.95, 2.55)), PARED_LOCAL)
    l.losa("Techo", 10, 12, 3.7, 4, PARED_LOCAL)
    l.losa("Piso", 10, 12, -0.1, 0.1, BALDOSA)
    l.caja("Mostrador", (-2, 0.6, -1), (3.6, 1, 0.6), MUEBLE)
    l.caja("Estante1", (-4.35, 1.05, 2.8), (0.6, 1.9, 3.6), MUEBLE)
    l.caja("Estante2", (0, 0.85, 2.4), (2.4, 1.5, 0.7), MUEBLE)


def armar_edificio_subible(p):
    """Tres plantas de 4 m. Encima va la fachada lisa, desde los 12 m."""
    ventanas = tuple((x, 2.4, 1, 2.5) for x in (-6, 0, 6))
    huecos = ((-6.2, -2, -5.7, -3.8), (2.8, 7, -5.7, -3.8))
    for piso, frente_piso in enumerate((((4, 2.2, 0, 2.7), (-4, 4, 0.95, 2.55)), ventanas, ventanas)):
        l = Planta(p, y=4 * piso, z=-6)
        l.paredes(piso, 20, 12, 3.7, frente_piso, PARED_HOTEL)
        l.losa("Techo%d_" % piso, 20, 12, 3.7, 4, PARED_HOTEL, huecos[piso] if piso < 2 else None)
        l.caja("Tabique%d" % piso, (-1.6, 1.85, 3), (0.2, 3.7, 5.5), PARED_HOTEL)
    l = Planta(p, z=-6)
    l.losa("Piso", 20, 12, -0.1, 0.1, BALDOSA)
    for i, (x, y) in enumerate(((0, 0), (9, 4)), 1):
        l.caja("Escalera%d" % i, (x - 4.9445, y + 1.9168, -4.75), (7.2111, 0.2, 1.8), ESCALERA, 33.69)
        l.caja("Pasamanos%d" % i, (x - 5.1941, y + 2.2912, -3.8), (7.2111, 0.9, 0.1), ESCALERA, 33.69)
        l.caja("Baranda%d" % i, (x - 4.1, y + 4.5, -3.7), (4.2, 1, 0.1), ESCALERA)
    l.caja("Recepcion", (1.5, 0.65, 0), (2.6, 1.1, 0.7), MUEBLE)
    l.caja("Escritorio1", (-6, 4.4, 2.5), (1.8, 0.8, 0.9), MUEBLE)
    l.caja("Escritorio2", (4, 8.4, 2.5), (1.8, 0.8, 0.9), MUEBLE)


BP_LOCAL = pieza("BP_Local", unreal.Actor, armar_local)
BP_EDIFICIO = pieza("BP_EdificioSubible", unreal.Actor, armar_edificio_subible)
BP_CARTEL = c.blueprint("Mapa/BP_Cartel", unreal.ShopSign, lambda x: poner(x, lit_material=CARTEL, unlit_material=CARTEL_APAGADO))
BP_AUTO = pieza("BP_Auto", unreal.PaintedProp, armar_auto)
BP_COLECTIVO = pieza("BP_Colectivo", unreal.Actor, armar_colectivo)
BP_FAROL = pieza("BP_Farol", unreal.StreetLamp, armar_farol)
BP_OBELISCO = pieza("BP_Obelisco", unreal.Actor, armar_obelisco)
BP_RAID = c.blueprint("BP_RaidCentro", c.BP_RAID, lambda r: poner(r, duration_seconds=600))


# --- Datos del mapa ---

# Alto y color de los edificios de cada cuadra, desde el Obelisco hacia afuera. Todos miden 20 x 12 m.
CUADRAS = {
    "AvenidaNorteEste": ((34, .34, .31, .27), (42, .22, .21, .22), (30, .29, .28, .27), (42, .30, .29, .26), (42, .30, .27, .23)),
    "AvenidaNorteOeste": ((26, .32, .32, .29), (46, .36, .35, .35), (30, .26, .24, .25), (22, .37, .37, .32), (30, .38, .35, .37)),
    "AvenidaSurEste": ((34, .23, .21, .20), (22, .27, .26, .26), (38, .22, .21, .18), (46, .26, .23, .20), (38, .40, .38, .36)),
    "AvenidaSurOeste": ((38, .40, .38, .34), (42, .37, .36, .29), (38, .36, .32, .30), (42, .34, .31, .28), (38, .42, .38, .39)),
    "CorrientesEsteNorte": ((26, .25, .24, .24), (46, .35, .34, .33), (22, .39, .35, .38), (30, .31, .29, .31), (38, .37, .34, .33)),
    "CorrientesEsteSur": ((22, .31, .28, .26), (30, .38, .35, .31), (38, .38, .33, .36), (46, .31, .28, .29), (38, .37, .34, .30)),
    "CorrientesOesteNorte": ((46, .30, .28, .29), (30, .25, .23, .23), (30, .23, .22, .22), (30, .41, .41, .37), (22, .23, .21, .22)),
    "CorrientesOesteSur": ((30, .34, .34, .29), (30, .32, .29, .31), (42, .33, .32, .25), (34, .25, .24, .24), (38, .40, .36, .37)),
}

# Carteles, por cuadra y número de edificio. El tipo dice qué hay en la planta baja: un local al que se entra, un
# edificio al que se sube o nada (persianas). Sin color, el cartel no anda.
CARTEL_ROJO, CARTEL_AMBAR, CARTEL_VERDE, CARTEL_AZUL, CARTEL_ROSA = (
    (255, 64, 51), (255, 191, 64), (77, 255, 128), (89, 153, 255), (255, 102, 204))
COMERCIOS = {
    ("AvenidaNorteEste", 1): ("local", "FARMACIA", CARTEL_ROJO),
    ("AvenidaNorteEste", 3): ("edificio", "HOTEL CENTRAL", CARTEL_AMBAR),
    ("AvenidaNorteEste", 5): ("local", "KIOSCO", CARTEL_VERDE),
    ("AvenidaNorteOeste", 1): (None, "TEATRO", CARTEL_ROJO),
    ("AvenidaNorteOeste", 2): ("local", "PIZZERÍA", CARTEL_AZUL),
    ("AvenidaNorteOeste", 3): (None, "HOTEL", None),
    ("AvenidaNorteOeste", 5): (None, "GALERÍA", None),
    ("AvenidaSurEste", 1): (None, "CINE", None),
    ("AvenidaSurEste", 2): ("local", "JOYERÍA", CARTEL_AMBAR),
    ("AvenidaSurEste", 3): (None, "BANCO", CARTEL_ROSA),
    ("AvenidaSurEste", 5): ("local", "LIBRERÍA", CARTEL_ROSA),
    ("AvenidaSurOeste", 1): ("local", "CASA DE CAMBIO", CARTEL_ROJO),
    ("AvenidaSurOeste", 3): (None, "ZAPATERÍA", None),
    ("AvenidaSurOeste", 4): ("local", "ELECTRÓNICA", CARTEL_VERDE),
    ("AvenidaSurOeste", 5): (None, "SASTRERÍA", None),
    ("CorrientesEsteNorte", 1): (None, "PARRILLA", None),
    ("CorrientesEsteNorte", 2): ("local", "ALMACÉN", CARTEL_AZUL),
    ("CorrientesEsteNorte", 3): (None, "LOTERÍA", CARTEL_AMBAR),
    ("CorrientesEsteNorte", 4): ("local", "FERRETERÍA", CARTEL_AMBAR),
    ("CorrientesEsteNorte", 5): (None, "PELUQUERÍA", None),
    ("CorrientesEsteSur", 1): ("local", "CAFÉ", CARTEL_ROSA),
    ("CorrientesOesteNorte", 3): ("local", "DISQUERÍA", CARTEL_ROJO),
    ("CorrientesOesteSur", 2): ("edificio", "PENSIÓN", CARTEL_AMBAR),
    ("CorrientesOesteSur", 4): ("local", "PANADERÍA", CARTEL_VERDE),
}

BLANCO, BORDO, AZUL, NEGRO, TAXI, GRIS, VERDE, REMIS = (
    (.5, .5, .48), (.4, .07, .06), (.08, .1, .2), (.06, .06, .07), (.75, .6, .08), (.35, .36, .38), (.2, .27, .2), (.08, .22, .12))

# Estacionados junto al cordón: distancia al Obelisco, desvío en grados y color.
ESTACIONADOS = {
    "AvenidaNorteOeste": ((52.6, -3, BLANCO), (60.1, -1, AZUL), (76.1, -1, TAXI), (83.4, 3, GRIS), (108.6, -2, NEGRO)),
    "AvenidaNorteEste": ((28.2, 3, GRIS), (35.1, 2, NEGRO), (43.1, -1, NEGRO), (52.6, 1, TAXI), (76.9, 3, GRIS),
                         (83.0, -1, BLANCO), (99.5, -1, GRIS), (108.8, 0, AZUL)),
    "AvenidaSurOeste": ((27.1, 2, AZUL), (51.6, 2, NEGRO), (75.1, 3, AZUL), (84.4, -1, BLANCO), (92.9, -4, NEGRO), (108.1, 1, GRIS)),
    "AvenidaSurEste": ((43.4, -4, AZUL), (60.7, 1, NEGRO), (68.4, 1, AZUL), (107.6, 0, BORDO)),
    "CorrientesOesteNorte": ((35.1, 0, BLANCO), (51.9, 0, BORDO), (69.0, -3, NEGRO), (76.3, 0, AZUL), (100.2, 1, BORDO)),
    "CorrientesOesteSur": ((51.9, 0, BLANCO), (67.7, 2, TAXI), (76.9, -4, AZUL), (91.5, 0, BLANCO)),
    "CorrientesEsteNorte": ((27.4, 1, BORDO), (52.1, -3, BORDO), (59.6, 0, NEGRO)),
    "CorrientesEsteSur": ((28.5, -2, TAXI), (36.4, 2, NEGRO), (43.3, 3, GRIS), (68.8, -1, TAXI), (84.4, 4, BORDO)),
}

# Cruzados, volcados (roll 180) o de costado (roll -90): x, y, z, roll, yaw y color.
CHOCADOS = (
    (2.5, 1.5, -34, 180, -35, BLANCO), (-3, .9, -71, -90, -70, BLANCO), (4, 0, -88, 0, 20, AZUL),
    (-2.5, 1.5, 44, 180, 60, BLANCO), (3, .9, 79, -90, -25, VERDE), (-4, 0, 96, 0, -50, VERDE),
    (47, 1.5, 1, 180, -15, AZUL), (83, 0, -1, 0, -110, VERDE), (-38, .9, -1.5, -90, -60, NEGRO),
    (-88, 1.5, 1, 180, -30, GRIS), (13, 0, 13, 0, -40, NEGRO), (-14, 1.5, -9, 180, 30, AZUL))

COLECTIVOS = ((-3.27, -52.1, -24), (62, .5, -70), (-62, -1, -97), (3, 60, 18))  # x, z, yaw

# Distancia al Obelisco de cada farol y si anda.
FAROLES = {
    "AvenidaNorteOeste": ((30, 1), (55, 0), (80, 1), (105, 0)),
    "AvenidaNorteEste": ((42, 1), (67, 0), (92, 1), (117, 1)),
    "AvenidaSurOeste": ((30, 1), (55, 1), (80, 1), (105, 1)),
    "AvenidaSurEste": ((42, 1), (67, 1), (92, 0), (117, 1)),
    "CorrientesOesteNorte": ((30, 0), (55, 1), (80, 0), (105, 0)),
    "CorrientesOesteSur": ((42, 1), (67, 0), (92, 0), (117, 1)),
    "CorrientesEsteNorte": ((30, 1), (55, 0), (80, 0), (105, 1)),
    "CorrientesEsteSur": ((42, 1), (67, 1), (92, 0), (117, 1)),
}

# Nombre: x, y, z, cuántos zombies y hasta dónde deambulan (metros). Son 36 en total.
HORDAS = {
    "Obelisco": (12, .1, -13, 5, 20), "AvenidaNorte": (-6, .1, -62, 4, 22), "SalidaNorte": (5, .1, -98, 4, 16),
    "AvenidaSur": (5, .1, 52, 4, 20), "CorrientesEste": (52, .1, 3, 4, 22), "FondoEste": (98, .1, 2, 4, 20),
    "CorrientesOeste": (-52, .1, 3, 4, 22), "SalidaOeste": (-94, .1, -2, 3, 16),
    "Hotel": (20, .1, -68, 2, 8), "Pension": (-52, .1, 16, 2, 8),
}

# x, y, z y giro (yaw). El frente del contenedor mira hacia donde apunta el giro.
CONTENEDORES = {
    "Heladera": (
        (25.2, 0.1, -33.8, -90), (15.2, 4, -63.1, 0), (25.2, 0.1, -113.8, -90), (-25.2, 0.1, -50.2, 90),
        (50.2, 0.1, -21.2, 180), (33.8, 0.1, 21.2, 0), (-60.9, 4, 11.2, 90), (-90.2, 0.1, 21.2, 0)),
    "Cajon": (
        (25.2, 0.1, -40, -90), (19, 4, -81.2, 180), (16.5, 8, -81.2, 180), (25.2, 0.1, -120, -90),
        (-25.2, 0.1, -44, 90), (25.2, 0.1, 44, -90), (25.2, 0.1, 110.2, -90), (-25.2, 0.1, 40, 90),
        (-25.2, 0.1, 93.8, 90), (-25.2, 0.1, 100, 90), (44, 0.1, -21.2, 180), (90.2, 0.1, -21.2, 180),
        (84, 0.1, -21.2, 180), (40, 0.1, 21.2, 0), (-73.8, 0.1, -21.2, 180), (-42.8, 4, 15, -90),
        (-42.8, 8, 12.5, -90), (-84, 0.1, 21.2, 0)),
    "Mochila": (
        (16, 0.1, -80.5, 180), (25.2, 0.1, 104, -90), (-80, 0.1, -21.2, 180), (-43.5, 0.1, 12, -90),
        (5.5, 0, -36, -40), (1.5, 0, -47, 70), (12, 0.08, -104, 160), (6, 0, 82, -130),
        (110, 0.08, 7.5, -20), (-64, 0, 2.6, -75), (5, 0.08, 5, -45)),
    "CajaFuerte": (
        (22, 8, -81, 180), (25.2, 0.1, 50.2, -90), (-25.2, 0.1, 33.8, 90), (-43, 8, 18, -90)),
}


def lugar(cuadra, distancia, avenida, corrientes):
    """Punto (x, z) de una cuadra a esa distancia del Obelisco y apartado del eje de la calle."""
    if cuadra.startswith("Avenida"):
        return avenida * (1 if cuadra.endswith("Este") else -1), distancia * (-1 if "Norte" in cuadra else 1)
    return distancia * (1 if "Este" in cuadra else -1), corrientes * (-1 if cuadra.endswith("Norte") else 1)


# Hacia dónde mira la vereda (frente a la calle) y hacia dónde va el tránsito.
def frente(cuadra):
    if cuadra.startswith("Avenida"):
        return 90 if cuadra.endswith("Este") else -90
    return 0 if cuadra.endswith("Norte") else 180


def mano(cuadra):
    if cuadra.startswith("Avenida"):
        return 0 if cuadra.endswith("Este") else 180
    return 90 if cuadra.endswith("Norte") else -90


# --- Armado ---

def giro(yaw, roll=0):
    return unreal.Rotator(roll=roll, pitch=0, yaw=yaw)


def fachada(caja, rgb):
    tono = lineal(*rgb)
    caja.static_mesh_component.set_material(0, FACHADA)
    caja.static_mesh_component.set_default_custom_primitive_data_vector3(0, unreal.Vector(tono.r, tono.g, tono.b))


def auto(nombre, x, y, z, yaw, rgb, roll=0, carpeta="Mapa/Autos"):
    agregar(BP_AUTO, nombre, carpeta, punto(x, y, z), giro(yaw, roll)).set_editor_property("color", lineal(*rgb))


def armar_calles():
    suelo = Grupo("", "Mapa/Suelo")
    suelo.caja("Asfalto", (0, -0.25, 0), (270, 0.5, 270), ASFALTO)
    suelo.caja("Plazoleta", (0, 0.04, 0), (16, 0.08, 16), PASTO)
    for norte in (-1, 1):
        for este in (-1, 1):
            nombre = "Vereda%s%s" % ("Norte" if norte < 0 else "Sur", "Este" if este > 0 else "Oeste")
            suelo.caja(nombre + "Avenida", (17.5 * este, 0.04, 71.5 * norte), (17, 0.08, 105), VEREDA)
            suelo.caja(nombre + "Corrientes", (71.5 * este, 0.04, 12.5 * norte), (105, 0.08, 13), VEREDA)
    numero = 1
    for distancia in range(30, 111, 10):
        for lado in (-1, 1):
            for nombre, centro, medida in (("Avenida", (0, 0.005, distancia * lado), (0.2, 0.02, 4)),
                                           ("Corrientes", (distancia * lado, 0.005, 0), (4, 0.02, 0.2))):
                linea = suelo.caja("Linea%s%d" % (nombre, numero), centro, medida, PINTURA)
                linea.set_folder_path("Mapa/Suelo/Lineas")
                linea.static_mesh_component.set_collision_profile_name("NoCollision")
            numero += 1


def armar_edificios():
    for cuadra, edificios in CUADRAS.items():
        for i, (alto, *rgb) in enumerate(edificios, 1):
            tipo, texto, tinta = COMERCIOS.get((cuadra, i), (None, None, None))
            x, z = lugar(cuadra, 12 + 20 * i, 14, 10)  # El medio del frente, sobre la vereda.
            carpeta = "Mapa/Edificios/" + cuadra
            nombre = "%s_%d" % (cuadra, i)
            g = Grupo(nombre, carpeta, x, 0, z, -frente(cuadra))

            def en_el_frente(clase, que, corrido, altura=0, afuera=0):
                rad = math.radians(g.giro)
                return agregar(clase, "%s_%s" % (que, nombre), carpeta,
                               punto(x + math.cos(rad) * corrido + math.sin(rad) * afuera, altura,
                                     z - math.sin(rad) * corrido + math.cos(rad) * afuera), giro(frente(cuadra)))

            desde = {"local": 4, "edificio": 12}.get(tipo, 0)
            fachada(g.caja("Fachada", (0, (desde + alto) / 2, -6), (20, alto - desde, 12), FACHADA), rgb)
            if tipo == "local":
                fachada(g.caja("Base", (5, 2, -6), (10, 4, 12), FACHADA), rgb)
                en_el_frente(BP_LOCAL, "Local", -5)
            elif tipo == "edificio":
                en_el_frente(BP_EDIFICIO, "Subible", 0)
            if texto:
                cartel = en_el_frente(BP_CARTEL, "Cartel", {"local": -5, "edificio": 4}.get(tipo, 0), 3.35, 0.05)
                r, v, a = tinta or (128, 120, 102)
                poner(cartel, text=texto, color=unreal.Color(r=r, g=v, b=a, a=255), lit=tinta is not None)


def armar_limites():
    limite = Grupo("", "Mapa/Limites")
    for nombre, x, z in (("Norte", 0, -1), ("Sur", 0, 1), ("Oeste", -1, 0), ("Este", 1, 0)):
        largo, fondo = (30, 52) if z else (22, 44)
        limite.caja("Valla" + nombre, (122 * x, 2.5, 122 * z), (largo, 5, 0.6) if z else (0.6, 5, largo), VALLA)
        fachada(limite.caja("Fondo" + nombre, (140 * x, 17, 140 * z), (fondo, 34, 8) if z else (8, 34, fondo), FACHADA), (.25, .24, .24))


def poner_piezas():
    agregar(BP_OBELISCO, "Obelisco", "Mapa", punto(0, 0, 0))
    for cuadra, faroles in FAROLES.items():
        for i, (distancia, anda) in enumerate(faroles, 1):
            x, z = lugar(cuadra, distancia, 9.7, 6.7)
            farol = agregar(BP_FAROL, "Farol_%s%d" % (cuadra, i), "Mapa/Faroles", punto(x, 0, z), giro(frente(cuadra)))
            farol.set_editor_property("lit", bool(anda))
    for cuadra, autos in ESTACIONADOS.items():
        for i, (distancia, desvio, rgb) in enumerate(autos, 1):
            x, z = lugar(cuadra, distancia, 7.7, 4.8)
            auto("Auto_%s%d" % (cuadra, i), x, 0, z, mano(cuadra) + desvio, rgb)
    for i, (x, y, z, roll, yaw, rgb) in enumerate(CHOCADOS, 1):
        auto("Auto_Chocado%d" % i, x, y, z, yaw, rgb, roll)
    for i, (x, z, yaw) in enumerate(COLECTIVOS, 1):
        agregar(BP_COLECTIVO, "Colectivo%d" % i, "Mapa/Autos", punto(x, 0, z), giro(yaw))


def armar_noche():
    luna = agregar(unreal.DirectionalLight, "Luna", "Mapa/Ambiente", unreal.Vector(0, 0, 9000), unreal.Rotator(roll=0, pitch=-55, yaw=145))
    luz_luna = luna.get_component_by_class(unreal.DirectionalLightComponent)
    luz_luna.set_mobility(MOVIL)
    poner(luz_luna, intensity=1.0, light_color=unreal.Color(r=153, g=184, b=255, a=255), atmosphere_sun_light=True)
    agregar(unreal.SkyAtmosphere, "Atmosfera", "Mapa/Ambiente", unreal.Vector())
    cielo = agregar(unreal.SkyLight, "LuzDelCielo", "Mapa/Ambiente", unreal.Vector(0, 0, 9000))
    luz_cielo = cielo.get_component_by_class(unreal.SkyLightComponent)
    luz_cielo.set_mobility(MOVIL)
    poner(luz_cielo, real_time_capture=True, intensity=16.0, light_color=unreal.Color(r=255, g=215, b=150, a=255))
    niebla = agregar(unreal.ExponentialHeightFog, "Niebla", "Mapa/Ambiente", unreal.Vector(0, 0, 0))
    poner(niebla.get_component_by_class(unreal.ExponentialHeightFogComponent), fog_density=0.02)
    imagen = agregar(unreal.PostProcessVolume, "Imagen", "Mapa/Ambiente", unreal.Vector())
    imagen.set_editor_property("unbound", True)
    ajustes = imagen.get_editor_property("settings")
    # Exposición fija: la noche queda oscura aunque se mire una pared negra.
    poner(ajustes, override_auto_exposure_min_brightness=True, auto_exposure_min_brightness=0.5,
          override_auto_exposure_max_brightness=True, auto_exposure_max_brightness=0.5)
    imagen.set_editor_property("settings", ajustes)


def poner_juego():
    navegacion = agregar(unreal.NavMeshBoundsVolume, "Navegacion", "Juego", unreal.Vector(0, 0, 600))
    navegacion.set_actor_scale3d(unreal.Vector(124, 124, 6.5))
    agregar(unreal.PlayerStart, "Inicio", "Juego", punto(0, 0.95, 117))
    for nombre, titulo, x, z, ax, az, yaw in (
            ("Norte", "Remís de Don Carlos (9 de Julio norte)", 0, -116, 2, -116, 0),
            ("Oeste", "Flete de Marta (Corrientes oeste)", -116, 0, -116, -2, -90)):
        agregar(c.BP_SALIDA, "Salida_" + nombre, "Juego", punto(x, 1.5, z)).set_editor_property("display_name", titulo)
        auto("Salida_%s_Auto" % nombre, ax, 0, az, yaw, REMIS, carpeta="Juego")
        c.luz("Salida_%s_Luz" % nombre, x, 2.5, z, (0.3, 1, 0.4), 40, 11, False)


def guardar():
    # Ver poner_contenedores en crear_contenido.py: la malla vacía no se tiene que guardar.
    for actor in c.actores.get_all_level_actors():
        if isinstance(actor, unreal.RecastNavMesh):
            c.actores.destroy_actor(actor)
    niveles.save_current_level()


def poner_raid():
    for nombre, (x, y, z, cantidad, radio) in HORDAS.items():
        horda = agregar(c.BP_HORDA, "Horda_" + nombre, "Juego/Hordas", punto(x, y, z))
        poner(horda, count=cantidad, roam_radius=radio * 100)
    clases = {"Heladera": c.BP_HELADERA, "Cajon": c.BP_CAJON, "Mochila": c.BP_MOCHILA, "CajaFuerte": c.BP_CAJA_FUERTE}
    for tipo, lugares in CONTENEDORES.items():
        for i, (x, y, z, yaw) in enumerate(lugares, 1):
            agregar(clases[tipo], "%s%d" % (tipo, i), "Contenedores", punto(x, y, z), giro(yaw))


def poner_fachadas(todos):
    """El mapa del primer paso tenía volúmenes lisos: los cambia por los edificios."""
    for actor in todos:
        if str(actor.get_folder_path()).startswith("Mapa/Edificios"):
            c.actores.destroy_actor(actor)
        elif actor.get_actor_label().startswith("Fondo"):
            actor.static_mesh_component.set_material(0, FACHADA)
    armar_edificios()


def completar():
    """Suma lo que le falte a un mapa hecho en un paso anterior. Lo demás no se toca."""
    niveles.load_level(MAPA)
    todos = c.actores.get_all_level_actors()

    def hay(clase):
        return any(isinstance(a, clase) for a in todos)
    faltan_fachadas, falta_raid = not hay(unreal.ShopSign), not hay(unreal.Horde) and not hay(unreal.LootContainer)
    if faltan_fachadas:
        poner_fachadas(todos)
    if falta_raid:
        poner_raid()
    if faltan_fachadas or falta_raid:
        guardar()
        unreal.log("ZC completado " + MAPA)


if lib.does_asset_exist(MAPA):
    completar()
else:
    niveles.new_level(MAPA)
    armar_calles()
    armar_edificios()
    armar_limites()
    poner_piezas()
    armar_noche()
    poner_juego()
    poner_raid()
    mundo = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    mundo.get_world_settings().set_editor_property("default_game_mode", BP_RAID)
    guardar()
    unreal.log("ZC creado " + MAPA)
unreal.log("ZC centro listo")
