#include "IconCache.h"
#include "WinUtil.h"

#include <shellapi.h>
#include <cstdint>
#include <vector>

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
    // 1) Icono grande (64x64) del propio ejecutable.
    HICON icon = nullptr;
    UINT id = 0;
    UINT got = PrivateExtractIconsW(path.c_str(), 0, 64, 64, &icon, &id, 1, 0);
    if (got == 0 || got == 0xFFFFFFFF || !icon)
    {
        // 2) Si no, el icono que muestra el Explorador (accesos directos, .bat...).
        icon = nullptr;
        SHFILEINFOW sfi{};
        if (SHGetFileInfoW(path.c_str(), 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON))
            icon = sfi.hIcon;
    }
    if (!icon) return nullptr;

    ICONINFO ii{};
    if (!GetIconInfo(icon, &ii) || !ii.hbmColor)
    {
        if (ii.hbmMask) DeleteObject(ii.hbmMask);
        DestroyIcon(icon);
        return nullptr;
    }

    BITMAP bm{};
    GetObjectW(ii.hbmColor, sizeof(bm), &bm);
    const int w = bm.bmWidth, h = bm.bmHeight;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h; // de arriba a abajo
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    std::vector<uint8_t> px((size_t)w * h * 4);
    HDC dc = GetDC(nullptr);
    GetDIBits(dc, ii.hbmColor, 0, h, px.data(), &bi, DIB_RGB_COLORS);

    // Iconos antiguos sin canal alfa: la transparencia viene de la máscara.
    bool hasAlpha = false;
    for (size_t i = 3; i < px.size(); i += 4)
        if (px[i]) { hasAlpha = true; break; }
    if (!hasAlpha && ii.hbmMask)
    {
        std::vector<uint8_t> mask(px.size());
        GetDIBits(dc, ii.hbmMask, 0, h, mask.data(), &bi, DIB_RGB_COLORS);
        for (size_t i = 0; i < px.size(); i += 4)
            px[i + 3] = mask[i] ? 0 : 255;
    }
    ReleaseDC(nullptr, dc);
    DeleteObject(ii.hbmColor);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    DestroyIcon(icon);

    D3D11_TEXTURE2D_DESC td{};
    td.Width = w;
    td.Height = h;
    td.MipLevels = 1;
    td.ArraySize = 1;
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA sd{};
    sd.pSysMem = px.data();
    sd.SysMemPitch = (UINT)w * 4;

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
