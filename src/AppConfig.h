#pragma once
#include <filesystem>
#include <string>
#include <vector>

struct AppEntry
{
    std::string name;     // Nombre visible
    std::string path;     // Ejecutable, acceso directo, .bat, URL...
    std::string args;     // Argumentos opcionales
    std::string category; // Categoría a la que pertenece
};

// Lista de categorías y aplicaciones, guardada en un archivo apps.ini:
//
//   [Juegos]
//   Mi juego = C:\Juegos\juego.exe | --fullscreen
//
// Todo lo que va tras '|' son argumentos (opcional).
class AppConfig
{
public:
    std::vector<std::string> categories;
    std::vector<AppEntry> apps;

    bool Load(const std::filesystem::path& file);
    bool Save(const std::filesystem::path& file) const;
    void LoadDefaults();

    bool AddCategory(const std::string& name);
    int CountIn(const std::string& category) const;
};
