# Nexora

Launcher de aplicaciones para Windows hecho en C++20 con [Dear ImGui](https://github.com/ocornut/imgui) y DirectX 11.

- Categorías en la barra lateral (Utilidades, Herramientas, Juegos... y las que crees tú).
- Cada aplicación aparece con su icono real; un clic la abre.
- Clic derecho en una aplicación: abrir, abrir ubicación, editar o quitar.
- Clic derecho en una categoría: añadir aplicación o eliminarla (si está vacía).
- Buscador y arrastrar un `.exe` o acceso directo a la ventana para añadirlo.

## Compilar

Requisitos: CMake, Ninja y un GCC moderno (MinGW-w64 / WinLibs). Dear ImGui se descarga solo la primera vez.

```powershell
./build.ps1 -Run
```

El ejecutable queda en `build/Nexora.exe` y no necesita DLLs adicionales.

## apps.ini

La lista se guarda en `apps.ini`, al lado del ejecutable. Se puede editar a mano:

```ini
[Juegos]
Mi juego = C:\Juegos\MiJuego\juego.exe | --fullscreen

[Utilidades]
Bloc de notas = notepad.exe
```

Lo que va después de `|` son argumentos (opcional). Se aceptan variables de entorno como `%USERPROFILE%`.

## Estructura

| Archivo | Qué hace |
|---|---|
| `src/main.cpp` | Ventana Win32, DirectX 11 y bucle principal |
| `src/LauncherUI.*` | Toda la interfaz (barra lateral, rejilla, ventanas) |
| `src/AppConfig.*` | Categorías y aplicaciones, lectura/escritura de `apps.ini` |
| `src/IconCache.*` | Extrae los iconos de los programas y los convierte en texturas |
| `src/WinUtil.h` | Conversión UTF-8/UTF-16 y resolución de rutas |
