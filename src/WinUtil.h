#pragma once
// Utilidades pequeñas para hablar con la API de Windows (UTF-8 <-> UTF-16, rutas).
#include <windows.h>
#include <string>

inline std::wstring Widen(const std::string& s)
{
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

inline std::string Narrow(const std::wstring& w)
{
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

// Expande variables como %WINDIR% o %USERPROFILE%.
inline std::wstring ExpandEnv(const std::wstring& in)
{
    if (in.find(L'%') == std::wstring::npos) return in;
    DWORD n = ExpandEnvironmentStringsW(in.c_str(), nullptr, 0);
    std::wstring out(n, L'\0');
    ExpandEnvironmentStringsW(in.c_str(), out.data(), n);
    if (!out.empty() && out.back() == L'\0') out.pop_back();
    return out;
}

// Convierte "notepad.exe" en "C:\Windows\System32\notepad.exe" buscando en el PATH.
inline std::wstring ResolvePath(const std::wstring& raw)
{
    std::wstring path = ExpandEnv(raw);
    if (path.find_first_of(L"\\/") != std::wstring::npos) return path;
    wchar_t buf[MAX_PATH];
    if (SearchPathW(nullptr, path.c_str(), L".exe", MAX_PATH, buf, nullptr) > 0) return buf;
    return path;
}
