#define IMGUI_DEFINE_MATH_OPERATORS
#include "LauncherUI.h"
#include "WinUtil.h"

#include "imgui.h"

#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
const ImVec4 kAccent = ImVec4(0.47f, 0.42f, 0.98f, 1.00f);
const ImVec4 kSidebarBg = ImVec4(0.075f, 0.075f, 0.095f, 1.00f);
const ImVec4 kContentBg = ImVec4(0.105f, 0.105f, 0.130f, 1.00f);

void CopyTo(char* dst, size_t size, const std::string& src)
{
    snprintf(dst, size, "%s", src.c_str());
}

std::string ToLowerAscii(std::string s)
{
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Recorta un texto UTF-8 con "..." para que quepa en `maxWidth` píxeles.
std::string Ellipsize(const std::string& text, float maxWidth)
{
    if (ImGui::CalcTextSize(text.c_str()).x <= maxWidth) return text;
    std::string s = text;
    while (!s.empty())
    {
        while (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back(); // bytes de continuación
        if (!s.empty()) s.pop_back();
        if (ImGui::CalcTextSize((s + "...").c_str()).x <= maxWidth) break;
    }
    return s + "...";
}

std::string FileStem(const std::string& pathUtf8)
{
    return Narrow(std::filesystem::path(Widen(pathUtf8)).stem().wstring());
}

bool BrowseForFile(std::string& out)
{
    wchar_t buf[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = L"Programas y accesos directos\0*.exe;*.lnk;*.bat;*.cmd;*.url\0"
                      L"Todos los archivos\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Elegir aplicación";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&ofn)) return false;
    out = Narrow(buf);
    return true;
}
} // namespace

LauncherUI::LauncherUI(ID3D11Device* device, std::filesystem::path configPath, ImFont* titleFont)
    : m_configPath(std::move(configPath)), m_icons(device), m_titleFont(titleFont)
{
    if (!m_config.Load(m_configPath) || m_config.categories.empty())
    {
        m_config.LoadDefaults();
        Save();
    }
}

void LauncherUI::ApplyStyle()
{
    ImGuiStyle& st = ImGui::GetStyle();
    ImGui::StyleColorsDark(&st);
    st.WindowRounding = 10.0f;
    st.ChildRounding = 0.0f;
    st.FrameRounding = 7.0f;
    st.PopupRounding = 8.0f;
    st.GrabRounding = 6.0f;
    st.FramePadding = ImVec2(10, 7);
    st.ItemSpacing = ImVec2(10, 8);
    st.WindowPadding = ImVec2(18, 16);
    st.WindowBorderSize = 0.0f;
    st.PopupBorderSize = 1.0f;
    st.SelectableTextAlign = ImVec2(0.0f, 0.5f);

    ImVec4* c = st.Colors;
    c[ImGuiCol_WindowBg] = kContentBg;
    c[ImGuiCol_ChildBg] = ImVec4(0, 0, 0, 0);
    c[ImGuiCol_PopupBg] = ImVec4(0.13f, 0.13f, 0.16f, 1.0f);
    c[ImGuiCol_Border] = ImVec4(0.22f, 0.22f, 0.28f, 1.0f);
    c[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.15f, 0.19f, 1.0f);
    c[ImGuiCol_FrameBgHovered] = ImVec4(0.19f, 0.19f, 0.24f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(0.22f, 0.22f, 0.28f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.18f, 0.18f, 0.23f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.24f, 0.24f, 0.31f, 1.0f);
    c[ImGuiCol_ButtonActive] = ImVec4(0.28f, 0.28f, 0.36f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.28f);
    c[ImGuiCol_HeaderHovered] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.18f);
    c[ImGuiCol_HeaderActive] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.38f);
    c[ImGuiCol_CheckMark] = kAccent;
    c[ImGuiCol_SliderGrab] = kAccent;
    c[ImGuiCol_Separator] = ImVec4(0.20f, 0.20f, 0.26f, 1.0f);
    c[ImGuiCol_TextSelectedBg] = ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.35f);
    c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);
    c[ImGuiCol_ScrollbarBg] = ImVec4(0, 0, 0, 0);
}

// ---------------------------------------------------------------------------

void LauncherUI::Draw()
{
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PopStyleVar(2);

    DrawSidebar();
    ImGui::SameLine(0, 0);
    DrawContent();

    DrawEditorModal();
    DrawCategoryModal();
    ImGui::End();
}

void LauncherUI::DrawSidebar()
{
    const float fs = ImGui::GetFontSize();
    const float width = fs * 13.0f;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, kSidebarBg);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(fs * 0.9f, fs * 1.1f));
    ImGui::BeginChild("sidebar", ImVec2(width, 0), ImGuiChildFlags_AlwaysUseWindowPadding);

    ImGui::PushFont(m_titleFont);
    ImGui::TextColored(kAccent, "NEXORA");
    ImGui::PopFont();
    ImGui::TextDisabled("Tu launcher de aplicaciones");
    ImGui::Dummy(ImVec2(0, fs * 0.6f));
    ImGui::TextDisabled("CATEGORÍAS");

    const float rowH = fs * 2.0f;
    auto row = [&](const char* label, int idx, int count) {
        char id[200];
        snprintf(id, sizeof(id), "  %s##cat%d", label, idx);
        if (ImGui::Selectable(id, m_selected == idx, 0, ImVec2(0, rowH))) m_selected = idx;
        ImVec2 mn = ImGui::GetItemRectMin(), mx = ImGui::GetItemRectMax();
        char num[16];
        snprintf(num, sizeof(num), "%d", count);
        ImVec2 ts = ImGui::CalcTextSize(num);
        ImGui::GetWindowDrawList()->AddText(ImVec2(mx.x - ts.x - fs * 0.6f, mn.y + (rowH - ts.y) * 0.5f),
                                            ImGui::GetColorU32(ImGuiCol_TextDisabled), num);
        if (m_selected == idx) // barrita de color a la izquierda del seleccionado
            ImGui::GetWindowDrawList()->AddRectFilled(mn, ImVec2(mn.x + 3.0f, mx.y),
                                                      ImGui::GetColorU32(kAccent), 2.0f);
    };

    row("Todas", -1, (int)m_config.apps.size());

    int deleteCategory = -1;
    for (int i = 0; i < (int)m_config.categories.size(); ++i)
    {
        const std::string& cat = m_config.categories[i];
        int count = m_config.CountIn(cat);
        row(cat.c_str(), i, count);
        if (ImGui::BeginPopupContextItem())
        {
            if (ImGui::MenuItem("Añadir aplicación aquí"))
            {
                m_selected = i;
                BeginEdit(-1);
            }
            if (ImGui::MenuItem("Eliminar categoría", nullptr, false, count == 0)) deleteCategory = i;
            if (count > 0) ImGui::TextDisabled("(vacíala antes de eliminarla)");
            ImGui::EndPopup();
        }
    }
    if (deleteCategory >= 0)
    {
        SetStatus("Categoría \"" + m_config.categories[deleteCategory] + "\" eliminada");
        m_config.categories.erase(m_config.categories.begin() + deleteCategory);
        m_selected = -1;
        Save();
    }

    // Botón fijo abajo del todo
    const float btnH = ImGui::GetFrameHeight() + fs * 0.4f;
    const float bottom = ImGui::GetWindowHeight() - ImGui::GetStyle().WindowPadding.y - btnH;
    if (ImGui::GetCursorPosY() < bottom) ImGui::SetCursorPosY(bottom);
    if (ImGui::Button("+  Nueva categoría", ImVec2(-FLT_MIN, btnH)))
    {
        m_newCategory[0] = '\0';
        m_openCategory = true;
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void LauncherUI::DrawContent()
{
    const float fs = ImGui::GetFontSize();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(fs * 1.6f, fs * 1.2f));
    ImGui::BeginChild("content", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);

    // --- Cabecera ---------------------------------------------------------
    const bool all = m_selected < 0 || m_selected >= (int)m_config.categories.size();
    if (all) m_selected = -1;
    const std::string title = all ? "Todas las aplicaciones" : m_config.categories[m_selected];

    ImGui::PushFont(m_titleFont);
    ImGui::TextUnformatted(title.c_str());
    ImGui::PopFont();

    // Filtrado por categoría + búsqueda
    std::vector<int> visible;
    const std::string query = ToLowerAscii(m_search);
    for (int i = 0; i < (int)m_config.apps.size(); ++i)
    {
        const AppEntry& a = m_config.apps[i];
        if (!all && a.category != title) continue;
        if (!query.empty() && ToLowerAscii(a.name).find(query) == std::string::npos) continue;
        visible.push_back(i);
    }
    ImGui::TextDisabled("%d %s", (int)visible.size(), visible.size() == 1 ? "aplicación" : "aplicaciones");
    ImGui::Spacing();

    const float addW = fs * 11.0f;
    ImGui::SetNextItemWidth(std::min(fs * 22.0f, ImGui::GetContentRegionAvail().x - addW - fs));
    ImGui::InputTextWithHint("##search", "Buscar aplicación...", m_search, sizeof(m_search));
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(kAccent.x + 0.07f, kAccent.y + 0.07f, kAccent.z, 1));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(kAccent.x - 0.07f, kAccent.y - 0.07f, kAccent.z, 1));
    if (ImGui::Button("+  Añadir aplicación", ImVec2(addW, 0))) BeginEdit(-1);
    ImGui::PopStyleColor(3);

    ImGui::Dummy(ImVec2(0, fs * 0.3f));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, fs * 0.5f));

    // --- Rejilla de aplicaciones -----------------------------------------
    const float statusH = ImGui::GetTextLineHeightWithSpacing() + fs * 0.4f;
    ImGui::BeginChild("grid", ImVec2(0, -statusH));
    if (visible.empty())
    {
        ImGui::Dummy(ImVec2(0, fs * 3));
        const char* msg = m_search[0] ? "Ninguna aplicación coincide con la búsqueda."
                                      : "Aún no hay aplicaciones aquí.";
        const char* hint = "Pulsa \"+ Añadir aplicación\" o arrastra un .exe a la ventana.";
        float w = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX((w - ImGui::CalcTextSize(msg).x) * 0.5f);
        ImGui::TextUnformatted(msg);
        if (!m_search[0])
        {
            ImGui::SetCursorPosX((w - ImGui::CalcTextSize(hint).x) * 0.5f);
            ImGui::TextDisabled("%s", hint);
        }
    }
    else
    {
        const float tile = fs * 7.5f;
        const float gap = fs * 0.8f;
        const float avail = ImGui::GetContentRegionAvail().x;
        const int cols = std::max(1, (int)((avail + gap) / (tile + gap)));
        for (int n = 0; n < (int)visible.size(); ++n)
        {
            if (n % cols != 0) ImGui::SameLine(0, gap);
            else if (n > 0) ImGui::Dummy(ImVec2(0, gap * 0.25f));
            DrawAppTile(visible[n], tile);
        }
    }
    ImGui::EndChild();

    if (m_pendingDelete >= 0 && m_pendingDelete < (int)m_config.apps.size())
    {
        SetStatus("\"" + m_config.apps[m_pendingDelete].name + "\" eliminada del launcher");
        m_config.apps.erase(m_config.apps.begin() + m_pendingDelete);
        Save();
    }
    m_pendingDelete = -1;

    // --- Barra de estado ---------------------------------------------------
    if (ImGui::GetTime() - m_statusTime < 5.0 && !m_status.empty())
    {
        ImGui::Dummy(ImVec2(0, fs * 0.2f));
        ImGui::TextColored(m_statusError ? ImVec4(1.0f, 0.45f, 0.45f, 1) : ImVec4(0.55f, 0.85f, 0.6f, 1), "%s",
                           m_status.c_str());
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void LauncherUI::DrawAppTile(int index, float size)
{
    const AppEntry& app = m_config.apps[index];
    ImGui::PushID(index);

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 sz(size, size);
    if (ImGui::InvisibleButton("tile", sz)) Launch(app);
    const bool hovered = ImGui::IsItemHovered();
    const bool active = ImGui::IsItemActive();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal | ImGuiHoveredFlags_NoSharedDelay))
        ImGui::SetTooltip("%s\n%s%s%s", app.name.c_str(), app.path.c_str(), app.args.empty() ? "" : " ",
                          app.args.c_str());

    if (ImGui::BeginPopupContextItem("ctx"))
    {
        if (ImGui::MenuItem("Abrir")) Launch(app);
        if (ImGui::MenuItem("Abrir ubicación del archivo")) OpenLocation(app);
        if (ImGui::MenuItem("Editar")) BeginEdit(index);
        ImGui::Separator();
        if (ImGui::MenuItem("Quitar del launcher")) m_pendingDelete = index;
        ImGui::EndPopup();
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = size * 0.09f;
    ImU32 bg = ImGui::GetColorU32(active    ? ImVec4(0.20f, 0.20f, 0.29f, 1)
                                  : hovered ? ImVec4(0.16f, 0.16f, 0.22f, 1)
                                            : ImVec4(0.135f, 0.135f, 0.17f, 1));
    dl->AddRectFilled(pos, pos + sz, bg, rounding);
    if (hovered) dl->AddRect(pos, pos + sz, ImGui::GetColorU32(kAccent), rounding, 0, 1.5f);

    // Icono (o la inicial si no tiene)
    const float iconSz = size * 0.42f;
    const ImVec2 ip(pos.x + (size - iconSz) * 0.5f, pos.y + size * 0.15f);
    if (ID3D11ShaderResourceView* srv = m_icons.Get(app.icon.empty() ? app.path : app.icon))
    {
        dl->AddImage((ImTextureID)(intptr_t)srv, ip, ip + ImVec2(iconSz, iconSz));
    }
    else
    {
        const ImVec2 c = ip + ImVec2(iconSz, iconSz) * 0.5f;
        dl->AddCircleFilled(c, iconSz * 0.5f, ImGui::GetColorU32(ImVec4(kAccent.x, kAccent.y, kAccent.z, 0.8f)));
        char initial[2] = {(char)std::toupper((unsigned char)app.name[0]), 0};
        if ((unsigned char)initial[0] >= 0x80) initial[0] = '?';
        ImVec2 ts = ImGui::CalcTextSize(initial);
        dl->AddText(c - ts * 0.5f, IM_COL32_WHITE, initial);
    }

    // Nombre centrado
    const std::string label = Ellipsize(app.name, size - size * 0.12f);
    const ImVec2 ts = ImGui::CalcTextSize(label.c_str());
    dl->AddText(ImVec2(pos.x + (size - ts.x) * 0.5f, ip.y + iconSz + size * 0.11f),
                ImGui::GetColorU32(ImGuiCol_Text), label.c_str());

    ImGui::PopID();
}

// ---------------------------------------------------------------------------

void LauncherUI::BeginEdit(int index, const std::string& path)
{
    m_editIndex = index;
    if (index >= 0)
    {
        const AppEntry& a = m_config.apps[index];
        CopyTo(m_editName, sizeof(m_editName), a.name);
        CopyTo(m_editPath, sizeof(m_editPath), a.path);
        CopyTo(m_editArgs, sizeof(m_editArgs), a.args);
        CopyTo(m_editIcon, sizeof(m_editIcon), a.icon);
        auto it = std::find(m_config.categories.begin(), m_config.categories.end(), a.category);
        m_editCategory = it == m_config.categories.end() ? 0 : (int)(it - m_config.categories.begin());
    }
    else
    {
        CopyTo(m_editName, sizeof(m_editName), path.empty() ? "" : FileStem(path));
        CopyTo(m_editPath, sizeof(m_editPath), path);
        m_editArgs[0] = '\0';
        m_editIcon[0] = '\0';
        m_editCategory = std::max(0, m_selected);
    }
    m_openEditor = true;
}

void LauncherUI::DrawEditorModal()
{
    const float fs = ImGui::GetFontSize();
    if (m_openEditor)
    {
        ImGui::OpenPopup("##editor");
        m_openEditor = false;
    }
    ImGui::SetNextWindowSize(ImVec2(fs * 30.0f, 0));
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("##editor", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize))
        return;

    ImGui::PushFont(m_titleFont);
    ImGui::TextUnformatted(m_editIndex < 0 ? "Añadir aplicación" : "Editar aplicación");
    ImGui::PopFont();
    ImGui::Spacing();

    ImGui::TextDisabled("Nombre");
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::InputText("##name", m_editName, sizeof(m_editName));

    ImGui::TextDisabled("Ruta del programa");
    const float browseW = fs * 6.0f;
    ImGui::SetNextItemWidth(-browseW - ImGui::GetStyle().ItemSpacing.x);
    ImGui::InputText("##path", m_editPath, sizeof(m_editPath));
    ImGui::SameLine();
    if (ImGui::Button("Examinar", ImVec2(browseW, 0)))
    {
        std::string picked;
        if (BrowseForFile(picked))
        {
            CopyTo(m_editPath, sizeof(m_editPath), picked);
            if (!m_editName[0]) CopyTo(m_editName, sizeof(m_editName), FileStem(picked));
        }
    }

    ImGui::TextDisabled("Argumentos (opcional)");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText("##args", m_editArgs, sizeof(m_editArgs));

    ImGui::TextDisabled("Icono (opcional: .exe o .ico del que sacar el icono)");
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText("##icon", m_editIcon, sizeof(m_editIcon));

    ImGui::TextDisabled("Categoría");
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (m_editCategory >= (int)m_config.categories.size()) m_editCategory = 0;
    const char* preview = m_config.categories.empty() ? "(crea una categoría primero)"
                                                      : m_config.categories[m_editCategory].c_str();
    if (ImGui::BeginCombo("##cat", preview))
    {
        for (int i = 0; i < (int)m_config.categories.size(); ++i)
            if (ImGui::Selectable(m_config.categories[i].c_str(), i == m_editCategory)) m_editCategory = i;
        ImGui::EndCombo();
    }

    ImGui::Dummy(ImVec2(0, fs * 0.5f));
    const bool valid = m_editName[0] && m_editPath[0] && !m_config.categories.empty() &&
                       !std::strchr(m_editName, '=') && !std::strchr(m_editPath, '|');
    const float bw = fs * 6.5f;
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - bw * 2 -
                         ImGui::GetStyle().ItemSpacing.x);
    if (ImGui::Button("Cancelar", ImVec2(bw, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
        ImGui::CloseCurrentPopup();
    ImGui::SameLine();
    ImGui::BeginDisabled(!valid);
    ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
    if (ImGui::Button("Guardar", ImVec2(bw, 0)) || (valid && ImGui::IsKeyPressed(ImGuiKey_Enter)))
    {
        AppEntry entry{m_editName, m_editPath, m_editArgs, m_config.categories[m_editCategory], m_editIcon};
        if (m_editIndex >= 0 && m_editIndex < (int)m_config.apps.size())
            m_config.apps[m_editIndex] = entry;
        else
            m_config.apps.push_back(entry);
        Save();
        SetStatus("\"" + entry.name + "\" guardada en " + entry.category);
        ImGui::CloseCurrentPopup();
    }
    ImGui::PopStyleColor();
    ImGui::EndDisabled();

    ImGui::EndPopup();
}

void LauncherUI::DrawCategoryModal()
{
    const float fs = ImGui::GetFontSize();
    if (m_openCategory)
    {
        ImGui::OpenPopup("##newcat");
        m_openCategory = false;
    }
    ImGui::SetNextWindowSize(ImVec2(fs * 20.0f, 0));
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal("##newcat", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize))
        return;

    ImGui::PushFont(m_titleFont);
    ImGui::TextUnformatted("Nueva categoría");
    ImGui::PopFont();
    ImGui::Spacing();
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    bool enter = ImGui::InputTextWithHint("##catname", "Ej: Diseño, Música, Emuladores...", m_newCategory,
                                          sizeof(m_newCategory), ImGuiInputTextFlags_EnterReturnsTrue);
    ImGui::Dummy(ImVec2(0, fs * 0.3f));

    const float bw = fs * 6.0f;
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - bw * 2 -
                         ImGui::GetStyle().ItemSpacing.x);
    if (ImGui::Button("Cancelar", ImVec2(bw, 0)) || ImGui::IsKeyPressed(ImGuiKey_Escape))
        ImGui::CloseCurrentPopup();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, kAccent);
    if (ImGui::Button("Crear", ImVec2(bw, 0)) || enter)
    {
        std::string name = m_newCategory;
        name.erase(std::remove_if(name.begin(), name.end(), [](char c) { return c == '[' || c == ']'; }),
                   name.end());
        if (m_config.AddCategory(name))
        {
            m_selected = (int)m_config.categories.size() - 1;
            Save();
            SetStatus("Categoría \"" + name + "\" creada");
            ImGui::CloseCurrentPopup();
        }
        else
        {
            SetStatus(name.empty() ? "Escribe un nombre para la categoría" : "Esa categoría ya existe", true);
        }
    }
    ImGui::PopStyleColor();
    ImGui::EndPopup();
}

// ---------------------------------------------------------------------------

void LauncherUI::OnFileDropped(const std::string& pathUtf8)
{
    BeginEdit(-1, pathUtf8);
}

void LauncherUI::Launch(const AppEntry& app)
{
    const std::wstring file = ResolvePath(Widen(app.path));
    const std::wstring args = ExpandEnv(Widen(app.args));
    const std::filesystem::path p(file);
    // Carpeta de trabajo = la del programa (solo si es un archivo real, no shell: ni steam://)
    std::error_code ec;
    const std::wstring dir =
        std::filesystem::is_regular_file(p, ec) && p.has_parent_path() ? p.parent_path().wstring() : L"";

    HINSTANCE r = ShellExecuteW(nullptr, L"open", file.c_str(), args.empty() ? nullptr : args.c_str(),
                                dir.empty() ? nullptr : dir.c_str(), SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32)
        SetStatus("No se pudo abrir \"" + app.name + "\". Revisa la ruta.", true);
    else
        SetStatus("Abriendo " + app.name + "...");
}

void LauncherUI::OpenLocation(const AppEntry& app)
{
    std::wstring file = ResolvePath(Widen(app.path));
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) file = ResolvePath(Widen(app.icon)); // p. ej. juegos de Steam
    if (!std::filesystem::exists(file, ec))
    {
        SetStatus("\"" + app.name + "\" no es un archivo en disco (app de la Store o enlace)", true);
        return;
    }
    const std::wstring params = L"/select,\"" + file + L"\"";
    ShellExecuteW(nullptr, L"open", L"explorer.exe", params.c_str(), nullptr, SW_SHOWNORMAL);
}

void LauncherUI::Save()
{
    if (!m_config.Save(m_configPath)) SetStatus("No se pudo guardar " + Narrow(m_configPath.wstring()), true);
}

void LauncherUI::SetStatus(const std::string& text, bool error)
{
    m_status = text;
    m_statusError = error;
    m_statusTime = ImGui::GetTime();
}
