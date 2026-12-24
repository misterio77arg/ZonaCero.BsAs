"""Importó los sonidos de Tools/Audio, creó Audio/DA_Sonidos y los asignó en los Blueprints.

Solo importa lo que falta y solo llena lo que está vacío: no pisa cambios. Para volver a importar un sonido, borrarlo antes
en el editor. Los .wav los arma preparar_sonidos.py.
Uso: UnrealEditor-Cmd.exe ZonaCero.uproject -run=pythonscript -script=<ruta completa a este archivo>
"""
import glob
import os

import unreal

lib = unreal.EditorAssetLibrary
herramientas = unreal.AssetToolsHelpers.get_asset_tools()
AUDIO = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "Audio")
BUCLES = ("viento", "fuego")

for archivo in sorted(glob.glob(os.path.join(AUDIO, "*.wav"))):
    nombre = os.path.splitext(os.path.basename(archivo))[0]
    if lib.does_asset_exist("/Game/Audio/" + nombre):
        continue
    tarea = unreal.AssetImportTask()
    for clave, valor in dict(filename=archivo, destination_path="/Game/Audio", destination_name=nombre,
                             automated=True, save=False, replace_existing=False).items():
        tarea.set_editor_property(clave, valor)
    herramientas.import_asset_tasks([tarea])
    onda = lib.load_asset("/Game/Audio/" + nombre)
    if onda is None:
        raise RuntimeError("No se importó " + nombre)
    onda.set_editor_property("looping", nombre in BUCLES)
    lib.save_loaded_asset(onda, False)


def uno(nombre):
    asset = lib.load_asset("/Game/Audio/" + nombre)
    if asset is None:
        raise RuntimeError("Falta el sonido " + nombre)
    return asset


def varios(nombre):
    """nombre_1, nombre_2… todos los que haya."""
    lista = []
    while lib.does_asset_exist("/Game/Audio/%s_%d" % (nombre, len(lista) + 1)):
        lista.append(uno("%s_%d" % (nombre, len(lista) + 1)))
    if not lista:
        raise RuntimeError("Faltan los sonidos " + nombre)
    return lista


def llenar(objeto, **valores):
    """Pone cada valor solo si estaba vacío. Devuelve si cambió algo."""
    cambio = False
    for propiedad, valor in valores.items():
        actual = objeto.get_editor_property(propiedad)
        if actual is None or (isinstance(actual, unreal.Array) and len(actual) == 0):
            objeto.set_editor_property(propiedad, valor)
            cambio = True
    return cambio


def en_blueprint(nombre, partes=None, **valores):
    path = "/Game/Blueprints/" + nombre
    base = unreal.get_default_object(lib.load_blueprint_class(path))
    cambio = llenar(base, **valores)
    for parte, suyos in (partes or {}).items():
        componente = next(c for c in base.get_components_by_class(unreal.SceneComponent) if c.get_name() == parte)
        cambio = llenar(componente, **suyos) or cambio
    if cambio:
        lib.save_asset(path, False)


TABLA = "/Game/Audio/DA_Sonidos"
if not lib.does_asset_exist(TABLA):
    fabrica = unreal.DataAssetFactory()
    fabrica.set_editor_property("data_asset_class", unreal.GameSounds)
    herramientas.create_asset("DA_Sonidos", "/Game/Audio", unreal.GameSounds, fabrica)
tabla = lib.load_asset(TABLA)
if llenar(tabla, hover=uno("boton_encima"), click=uno("boton"), menu_loop=uno("fuego"), move_item=varios("mover_objeto"),
          pick_up=varios("agarrar"), drop=varios("tirar"), money=varios("plata"), extraction_tick=[uno("salida_segundo")],
          extracted=[uno("extraer")], died=[uno("morir")], siren=[uno("sirena")]):
    lib.save_loaded_asset(tabla, False)

en_blueprint("BP_Survivor", step_sounds=varios("paso"), hurt_sounds=varios("jugador_herido"), heartbeat_sound=uno("latido"), partes={
    "Flashlight": dict(click_sound=uno("linterna")),
    "Melee": dict(swing_sounds=varios("cano_aire"), flesh_sounds=varios("golpe_cuerpo"), wall_sounds=varios("golpe_pared")),
    "Firearm": dict(shot_sounds=varios("disparo"), empty_sounds=varios("gatillo"), reload_sounds=varios("recarga"))})
# El corredor y el gordo los heredan de este, con su propio tono (Voice Pitch).
en_blueprint("BP_Zombie", groan_sounds=varios("zombie_grunido"), step_sounds=varios("zombie_paso"), attack_sounds=varios("zombie_ataque"),
             spotted_sounds=varios("zombie_te_vio"), hit_sounds=varios("zombie_golpeado"), death_sounds=varios("zombie_muerte"))
for contenedor in ("Cajon", "Heladera", "CajaFuerte", "Mochila"):
    abrir = {"CajaFuerte": "abrir_caja_fuerte"}.get(contenedor, "abrir_" + contenedor.lower())
    en_blueprint("BP_" + contenedor, open_sounds=[uno(abrir)], search_sounds=varios("revolver"))
en_blueprint("BP_RaidGameMode", ambience_loop=uno("viento"), distant_sounds=varios("lejos"))
unreal.log_warning("ZC sonidos listos")
