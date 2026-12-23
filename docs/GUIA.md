# Zona Cero: BS AS en Unreal Engine 5.9

Versión en Unreal del prototipo de Godot (`D:\Code\SirenaNegra`, que queda intacto).

## Abrir y jugar
Doble clic en `ZonaCero.uproject`. Se abre `Maps/MapaPrueba`; **Alt+P** juega y **Esc** corta.
Si pregunta por recompilar el módulo `ZonaCero`, decir que sí.

| Tecla | Acción | Tecla | Acción |
|---|---|---|---|
| WASD, mouse | moverse y mirar | Clic izquierdo | pegar o disparar |
| Shift | correr | 1 / 2 | caño / pistola |
| C | agacharse o pararse | R | recargar |
| Espacio | saltar | T | linterna |
| Q / E | inclinarse | F | revisar o agarrar |
| Tab | mochila | | |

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
| Duración de la raid | `BP_RaidGameMode` |
| Nombre y segundos de la salida | el actor `Salida_Remis` del mapa |
| Teclas | `Input/IMC_ZonaCero` |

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
| `inventory_ui.gd`, `item_dragger.gd` | `UI/InventoryScreen` |
| `grid_view.gd` | `UI/GridView` |

## Provisorio
- La mochila empieza vacía en cada raid: conservar lo extraído llega con el refugio y la partida guardada.
- Los zombies son el maniquí de Epic teñido; armas, casas, autos, contenedores y objetos son cajas; los sonidos son los generados para Godot.

## Falta pasar
1. Refugio, venta, compra de balas y partida guardada.
2. Mapa del centro con el Obelisco.

## Herramientas
- `Tools/Probar.ps1`: pruebas automáticas (alrededor de un minuto). Correrlo después de tocar el C++.
- `Tools/crear_contenido.py`: creó los assets iniciales. Solo crea lo que falta; no pisa cambios.

## Al clonar
El repositorio usa Git LFS y se trabaja en la rama `develop`. No incluye los maniquíes de Epic (su licencia no permite
publicarlos sueltos). Antes de abrir el proyecto, copiar la carpeta
`UE_5.9\Templates\TemplateResources\High\Characters\Content\Mannequins` adentro de `Content\Characters`.
