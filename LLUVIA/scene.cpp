#include "scene.h"
#include <fstream>
#include <sstream>
#include <algorithm>

// Constructor: crea una escena con algunos objetos de ejemplo

Scene::Scene() {
    addObject(ObjectType::Cube,   Vec3(-2.f,  0.f,  0.f));
    addObject(ObjectType::Sphere, Vec3( 2.f,  0.f,  0.f));
    addObject(ObjectType::Torus,  Vec3( 0.f,  0.f, -2.f));
    addObject(ObjectType::Teapot, Vec3( 0.f,  0.f,  2.f));
    selectIndex(0);
}


// addObject: crea un nuevo objeto y lo agrega al final de la lista
void Scene::addObject(ObjectType type, Vec3 position) {
    objects_.push_back(std::make_unique<Object3D>(type, position));
}


// deleteSelected: elimina el objeto activo y ajusta la selección

void Scene::deleteSelected() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return;
    objects_.erase(objects_.begin() + selected_idx_);
    clampSelection();
}

// duplicateSelected: copia el objeto seleccionado con un pequeño offset
void Scene::duplicateSelected() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return;

    const Object3D* src = objects_[selected_idx_].get();
    Vec3 new_pos = src->position() + Vec3(0.5f, 0.5f, 0.f);

    addObject(src->type(), new_pos);

    // El nuevo objeto hereda color, rotación y escala del original
    Object3D* dup = objects_.back().get();
    dup->setColor(src->color());
    dup->setRotation(src->rotation());
    dup->setScale(src->scale());

    // Seleccionar el duplicado
    selectIndex((int)objects_.size() - 1);
}

// Selección

void Scene::selectIndex(int idx) {
    // Deseleccionar el anterior
    if (selected_idx_ >= 0 && selected_idx_ < (int)objects_.size())
        objects_[selected_idx_]->setSelected(false);

    selected_idx_ = idx;

    // Seleccionar el nuevo
    if (selected_idx_ >= 0 && selected_idx_ < (int)objects_.size())
        objects_[selected_idx_]->setSelected(true);
}

void Scene::selectById(int id) {
    for (int i = 0; i < (int)objects_.size(); ++i) {
        if (objects_[i]->id() == id) {
            selectIndex(i);
            return;
        }
    }
}

void Scene::selectNext() {
    if (objects_.empty()) return;
    int next = (selected_idx_ + 1) % (int)objects_.size();
    selectIndex(next);
}

void Scene::selectPrev() {
    if (objects_.empty()) return;
    int n = (int)objects_.size();
    int prev = (selected_idx_ - 1 + n) % n;
    selectIndex(prev);
}

const Object3D* Scene::selectedObject() const {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return nullptr;
    return objects_[selected_idx_].get();
}
Object3D* Scene::selectedObject() {
    if (selected_idx_ < 0 || selected_idx_ >= (int)objects_.size()) return nullptr;
    return objects_[selected_idx_].get();
}

// Transformaciones sobre el objeto seleccionado

void Scene::translateSelected(Vec3 delta) {
    if (auto* o = selectedObject()) o->translate(delta);
}
void Scene::rotateSelected(Vec3 delta_deg) {
    if (auto* o = selectedObject()) o->rotate(delta_deg);
}
void Scene::scaleSelected(Vec3 factor) {
    if (auto* o = selectedObject()) o->scaleBy(factor);
}

// clampSelection: después de borrar, ajusta el índice para que siga válido

void Scene::clampSelection() {
    if (objects_.empty()) {
        selected_idx_ = -1;
        return;
    }
    if (selected_idx_ >= (int)objects_.size())
        selected_idx_ = (int)objects_.size() - 1;
    if (selected_idx_ >= 0)
        objects_[selected_idx_]->setSelected(true);
}


// saveToFile: guarda la escena en formato texto simple
// Formato por línea: id type px py pz rx ry rz sx sy sz r g b

bool Scene::saveToFile(const std::string &path) const {
    std::ofstream f(path);
    if (!f.is_open()) return false;

    f << "# Editor 3D - Escena\n";
    f << objects_.size() << "\n";

    for (const auto &obj : objects_) {
        Vec3   p = obj->position();
        Vec3   r = obj->rotation();
        Vec3   s = obj->scale();
        Color3 c = obj->color();
        f << (int)obj->type() << " "
          << p.x << " " << p.y << " " << p.z << " "
          << r.x << " " << r.y << " " << r.z << " "
          << s.x << " " << s.y << " " << s.z << " "
          << c.r << " " << c.g << " " << c.b << "\n";
    }
    return true;
}


// loadFromFile: carga desde el formato guardado por saveToFile
bool Scene::loadFromFile(const std::string &path) {
    std::ifstream f(path);
    if (!f.is_open()) return false;

    std::string line;
    // Saltar comentarios
    while (std::getline(f, line))
        if (!line.empty() && line[0] != '#') break;

    int count = std::stoi(line);
    objects_.clear();
    selected_idx_ = -1;

    for (int i = 0; i < count; ++i) {
        if (!std::getline(f, line)) break;
        std::istringstream ss(line);
        int type_int;
        float px,py,pz,rx,ry,rz,sx,sy,sz,cr,cg,cb;
        ss >> type_int >> px >> py >> pz
           >> rx >> ry >> rz
           >> sx >> sy >> sz
           >> cr >> cg >> cb;

        auto type = static_cast<ObjectType>(type_int);
        addObject(type, Vec3(px,py,pz));
        Object3D* obj = objects_.back().get();
        obj->setRotation(Vec3(rx,ry,rz));
        obj->setScale(Vec3(sx,sy,sz));
        obj->setColor(Color3(cr,cg,cb));
    }

    if (!objects_.empty()) selectIndex(0);
    return true;
}
