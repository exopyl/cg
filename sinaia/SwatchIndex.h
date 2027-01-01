#pragma once

// Pastilles de couleur de l'arbre des matériaux, sans wxWidgets, pour être testées
// dans TU. MyFrame::UpdatePropertiesGrid les dessine et les range dans la liste
// d'images de l'arbre.

#include <map>
#include <tuple>

namespace sinaia {

struct SwatchColor
{
    unsigned char r = 0;
    unsigned char g = 0;
    unsigned char b = 0;

    bool operator<(const SwatchColor& o) const { return std::tie(r, g, b) < std::tie(o.r, o.g, o.b); }
};

// Les composantes viennent de Material en 0..1, mais rien ne le garantit (un MTL mal
// formé peut porter n'importe quoi) : elles sont bornées.
inline SwatchColor ToSwatchColor(float r, float g, float b)
{
    auto to8 = [](float v) -> unsigned char
    {
        const int i = (int)(v * 255.f + 0.5f);
        return (unsigned char)(i < 0 ? 0 : (i > 255 ? 255 : i));
    };
    return { to8(r), to8(g), to8(b) };
}

// Indice d'image de chaque couleur : une image par couleur DISTINCTE, quel que soit
// le nombre de lignes de l'arbre qui la montrent.
class SwatchIndex
{
public:
    // `add` crée l'image d'une couleur nouvelle et rend son indice.
    template <typename Add>
    int IndexOf(const SwatchColor& color, Add&& add)
    {
        const auto known = m_indices.find(color);
        if (known != m_indices.end())
            return known->second;
        const int index = add(color);
        m_indices.emplace(color, index);
        return index;
    }

private:
    std::map<SwatchColor, int> m_indices;
};

} // namespace sinaia
