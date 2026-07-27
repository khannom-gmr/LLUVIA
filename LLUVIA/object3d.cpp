#include "object3d.h"
#include <cmath>
#include <sstream>
#include <GL/glut.h>
#include <GL/glu.h>

int Object3D::next_id_ = 1;

float Vec3::length() const { return std::sqrt(x*x+y*y+z*z); }
Vec3  Vec3::normalized() const {
    float l=length(); return (l<1e-6f) ? Vec3(0,0,0) : Vec3(x/l,y/l,z/l);
}

std::string typeName(ObjectType t) {
    switch(t){
        case ObjectType::Cube:     return "Cube";
        case ObjectType::Sphere:   return "Sphere";
        case ObjectType::Torus:    return "Torus";
        case ObjectType::Teapot:   return "Teapot";
        case ObjectType::Cone:     return "Cone";
        case ObjectType::Cylinder: return "Cylinder";
    }
    return "Unknown";
}

Object3D::Object3D(ObjectType type, Vec3 position)
    : id_(next_id_++), type_(type), position_(position)
{
    switch(type){
        case ObjectType::Cube:     color_=Color3(0.4f,0.6f,1.0f); break;
        case ObjectType::Sphere:   color_=Color3(0.4f,1.0f,0.6f); break;
        case ObjectType::Torus:    color_=Color3(1.0f,0.6f,0.2f); break;
        case ObjectType::Teapot:   color_=Color3(0.9f,0.4f,0.4f); break;
        case ObjectType::Cone:     color_=Color3(0.8f,0.8f,0.3f); break;
        case ObjectType::Cylinder: color_=Color3(0.7f,0.4f,1.0f); break;
    }
}

std::string Object3D::name() const {
    std::ostringstream ss;
    ss << typeName(type_) << "_" << id_;
    return ss.str();
}

void Object3D::scaleBy(Vec3 f) {
    scale_.x = std::max(0.05f, scale_.x * f.x);
    scale_.y = std::max(0.05f, scale_.y * f.y);
    scale_.z = std::max(0.05f, scale_.z * f.z);
}

void Object3D::applyTransform() const {
    glTranslatef(position_.x, position_.y, position_.z);
    glRotatef(rotation_.z, 0,0,1);
    glRotatef(rotation_.y, 0,1,0);
    glRotatef(rotation_.x, 1,0,0);
    glScalef(scale_.x, scale_.y, scale_.z);
}

// drawPrimitive: Cilindro implementado con GLUquadric (correcto)
void Object3D::drawPrimitive() const {
    switch(type_){
        case ObjectType::Cube:
            glutSolidCube(1.0);
            break;
        case ObjectType::Sphere:
            glutSolidSphere(0.6, 32, 32);
            break;
        case ObjectType::Torus:
            glutSolidTorus(0.2, 0.5, 24, 48);
            break;
        case ObjectType::Teapot:
            glutSolidTeapot(0.6);
            break;
        case ObjectType::Cone:
            glutSolidCone(0.5, 1.0, 32, 16);
            break;
        case ObjectType::Cylinder: {
            // Cilindro real usando GLU quadric
            GLUquadric* q = gluNewQuadric();
            gluQuadricNormals(q, GLU_SMOOTH);
            // Cuerpo
            glPushMatrix();
            glTranslatef(0, -0.5f, 0);
            glRotatef(-90, 1, 0, 0);
            gluCylinder(q, 0.4, 0.4, 1.0, 32, 8);
            // Tapa inferior
            gluDisk(q, 0, 0.4, 32, 1);
            // Tapa superior
            glTranslatef(0, 0, 1.0f);
            gluDisk(q, 0, 0.4, 32, 1);
            glPopMatrix();
            gluDeleteQuadric(q);
            break;
        }
    }
}

void Object3D::draw() const {
    glPushMatrix();
    applyTransform();

    float amb[4]  = {color_.r*0.2f, color_.g*0.2f, color_.b*0.2f, 1.f};
    float diff[4] = {color_.r,      color_.g,      color_.b,      1.f};
    float spec[4] = {0.8f, 0.8f, 0.8f, 1.f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT,   amb);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE,   diff);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR,  spec);
    glMaterialf (GL_FRONT_AND_BACK, GL_SHININESS, 64.f);
    glColor3f(color_.r, color_.g, color_.b);

    drawPrimitive();
    if (selected_) drawWireframe();

    glPopMatrix();
}

void Object3D::drawWireframe() const {
    glDisable(GL_LIGHTING);
    glColor3f(1.f, 1.f, 0.f);
    glLineWidth(2.f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glPushMatrix();
    glScalef(1.06f, 1.06f, 1.06f);
    switch(type_){
        case ObjectType::Cube:     glutWireCube(1.0);                   break;
        case ObjectType::Sphere:   glutWireSphere(0.6,16,16);           break;
        case ObjectType::Torus:    glutWireTorus(0.2,0.5,12,24);        break;
        case ObjectType::Teapot:   glutWireTeapot(0.6);                 break;
        case ObjectType::Cone:     glutWireCone(0.5,1.0,16,8);          break;
        case ObjectType::Cylinder: {
            GLUquadric* q = gluNewQuadric();
            gluQuadricNormals(q, GLU_NONE);
            glPushMatrix();
            glTranslatef(0,-0.5f,0);
            glRotatef(-90,1,0,0);
            gluCylinder(q,0.4,0.4,1.0,16,4);
            glPopMatrix();
            gluDeleteQuadric(q);
            break;
        }
    }
    glPopMatrix();
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}
