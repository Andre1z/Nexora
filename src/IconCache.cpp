#include "IconCache.h"
#include "WinUtil.h"

#include <shellapi.h>
#include <shobjidl.h>
#include <cstdint>
#include <vector>

namespace
{
struct Pixels
{
    int w = 0, h = 0;
    std::vector<uint8_t> bgra;
};

// Copia un HBITMAP a un buffer BGRA de arriba a abajo.
bool ReadBitmap(HBITMAP bmp, Pixels& out)
{
    BITMAP bm{};
    if (!GetObjectW(bmp, sizeof(bm), &bm) || bm.bmWidth <= 0 || bm.bmHeight <= 0) return false;
    out.w = bm.bmWidth;
    out.h = bm.bmHeight;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = out.w;
    bi.bmiHeader.biHeight = -out.h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    out.bgra.resize((size_t)out.w * out.h * 4);
    HDC dc = GetDC(nullptr);
    int lines = GetDIBits(dc, bmp, 0, out.h, out.bgra.data(), &bi, DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    return lines == out.h;
}

bool HasAlpha(const Pixels& p)
{
    for (size_t i = 3; i < p.bgra.size(); i += 4)
        if (p.bgra[i]) return true;
    return false;
}

// HICON -> píxeles (destruye el icono).
bool IconToPixels(HICON icon, Pixels& out)
{
    ICONINFO ii{};
    bool ok = GetIconInfo(icon, &ii) && ii.hbmColor && ReadBitmap(ii.hbmColor, out);
    // Iconos antiguos sin canal alfa: la transparencia viene de la máscara.
    if (ok && !HasAlpha(out) && ii.hbmMask)
    {
        Pixels mask;
        if (ReadBitmap(ii.hbmMask, mask) && mask.bgra.size() == out.bgra.size())
            for (size_t i = 0; i < out.bgra.size(); i += 4) out.bgra[i + 3] = mask.bgra[i] ? 0 : 255;
    }
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    DestroyIcon(icon);
    return ok;
}

// Icono a través del Shell: sirve para apps de la Microsoft Store
// (shell:AppsFolder\...), accesos directos y cualquier archivo.
bool ShellImage(const std::wstring& path, Pixels& out)
{
    IShellItemImageFactory* factory = nullptr;
    if (FAILED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_IShellItemImageFactory,
                                           reinterpret_cast<void**>(&factory))))
        return false;
    HBITMAP bmp = nullptr;
    HRESULT hr = factory->GetImage(SIZE{64, 64}, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &bmp);
    factory->Release();
    if (FAILED(hr) || !bmp) return false;
    bool ok = ReadBitmap(bmp, out);
    DeleteObject(bmp);
    if (ok && !HasAlpha(out))
        for (size_t i = 3; i < out.bgra.size(); i += 4) out.bgra[i] = 255;
    return ok;
}

bool LoadPixels(const std::wstring& path, Pixels& out)
{
    // 1) Icono grande (64x64) de un .exe, .dll o .ico.
    HICON icon = nullptr;
    UINT id = 0;
    UINT got = PrivateExtractIconsW(path.c_str(), 0, 64, 64, &icon, &id, 1, 0);
    if (got != 0 && got != 0xFFFFFFFF && icon) return IconToPixels(icon, out);

    // 2) Lo que muestra el Explorador (apps de la Store, .lnk, .bat...).
    if (ShellImage(path, out)) return true;

    // 3) Último recurso.
    SHFILEINFOW sfi{};
    if (SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON) && sfi.hIcon)
        return IconToPixels(sfi.hIcon, out);
    return false;
}
} // namespace

IconCache::~IconCache()
{
    for (auto& [path, srv] : m_cache)
        if (srv) srv->Release();
}

ID3D11ShaderResourceView* IconCache::Get(const std::string& pathUtf8)
{
    auto it = m_cache.find(pathUtf8);
    if (it != m_cache.end()) return it->second;
    ID3D11ShaderResourceView* srv = Load(ResolvePath(Widen(pathUtf8)));
    m_cache[pathUtf8] = srv; // también guardamos nullptr para no reintentar cada frame
    return srv;
}

ID3D11ShaderResourceView* IconCache::Load(const std::wstring& path)
{
    Pixels px;
    if (!LoadPixels(path, px)) return nullptr;

    D3D11_TEXTURE2D_DESC td{};
    td.Width = px.w;
    td.Height = px.h;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = px.bgra.data();
    sd.SysMemPitch = (UINT)px.w * 4;

    ID3D11Texture2D* tex = nullptr;
    if (FAILED(m_device->CreateTexture2D(&td, &sd, &tex))) return nullptr;

    D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
    sv.Format = td.Format;
    sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    sv.Texture2D.MipLevels = 1;

    ID3D11ShaderResourceView* srv = nullptr;
    m_device->CreateShaderResourceView(tex, &sv, &srv);
    tex->Release();
    return srv;
}
