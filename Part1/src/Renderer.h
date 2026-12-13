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
    glm::vec3 Ka;
    glm::vec3 Kd;
    glm::vec3 Ks;
    glm::vec3 Kr;
    glm::vec3 Kt;
    float Shininess;
};

struct Shape
{
    ShapeType ShapeType;
    ObjectType ObjectType;
    glm::vec4 Params;
    Material Material;
};

struct HitResult
{
    bool Hit;
    Shape HitShape;
    glm::vec3 HitPoint;
    glm::vec3 Normal;
};

struct Light
{
    LightType Type;
    glm::vec3 Direction;
    glm::vec3 Position;
    glm::vec3 Intensity;
    float CutoffAngle;
};

struct SceneInfo
{
    glm::vec3 GlobalAmbient;
    std::vector<Light> Lights;
    std::vector<Shape> Shapes;
};

class Renderer
{
public:
    Renderer() = default;
    ~Renderer() = default;

    uint8_t* RenderScene(const std::string& filename) const;

private:
    glm::vec3 RayTrace(const SceneInfo& sceneInfo, const Ray& ray, int32_t depth, bool medium) const;
    HitResult TestHit(const SceneInfo& sceneInfo, const Ray& ray) const;
    glm::vec3 CalculateColor(const SceneInfo& scene, const Ray& ray, const HitResult& hitResult, int32_t depth, bool medium) const;
    glm::vec3 CheckerboardColor(const glm::vec3& color, const glm::vec3& hitPoint) const;

private:
    static const HitResult NoHit;
};