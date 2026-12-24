"""Arma los sonidos de Tools/Audio a partir de las grabaciones originales (ver docs/SONIDOS.md): recorta, cambia el tono,
empareja el volumen y crea los bucles. La sirena, el latido y el final se generan acá.

Uso: python Tools/preparar_sonidos.py <carpeta con las grabaciones>     (necesita numpy, scipy y soundfile)
"""
import sys
from pathlib import Path

import numpy as np
import soundfile as sf
from scipy.signal import butter, fftconvolve, resample_poly, sosfilt

R = 44100
ORIGEN = Path(sys.argv[1])
SALIDA = Path(__file__).resolve().parent / "Audio"
azar = np.random.default_rng(7)


# --- Herramientas ---

def buscar(ruta):
    """"paquete/archivo", sin importar en qué subcarpeta del paquete está."""
    paquete, archivo = ruta.split("/")
    return next(p for p in sorted((ORIGEN / paquete).rglob(archivo)) if "__MACOSX" not in p.parts)


def abrir(ruta, desde=0.0, hasta=None, tono=1.0, estereo=False):
    """`tono` menor que 1 lo hace más grave y más largo."""
    a, r = sf.read(buscar(ruta), always_2d=True)
    a = a[int(desde * r):int(hasta * r) if hasta else None]
    if not estereo:
        a = a.mean(1, keepdims=True)
    return resample_poly(a, R, int(r * tono), axis=0)


def filtro(a, tipo, hz):
    return sosfilt(butter(2, hz, tipo, fs=R, output="sos"), a, axis=0)


def recortar(a, umbral=0.02):
    """Saca el silencio de las puntas, así suena apenas se lo pide."""
    fuerte = np.where(np.abs(a).max(1) > umbral * np.abs(a).max())[0]
    return a[max(fuerte[0] - 40, 0):fuerte[-1] + 400]


def puntas(a, entra=0.002, sale=0.03):
    a = a.copy()
    e, s = int(entra * R), min(int(sale * R), len(a) // 2)
    a[:e] *= np.linspace(0, 1, e)[:, None]
    a[-s:] *= np.linspace(1, 0, s)[:, None] ** 2
    return a


def volumen(a, db):
    """Lleva la parte más fuerte (ventanas de 50 ms) a ese volumen, redondeando los picos que se pasen."""
    v = int(0.05 * R)
    energia = np.convolve((a ** 2).mean(1), np.ones(v) / v, "same") if len(a) > v else np.array([(a ** 2).mean()])
    a = a * 10 ** (db / 20) / np.sqrt(energia.max())
    return np.where(np.abs(a) > 0.7, np.sign(a) * (0.7 + 0.28 * np.tanh((np.abs(a) - 0.7) / 0.28)), a)


def sumar(*partes):
    """Cada parte es (sonido, volumen, segundos de demora)."""
    largo = max(len(a) + int(d * R) for a, _, d in partes)
    total = np.zeros((largo, partes[0][0].shape[1]))
    for a, v, d in partes:
        total[int(d * R):int(d * R) + len(a)] += a * v
    return total


def eco(a, segundos, corte, mezcla):
    """Calle vacía entre edificios: una cola de ruido que se apaga."""
    n = int(segundos * R)
    cola = filtro(azar.standard_normal((n, 1)), "low", corte) * np.exp(-6 * np.arange(n) / n)[:, None]
    mojado = fftconvolve(np.vstack([a, np.zeros((n, 1))]), cola)[:len(a) + n]
    mojado *= np.abs(a).max() / np.abs(mojado).max()
    return sumar((a, 1 - mezcla, 0), (mojado, mezcla, 0))


def bucle(a, cruce=1.5):
    """Funde el final con el principio, para que no se note la vuelta."""
    n = int(cruce * R)
    sube = np.sin(np.linspace(0, np.pi / 2, n))[:, None]
    return np.vstack([a[-n:] * sube[::-1] + a[:n] * sube, a[n:-n]])


def guardar(nombre, a, db=-14, cortar=True, bordes=True):
    if cortar:
        a = recortar(a)
    if bordes:
        a = puntas(a)
    a = volumen(a, db)
    sf.write(SALIDA / (nombre + ".wav"), a, R, subtype="PCM_16")


def serie(nombre, sonidos, **opciones):
    for i, a in enumerate(sonidos, 1):
        guardar("%s_%d" % (nombre, i), a, **opciones)


def onda(segundos, hz):
    n = int(segundos * R)
    fase = 2 * np.pi * np.cumsum(np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(hz)), hz)) / R
    return np.sin(fase)[:, None]


def golpe(segundos, desde, hasta):
    """Un golpe grave, para darle peso a los demás."""
    a = onda(segundos, [desde, hasta])
    return a * np.exp(-7 * np.linspace(0, 1, len(a)))[:, None]


# --- Zombies ---

ZOMBI = "zombis/zombie-%d.wav"


def zombies():
    serie("zombie_grunido", [abrir(ZOMBI % n, tono=t) for n, t in ((16, .8), (17, .78), (18, .8), (15, .75), (20, .78), (1, .75))], db=-16)
    serie("zombie_te_vio", [abrir(ZOMBI % n, tono=.88) for n in (10, 21, 14)], db=-12)
    serie("zombie_ataque", [abrir(ZOMBI % n, tono=.9) for n in (4, 6, 7, 12)], db=-12)
    serie("zombie_golpeado", [abrir(ZOMBI % n, tono=.9) for n in (11, 13, 24, 5)], db=-14)
    serie("zombie_muerte", [abrir(ZOMBI % n, tono=.68) for n in (19, 8, 23)], db=-13)
    # Arrastran los pies: arena, sin agudos y más lenta.
    serie("zombie_paso", [filtro(abrir("fanto/Fantozzi-Sand%s.flac" % n, tono=.7), "low", 2500) for n in ("L1", "L2", "R1", "R3")], db=-20)


# --- Jugador y armas ---

def jugador():
    serie("paso", [filtro(abrir("fanto/Fantozzi-Stone%s.flac" % n, tono=.9), "low", 5000) for n in ("L1", "R1", "L2", "R2", "L3", "R3")], db=-19)
    serie("jugador_herido", [sumar((abrir("dolor/slightscream-%s.flac" % n, tono=.92), .8, 0), (golpe(.25, 120, 45), .6, 0))
                             for n in ("08", "11", "14", "01")], db=-14)
    latido = sumar((golpe(.22, 70, 38), 1, 0), (golpe(.2, 62, 34), .65, .24))
    guardar("latido", filtro(latido, "low", 180), db=-13)
    guardar("linterna", abrir("ui51/switch7.wav", tono=.85), db=-18)


def armas():
    tomas = [("F_47P", .33), ("F_47P", 4.4), ("F_41P", .43), ("F_41P", 4.8)]
    tiros = [recortar(abrir("armas/%s.wav" % n, t - .02, t + 1.5), .05) for n, t in tomas]
    serie("disparo", [puntas(eco(sumar((a, 1, 0), (golpe(.25, 150, 40), .5, 0)), 1.4, 2200, .28), .0005, .5) for a in tiros], db=-7, bordes=False)
    # La recarga dura 1,8 segundos en el juego: sale el cargador, entra y se corre la corredera.
    a = abrir("recarga/a.wav")
    guardar("recarga_1", sumar((a[:int(.35 * R)], .9, 0), (a[int(.5 * R):int(.9 * R)], .9, .75), (a[int(.95 * R):], 1, 1.3)), db=-15)
    guardar("gatillo_1", abrir("recarga/a.wav", .08, .2, tono=1.1), db=-18)

    serie("cano_aire", [filtro(abrir("swish/swish-%d.wav" % n, tono=.55), "low", 3500)
                         for n in (3, 7, 9, 5)], db=-18)
    golpes = [abrir("hits/hit%02d.*" % n, hasta=.7) for n in (20, 24, 33, 34, 22)]
    serie("golpe_cuerpo", [sumar((recortar(a, .05), 1, 0), (golpe(.2, 130, 45), .7, 0)) for a in golpes], db=-10)
    metales = [abrir("metal/metal_hit_%02d.ogg" % n, tono=.85) for n in (1, 3, 4)]
    serie("golpe_pared", [sumar((a, 1, 0), (golpe(.12, 180, 80), .4, 0)) for a in metales], db=-12)


# --- Contenedores y objetos ---

def objetos():
    def de(paquete, nombre, **mas):
        return abrir(paquete + "/" + nombre + ".*", **mas)

    guardar("abrir_cajon", de("sfx100", "wooded_box_open", tono=.9), db=-15)
    guardar("abrir_heladera", de("sfx100", "microwave_door_open", tono=.75), db=-15)
    guardar("abrir_caja_fuerte", sumar((de("metal", "lock_open_01", tono=.85), 1, 0), (de("metal", "metal_open_01", tono=.7), .9, .6)), db=-14)
    guardar("abrir_mochila", de("rpg50", "clothBelt", tono=.9), db=-17)
    serie("revolver", [de("rpg50", n, tono=.95) for n in ("cloth1", "cloth3", "beltHandle2", "handleSmallLeather")], db=-19)
    serie("mover_objeto", [de("rpg50", n) for n in ("cloth2", "cloth3", "handleSmallLeather2")], db=-20)
    serie("agarrar", [de("rpg50", n) for n in ("clothBelt2", "cloth4", "handleSmallLeather")], db=-18)
    serie("tirar", [de("rpg50", "dropLeather", tono=t) for t in (.85, 1)], db=-16)
    serie("plata", [de("rpg50", n) for n in ("handleCoins", "handleCoins2")], db=-18)
    guardar("boton", abrir("ui51/switch28.wav", tono=.8), db=-18)
    guardar("boton_encima", filtro(abrir("ui51/rollover2.wav", tono=.8), "low", 5000), db=-26)


# --- Ambiente y raid ---

def sirena(segundos, vueltas):
    """Sirena de ataque aéreo: el motor sube y baja."""
    tono = onda(segundos, sum(([250, 440, 460, 445] for _ in range(vueltas)), []) + [180])
    cuerpo = np.tanh(tono * 2.5) * .7 + tono * .5
    return puntas(eco(filtro(cuerpo, "low", 1600), 2.5, 1200, .5), .8, 2.5)


def lejos(a, corte=700):
    return puntas(eco(filtro(a, "low", corte), 2.8, corte, .75), .005, 1.2)


def ambiente():
    viento = filtro(abrir("viento/a.ogg", 20, 53, estereo=True), "low", 1400)
    rumor = filtro(azar.standard_normal(viento.shape), "low", 90)
    t = np.arange(len(viento)) / R
    rafaga = .7 + .3 * np.sin(2 * np.pi * t / 15)[:, None]  # Entra justo dos veces en los 30 segundos del bucle.
    mezcla = viento / viento.std() * rafaga + rumor / rumor.std() * .5
    guardar("viento", bucle(mezcla), db=-20, cortar=False, bordes=False)
    fuego = filtro(abrir("fuego/a.wav", 1, 27, estereo=True), "high", 60)
    fuego = filtro(fuego, "low", 6000)
    grave = filtro(azar.standard_normal(fuego.shape), "low", 160)
    guardar("fuego", bucle(fuego / fuego.std() + grave / grave.std() * .5), db=-18, cortar=False, bordes=False)

    escopeta = "armas/N_26P.wav"
    fusil = "armas/C_36P.wav"
    guardar("lejos_1", lejos(abrir(escopeta, .76, 2)), db=-18, bordes=False)
    tiro = abrir(fusil, .61, 1.4)
    guardar("lejos_2", lejos(sumar((tiro, 1, 0), (tiro, .9, .55), (tiro, 1, .8), (tiro, .8, 1.9))), db=-18, bordes=False)
    guardar("lejos_3", lejos(abrir("metal/metal_falling_01.ogg", tono=.6), 1200), db=-20, bordes=False)
    guardar("lejos_4", lejos(abrir(ZOMBI % 17, tono=.6), 900), db=-20, bordes=False)
    guardar("lejos_5", lejos(abrir(ZOMBI % 21, tono=.55), 800), db=-20, bordes=False)
    guardar("lejos_6", lejos(abrir("metal/metal_sheet_03.ogg", tono=.5), 1000), db=-20, bordes=False)

    guardar("sirena", sirena(9, 2), db=-14, bordes=False)
    guardar("salida_segundo", puntas(onda(.09, [660, 640]), .004, .06), db=-20, cortar=False)
    puerta = [abrir("sfx100/" + n, tono=.75) for n in ("door_close_03.ogg", "slam_02.ogg")]
    guardar("extraer", sumar((puerta[0], .9, 0), (puerta[1], 1, .12)), db=-12)
    drone = sum(onda(4, [hz, hz * .8]) for hz in (55, 58.3, 82.5))
    guardar("morir", puntas(sumar((golpe(.8, 90, 28), 2.5, 0), (filtro(drone, "low", 300), .5, 0)), .002, 3), db=-13, cortar=False, bordes=False)


SALIDA.mkdir(exist_ok=True)
for hacer in (zombies, jugador, armas, objetos, ambiente):
    hacer()
print("Listos:", len(list(SALIDA.glob("*.wav"))))
