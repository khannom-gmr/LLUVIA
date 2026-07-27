#pragma once
#include <vector>
#include "object3d.h"   // Vec3



// Simulación de lluvia "media complejidad" para el editor 3D :
//   - Gotas: se dibujan como pequeños streaks (líneas) que caen dentro
//            de un área cúbica centrada en el origen del mundo.
//   - Salpicadura: al tocar el suelo (Y = groundY_, el mismo plano de
//            drawGrid()) la gota se convierte en un anillo que se
//            expande y se desvanece; luego la gota reaparece arriba.

class RainSystem {
public:
    explicit RainSystem(int dropCount = 800,
                         float areaSize = 16.f,   // ancho/profundidad del área de lluvia
                         float height   = 10.f,   // altura desde la que caen las gotas
                         float groundY  = 0.f);   // plano del suelo (igual que drawGrid)

    // Avanza la simulación. dt en segundos.
    void update(float dt);

    void draw() const;

    // Encendido / apagado
    void toggle()            { enabled_ = !enabled_; }
    bool enabled()      const { return enabled_; }

    void  addIntensity(int delta);           // +/- gotas, con límites
    int   dropCount()   const { return (int)drops_.size(); }

    // Viento horizontal (opcional, sutil por defecto)
    void setWind(float wx, float wz) { windX_ = wx; windZ_ = wz; }

private:
    struct Drop {
        Vec3  pos;
        float speed        = 6.f;    // velocidad de caída (unidades/seg)
        float length        = 0.35f; // largo del streak visual
        bool  splashing     = false;
        float splashTimer   = 0.f;
        float splashDuration = 0.35f;
    };

    std::vector<Drop> drops_;
    float areaSize_;
    float height_;
    float groundY_;
    bool  enabled_ = true;
    float windX_ = 0.f, windZ_ = 0.f;

    static const int   MIN_DROPS = 50;
    static const int   MAX_DROPS = 4000;

    void resetDrop(Drop &d, bool randomHeight);
};
