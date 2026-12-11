#pragma once
#include "AppConfig.h"
#include "IconCache.h"

#include <filesystem>
#include <string>

struct ImFont;

class LauncherUI
{
public:
    LauncherUI(ID3D11Device* device, std::filesystem::path configPath, ImFont* titleFont);

    static void ApplyStyle();
    void Draw();
    void OnFileDropped(const std::string& pathUtf8);

private:
    void DrawSidebar();
    void DrawContent();
    void DrawAppTile(int index, float size);
    void DrawEditorModal();
    void DrawCategoryModal();

    void BeginEdit(int index, const std::string& path = {});
    void Launch(const AppEntry& app);
    void OpenLocation(const AppEntry& app);
    void Save();
    void SetStatus(const std::string& text, bool error = false);

    AppConfig m_config;
    std::filesystem::path m_configPath;
    IconCache m_icons;
    ImFont* m_titleFont;

    int m_selected = -1; // -1 = "Todas"
    char m_search[128] = {};
    int m_pendingDelete = -1;

    // Ventana de añadir / editar aplicación
    bool m_openEditor = false;
    int m_editIndex = -1; // -1 = nueva
    char m_editName[128] = {};
    char m_editPath[512] = {};
    char m_editArgs[256] = {};
    char m_editIcon[512] = {};
    int m_editCategory = 0;

    // Ventana de nueva categoría
    bool m_openCategory = false;
    char m_newCategory[64] = {};

    std::string m_status;
    bool m_statusError = false;
    double m_statusTime = -100.0;
};
