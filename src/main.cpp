#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <vector>

#include "Benchmark.hpp"
#include "SpriteBatcher.hpp"
#include "TextureAtlas.hpp"

namespace {

constexpr int kWindowWidth = 1280;
constexpr int kWindowHeight = 720;

constexpr float kWorldWidth = kWindowWidth * 3.f;
constexpr float kWorldHeight = kWindowHeight * 3.f;

constexpr float kSpriteSize = 16.f;
constexpr float kMinSpeed = 30.f;
constexpr float kMaxSpeed = 90.f;

const std::array<std::size_t, 5> kDensityLevels = {1000, 5000, 20000, 100000, 500000};
constexpr std::size_t kMaxSprites = 500000;

enum class RenderMode { Unbatched, Batched };

struct Vec2 {
    float x = 0.f, y = 0.f;
};

struct FRect {
    float left = 0.f, top = 0.f, width = 0.f, height = 0.f;
};

struct SpriteData {
    Vec2 position;
    Vec2 velocity;
    int atlasIndex;
};

std::vector<SpriteData> generateSprites(std::size_t count, std::mt19937& rng) {
    std::uniform_real_distribution<float> distX(0.f, kWorldWidth - kSpriteSize);
    std::uniform_real_distribution<float> distY(0.f, kWorldHeight - kSpriteSize);
    std::uniform_real_distribution<float> distSpeed(kMinSpeed, kMaxSpeed);
    std::uniform_real_distribution<float> distAngle(0.f, 6.28318f);
    std::uniform_int_distribution<int> distAtlas(0, 15);

    std::vector<SpriteData> sprites;
    sprites.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const float angle = distAngle(rng);
        const float speed = distSpeed(rng);
        sprites.push_back(SpriteData{
            Vec2{distX(rng), distY(rng)},
            Vec2{std::cos(angle) * speed, std::sin(angle) * speed},
            distAtlas(rng)
        });
    }
    return sprites;
}

void updateSprites(std::vector<SpriteData>& sprites, float dt) {
    for (auto& s : sprites) {
        s.position.x += s.velocity.x * dt;
        s.position.y += s.velocity.y * dt;
        if (s.position.x < 0.f || s.position.x > kWorldWidth - kSpriteSize) {
            s.velocity.x = -s.velocity.x;
            s.position.x = std::max(0.f, std::min(s.position.x, kWorldWidth - kSpriteSize));
        }
        if (s.position.y < 0.f || s.position.y > kWorldHeight - kSpriteSize) {
            s.velocity.y = -s.velocity.y;
            s.position.y = std::max(0.f, std::min(s.position.y, kWorldHeight - kSpriteSize));
        }
    }
}

bool isVisible(const Vec2& pos, const FRect& view) {
    return !(pos.x + kSpriteSize < view.left || pos.x > view.left + view.width ||
             pos.y + kSpriteSize < view.top || pos.y > view.top + view.height);
}

ALLEGRO_FONT* loadAnyFont(int size) {
    const std::array<const char*, 5> candidates = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSans.ttf",
        "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
    };
    for (const char* path : candidates) {
        ALLEGRO_FONT* font = al_load_ttf_font(path, size, 0);
        if (font) return font;
    }
    return nullptr;
}

std::string formatMs(float ms) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(3) << ms;
    return oss.str();
}

std::string formatPercent(float pct) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << pct << " %";
    return oss.str();
}

} // namespace

int main() {
    if (!al_init()) {
        std::cerr << "Error al inicializar Allegro5.\n";
        return 1;
    }
    al_install_keyboard();
    al_install_mouse();
    if (!al_init_primitives_addon()) {
        std::cerr << "Error al inicializar allegro_primitives.\n";
        return 1;
    }
    al_init_font_addon();
    if (!al_init_ttf_addon()) {
        std::cerr << "Error al inicializar allegro_ttf.\n";
        return 1;
    }

    al_set_new_display_option(ALLEGRO_VSYNC, 2, ALLEGRO_SUGGEST); // vsync OFF
    ALLEGRO_DISPLAY* display = al_create_display(kWindowWidth, kWindowHeight);
    if (!display) {
        std::cerr << "Error al crear la ventana.\n";
        return 1;
    }
    al_set_window_title(display, "Pseudo-Batching Demo - Allegro5 (Tesis Salazar Naupa)");

    ALLEGRO_FONT* font = loadAnyFont(14);
    if (!font) {
        std::cerr << "No se encontro ninguna fuente TTF del sistema.\n"
                  << "Instala una con: sudo apt install fonts-dejavu-core\n";
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();
    al_register_event_source(queue, al_get_display_event_source(display));
    al_register_event_source(queue, al_get_keyboard_event_source());
    al_register_event_source(queue, al_get_mouse_event_source());

    std::mt19937 rng(std::random_device{}());

    TextureAtlas atlas;
    SpriteBatcher batcher(kMaxSprites);

    std::size_t densityIndex = 0;
    RenderMode mode = RenderMode::Unbatched;

    std::vector<SpriteData> sprites = generateSprites(kDensityLevels[densityIndex], rng);
    FrameTimeSampler sampler;
    std::array<DensityResult, kDensityLevels.size()> results{};

    const FRect viewRect{
        (kWorldWidth - kWindowWidth) / 2.f,
        (kWorldHeight - kWindowHeight) / 2.f,
        static_cast<float>(kWindowWidth),
        static_cast<float>(kWindowHeight)
    };

    const float buttonX = kWindowWidth - 245.f;
    const float buttonY = 10.f;
    const float buttonW = 230.f;
    const float buttonH = 34.f;

    auto resetSampleForCurrentState = [&]() { sampler.reset(); };

    auto regenerateSprites = [&]() {
        sprites = generateSprites(kDensityLevels[densityIndex], rng);
        resetSampleForCurrentState();
    };

    bool running = true;
    double lastTime = al_get_time();

    while (running) {
        ALLEGRO_EVENT ev;
        while (al_get_next_event(queue, &ev)) {
            if (ev.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
                running = false;
            } else if (ev.type == ALLEGRO_EVENT_KEY_DOWN) {
                switch (ev.keyboard.keycode) {
                    case ALLEGRO_KEY_ESCAPE:
                        running = false;
                        break;
                    case ALLEGRO_KEY_UP:
                        if (densityIndex + 1 < kDensityLevels.size()) {
                            ++densityIndex;
                            regenerateSprites();
                        }
                        break;
                    case ALLEGRO_KEY_DOWN:
                        if (densityIndex > 0) {
                            --densityIndex;
                            regenerateSprites();
                        }
                        break;
                    case ALLEGRO_KEY_SPACE:
                    case ALLEGRO_KEY_B:
                        mode = (mode == RenderMode::Unbatched) ? RenderMode::Batched
                                                                : RenderMode::Unbatched;
                        resetSampleForCurrentState();
                        break;
                    case ALLEGRO_KEY_R:
                        results.fill(DensityResult{});
                        resetSampleForCurrentState();
                        break;
                    default:
                        break;
                }
            } else if (ev.type == ALLEGRO_EVENT_MOUSE_BUTTON_DOWN) {
                if (ev.mouse.button == 1) {
                    const float mx = static_cast<float>(ev.mouse.x);
                    const float my = static_cast<float>(ev.mouse.y);
                    if (mx >= buttonX && mx <= buttonX + buttonW &&
                        my >= buttonY && my <= buttonY + buttonH) {
                        mode = (mode == RenderMode::Unbatched) ? RenderMode::Batched
                                                                : RenderMode::Unbatched;
                        resetSampleForCurrentState();
                    }
                }
            }
        }
        if (!running) break;

        const double now = al_get_time();
        const float dt = static_cast<float>(now - lastTime);
        lastTime = now;
        updateSprites(sprites, dt);

        al_clear_to_color(al_map_rgb(18, 18, 24));

        ALLEGRO_TRANSFORM worldTransform;
        al_identity_transform(&worldTransform);
        al_translate_transform(&worldTransform, -viewRect.left, -viewRect.top);
        al_use_transform(&worldTransform);

        al_draw_rectangle(viewRect.left + 1.f, viewRect.top + 1.f,
                           viewRect.left + viewRect.width - 1.f,
                           viewRect.top + viewRect.height - 1.f,
                           al_map_rgba(255, 255, 255, 60), 2.f);

        const double drawStart = al_get_time();
        std::size_t drawCalls = 0;

        if (mode == RenderMode::Unbatched) {
            ALLEGRO_BITMAP* atlasBmp = atlas.bitmap();
            const float scale = kSpriteSize / static_cast<float>(TextureAtlas::kCellPixels);
            for (const auto& s : sprites) {
                const AtlasRect r = atlas.cellRect(s.atlasIndex);
                al_draw_scaled_bitmap(atlasBmp,
                    static_cast<float>(r.x), static_cast<float>(r.y),
                    static_cast<float>(r.w), static_cast<float>(r.h),
                    s.position.x, s.position.y,
                    r.w * scale, r.h * scale, 0);
                ++drawCalls;
            }
        } else {
            batcher.begin();
            for (const auto& s : sprites) {
                if (isVisible(s.position, viewRect)) {
                    batcher.addQuad(s.position.x, s.position.y, kSpriteSize, kSpriteSize,
                                     atlas.cellRect(s.atlasIndex));
                }
            }
            batcher.flush(atlas.bitmap());
            drawCalls = (batcher.visibleCount() > 0) ? 1 : 0;
        }

        const double drawEnd = al_get_time();
        const float frameMs = static_cast<float>((drawEnd - drawStart) * 1000.0);
        sampler.addSample(frameMs);
        if (sampler.isReady()) {
            DensityResult& r = results[densityIndex];
            if (mode == RenderMode::Unbatched) r.baseMs = sampler.average();
            else r.batchMs = sampler.average();
        }

        ALLEGRO_TRANSFORM identity;
        al_identity_transform(&identity);
        al_use_transform(&identity);

        std::ostringstream hud;
        hud << "Densidad: N = " << kDensityLevels[densityIndex]
            << "  (nivel " << (densityIndex + 1) << "/5 - flecha ARRIBA/ABAJO cambia)\n"
            << "Modo: " << (mode == RenderMode::Unbatched ? "SIN BATCHING (T_base)"
                                                            : "PSEUDO-BATCHING (T_batch)")
            << "   [ESPACIO / B / click boton para alternar]\n"
            << "Draw calls este fotograma: " << drawCalls
            << "   Sprites visibles: "
            << (mode == RenderMode::Batched ? batcher.visibleCount() : sprites.size()) << "\n"
            << "Muestra: " << sampler.count() << "/" << FrameTimeSampler::kSampleCount;
        if (sampler.isReady()) {
            hud << "  ->  promedio = " << formatMs(sampler.average()) << " ms (congelado)";
        } else {
            hud << "  (midiendo...)";
        }
        hud << "\nFPS instantaneo: " << (dt > 0.f ? static_cast<int>(1.f / dt) : 0)
            << "   R = reiniciar tabla   ESC = salir";

        al_draw_filled_rectangle(6.f, 6.f, kWindowWidth - 14.f, 106.f, al_map_rgba(0, 0, 0, 160));
        al_draw_multiline_text(font, al_map_rgb(255, 255, 255), 12.f, 12.f,
                                kWindowWidth - 24.f, 18.f, ALLEGRO_ALIGN_LEFT, hud.str().c_str());

        const ALLEGRO_COLOR buttonColor = (mode == RenderMode::Unbatched)
            ? al_map_rgb(150, 40, 40) : al_map_rgb(40, 130, 70);
        al_draw_filled_rectangle(buttonX, buttonY, buttonX + buttonW, buttonY + buttonH, buttonColor);
        al_draw_rectangle(buttonX, buttonY, buttonX + buttonW, buttonY + buttonH,
                           al_map_rgb(255, 255, 255), 2.f);
        al_draw_text(font, al_map_rgb(255, 255, 255), buttonX + 12.f, buttonY + 8.f,
                     ALLEGRO_ALIGN_LEFT,
                     mode == RenderMode::Unbatched ? "Cambiar a BATCHING"
                                                    : "Cambiar a SIN BATCHING");
        std::ostringstream table;
        table << std::left
              << std::setw(12) << "Densidad" << std::setw(14) << "T_base(ms)"
              << std::setw(14) << "T_batch(ms)" << "Reduccion(%)\n";
        table << "--------------------------------------------------------\n";
        for (std::size_t i = 0; i < kDensityLevels.size(); ++i) {
            const DensityResult& r = results[i];
            table << std::left << std::setw(12) << kDensityLevels[i]
                  << std::setw(14) << (r.hasBase() ? formatMs(r.baseMs) : std::string("-"))
                  << std::setw(14) << (r.hasBatch() ? formatMs(r.batchMs) : std::string("-"))
                  << (r.hasBoth() ? formatPercent(r.reductionPercent()) : std::string("-"))
                  << (i == densityIndex ? "  <-- actual" : "")
                  << "\n";
        }

        al_draw_filled_rectangle(6.f, kWindowHeight - 156.f, 566.f, kWindowHeight - 18.f,
                                  al_map_rgba(0, 0, 0, 170));
        al_draw_multiline_text(font, al_map_rgb(255, 230, 150), 12.f, kWindowHeight - 150.f,
                                548.f, 18.f, ALLEGRO_ALIGN_LEFT, table.str().c_str());

        al_flip_display();
    }

    std::cout << "\n=== Resultados finales (copiar al Cuadro 5.1 / 5.2) ===\n";
    for (std::size_t i = 0; i < kDensityLevels.size(); ++i) {
        const DensityResult& r = results[i];
        std::cout << kDensityLevels[i] << " & "
                  << (r.hasBase() ? formatMs(r.baseMs) : "-") << " & "
                  << (r.hasBatch() ? formatMs(r.batchMs) : "-") << " & "
                  << (r.hasBoth() ? formatPercent(r.reductionPercent()) : "-") << " \\\\\n";
    }

    al_destroy_event_queue(queue);
    al_destroy_font(font);
    al_destroy_display(display);
    return 0;
}