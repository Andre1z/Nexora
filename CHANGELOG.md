# Changelog

Todos los cambios relevantes de Nexora se documentan en este archivo.
El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y el proyecto usa [versionado semántico](https://semver.org/lang/es/).

## [0.1] - 2026-12-11

Primera versión pública de Nexora.

### Añadido

- **Launcher con categorías**: barra lateral con categorías personalizables (Juegos, Navegadores, IA, Editores de vídeo, Programación…) y contador de aplicaciones.
- **Rejilla de aplicaciones** con el icono real de cada programa; un clic para abrirlo.
- **Búsqueda instantánea** por nombre.
- **Añadir, editar y quitar aplicaciones** desde la interfaz, con selector de archivos.
- **Arrastrar y soltar** un `.exe` o acceso directo sobre la ventana para añadirlo.
- **Menú contextual** en cada aplicación: abrir, abrir ubicación del archivo, editar y quitar.
- **Configuración en `apps.ini`**, legible y editable a mano (`Nombre = ruta | argumentos | icono`).
- **Soporte para URIs y apps de la Microsoft Store**: `steam://`, `com.epicgames.launcher://`, `shell:AppsFolder\…`.
- **Campo de icono opcional**, para mostrar el icono del juego aunque se lance mediante Steam o Epic.
- **Icono de la aplicación** basado en el logo de Nexora, e información de versión en el ejecutable.
- **Tema oscuro** con barra de título oscura y escalado automático en pantallas HiDPI.
- **Ejecutable autónomo** enlazado estáticamente: no necesita DLL adicionales.
- Script `build.ps1` para compilar con un solo comando y `tools/make-icon.ps1` para regenerar el icono.

### Mejorado

- Los iconos se obtienen de tres fuentes en cascada (`PrivateExtractIconsW` → `IShellItemImageFactory` → `SHGetFileInfoW`), así que también tienen icono las apps de la Store y los accesos directos.
- Los iconos se cargan una sola vez y se guardan en caché como texturas.
- Cuando la ventana está minimizada o tapada, no se redibuja, para no gastar CPU ni GPU.

### Corregido

- Al abrir URIs y apps de la Store fallaba la carpeta de trabajo; ahora solo se usa cuando la ruta es un archivo real.
- "Abrir ubicación" ya no falla con apps que no son archivos en disco: recurre al archivo del icono o muestra un aviso.
- El script de compilación ya no puede usar por error el MinGW antiguo (GCC 6.3) que haya en el `PATH`.
- Dear ImGui se descarga con git, porque la descarga por HTTPS de algunas versiones de CMake fallaba al verificar certificados.

[0.1]: https://github.com/Andre1z/Nexora/releases/tag/v0.1
