# Parche del lanzador / Launcher patch

Esta carpeta contiene el código del generador y aplicador de parches. Todavía no hay un paquete jugable de la edición comunitaria 1.4. La prueba con el lanzador original de Cactus reconstruye un archivo de prueba y no arranca el juego.

This directory contains the patch builder and applier source. There is no playable 1.4 community patch yet. The round-trip test against Cactus's original launcher reconstructs a test file and does not start the game.

## Instalación / Installation

1. Descarga y extrae la [versión original compatible de Cactus](https://github.com/CactusVRStudios/KHARVOX-THIEF/releases/tag/v1.4). Download and extract the original compatible release.
2. Cuando esté publicada la descarga comunitaria, extrae el parche en otra carpeta. Once the community download is available, extract the patch to a separate directory.
3. En PowerShell 7 para Windows, desde la carpeta del parche, ejecuta el comando con las rutas correspondientes. In PowerShell 7 on Windows, run the command from the patch directory and substitute your paths.

```powershell
.\LauncherPatch.ps1 -Original 'C:\Mods\Cactus\ThiefLauncher.exe' -Output 'C:\Mods\Cactus\ThiefLauncher-Community.exe'
```

El parche comprueba el SHA-256 del lanzador original, del delta y del resultado antes de publicar la copia en el destino. Rechaza destinos existentes y nunca inicia el juego. Para volver a la versión original, abre el lanzador de Cactus.

The applier verifies the original, delta and result by SHA-256 before placing the new copy. It rejects existing output paths and never launches the game. To return to the original version, open Cactus's launcher.

## Empaquetado / Building a patch bundle

Con dos binarios locales verificados, ejecuta lo siguiente. Use two verified local launcher binaries.

```powershell
.\LauncherPatch.ps1 -Build -BaseLauncher 'C:\Mods\Cactus\ThiefLauncher.exe' -CommunityLauncher 'C:\Build\ThiefLauncher-Community.exe' -BaseVersion '1.4' -Destination 'C:\Build\CommunityPatch-1.4'
```

El generador reconstruye el destino y compara su huella antes de entregar el paquete. Antes de publicar el delta, revisa los derechos de redistribución de **todos los bytes añadidos** y conserva los avisos de licencia aplicables. Un delta puede incluir recursos nuevos o modificados. Publica el delta, el manifiesto, el aplicador, las instrucciones y los avisos. Prueba ambas campañas con el ejecutable reconstruido.

The builder reconstructs the target and checks its digest before delivering the bundle. Before publishing, verify redistribution rights for **all added bytes** and retain applicable license notices. A delta can contain new or changed embedded assets. Publish the delta, manifest, applier, instructions and notices. Test both campaigns using the reconstructed executable.

Lanzador original verificado / Verified original launcher SHA-256 for Cactus v1.4

```text
399B520E38ECA046EAE506162895DEDF2FE2CF74016C80DE3C7C18A4B185CA4D
```

Creado a partir del trabajo de CactusVRStudios. / Based on the work of CactusVRStudios. [Original project](https://github.com/CactusVRStudios/KHARVOX-THIEF) · [MIT license](../../LICENSE)
