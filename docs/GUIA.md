# Zona Cero: BS AS en Unreal Engine 5.9

Versión en Unreal del prototipo de Godot (`D:\Code\SirenaNegra`, que queda intacto).

## Abrir y jugar
Doble clic en `ZonaCero.uproject`. Se abre `Maps/Refugio` (un mapa vacío: el refugio es una pantalla); **Alt+P** juega
y **Esc** corta (por eso, para probar la pausa ahí, usar **P**). Para ajustar cosas rápido, abrir `Maps/MapaPrueba` y jugar desde ahí: se entra con la mochila vacía y
la partida guardada no se toca.
Si pregunta por recompilar el módulo `ZonaCero`, decir que sí.

| Tecla | Acción | Tecla | Acción |
|---|---|---|---|
| WASD, mouse | moverse y mirar | Clic izquierdo | pegar o disparar |
| Shift | correr | 1 / 2 | caño / pistola |
| C | agacharse o pararse | R | recargar |
| Espacio | saltar | T | linterna |
| Q / E | inclinarse | F | revisar o agarrar |
| Tab | mochila | Esc o P | pausa |

**Refugio.** Clic: pasar entre depósito y mochila. Clic derecho: vender. Arrastrar: acomodar. **R** al arrastrar: girar.
Lo que queda en la mochila va a la raid. Si extraés, la conservás; si morís o se acaba el tiempo, la perdés. El depósito y
la plata no se pierden nunca. Si se corta el juego a mitad de una raid, volvés con lo que llevabas al entrar.

Objetivo: cruzar la calle y quedarse 7 segundos junto al remís, antes de los 5 minutos.

Con la mochila abierta el juego no se pausa. **Clic**: pasar al otro lado. **Arrastrar**: acomodar.
**R** al arrastrar: girar. **Clic derecho** o arrastrar afuera: tirar al piso. **F**, **Tab** o **Esc**: cerrar
(jugando adentro del editor conviene F o Tab, porque Esc también corta la partida).

La pistola ya no se tiene desde el principio: sale en cajas fuertes y, rara vez, en mochilas abandonadas.
Para probarla rápido, arrastrar `BP_ObjetoTirado` al mapa y en **Data** elegir `DA_Pistola` (y `Loaded` = 7).

## Dónde se cambia cada cosa
La lógica está en C++; los valores, modelos y sonidos se tocan en los Blueprints de `Content/Blueprints`,
panel **Class Defaults**, categoría **Zona Cero**.

| Quiero cambiar | Abrir |
|---|---|
| Velocidad, energía, ruido, sensibilidad del mouse | `BP_Survivor` |
| Daño y alcance de las armas, linterna | `BP_Survivor`, componentes `Melee`, `Firearm`, `Flashlight` |
| Vida, sentidos, velocidad y ataque de los zombies | `BP_Zombie` (común), `BP_Corredor`, `BP_Gordo` |
| Cuántos zombies hay y dónde | los actores `Horda_...` del mapa |
| Tamaño, precio y frecuencia de un objeto; balas del cargador | los `DA_...` de `Content/Items` |
| Qué trae un contenedor, cuánto y cuánto se tarda en revisar | `BP_Cajon`, `BP_Heladera`, `BP_CajaFuerte`, `BP_Mochila` |
| Casillas de la mochila del jugador | `BP_Survivor`, `Backpack Size` |
| Tamaño del depósito, precio y cantidad de balas, mapa al que se sale | `BP_ShelterGameMode` |
| Duración de la raid | `BP_RaidGameMode` |
| Nombre y segundos de la salida | el actor `Salida_Remis` del mapa |
| Teclas | `Input/IMC_ZonaCero` |
| Sonidos | ver `docs/SONIDOS.md` |
| Modelo de cada zombie | `BP_Zombie`, `BP_Corredor`, `BP_Gordo`, componente `Mesh`: *Skeletal Mesh Asset* |
| Tono y brillo del zombie común | `Characters/Zombies/Zombie_01/MI_Zombie_01`: `Tinte`, `Rugosidad`, `RugosidadSangre` |
| Menú principal, opciones y pausa | `UI/WBP_Menu`, `UI/WBP_Opciones`, `UI/WBP_Pausa` |

`BP_Corredor` y `BP_Gordo` son hijos de `BP_Zombie`: lo que se cambia en el padre les llega, salvo lo que ellos
redefinen. Para un zombie nuevo: clic derecho en `BP_Zombie` > *Create Child Blueprint Class*, cambiar valores
y sumarlo a `Specials` en `BP_Horda`.

Para un objeto nuevo: duplicar un `DA_...` de `Content/Items`, cambiarle los valores y sumarlo a la lista `Loot` de los
contenedores donde pueda aparecer. Para un contenedor nuevo: duplicar `BP_Cajon`. Para sumar uno al mapa, arrastrarlo.

## De Godot a Unreal
| Godot | Unreal |
|---|---|
| Escena `.tscn` | Blueprint (o mapa) |
| Script `.gd` | clase C++ o grafo de Blueprint |
| `@export` | `UPROPERTY(EditAnywhere)` |
| Señal | Event Dispatcher / delegate |
| `_ready` / `_process` | BeginPlay / Tick |
| Recurso `.tres` | Data Asset |
| Escena heredada | Blueprint hijo |
| CharacterBody3D | Character |
| NavigationRegion3D | NavMeshBoundsVolume (tecla P para ver la malla) |
| 1 unidad = 1 metro | 1 unidad = 1 centímetro |

| Archivo de Godot | Archivo de Unreal (`Source/ZonaCero`) |
|---|---|
| `player.gd`, `flashlight.gd` | `Player/Survivor`, `Player/FlashlightComponent` |
| `melee_weapon.gd`, `firearm.gd` | `Weapons/MeleeWeaponComponent`, `Weapons/FirearmComponent` |
| `zombie.gd`, `horde.gd` | `Zombies/Zombie`, `Zombies/Horde` |
| `raid.gd`, `extraction_zone.gd` | `Raid/RaidGameMode`, `Raid/ExtractionZone` |
| `raid_hud.gd` | `UI/RaidHud` |
| `item_data.gd`, `loot_item.gd`, `grid_inventory.gd` | `Loot/ItemData`, `Loot/LootItem`, `Loot/GridInventory` |
| `loot_container.gd`, `ground_item.gd` | `Loot/LootContainer`, `Loot/GroundItem` |
| `interactor.gd` | `Player/InteractorComponent` |
| `inventory_ui.gd`, `item_dragger.gd` | `UI/InventoryScreen`, `UI/GridScreen` (base con el arrastre) |
| `grid_view.gd` | `UI/GridView` |
| `profile.gd` | `Shelter/GameProfile` |
| `shelter.gd` | `Shelter/ShelterGameMode`, `UI/ShelterScreen` |
| (no existía) | `UI/MenuScreens`, `UI/GameOptions`, `UI/FpsCounter`, `Audio/GameSounds` |

## Provisorio
- El corredor y el gordo son el maniquí de Epic teñido, y el común usa sus animaciones; armas, casas, el colectivo del mapa de prueba, contenedores y objetos son cajas.

## Partida guardada
Está en `Saved/SaveGames/partida.json` y se escribe con cada cambio en el refugio y al terminar la raid. Es texto: con el
juego cerrado se puede cambiar `money` para probar. Para empezar de cero, borrar el archivo. Si está dañado, el juego lo
aparta como `partida.json.roto` y empieza una partida nueva. Si se borra o se mueve un `DA_...`, ese objeto desaparece de
las partidas guardadas.

## Elegir mapa
**Salir a la raid** abre `UI/WBP_Mapas`, un Widget Blueprint: doble clic y se arma a mano en el diseñador.

- **Mover o agrandar:** arrastrar en el lienzo. En *Details* se cambian textos, imágenes y colores.
- **Sumar textos o imágenes:** arrastrarlos desde *Palette* (*Text*, *Image*).
- **Sumar un mapa:** arrastrar **Boton de mapa** (*Palette > Zona Cero*) y elegir el nivel en *Details > Zona Cero > Map*. No hace
  falta conectar nada. Para el texto, soltarle un *Text* adentro.
- **Imagen en un botón:** *Details > Style > Normal, Hovered y Pressed > Image*.
- El botón que se llame `BackButton` vuelve al refugio. Esc también (adentro del editor, Esc corta la partida).

El nivel de un mapa nuevo tiene que usar como *GameMode Override* `BP_RaidGameMode` o un hijo, como `BP_RaidCentro`.

## Menú, opciones y pausa
Se editan igual que `WBP_Mapas`: mover, cambiar imágenes, textos y colores con libertad. Cada botón funciona **por su nombre**, así
que no hay que renombrarlo; si se borra, esa función no aparece y nada se rompe.

| Pantalla | Nombres que hacen algo |
|---|---|
| `WBP_Menu` | `PlayButton`, `OptionsButton`, `QuitButton` |
| `WBP_Pausa` | `ResumeButton`, `OptionsButton`, `AbandonButton`; `ConfirmPanel` con `ConfirmButton` y `CancelButton` |
| `WBP_Opciones` | `VolumeSlider`, `SensitivitySlider`, `QualityButton`, `FullscreenButton`, `VSyncButton`, `FpsButton`, el texto de cada uno (`VolumeText`...) y `BackButton` |

- El menú aparece al abrir el juego, no al volver de una raid. Desde el refugio se vuelve con **Menú principal**.
- La pausa frena la partida. Abandonar cuenta como perder: la mochila se pierde. Con la mochila abierta no se puede pausar.
- `ConfirmPanel` empieza oculto en el juego, aunque en el diseñador se vea.
- Las opciones se aplican en el momento y se guardan en `Saved/Config/WindowsEditor/GameUserSettings.ini`. La sensibilidad multiplica a
  *Mouse Sensitivity* de `BP_Survivor`.
- **Mostrar FPS** pone los cuadros por segundo arriba a la derecha, en todas las pantallas (`UI/FpsCounter`). De fábrica está apagado.
- Adentro del editor, pantalla completa solo se anota (se ve al abrir el juego aparte) y la calidad también cambia la del editor.
- En calidad baja, las sombras y la luz que rebota quedan en media: sin ellas, los interiores a oscuras se verían sin linterna.
  En el centro y en 4K, *Baja* da unos 125 cuadros por segundo y *Épica* unos 100.

**Humo y chispas.** Son la imagen `Fuego` de `WBP_Menu` y `WBP_Mapas`. Se ajustan en `Materials/MI_Fuego`, para las dos a la vez: *Humo*,
*AltoHumo* (hasta dónde sube, de 0 a 1), *Chispas* (cantidad, de 0 a 1), *BrilloChispas*, *Resplandor* y *Velocidad*. Para que una pantalla
tenga valores propios, duplicar `MI_Fuego` y elegir la copia en la imagen. Para sacarlo, borrar la imagen. Va detrás de los botones
por su *ZOrder* (-1; el fondo tiene -2).

## Mapa del centro
`Maps/Centro`: el Obelisco, la 9 de Julio y Corrientes, de noche. Se sale ahí desde el refugio; también se puede abrir y jugar directo. Las piezas que
se repiten están en `Blueprints/Mapa`: si se cambia una (por ejemplo `BP_Auto`), cambia en todo el mapa. En cada copia se
puede elegir si el farol anda (**Lit**), y el **Text**, **Color** y **Lit** de los carteles.
Se entra a 12 locales y se sube a dos edificios de tres plantas: el Hotel Central y la Pensión.

| Quiero cambiar | Dónde |
|---|---|
| Qué tan oscura es la noche | actor `Imagen`, *Exposure > Min/Max EV100* (los dos iguales; más alto es más oscuro) |
| Luz de fondo y de la luna | actores `LuzDelCielo` y `Luna`, *Intensity* |
| Luz de los faroles o del Obelisco | `BP_Farol`, `BP_Obelisco` |
| Modelo de los colectivos | `BP_Colectivo`, componente `Modelo`; la pintura son las texturas `T_Bus98_Lados_...` y `T_Bus98_Techo_...` de `Items/vehiculos/Bus98` |
| Modelo de los autos | `BP_Auto` (corto) y `BP_AutoLargo`, componente `Modelo`: *Static Mesh*, escala y altura |
| Interior de los locales o de los edificios | `BP_Local`, `BP_EdificioSubible` |
| Cuántas ventanas están prendidas y cuánto brillan | `Materials/M_Fachada`, *VentanasEncendidas* y *BrilloVentanas* |
| Potencia de la linterna | `BP_Survivor`, componente `Flashlight`, *Intensity* |
| Zombies del centro | los actores `Horda_...` (carpeta `Juego/Hordas`): *Count* y *Roam Radius* |
| Contenedores del centro | carpeta `Contenedores`; se mueven, copian o borran a mano |
| Duración de la raid en el centro | `BP_RaidCentro` |

### Sumar un auto hecho con TRELLIS.2
1. Exportarlo en GLB, que conserva metal y rugosidad (en FBX se importan sueltos). Si entra sin texturas, abrirlo en Blender y
   volver a exportarlo como *glTF Binary* con imágenes PNG.
2. Importarlo en `Items/vehiculos` con Nanite activado. TRELLIS.2 hace todo de 1 metro: la escala es el largo real en metros.
3. Para cambiar uno del mapa, elegirlo como *Static Mesh* en `BP_Auto`. Para sumar otro, crear un Blueprint hijo de `BP_Auto`.

Si vino de un FBX, el material se arregla usando `Materials/M_Vehiculo` como *Parent*, con la textura de metal y rugosidad en
*OrmMap* (esa textura va sin *sRGB* y con compresión *Masks*).

## Rendimiento
Medido en el centro con los 36 zombies, a 3840x2160, en la PC de desarrollo (Ryzen 7 3800X, RTX 5070 Ti): unos 130 cuadros
por segundo, también en plena pelea. Se mide con `Tools/Medir.ps1`; con el juego abierto, `stat unit` en la consola.

- Unreal dibuja a menos resolución y agranda la imagen. Para más nitidez, `r.ScreenPercentage 67` (unos 110 a 125 por
  segundo) o `75` (unos 95 a 120).
- Lo que más pesa es la luz que rebota (Lumen). Sin ella son unos 170, pero cambia la iluminación:
  `r.Lumen.DiffuseIndirect.Allow 0`. Sacar sombras no ayuda.
- Los zombies que no se ven no se animan, y los lejanos lo hacen con menos cuadros (constructor de `Zombie.cpp`).

## Herramientas
- `Tools/Probar.ps1`: pruebas automáticas (alrededor de un minuto). Correrlo después de tocar el C++.
- `Tools/Medir.ps1`: cuánto tarda cada cuadro en 4K. Correrlo solo, con el editor cerrado. Con `-Ajustes` compara opciones.
- `Tools/crear_mapas.py`: creó `WBP_Mapas`. Si ya existe, no la toca.
- `Tools/crear_menu.py`: creó el menú, las opciones, la pausa y su tecla. Lo que ya existe no lo toca.
- `Tools/crear_fuego.py`: creó el humo y las chispas de esas pantallas, con las mismas reglas.
- `Tools/preparar_sonidos.py` y `Tools/crear_sonidos.py`: armaron los `.wav` y los importaron. El segundo solo llena lo que está vacío.
- `Tools/poner_zombie.py`: importó el modelo del zombie común y lo puso en `BP_Zombie`. Si ya tiene modelo, no toca nada.
- `Tools/poner_colectivo.py`: importó el colectivo 98 y lo puso en `BP_Colectivo`, con las mismas reglas.
- `Tools/poner_autos.py`: cambió los autos de cajas por los modelos. Si `BP_Auto` ya tiene modelo, no toca nada.
- `Tools/crear_centro.py`: creó el mapa del centro y sus piezas, con las mismas reglas que el siguiente.
- Las fotos del centro que sacan las pruebas quedan en `Saved/Pruebas/Centro_*.png`.
- `Tools/crear_contenido.py`: creó los assets iniciales; los sonidos los pone después `crear_sonidos.py`. Solo crea lo que falta; no pisa cambios.

## Al clonar
El repositorio usa Git LFS y se trabaja en la rama `develop`. No incluye los maniquíes de Epic (su licencia no permite
publicarlos sueltos). Antes de abrir el proyecto, copiar la carpeta
`UE_5.9\Templates\TemplateResources\High\Characters\Content\Mannequins` adentro de `Content\Characters`.
