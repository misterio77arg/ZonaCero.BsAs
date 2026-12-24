"""Creó WBP_Menu, WBP_Opciones y WBP_Pausa, y la tecla de pausa. Lo que ya existe no lo toca: se edita a mano en Unreal.

Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo>
"""
import os
import unreal

lib = unreal.EditorAssetLibrary
umg = unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
FONDO = "/Game/Imagenes/FondoMenu"
IMAGEN = r"D:\Code\AssetsAplicados\1d47bd56-92f5-40ff-b87e-280d757958fd.png"  # Solo hace falta si no está FONDO.
MARCO = "/Game/Imagenes/BtnGenericButton"
CLARO = unreal.LinearColor(1, 1, 1, 1)
GRIS = unreal.LinearColor(0.5, 0.55, 0.52, 1)
VERDE = unreal.LinearColor(0.03, 0.6, 0.2, 1)
SOMBRA = unreal.LinearColor(0.005, 0.008, 0.007, 0.8)


def importar_fondo():
    if lib.does_asset_exist(FONDO) or not os.path.exists(IMAGEN):
        return
    tarea = unreal.AssetImportTask()
    for nombre, valor in dict(filename=IMAGEN, destination_path="/Game/Imagenes", destination_name="FondoMenu",
                              automated=True, save=False).items():
        tarea.set_editor_property(nombre, valor)
    herramientas.import_asset_tasks([tarea])
    textura = lib.load_asset(FONDO)
    textura.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    lib.save_loaded_asset(textura)


def engrosar(barra):
    """La barra de fábrica mide 2 píxeles y casi no se ve."""
    estilo = barra.get_editor_property("widget_style")
    estilo.set_editor_property("bar_thickness", 8.0)
    for estado in ("normal_thumb_image", "hovered_thumb_image", "disabled_thumb_image"):
        pincel = estilo.get_editor_property(estado)
        pincel.set_editor_property("image_size", unreal.DeprecateSlateVector2D(16, 32))
        estilo.set_editor_property(estado, pincel)
    barra.set_editor_property("widget_style", estilo)


class Pantalla:
    """Arma una pantalla. Las posiciones son sobre un lienzo de 1920x1080."""

    def __init__(self, nombre, clase):
        self.nombre = nombre
        self.bp = umg.create_widget_blueprint("/Game/UI", nombre, clase)
        self.lienzo = self.sumar(unreal.CanvasPanel, "Lienzo")[0]

    def sumar(self, clase, nombre, padre=None):
        info = umg.create_and_add_widget(self.bp, clase, nombre, padre)
        if not info.widget:
            raise RuntimeError("No se pudo crear " + nombre)
        return info.widget, info.slot

    def ubicar(self, slot, ancla, x, y, ancho, alto, medio=(0, 0)):
        punto = unreal.Vector2D(*ancla)
        slot.set_anchors(unreal.Anchors(minimum=punto, maximum=punto))
        slot.set_offsets(unreal.Margin(x, y, ancho, alto))
        slot.set_alignment(unreal.Vector2D(*medio))

    def llenar(self, slot):
        slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(1, 1)))
        slot.set_offsets(unreal.Margin(0, 0, 0, 0))

    def fondo(self, brillo):
        imagen, slot = self.sumar(unreal.Image, "Fondo", self.lienzo)
        imagen.set_brush_from_texture(lib.load_asset(FONDO))
        imagen.set_editor_property("color_and_opacity", unreal.LinearColor(brillo, brillo, brillo, 1))
        self.llenar(slot)

    def sombra(self, nombre, padre, color=SOMBRA):
        imagen, slot = self.sumar(unreal.Image, nombre, padre)
        imagen.set_editor_property("color_and_opacity", color)
        return slot

    def texto(self, nombre, contenido, tamano, padre, color=CLARO, letra=None):
        letras, slot = self.sumar(unreal.TextBlock, nombre, padre)
        letras.set_editor_property("text", contenido)
        letras.set_editor_property("color_and_opacity", unreal.SlateColor(specified_color=color))
        fuente = letras.get_editor_property("font")
        fuente.set_editor_property("size", tamano)
        if letra:
            fuente.set_editor_property("letter_spacing", letra)
        letras.set_editor_property("font", fuente)
        return slot

    def boton(self, nombre, contenido, padre, tamano=20, nombre_texto=None):
        """Con el mismo marco que el botón de volver de WBP_Mapas."""
        boton, slot = self.sumar(unreal.Button, nombre, padre)
        estilo = boton.get_editor_property("widget_style")
        for estado, brillo in (("normal", 0.6), ("hovered", 1.0), ("pressed", 0.4), ("disabled", 0.2)):
            pincel = unreal.SlateBrush()
            pincel.set_editor_property("resource_object", lib.load_asset(MARCO))
            pincel.set_editor_property("draw_as", unreal.SlateBrushDrawType.IMAGE)
            pincel.set_editor_property("image_size", unreal.DeprecateSlateVector2D(300, 93))
            pincel.set_editor_property("tint_color", unreal.SlateColor(specified_color=unreal.LinearColor(brillo, brillo, brillo, 1)))
            estilo.set_editor_property(estado, pincel)
        boton.set_editor_property("widget_style", estilo)
        self.texto(nombre_texto or "Texto" + nombre, contenido, tamano, boton)
        return slot

    def guardar(self):
        if not umg.compile_widget_blueprint(self.bp):
            raise RuntimeError(self.nombre + " no compila")
        opciones = "/Game/UI/WBP_Opciones"
        if self.nombre != "WBP_Opciones":
            valores = unreal.get_default_object(self.bp.generated_class())
            valores.set_editor_property("options_screen_class", lib.load_asset(opciones).generated_class())
        lib.save_loaded_asset(self.bp, False)
        unreal.log("ZC creado " + self.nombre)


def crear_opciones():
    p = Pantalla("WBP_Opciones", unreal.OptionsScreen)
    p.fondo(0.25)
    panel, slot = p.sumar(unreal.CanvasPanel, "Panel", p.lienzo)
    p.ubicar(slot, (0.5, 0.5), 0, 0, 1000, 760, (0.5, 0.5))
    p.llenar(p.sombra("SombraPanel", panel))
    p.ubicar(p.texto("Titulo", "OPCIONES", 40, panel, letra=200), (0, 0), 70, 50, 600, 70)

    def fila(y, nombre, contenido):
        p.ubicar(p.texto("Nombre" + nombre, contenido, 20, panel, GRIS), (0, 0), 70, y + 16, 400, 40)

    def deslizador(y, nombre, contenido):
        fila(y, nombre, contenido)
        barra, slot = p.sumar(unreal.Slider, nombre + "Slider", panel)
        engrosar(barra)
        barra.set_editor_property("slider_bar_color", unreal.LinearColor(0.15, 0.2, 0.17, 1))
        barra.set_editor_property("slider_handle_color", VERDE)
        p.ubicar(slot, (0, 0), 480, y + 10, 330, 40)
        p.ubicar(p.texto(nombre + "Text", "100 %", 20, panel), (0, 0), 840, y + 16, 120, 40)

    def elegir(y, nombre, contenido, valor):
        fila(y, nombre, contenido)
        p.ubicar(p.boton(nombre + "Button", valor, panel, 18, nombre + "Text"), (0, 0), 520, y, 250, 64)

    deslizador(160, "Volume", "Volumen")
    deslizador(250, "Sensitivity", "Sensibilidad del mouse")
    elegir(335, "Quality", "Calidad de imagen", "Épica")
    elegir(425, "Fullscreen", "Pantalla completa", "Sí")
    elegir(515, "VSync", "Sincronización vertical", "No")
    p.ubicar(p.boton("BackButton", "Volver", panel), (0, 0), 70, 640, 260, 76)
    p.guardar()


def sumar_fps():
    """Agrega la fila "Mostrar FPS" a WBP_Opciones, si no la tiene: agranda el panel y baja el botón de volver."""
    def buscar(nombre):
        return unreal.find_object(None, "/Game/UI/WBP_Opciones.WBP_Opciones:WidgetTree." + nombre)

    p = Pantalla.__new__(Pantalla)
    p.nombre, p.bp = "WBP_Opciones", lib.load_asset("/Game/UI/WBP_Opciones")
    if buscar("FpsButton"):
        return
    panel, volver = buscar("Panel"), buscar("BackButton")
    if not panel or not volver:
        raise RuntimeError("WBP_Opciones no tiene Panel o BackButton")
    for elemento, propiedad in ((panel, "bottom"), (volver, "top")):
        slot = elemento.get_editor_property("slot")
        margen = slot.get_offsets()
        margen.set_editor_property(propiedad, margen.get_editor_property(propiedad) + 90)
        slot.set_offsets(margen)
    p.ubicar(p.texto("NombreFps", "Mostrar FPS", 20, panel, GRIS), (0, 0), 70, 621, 400, 40)
    p.ubicar(p.boton("FpsButton", "No", panel, 18, "FpsText"), (0, 0), 520, 605, 250, 64)
    p.guardar()


def crear_menu():
    p = Pantalla("WBP_Menu", unreal.MainMenuScreen)
    p.fondo(1)
    slot = p.sombra("SombraMenu", p.lienzo, unreal.LinearColor(0.005, 0.008, 0.007, 0.6))
    slot.set_anchors(unreal.Anchors(minimum=unreal.Vector2D(0, 0), maximum=unreal.Vector2D(0, 1)))
    slot.set_offsets(unreal.Margin(0, 0, 560, 0))
    p.ubicar(p.texto("Titulo", "ZONA CERO", 60, p.lienzo), (0, 0), 80, 120, 480, 100)
    p.ubicar(p.texto("Subtitulo", "BUENOS AIRES", 22, p.lienzo, VERDE, 600), (0, 0), 86, 215, 470, 50)
    for indice, (nombre, contenido) in enumerate((("PlayButton", "Jugar"), ("OptionsButton", "Opciones"), ("QuitButton", "Salir"))):
        p.ubicar(p.boton(nombre, contenido, p.lienzo, 24), (0, 0.5), 80, -60 + indice * 125, 340, 105)
    p.guardar()


def crear_pausa():
    p = Pantalla("WBP_Pausa", unreal.PauseScreen)
    p.llenar(p.sombra("Sombra", p.lienzo, unreal.LinearColor(0, 0, 0, 0.65)))
    p.ubicar(p.texto("Titulo", "PAUSA", 48, p.lienzo, letra=300), (0, 0.5), 80, -250, 480, 90)
    botones = (("ResumeButton", "Seguir jugando"), ("OptionsButton", "Opciones"), ("AbandonButton", "Abandonar la raid"))
    for indice, (nombre, contenido) in enumerate(botones):
        p.ubicar(p.boton(nombre, contenido, p.lienzo, 22), (0, 0.5), 80, -110 + indice * 125, 340, 105)
    panel, slot = p.sumar(unreal.CanvasPanel, "ConfirmPanel", p.lienzo)
    p.ubicar(slot, (0.5, 0.5), 60, 0, 760, 340, (0.5, 0.5))
    p.llenar(p.sombra("SombraConfirmar", panel, unreal.LinearColor(0.005, 0.008, 0.007, 0.95)))
    p.ubicar(p.texto("Pregunta", "¿Abandonar la raid?", 30, panel), (0, 0), 50, 45, 660, 50)
    p.ubicar(p.texto("Aviso", "Perdés todo lo que llevás en la mochila.", 18, panel, GRIS), (0, 0), 50, 115, 660, 40)
    p.ubicar(p.boton("ConfirmButton", "Abandonar", panel), (0, 0), 50, 210, 300, 88)
    p.ubicar(p.boton("CancelButton", "Seguir", panel), (0, 0), 410, 210, 300, 88)
    p.guardar()


def asignar(blueprint, propiedad, valor):
    """Pone un valor de fábrica en un Blueprint, si todavía no tiene."""
    bp = lib.load_asset(blueprint)
    valores = unreal.get_default_object(bp.generated_class())
    if not valores.get_editor_property(propiedad):
        valores.set_editor_property(propiedad, valor)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        lib.save_loaded_asset(bp, False)
        unreal.log("ZC %s: %s" % (blueprint, propiedad))


def crear_tecla():
    ruta = "/Game/Input/IA_Pausa"
    if not lib.does_asset_exist(ruta):
        nueva = herramientas.create_asset("IA_Pausa", "/Game/Input", unreal.InputAction, unreal.InputAction_Factory())
        nueva.set_editor_property("value_type", unreal.InputActionValueType.BOOLEAN)
        lib.save_loaded_asset(nueva)
    accion = lib.load_asset(ruta)
    contexto = lib.load_asset("/Game/Input/IMC_ZonaCero")
    datos = contexto.get_editor_property("default_key_mappings")
    lista = list(datos.get_editor_property("mappings"))
    if accion not in [m.get_editor_property("action") for m in lista]:
        for tecla in ("Escape", "P"):
            clave = unreal.Key()
            clave.import_text(tecla)
            mapeo = unreal.EnhancedActionKeyMapping()
            mapeo.set_editor_property("action", accion)
            mapeo.set_editor_property("key", clave)
            lista.append(mapeo)
        datos.set_editor_property("mappings", lista)
        contexto.set_editor_property("default_key_mappings", datos)
        lib.save_loaded_asset(contexto, False)
        unreal.log("ZC teclas de pausa")
    asignar("/Game/Blueprints/BP_Survivor", "pause_action", accion)


importar_fondo()
for nombre, crear in (("WBP_Opciones", crear_opciones), ("WBP_Menu", crear_menu), ("WBP_Pausa", crear_pausa)):
    if not lib.does_asset_exist("/Game/UI/" + nombre):
        crear()
sumar_fps()
asignar("/Game/Blueprints/BP_ShelterGameMode", "menu_screen_class", lib.load_asset("/Game/UI/WBP_Menu").generated_class())
asignar("/Game/Blueprints/BP_RaidGameMode", "pause_screen_class", lib.load_asset("/Game/UI/WBP_Pausa").generated_class())
crear_tecla()
unreal.log("ZC menu listo")
