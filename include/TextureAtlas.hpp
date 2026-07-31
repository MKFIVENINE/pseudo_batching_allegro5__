#pragma once

#include <allegro5/allegro.h>


struct AtlasRect {
    int x = 0, y = 0, w = 0, h = 0;
};


class TextureAtlas {
public:
    static constexpr int kGridSize = 4;     // 4x4 = 16 celdas / colores
    static constexpr int kCellPixels = 64;  // tamaño de cada celda en la textura

    TextureAtlas();
    ~TextureAtlas();

    TextureAtlas(const TextureAtlas&) = delete;
    TextureAtlas& operator=(const TextureAtlas&) = delete;

    ALLEGRO_BITMAP* bitmap() const { return m_bitmap; }
    AtlasRect cellRect(int index) const;
    int cellCount() const { return kGridSize * kGridSize; }

private:
    ALLEGRO_BITMAP* m_bitmap = nullptr;
};