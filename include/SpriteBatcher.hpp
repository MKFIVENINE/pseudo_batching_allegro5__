#pragma once

#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h> 
#include <cstddef>
#include <vector>

#include "TextureAtlas.hpp"


class SpriteBatcher {
public:
    explicit SpriteBatcher(std::size_t maxSprites);

    void begin();

    void addQuad(float posX, float posY, float sizeX, float sizeY,
                 const AtlasRect& textureRect);

    void flush(ALLEGRO_BITMAP* texture);

    std::size_t visibleCount() const { return m_visibleCount; }
    std::size_t capacity() const { return m_maxSprites; }

private:
    std::size_t m_maxSprites;
    std::size_t m_visibleCount = 0;
    std::vector<ALLEGRO_VERTEX> m_vertices; // preasignado a maxSprites * 6
};