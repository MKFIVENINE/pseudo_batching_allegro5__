#include "SpriteBatcher.hpp"

#include <allegro5/allegro_primitives.h>

SpriteBatcher::SpriteBatcher(std::size_t maxSprites)
    : m_maxSprites(maxSprites) {
    m_vertices.resize(maxSprites * 6); 
}

void SpriteBatcher::begin() {
    m_visibleCount = 0; 

void SpriteBatcher::addQuad(float posX, float posY, float sizeX, float sizeY,
                             const AtlasRect& textureRect) {
    if (m_visibleCount >= m_maxSprites) return;

    const std::size_t base = m_visibleCount * 6;

    const float left = posX;
    const float top = posY;
    const float right = left + sizeX;
    const float bottom = top + sizeY;

    const float u0 = static_cast<float>(textureRect.x);
    const float v0 = static_cast<float>(textureRect.y);
    const float u1 = static_cast<float>(textureRect.x + textureRect.w);
    const float v1 = static_cast<float>(textureRect.y + textureRect.h);

    const ALLEGRO_COLOR white = al_map_rgb(255, 255, 255);

    m_vertices[base + 0] = ALLEGRO_VERTEX{left,  top,    0.f, u0, v0, white};
    m_vertices[base + 1] = ALLEGRO_VERTEX{right, top,    0.f, u1, v0, white};
    m_vertices[base + 2] = ALLEGRO_VERTEX{right, bottom, 0.f, u1, v1, white};

    m_vertices[base + 3] = ALLEGRO_VERTEX{left,  top,    0.f, u0, v0, white};
    m_vertices[base + 4] = ALLEGRO_VERTEX{right, bottom, 0.f, u1, v1, white};
    m_vertices[base + 5] = ALLEGRO_VERTEX{left,  bottom, 0.f, u0, v1, white};

    ++m_visibleCount;
}

void SpriteBatcher::flush(ALLEGRO_BITMAP* texture) {
    if (m_visibleCount == 0) return;

    al_draw_prim(m_vertices.data(), nullptr, texture, 0,
                 static_cast<int>(m_visibleCount * 6), ALLEGRO_PRIM_TRIANGLE_LIST);
}