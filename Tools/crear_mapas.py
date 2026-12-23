"""Creó WBP_Mapas, la pantalla para elegir mapa. Si ya existe no la toca: se edita a mano en Unreal.

Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo>
"""
import unreal

lib = unreal.EditorAssetLibrary
WIDGET = "/Game/UI/WBP_Mapas"
FONDO = "/Game/Imagenes/1091d6e2-55e9-44e9-9681-c992c5b2d487"
umg = unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)


def crear():
    bp = umg.create_widget_blueprint("/Game/UI", "WBP_Mapas", unreal.MapScreen)

    def sumar(clase, nombre, padre=None):
        info = umg.create_and_add_widget(bp, clase, nombre, padre)
        if not info.widget:
            raise RuntimeError("No se pudo crear " + nombre)
        return info.widget, info.slot

    def ubicar(slot, x1, y1, x2, y2, izquierda, arriba, derecha, abajo, medio=(0, 0)):
        slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(x1, y1), maximum=unreal.Vector2D(x2, y2)))
        slot.set_offsets(unreal.Margin(izquierda, arriba, derecha, abajo))
        slot.set_alignment(unreal.Vector2D(*medio))

    def texto(nombre, contenido, tamano, boton):
        letras, _ = sumar(unreal.TextBlock, nombre, boton)
        letras.set_editor_property("text", contenido)
        fuente = letras.get_editor_property("font")
        fuente.set_editor_property("size", tamano)
        letras.set_editor_property("font", fuente)

    lienzo, _ = sumar(unreal.CanvasPanel, "Lienzo")
    fondo, slot = sumar(unreal.Image, "Fondo", lienzo)
    if lib.does_asset_exist(FONDO):
        fondo.set_brush_from_texture(lib.load_asset(FONDO))
    ubicar(slot, 0, 0, 1, 1, 0, 0, 0, 0)

    # Anclado a su lugar en la imagen: sigue ahí aunque cambie el tamaño de la ventana.
    boton, slot = sumar(unreal.MapButton, "BotonObelisco", lienzo)
    boton.set_editor_property("map", lib.load_asset("/Game/Maps/Centro"))
    boton.set_editor_property("background_color", unreal.LinearColor(0.35, 0.03, 0.02, 0.9))
    ubicar(slot, 0.58, 0.46, 0.58, 0.46, 0, 0, 220, 64, (0.5, 0.5))
    texto("TextoObelisco", "Obelisco", 24, boton)

    volver, slot = sumar(unreal.Button, "BackButton", lienzo)
    volver.set_editor_property("background_color", unreal.LinearColor(0.16, 0.14, 0.12, 0.95))
    ubicar(slot, 0, 1, 0, 1, 64, -64, 260, 52, (0, 1))
    texto("TextoVolver", "Volver al refugio", 16, volver)

    if not umg.compile_widget_blueprint(bp):
        raise RuntimeError("WBP_Mapas no compila")
    lib.save_loaded_asset(bp)
    unreal.log("ZC creado " + WIDGET)


if not lib.does_asset_exist(WIDGET):
    crear()
refugio = lib.load_asset("/Game/Blueprints/BP_ShelterGameMode")
valores = unreal.get_default_object(refugio.generated_class())
if not valores.get_editor_property("map_screen_class"):
    valores.set_editor_property("map_screen_class", lib.load_asset(WIDGET).generated_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(refugio)
    lib.save_loaded_asset(refugio)
    unreal.log("ZC BP_ShelterGameMode usa " + WIDGET)
unreal.log("ZC mapas listo")
