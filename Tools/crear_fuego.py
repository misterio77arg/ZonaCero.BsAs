"""Creó el humo y las chispas del menú y de la pantalla de mapas. Lo que ya existe no lo toca.

M_Fuego es el dibujo; MI_Fuego tiene los valores para ajustar. En cada pantalla es una imagen que se llama "Fuego".
Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo>
"""
import unreal

lib = unreal.EditorAssetLibrary
mat = unreal.MaterialEditingLibrary
umg = unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
MATERIAL, INSTANCIA = "/Game/Materials/M_Fuego", "/Game/Materials/MI_Fuego"
VALORES = {"Humo": 1.3, "AltoHumo": 0.75, "Chispas": 0.5, "BrilloChispas": 1.0, "Resplandor": 0.6, "Velocidad": 1.0}

CODIGO = """
struct FRuido
{
    float Azar(float2 p)
    {
        float3 q = frac(float3(p.xyx) * 0.1031);
        q += dot(q, q.yzx + 33.33);
        return frac((q.x + q.y) * q.z);
    }
    float Suave(float2 p)
    {
        float2 i = floor(p), f = frac(p);
        f = f * f * (3 - 2 * f);
        return lerp(lerp(Azar(i), Azar(i + float2(1, 0)), f.x), lerp(Azar(i + float2(0, 1)), Azar(i + float2(1, 1)), f.x), f.y);
    }
    float Nube(float2 p)
    {
        float total = 0, peso = 0.5;
        for (int k = 0; k < 5; k++)
        {
            total += Suave(p) * peso;
            p = float2(p.x * 1.6 - p.y * 1.2, p.x * 1.2 + p.y * 1.6) + 17.3;
            peso *= 0.5;
        }
        return total;
    }
};
FRuido R;
float t = Tiempo * Velocidad;
// Ancho sobre alto de la pantalla, para que nada salga estirado.
float ancho = abs(ddy(UV.y)) / max(abs(ddx(UV.x)), 1e-6);
float2 p = float2(UV.x * ancho, UV.y);
float alto = 1 - UV.y; // 0 abajo, 1 arriba

// Humo: dos nubes que suben, una deformada por la otra.
float2 q = p * 2.4 + float2(sin(t * 0.13) * 0.3, t * 0.3);
float vuelta = R.Nube(q * 1.3 + float2(t * 0.06, t * 0.12));
float nube = smoothstep(0.32, 0.75, R.Nube(q + vuelta * 1.8));
float hilos = smoothstep(0.3, 0.7, R.Nube(q * 2.3 + vuelta * 2.5 + float2(0, t * 0.25)));
float borde = AltoHumo * (0.65 + 0.6 * R.Suave(float2(p.x * 1.7, t * 0.2)));
float humo = saturate(nube * (0.3 + 0.7 * hilos) * Humo * smoothstep(borde, 0, alto) * 1.1);

// El fuego no se ve: solo la luz que le pega al humo desde abajo, y que tiembla.
float temblor = 0.75 + 0.35 * R.Suave(float2(t * 3.5, p.x * 1.5));
float luz = exp(-alto * 11) * temblor * Resplandor;
float3 colorHumo = float3(0.022, 0.02, 0.019) * (0.4 + 1.2 * hilos) + float3(0.8, 0.13, 0.015) * luz * (0.1 + 0.9 * hilos * nube);
float cubre = saturate(humo + luz * 0.35);

// Chispas: tres capas, de lejos a cerca. Cada columna sube a su velocidad.
float3 brillo = 0;
for (int c = 0; c < 3; c++)
{
    float escala = 30 - c * 8;
    float2 g = p * escala;
    g.x += sin(p.y * 5 + t * 0.7 + c * 2) * 0.6;
    float columna = floor(g.x);
    g.y += t * (1.6 + c * 0.5) * (0.6 + 0.9 * R.Azar(float2(columna, c * 7 + 3))) + R.Azar(float2(columna, c + 50)) * 40;
    float2 celda = floor(g);
    float a = R.Azar(celda + c * 31), b = R.Azar(celda + c * 57 + 11);
    float2 centro = float2(0.3 + 0.4 * b + sin(t * 2.5 + a * 40) * 0.12, 0.3 + 0.4 * R.Azar(celda + 91));
    float2 d = (frac(g) - centro) * float2(1, 0.65);
    float radio = 0.025 + 0.035 * b;
    float punto = smoothstep(radio, radio * 0.3, length(d)) + 0.3 * smoothstep(radio * 3.5, 0, length(d));
    float vida = smoothstep(0.35 + 0.65 * a / max(Chispas, 0.01), 0, alto); // Se apagan al subir, cada una a su altura.
    float titila = 0.6 + 0.4 * sin(t * (6 + 9 * b) + a * 60);
    brillo += lerp(float3(1, 0.1, 0.01), float3(1, 0.36, 0.07), b) * punto * vida * titila * step(a, Chispas);
}
brillo *= BrilloChispas;
float chispa = saturate(max(brillo.r, brillo.g));
float opaco = 1 - (1 - cubre) * (1 - chispa);
float3 color = lerp(colorHumo * cubre, brillo / max(chispa, 1e-4), chispa) / max(opaco, 1e-4);
return float4(color, opaco);
"""


def crear_material():
    m = herramientas.create_asset("M_Fuego", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    dibujo = mat.create_material_expression(m, unreal.MaterialExpressionCustom, -300, 0)
    entradas = []
    for nombre in ["UV", "Tiempo"] + list(VALORES):
        entrada = unreal.CustomInput()
        entrada.set_editor_property("input_name", nombre)
        entradas.append(entrada)
    dibujo.set_editor_property("inputs", entradas)
    dibujo.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    dibujo.set_editor_property("description", "Humo y chispas")
    dibujo.set_editor_property("code", CODIGO)

    def unir(origen, destino):
        if not mat.connect_material_expressions(origen, "", dibujo, destino):
            raise RuntimeError("No se pudo conectar " + destino)

    unir(mat.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -800, -200), "UV")
    unir(mat.create_material_expression(m, unreal.MaterialExpressionTime, -800, -100), "Tiempo")
    for indice, (nombre, valor) in enumerate(VALORES.items()):
        numero = mat.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -800, indice * 90)
        numero.set_editor_property("parameter_name", nombre)
        numero.set_editor_property("default_value", valor)
        unir(numero, nombre)
    for canales, propiedad, y in (("rgb", unreal.MaterialProperty.MP_EMISSIVE_COLOR, 0), ("a", unreal.MaterialProperty.MP_OPACITY, 150)):
        mascara = mat.create_material_expression(m, unreal.MaterialExpressionComponentMask, 0, y)
        for canal in "rgba":
            mascara.set_editor_property(canal, canal in canales)
        mat.connect_material_expressions(dibujo, "", mascara, "")
        if not mat.connect_material_property(mascara, "", propiedad):
            raise RuntimeError("No se pudo conectar la salida")
    mat.recompile_material(m)
    lib.save_loaded_asset(m)


def crear_instancia():
    i = herramientas.create_asset("MI_Fuego", "/Game/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mat.set_material_instance_parent(i, lib.load_asset(MATERIAL))
    for nombre, valor in VALORES.items():
        mat.set_material_instance_scalar_parameter_value(i, nombre, valor)
    lib.save_loaded_asset(i)


def sumar(pantalla):
    """Entre el fondo y todo lo demás. Los botones y los textos no se tocan."""
    bp = lib.load_asset("/Game/UI/" + pantalla)

    def buscar(nombre):
        return unreal.find_object(None, "/Game/UI/%s.%s:WidgetTree.%s" % (pantalla, pantalla, nombre))

    if buscar("Fuego"):
        return
    lienzo, fondo = buscar("Lienzo"), buscar("Fondo")
    if not lienzo or not fondo:
        raise RuntimeError(pantalla + " no tiene Lienzo o Fondo")
    info = umg.create_and_add_widget(bp, unreal.Image, "Fuego", lienzo)
    info.widget.set_brush_from_material(lib.load_asset(INSTANCIA))
    info.widget.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    info.slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(1, 1)))
    info.slot.set_offsets(unreal.Margin(0, 0, 0, 0))
    info.slot.set_z_order(-1)
    for atras in (fondo, buscar("SombraMenu")):
        if atras:
            atras.get_editor_property("slot").set_z_order(-2)
    if not umg.compile_widget_blueprint(bp):
        raise RuntimeError(pantalla + " no compila")
    lib.save_loaded_asset(bp, False)
    unreal.log("ZC fuego en " + pantalla)


if not lib.does_asset_exist(MATERIAL):
    crear_material()
if not lib.does_asset_exist(INSTANCIA):
    crear_instancia()
for pantalla in ("WBP_Menu", "WBP_Mapas"):
    sumar(pantalla)
unreal.log("ZC fuego listo")
