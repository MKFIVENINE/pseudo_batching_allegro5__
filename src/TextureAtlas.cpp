#include "TextureAtlas.hpp"

#include <allegro5/allegro_primitives.h>

#include <array>

namespace {
struct RGB {
    unsigned char r, g, b;
};
} 

TextureAtlas::TextureAtlas() {
    const int size = kGridSize * kCellPixels;

    al_set_new_bitmap_flags(ALLEGRO_VIDEO_BITMAP);
    m_bitmap = al_create_bitmap(size, size);

    ALLEGRO_BITMAP* previousTarget = al_get_target_bitmap();
    al_set_target_bitmap(m_bitmap);

    const std::array<RGB, 16> palette = {{
        {231, 76, 60},  {230, 126, 34}, {241, 196, 15},
        {46, 204, 113}, {26, 188, 156}, {52, 152, 219},
        {41, 128, 185}, {155, 89, 182}, {142, 68, 173},
        {52, 73, 94},   {149, 165, 166}, {211, 84, 0},
        {39, 174, 96},  {22, 160, 133}, {192, 57, 43},
        {127, 140, 141}
    }};

    al_clear_to_color(al_map_rgb(255, 255, 255));

    for (int row = 0; row < kGridSize; ++row) {
        for (int col = 0; col < kGridSize; ++col) {
            const int idx = row * kGridSize + col;
            const RGB& p = palette[static_cast<std::size_t>(idx) % palette.size()];
            const ALLEGRO_COLOR fill = al_map_rgb(p.r, p.g, p.b);
            const ALLEGRO_COLOR border = al_map_rgb(p.r / 2, p.g / 2, p.b / 2);

            const float x0 = static_cast<float>(col * kCellPixels);
            const float y0 = static_cast<float>(row * kCellPixels);
            const float x1 = x0 + static_cast<float>(kCellPixels);
            const float y1 = y0 + static_cast<float>(kCellPixels);

            al_draw_filled_rectangle(x0, y0, x1, y1, fill);
            al_draw_rectangle(x0 + 1.f, y0 + 1.f, x1 - 1.f, y1 - 1.f, border, 2.f);
        }
    }

    al_set_target_bitmap(previousTarget);
}

TextureAtlas::~TextureAtlas() {
    if (m_bitmap) al_destroy_bitmap(m_bitmap);
}

AtlasRect TextureAtlas::cellRect(int index) const {
    const int col = index % kGridSize;
    const int row = (index / kGridSize) % kGridSize;
    return AtlasRect{col * kCellPixels, row * kCellPixels, kCellPixels, kCellPixels};
}