#pragma once
#include <d3d11.h>
#include <string>
#include <unordered_map>

// Extrae el icono de cada ejecutable y lo guarda como textura de DirectX 11
// para poder dibujarlo con ImGui. Cada ruta se carga una sola vez.
class IconCache
{
public:
    explicit IconCache(ID3D11Device* device) : m_device(device) {}
    ~IconCache();

    // Devuelve nullptr si el archivo no tiene icono o no existe.
    ID3D11ShaderResourceView* Get(const std::string& pathUtf8);

private:
    ID3D11ShaderResourceView* Load(const std::wstring& path);

    ID3D11Device* m_device;
    std::unordered_map<std::string, ID3D11ShaderResourceView*> m_cache;
};
