#include "AppConfig.h"

#include <algorithm>
#include <fstream>

static std::string Trim(const std::string& s)
{
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

bool AppConfig::Load(const std::filesystem::path& file)
{
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;

    categories.clear();
    apps.clear();

    std::string line, current;
    bool first = true;
    while (std::getline(in, line))
    {
        if (first)
        {
            first = false;
            if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3); // BOM UTF-8
        }
        line = Trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;

        if (line.front() == '[' && line.back() == ']')
        {
            current = Trim(line.substr(1, line.size() - 2));
            AddCategory(current);
            continue;
        }

        size_t eq = line.find('=');
        if (eq == std::string::npos || current.empty()) continue;

        AppEntry app;
        app.category = current;
        app.name = Trim(line.substr(0, eq));
        std::string rest = Trim(line.substr(eq + 1));
        size_t bar = rest.find('|');
        if (bar != std::string::npos)
        {
            app.path = Trim(rest.substr(0, bar));
            std::string tail = rest.substr(bar + 1);
            size_t bar2 = tail.rfind('|');
            if (bar2 != std::string::npos)
            {
                app.args = Trim(tail.substr(0, bar2));
                app.icon = Trim(tail.substr(bar2 + 1));
            }
            else
            {
                app.args = Trim(tail);
            }
        }
        else
        {
            app.path = rest;
        }
        if (!app.name.empty() && !app.path.empty()) apps.push_back(app);
    }
    return true;
}

bool AppConfig::Save(const std::filesystem::path& file) const
{
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    if (!out) return false;

    out << "; Nexora - lista de aplicaciones\n"
           "; Formato:  Nombre = ruta | argumentos | icono   (argumentos e icono opcionales)\n\n";
    for (const auto& cat : categories)
    {
        out << '[' << cat << "]\n";
        for (const auto& app : apps)
        {
            if (app.category != cat) continue;
            out << app.name << " = " << app.path;
            if (!app.args.empty() || !app.icon.empty()) out << " | " << app.args;
            if (!app.icon.empty()) out << " | " << app.icon;
            out << '\n';
        }
        out << '\n';
    }
    return true;
}

void AppConfig::LoadDefaults()
{
    categories = {"Utilidades", "Herramientas", "Juegos"};
    apps = {
        {"Bloc de notas", "notepad.exe", "", "Utilidades"},
        {"Calculadora", "calc.exe", "", "Utilidades"},
        {"Paint", "mspaint.exe", "", "Utilidades"},
        {"Explorador", "explorer.exe", "", "Herramientas"},
        {"Terminal (CMD)", "cmd.exe", "", "Herramientas"},
        {"PowerShell", "powershell.exe", "", "Herramientas"},
        {"Administrador de tareas", "taskmgr.exe", "", "Herramientas"},
        {"Panel de control", "control.exe", "", "Herramientas"},
    };
}

bool AppConfig::AddCategory(const std::string& name)
{
    if (name.empty()) return false;
    if (std::find(categories.begin(), categories.end(), name) != categories.end()) return false;
    categories.push_back(name);
    return true;
}

int AppConfig::CountIn(const std::string& category) const
{
    return (int)std::count_if(apps.begin(), apps.end(),
                              [&](const AppEntry& a) { return a.category == category; });
}
