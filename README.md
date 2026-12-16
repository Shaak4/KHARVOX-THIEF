# KHARVOX THIEF · Shaak4 community fork

[Español](#español) · [English](#english) · [Código original / Upstream](https://github.com/CactusVRStudios/KHARVOX-THIEF)

## Español

Gracias a **CactusVRStudios** y a sus colaboradores por crear KHARVOX THIEF y compartir su código. Este fork añade controles y ajustes de VR para **Uncharted 4: El desenlace del ladrón** y **Uncharted: El legado perdido**. Necesitas una copia legítima de *UNCHARTED: Colección Legado de los Ladrones* para PC.

### Mejoras

- Escalada y saltos por gestos con las animaciones del juego, balanceo en barras, manejo de cuerdas, natación y salida del agua.
- Conducción con una o dos manos, control por stick y un indicador de giro en el visor.
- Configuración zurda con sticks estándar, cartuchera lateral, cambios de arma rápidos, correcciones de agarre a dos manos y apuntado libre con recarga automática de la pistola al colgarte.
- Ajustes de alineación entre cabeza y cuerpo, sigilo agachado en hierba alta, avisos de interacción y cinemáticas estereoscópicas en Pimax.

### Novedades desde Shaak4 1.3

- **Coche.** La vista se centra hacia el volante al sentarte y después puedes mirar libremente. Se redujo la sensibilidad del giro físico y se ajustó su referencia para evitar que se invierta al girarte. Puedes seguir usando el stick.
- **Cabeza y torso en El legado perdido.** Se ajustaron la salida del coche, la transición al apuntar y la respuesta del cuerpo al mirar hacia abajo. Se aplicó la postura de torso recto de Uncharted 4 para mantener el equilibrio encima de palos y cornisas. También se ajustó el anclaje al recoger o transportar objetos.
- **Sigilo.** Se trasladó a El legado perdido el ajuste de Uncharted 4 para agacharse en hierba alta. La postura visual al salir del coche se gestiona por separado del estado de sigilo.
- **Pistola zurda.** Se revisaron la posición del arma en la mano izquierda y la transición al agarre con las dos manos en El legado perdido.
- **Pausa.** Los carteles originales conservan su diseño y muestran el texto en español. Las guías de gestos aparecen encima cuando se activa la opción experimental.

El paquete del lanzador pasó la verificación para ambas campañas. El centrado al volante y la detección en hierba alta en El legado perdido quedan pendientes de confirmar en el visor. Durante la revisión de rendimiento con Pimax y OFXR, OFXR gestionó la interpolación de fotogramas.

### Guías visuales

[Escalada y desplazamiento (PNG)](assets/guides/climbing-es.png) · [Conducción, combate e interacción (PNG)](assets/guides/driving-combat-es.png)

### Controles

Extrae el paquete del mod en una carpeta con permisos de escritura. Abre el lanzador, elige la campaña y selecciona **Full VR**. Usa **Start** en el lanzador para abrir el juego. Activa **Escalada por gestos (experimental)** en **Movimiento** para usar los gestos de desplazamiento y conducción. **Grip** es el botón lateral de agarre del mando. El **gatillo** es el botón frontal.

| Acción | Cómo usarla |
| --- | --- |
| Moverte y girar | Stick izquierdo para moverte y derecho para girar. Con **Mantener sticks estándar** puedes usar ese reparto en modo zurdo. |
| Saltar en tierra | Eleva ambos brazos con un impulso corto y decidido. También puedes hacerlo corriendo o al deslizarte. |
| Agarrarte a un saliente | Salta hacia un borde alcanzable y pulsa el grip para sostenerte. Mantén al menos un grip mientras estés colgado. Suelta ambos para dejarte caer. |
| Moverte por una cornisa | Mantén el grip de la mano de apoyo. Suelta el de la otra mano y desplázala hacia el lado al que quieres ir. Centra esa mano o vuelve a pulsar su grip para parar. |
| Cambiar de saliente | Lleva la mano libre hacia el próximo apoyo y da un impulso decidido en esa dirección. Pulsa el grip de la mano que llega al apoyo para mantener el agarre. Con el clavo anclado, el impulso puede ser diagonal. |
| Bajar o coronar una cornisa | Para bajar, dirige la mano libre hacia el apoyo de abajo. En el borde final, empuja con los brazos hacia abajo para subir arriba. |
| Balancearte en barras | Mantén los grips, bombea con los brazos y suéltalos cuando el balanceo lleve impulso hacia el destino. |
| Subir y bajar por la cuerda | Alterna los grips. Agarra más arriba y tira hacia abajo para subir. Agarra más abajo y mueve esa mano hacia arriba para bajar. |
| Tirar de una cuerda desde el suelo | Agarra y tira hacia ti, alternando las manos. |
| Nadar y salir del agua | Haz brazadas para avanzar. En la variante con dirección por mirada, mira hacia abajo para bucear y arriba para subir mientras braceas. Para salir por un borde, acerca ambas manos al borde con los grips pulsados. |
| Conducir | Pulsa uno o ambos grips y gira los mandos como un volante. Con ambos grips, el icono muestra el giro. El stick toma el control, recupera el agarre animado del juego y oculta el icono. |
| Sacar, intercambiar y guardar armas | Con la mano del arma, pulsa grip en el costado contrario para la pistola (derecho para zurdos) o detrás del hombro del arma para el arma larga. Desde un arma equipada puedes solicitar la otra directamente. Repite el gesto del arma equipada para guardarla. |
| Apuntar y disparar al colgarte | Usa el gatillo de la mano de apoyo para pedir el apuntado, dirige el arma con tu mano hábil y dispara con su gatillo. La pistola se puede recargar automáticamente al estar colgado. |
| Recarga manual e interacción | Con la recarga manual activa, toma munición del hombro contrario y llévala al arma. Para interactuar, pulsa el botón que indique el aviso en pantalla. |
| Sigilo | Agáchate en hierba alta para ocultarte visualmente. Siguen aplicándose el ruido y las alertas del juego. |

El juego decide qué salientes, cuerdas y bordes están al alcance. Los controles del mando siguen disponibles.

## English

Thanks to **CactusVRStudios** and the upstream contributors for creating KHARVOX THIEF and sharing its source. This fork adds VR controls and fixes for **Uncharted 4: A Thief’s End** and **Uncharted: The Lost Legacy**. You need a legitimate PC copy of *UNCHARTED: Legacy of Thieves Collection*.

### Improvements

- Gesture climbing and jumping with native animations, bar swings, rope handling, swimming and water exits.
- One- or two-handed motion steering with a headset indicator and stick fallback.
- Left-handed play with standard sticks, sidearm holster, quick weapon switching, two-handed grip fixes and free ledge aiming with automatic sidearm reload.
- Head and body alignment, crouched tall-grass concealment, interaction prompts and stereoscopic cinematics on Pimax.

### What’s new since Shaak4 1.3

- **Driving.** The view centers toward the wheel when you sit down, then you can look around freely. Motion steering is less sensitive and uses a reference intended to prevent steering from reversing when you turn physically. Stick steering remains available.
- **Head and torso in The Lost Legacy.** Adjusted vehicle exit, the transition to aiming, and the body response when looking down. Applied Uncharted 4’s upright torso pose when balancing on top of beams and ledges. Also adjusted the head anchor when picking up or carrying objects.
- **Stealth.** Ported the Uncharted 4 tall-grass crouch adjustment to The Lost Legacy. The visual pose on vehicle exit is handled separately from the stealth state.
- **Left-handed pistol.** Reviewed the pistol position in the left hand and the transition to a two-handed grip in The Lost Legacy.
- **Pause screen.** The original control cards preserve their layout and show Spanish text. Gesture guides appear above them when experimental gestures are enabled.

The launcher package passed verification for both campaigns. Wheel recentering and tall-grass detection in The Lost Legacy still need in-headset confirmation. OFXR handled frame interpolation during the performance check with Pimax and OFXR.

### Visual guides

[Climbing and Traversal (PNG)](assets/guides/climbing-en.png) · [Driving, Combat and Interaction (PNG)](assets/guides/driving-combat-en.png)

### Controls

Extract the mod package into a writable folder. Open the launcher, choose a campaign and select **Full VR**. Use **Start** in the launcher to open the game. Under **Movement**, enable **Gesture traversal (experimental)** for gesture traversal and motion steering. **Grip** means the side grip button. **Trigger** means the front trigger.

| Action | How to use it |
| --- | --- |
| Move and turn | Move with the left stick and turn with the right. Enable **Keep standard sticks** to keep this layout in Left Hand Mode. |
| Jump from the ground | Raise both arms in a short, deliberate motion. The gesture also works while running or sliding. |
| Catch a ledge | Jump toward a reachable edge and squeeze grip to hold. Keep at least one grip held while hanging. Release both to drop. |
| Traverse a ledge | Hold the support-hand grip. Release the other grip and move that hand toward the desired side. Center the free hand or squeeze its grip again to stop. |
| Transfer to another ledge | Reach toward the next contact with the free hand and give a deliberate impulse in that direction. Squeeze that hand’s grip as you reach the contact to hold. With a planted piton, the impulse can be diagonal. |
| Climb down or pull up | To climb down, guide the free hand toward the lower contact. At a final ledge, drive your arms downward to pull up. |
| Swing from a bar | Hold the grips, pump your arms and release when the swing carries momentum toward your destination. |
| Climb or descend a rope | Alternate grips. Grab higher and pull down to climb. Grab lower and move that hand upward to descend. |
| Pull a rope from the ground | Grip and pull toward yourself, alternating hands. |
| Swim and exit the water | Use swimming strokes to move forward. With gaze-directed swimming, look down to dive and up to surface while stroking. Reach for a water exit with both grips held. |
| Drive | Squeeze one or both grips and rotate the controllers like a steering wheel. With both grips held, the icon shows your steering direction. Stick input takes over, restores the native wheel pose and hides the icon. |
| Draw, swap and stow weapons | With the weapon hand, squeeze grip across your body for the sidearm (right side in Left Hand Mode), or behind the weapon-side shoulder for a long gun. Reach for the other slot to swap directly. Repeat the equipped weapon’s gesture to stow it. |
| Aim and fire from a ledge | Use the support-hand trigger to request aim, point the weapon with your weapon hand and fire with its trigger. The sidearm can reload automatically while hanging. |
| Manual reload and interact | With Manual Reload enabled, take ammunition from the opposite shoulder and bring it to the weapon. Press the button shown by the on-screen prompt to interact. |
| Stealth | Crouch in tall grass for visual concealment. Noise and in-game alerts still apply. |

The game determines which ledges, ropes and edges are in reach. Controller inputs remain available.

[Parche del lanzador / Launcher patch](tools/launcher-patch) · Herramienta probada, descarga jugable 1.4 pendiente / Tested tool, playable 1.4 download pending.

## Versiones / Versions

- [Community 1.3](https://github.com/Shaak4/KHARVOX-THIEF/tree/community-vr-1.3) · Referencia de las mejoras y controles de esta guía / Reference branch for the improvements and controls in this guide.
- [Community 1.4](https://github.com/Shaak4/KHARVOX-THIEF/tree/community-vr-1.4) · Adaptación en código fuente, con compilación nativa completa y pruebas en visor pendientes / Source port pending a complete native build and headset testing.
- [Upstream 1.4](https://github.com/CactusVRStudios/KHARVOX-THIEF/releases/tag/v1.4) · Versión original de Cactus, con la corrección de la pistola de juguete / Original Cactus release with the toy-pistol fix.

## Building from source

The native mod uses CMake 3.24 or newer, a Windows x64 C++20 toolchain and the Windows SDK. The CMake project expects these dependencies in the local source tree before configuration.

| Local directory | Upstream source |
| --- | --- |
| `third_party/openxr` | [Khronos OpenXR SDK](https://github.com/KhronosGroup/OpenXR-SDK) |
| `third_party/safetyhook` | [SafetyHook](https://github.com/cursey/safetyhook) with [Zydis](https://github.com/zyantific/zydis) |
| `third_party/ngx` | [NVIDIA DLSS SDK](https://github.com/NVIDIA/DLSS) |
| `third_party/renderdoc` | [RenderDoc application header](https://github.com/baldurk/renderdoc/blob/v1.x/renderdoc/api/app/renderdoc_app.h) |
| `third_party/circle` | Selected components from [KHARVOX CIRCLE](https://github.com/CactusVRStudios/KHARVOX-CIRCLE) arranged under the paths in `CMakeLists.txt` |

The public tree contains the mod and launcher source. Building the packaged launcher also requires the local runtime payload and assets. Use a release package to play.
