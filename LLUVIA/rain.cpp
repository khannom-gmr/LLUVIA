#include "rain.h"
#include <cstdlib>
#include <cmath>
#include <GL/glut.h>

static float frand(float a, float b) {
    return a + (b - a) * (float)std::rand() / (float)RAND_MAX;
}

RainSystem::RainSystem(int dropCount, float areaSize, float height, float groundY)
    : areaSize_(areaSize), height_(height), groundY_(groundY)
{
    drops_.resize(dropCount);
    for (auto &d : drops_) resetDrop(d, /*randomHeight=*/true);
}

// resetDrop: reubica una gota arriba del área, lista para caer de nuevo.
// randomHeight=true se usa solo al iniciar, para que no caigan todas
// sincronizadas la primera vez.
void RainSystem::resetDrop(Drop &d, bool randomHeight) {
    d.pos.x = frand(-areaSize_ * 0.5f, areaSize_ * 0.5f);
    d.pos.z = frand(-areaSize_ * 0.5f, areaSize_ * 0.5f);
    d.pos.y = randomHeight ? frand(groundY_ + 0.5f, height_) : height_;
    d.speed  = frand(5.f, 9.f);
    d.length = frand(0.25f, 0.45f);
    d.splashing = false;
    d.splashTimer = 0.f;
}

void RainSystem::update(float dt) {
    if (!enabled_ || dt <= 0.f) return;
    if (dt > 0.1f) dt = 0.1f;   // evita saltos grandes tras pausas/drag largo

    for (auto &d : drops_) {
        if (!d.splashing) {
            d.pos.y -= d.speed * dt;
            d.pos.x += windX_ * dt;
            d.pos.z += windZ_ * dt;

            if (d.pos.y <= groundY_) {
                d.pos.y = groundY_;
                d.splashing = true;
                d.splashTimer = 0.f;
            }
        } else {
            d.splashTimer += dt;
            if (d.splashTimer >= d.splashDuration) {
                resetDrop(d, /*randomHeight=*/false);
            }
        }
    }
}

void RainSystem::addIntensity(int delta) {
    int newCount = (int)drops_.size() + delta;
    if (newCount < MIN_DROPS) newCount = MIN_DROPS;
    if (newCount > MAX_DROPS) newCount = MAX_DROPS;

    if (newCount > (int)drops_.size()) {
        size_t old = drops_.size();
        drops_.resize(newCount);
        for (size_t i = old; i < drops_.size(); ++i) resetDrop(drops_[i], true);
    } else {
        drops_.resize(newCount);
    }
}

void RainSystem::draw() const {
    if (!enabled_ || drops_.empty()) return;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);   // no escribir en depth: evita "cortes" entre streaks translúcidos

    // Gotas (streaks)
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (const auto &d : drops_) {
        if (d.splashing) continue;
        glColor4f(0.75f, 0.85f, 1.0f, 0.55f);
        glVertex3f(d.pos.x, d.pos.y, d.pos.z);
        glColor4f(0.75f, 0.85f, 1.0f, 0.05f);
        glVertex3f(d.pos.x - windX_ * 0.02f,
                   d.pos.y + d.length,
                   d.pos.z - windZ_ * 0.02f);
    }
    glEnd();

    // Salpicaduras (anillos que se expanden y desvanecen)
    const int SEGS = 10;
    for (const auto &d : drops_) {
        if (!d.splashing) continue;
        float t      = d.splashTimer / d.splashDuration;      // 0..1
        float radius = 0.05f + t * 0.35f;
        float alpha  = (1.f - t) * 0.85f;

        glColor4f(0.8f, 0.9f, 1.0f, alpha);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < SEGS; ++i) {
            float a = (2.f * 3.14159265f * i) / SEGS;
            glVertex3f(d.pos.x + std::cos(a) * radius,
                       groundY_ + 0.002f,
                       d.pos.z + std::sin(a) * radius);
        }
        glEnd();

        // Pequeñas gotitas saltando hacia arriba, solo al inicio del splash
        if (t < 0.4f) {
            float dropAlpha = (0.4f - t) / 0.4f * 0.6f;
            glColor4f(0.85f, 0.92f, 1.0f, dropAlpha);
            glBegin(GL_LINES);
            for (int i = 0; i < 4; ++i) {
                float a = (2.f * 3.14159265f * i) / 4.f + 0.4f;
                float bx = d.pos.x + std::cos(a) * radius * 0.6f;
                float bz = d.pos.z + std::sin(a) * radius * 0.6f;
                glVertex3f(bx, groundY_, bz);
                glVertex3f(bx, groundY_ + 0.08f * (0.4f - t) / 0.4f, bz);
            }
            glEnd();
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}
