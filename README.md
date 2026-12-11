<div align="center">

<img src="src/logo.png" alt="Nexora" width="260">

**Launcher de aplicaciones para Windows, rápido, ligero y organizado por categorías.**

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4?logo=windows&logoColor=white)
![Dear ImGui](https://img.shields.io/badge/UI-Dear%20ImGui-7B68EE)
![DirectX 11](https://img.shields.io/badge/Render-DirectX%2011-107C10)
![CMake](https://img.shields.io/badge/Build-CMake%20%2B%20Ninja-064F8C?logo=cmake&logoColor=white)
![Licencia MIT](https://img.shields.io/badge/Licencia-MIT-green)

</div>

---

## Índice

- [Descripción](#descripción)
- [Características](#características)
- [Captura](#captura)
- [Requisitos](#requisitos)
- [Compilación](#compilación)
- [Uso](#uso)
- [Configuración (`apps.ini`)](#configuración-appsini)
- [Estructura del proyecto](#estructura-del-proyecto)
- [Arquitectura](#arquitectura)
- [Hoja de ruta](#hoja-de-ruta)
- [Licencia](#licencia)

## Descripción

**Nexora** reúne en una sola ventana todas las aplicaciones instaladas en el equipo: juegos, navegadores, editores de vídeo, herramientas de IA, utilidades del sistema… Cada aplicación se muestra con su icono real y se abre con un solo clic.

Está escrito en **C++20** sobre la API de Windows, con **Dear ImGui** para la interfaz y **DirectX 11** para el renderizado. El resultado es un único ejecutable, sin dependencias externas, que arranca al instante y apenas consume recursos.

## Características

| | |
|---|---|
| 🗂️ **Categorías** | Barra lateral con categorías personalizables y contador de aplicaciones. |
| 🖼️ **Iconos reales** | Extraídos de cada `.exe`, `.ico`, acceso directo o app de la Microsoft Store. |
| 🚀 **Lanzamiento en un clic** | Ejecutables, accesos directos, scripts y URIs (`steam://`, `com.epicgames.launcher://`, `shell:AppsFolder\…`). |
| 🎮 **Compatible con plataformas de juego** | Steam, Epic Games, Riot, EA, Battle.net, Xbox… |
| 🔎 **Búsqueda instantánea** | Filtra por nombre mientras escribes. |
| 🖱️ **Arrastrar y soltar** | Arrastra un `.exe` o acceso directo a la ventana para añadirlo. |
| ✏️ **Edición integrada** | Añade, edita, mueve de categoría o quita aplicaciones desde la propia interfaz. |
| 📄 **Configuración legible** | Todo se guarda en un `apps.ini` que también se puede editar a mano. |
| 🌙 **Tema oscuro y HiDPI** | Interfaz escalada según los PPP del monitor, con barra de título oscura. |
| 📦 **Ejecutable autónomo** | Enlazado estático: no necesita DLL adicionales. |

## Captura

<div align="center">
<img src="docs/screenshot.png" alt="Captura de Nexora" width="820">
</div>

## Requisitos

| Herramienta | Versión recomendada |
|---|---|
| Windows | 10 (20H1) o 11 |
| Compilador | GCC 13+ (MinGW-w64 / [WinLibs](https://winlibs.com/)) |
| CMake | 3.20 o superior |
| Ninja | Cualquier versión reciente |
| Git | Necesario para descargar Dear ImGui |

> Dear ImGui (v1.91.9b) se descarga automáticamente con `FetchContent` durante la primera configuración.

## Compilación

```powershell
git clone https://github.com/Andre1z/Nexora.git
cd Nexora
./build.ps1 -Run
```

El script usa el `g++` situado junto a `cmake.exe`, para evitar instalaciones antiguas de MinGW presentes en el `PATH`. Opciones disponibles:

| Parámetro | Descripción |
|---|---|
| `-Config Release` | Compilación optimizada (por defecto). |
| `-Config Debug` | Compilación con símbolos de depuración. |
| `-Run` | Abre Nexora al terminar. |

También se puede compilar manualmente:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

El ejecutable resultante queda en `build/Nexora.exe`.

## Uso

| Acción | Cómo |
|---|---|
| Abrir una aplicación | Clic en su tarjeta |
| Añadir una aplicación | Botón **+ Añadir aplicación** o arrastrar el archivo a la ventana |
| Editar, abrir ubicación o quitar | Clic derecho sobre la tarjeta |
| Crear categoría | Botón **+ Nueva categoría** |
| Eliminar categoría | Clic derecho sobre ella (debe estar vacía) |
| Buscar | Escribir en el cuadro de búsqueda |

## Configuración (`apps.ini`)

La lista de aplicaciones se guarda en `apps.ini`, junto al ejecutable. Si no existe, Nexora crea uno con varias aplicaciones de Windows de ejemplo.

```ini
[Juegos]
; Ejecutable directo
Plants vs. Zombies = C:\Games\Plants vs. Zombies GOTY\PlantsVsZombies.exe

; URI de Steam con el icono tomado del .exe del juego
Counter-Strike 2 = steam://rungameid/730 |  | C:\...\cs2.exe

[Navegadores]
Google Chrome = C:\Program Files\Google\Chrome\Application\chrome.exe

[IA]
; App de la Microsoft Store
Claude = shell:AppsFolder\Claude_pzs8sxrjxfjjc!Claude
```

**Formato de cada línea:**

```text
Nombre = ruta | argumentos | icono
```

| Campo | Obligatorio | Descripción |
|---|:---:|---|
| `Nombre` | ✔ | Texto mostrado en la tarjeta. No puede contener `=`. |
| `ruta` | ✔ | Ejecutable, acceso directo, script o URI. Admite variables como `%USERPROFILE%`. Los programas del `PATH` pueden escribirse sin ruta (`notepad.exe`). |
| `argumentos` | | Parámetros que se pasan al programa. |
| `icono` | | Archivo `.exe`, `.dll` o `.ico` del que tomar el icono. Útil para URIs. |

Las secciones `[...]` definen las categorías, en el mismo orden en que aparecen en la barra lateral.

## Estructura del proyecto

```text
Nexora/
├── assets/
│   ├── nexora.ico        # Icono de la aplicación (generado)
│   └── nexora.rc         # Recursos: icono e información de versión
├── docs/
│   └── screenshot.png
├── src/
│   ├── main.cpp          # Ventana Win32, DirectX 11 y bucle principal
│   ├── LauncherUI.*      # Interfaz: barra lateral, rejilla y diálogos
│   ├── AppConfig.*       # Modelo de datos y lectura/escritura de apps.ini
│   ├── IconCache.*       # Extracción de iconos y conversión a texturas
│   ├── WinUtil.h         # UTF-8 ⇄ UTF-16 y resolución de rutas
│   └── logo.png          # Logo original
├── tools/
│   └── make-icon.ps1     # Genera assets/nexora.ico a partir del logo
├── build.ps1             # Script de compilación
└── CMakeLists.txt
```

## Arquitectura

```text
          ┌──────────────┐
          │   main.cpp   │  Ventana Win32 · DirectX 11 · bucle de eventos
          └──────┬───────┘
                 │ dibuja cada frame
          ┌──────▼───────┐
          │  LauncherUI  │  Dear ImGui: categorías, rejilla, búsqueda y diálogos
          └──┬────────┬──┘
   lee/escribe│        │pide iconos
     ┌───────▼───┐ ┌──▼─────────┐
     │ AppConfig │ │ IconCache  │  HICON / IShellItemImageFactory → textura D3D11
     └─────┬─────┘ └────────────┘
           │
       apps.ini
```

- **Lanzamiento:** `ShellExecuteW`, de modo que cualquier ruta que Windows sepa abrir funciona igual que desde el Explorador.
- **Iconos:** se intenta primero `PrivateExtractIconsW` (64 px), después `IShellItemImageFactory` (apps de la Store y accesos directos) y, por último, `SHGetFileInfoW`. Cada icono se carga una sola vez y se guarda en caché como textura.
- **Texto:** todo se maneja internamente en UTF-8 y se convierte a UTF-16 solo al llamar a la API de Windows.

### Regenerar el icono

Si cambias `src/logo.png`, vuelve a generar el icono y recompila:

```powershell
./tools/make-icon.ps1
./build.ps1
```

## Hoja de ruta

- [ ] Detección automática de juegos de Steam, Epic Games, EA y otras plataformas
- [ ] Sección de favoritos y aplicaciones recientes
- [ ] Mover aplicaciones entre categorías arrastrándolas
- [ ] Recordar el tamaño y la posición de la ventana
- [ ] Atajo de teclado global para mostrar u ocultar el launcher
- [ ] Temas de color personalizables

## Licencia

Distribuido bajo la licencia **MIT**. Consulta el archivo [LICENSE](LICENSE) para más información.

<div align="center">
<sub>Hecho con C++ por <a href="https://github.com/Andre1z">Andrei Buga</a></sub>
</div>
