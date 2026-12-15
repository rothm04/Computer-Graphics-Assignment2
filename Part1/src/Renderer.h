#pragma once

#include <cstdint>
#include <vector>
#include <string>

#include "Camera.h"

enum ShapeType : uint8_t
{
    None = 0,
    Plane,
    Sphere,
};

enum ObjectType : uint8_t
{
    Object = 0,
    Reflective,
    Transparent
};

enum LightType : uint8_t
{
    Directional = 0,
    Spot
};

struct Material
{
    glm::dvec3 Ka;
    glm::dvec3 Kd;
    glm::dvec3 Ks;
    glm::dvec3 Kr;
    glm::dvec3 Kt;
    double Shininess;
};

struct Shape
{
    ShapeType ShapeType;
    ObjectType ObjectType;
    glm::dvec4 Params;
    Material Material;
};

struct HitResult
{
    bool Hit;
    Shape HitShape;
    glm::dvec3 HitPoint;
    glm::dvec3 Normal;
};

struct Light
{
    LightType Type;
    glm::dvec3 Direction;
    glm::dvec3 Position;
    glm::dvec3 Intensity;
    double CutoffAngle;
};

struct SceneInfo
{
    glm::dvec3 GlobalAmbient;
    std::vector<Light> Lights;
    std::vector<Shape> Shapes;
};

class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    uint8_t* RenderScene(const std::string& filename, uint32_t samplesX, uint32_t samplesY) const;

private:
    glm::dvec3 RayTrace(const SceneInfo& sceneInfo, const Ray& ray, int32_t depth, bool medium) const;
    HitResult TestHit(const SceneInfo& sceneInfo, const Ray& ray) const;
    glm::dvec3 CalculateColor(const SceneInfo& scene, const Ray& ray, const HitResult& hitResult, int32_t depth, bool medium) const;
    glm::dvec3 CheckerboardColor(const glm::dvec3& color, const glm::dvec3& hitPoint) const;

private:
    static const HitResult NoHit;
};