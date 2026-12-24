# Sonidos

Están en `Content/Audio`. Donde hay varias variantes (`paso_1`, `paso_2`…) el juego elige una al azar y le cambia apenas el tono.

## Dónde se cambia cada uno
Todo está en la categoría **Zona Cero > Sonidos** de cada Blueprint. Para probar otro sonido, arrastrar el `.wav` a
`Content/Audio` y elegirlo en la lista. Una lista vacía no suena.

| Sonido | Abrir |
|---|---|
| Pasos, dolor y latido con poca vida | `BP_Survivor` |
| Tiro, gatillo sin balas, recarga | `BP_Survivor`, componente `Firearm` |
| Caño: al aire, contra un cuerpo, contra una pared | `BP_Survivor`, componente `Melee` |
| Linterna | `BP_Survivor`, componente `Flashlight` |
| Gruñidos, cuando te descubre, ataque, golpe, muerte y pasos | `BP_Zombie` (`Voice Pitch` cambia el tono de cada tipo) |
| Abrir y revolver un contenedor | `BP_Cajon`, `BP_Heladera`, `BP_CajaFuerte`, `BP_Mochila` |
| Viento, sonidos lejanos, cada cuánto y con qué volumen | `BP_RaidGameMode` |
| Botones, fuego del menú, objetos, plata, salida, sirena y final | `Audio/DA_Sonidos` |

Si un sonido quedó fuerte o bajo, abrirlo en `Content/Audio` y cambiar **Volume**.

## De dónde salen
Son grabaciones con licencia **CC0** (dominio público: se pueden usar, modificar y publicar) de OpenGameArt.
`Tools/preparar_sonidos.py` las recortó, mezcló y emparejó; el resultado está en `Tools/Audio`.
La sirena, el latido, el pitido de la salida y el de la muerte los genera ese mismo script.

| Carpeta | Página en opengameart.org/content/ | Uso |
|---|---|---|
| `zombis` | zombies-sound-pack | zombies |
| `dolor` | 15-vocal-male-strainhurtpainjump-sounds | dolor del jugador |
| `hits` | 37-hitspunches | golpes en un cuerpo |
| `fanto` | fantozzis-footsteps-grasssand-stone | pasos |
| `swish` | swishes-sound-pack | caño al aire |
| `armas` | the-free-firearm-sound-library | tiros (una Bersa .380) y tiros lejanos |
| `recarga` | handgun-reload-sound-effect | recarga y gatillo |
| `metal` | 100-cc0-metal-and-wood-sfx | caño contra la pared, caja fuerte, chapas lejanas |
| `rpg50` | 50-rpg-sound-effects | revolver, objetos, plata |
| `sfx100` | 100-cc0-sfx | cajón, heladera, puerta de la salida |
| `ui51` | 51-ui-sound-effects-buttons-switches-and-clicks | botones, linterna |
| `viento` | windy-ambient-noise | viento |
| `fuego` | fireplace-sound-loop | fuego del menú |

Para volver a armarlos hay que bajar cada paquete, descomprimirlo en una carpeta con ese nombre y correr
`python Tools/preparar_sonidos.py <carpeta que las contiene>`. En `recarga`, `viento` y `fuego` el archivo se llama `a`
(`a.wav`, `a.ogg`, `a.wav`).
