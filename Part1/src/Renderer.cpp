#include "Renderer.h"

#include <iostream>
#include <fstream>

const HitResult Renderer::NoHit = { false };

uint8_t* Renderer::RenderScene(const std::string& filename, uint32_t samplesX, uint32_t samplesY) const
{
    std::ifstream sceneFile(filename);

    std::string line;
    SceneInfo sceneInfo;
    
    glm::dvec3 cameraPosition, cameraUp, cameraForward;
    double cameraDistance, screenHeight, screenWidth;

    int32_t spotlightPositionCount = 0;
    int32_t intensityCount = 0;
    int32_t normalObjectCount = 0;
    while(std::getline(sceneFile, line))
    {
        if(line[0] == 'e')
        {
            sscanf(line.c_str(), "e %lf %lf %lf %lf", &cameraPosition.x, &cameraPosition.y, &cameraPosition.z, &cameraDistance);
        }
        else if(line[0] == 'u')
        {
            sscanf(line.c_str(), "u %lf %lf %lf %lf", &cameraUp.x, &cameraUp.y, &cameraUp.z, &screenHeight);
        }
        else if(line[0] == 'f')
        {
            sscanf(line.c_str(), "f %lf %lf %lf %lf", &cameraForward.x, &cameraForward.y, &cameraForward.z, &screenWidth);
        }
        else if(line[0] == 'a')
        {
            sscanf(line.c_str(), "a %lf %lf %lf", &sceneInfo.GlobalAmbient.x, &sceneInfo.GlobalAmbient.y, &sceneInfo.GlobalAmbient.z);
        }
        else if(line[0] == 'd')
        {
            glm::dvec3 direction;
            double type;
            LightType lightType;
            sscanf(line.c_str(), "d %lf %lf %lf %lf", &direction.x, &direction.y, &direction.z, &type);
            if(type == 0.0f)
            {
                lightType = LightType::Directional;
            }
            else
            {
                lightType = LightType::Spot;
            }

            sceneInfo.Lights.push_back({
                lightType,
                direction,
                glm::dvec3(0.0, 0.0, 0.0),
                glm::dvec3(0.0, 0.0, 0.0),
                0.0
            });
        }
        else if(line[0] == 'p')
        {
            glm::dvec3 pos;
            double cutoffCosine;
            sscanf(line.c_str(), "p %lf %lf %lf %lf", &pos.x, &pos.y, &pos.z, &cutoffCosine);
            int32_t i = 0;
            int32_t spotlightCount = spotlightPositionCount;
            while(spotlightCount > 0)
            {
                i++;
                if(sceneInfo.Lights[i].Type == LightType::Spot) spotlightCount--;
            }
            spotlightPositionCount++;
            sceneInfo.Lights[i].Position = pos;
            sceneInfo.Lights[i].CutoffAngle = cutoffCosine;
        }
        else if(line[0] == 'i')
        {
            glm::dvec3 intensity;
            sscanf(line.c_str(), "i %lf %lf %lf", &intensity.x, &intensity.y, &intensity.z);
            sceneInfo.Lights[intensityCount].Intensity = intensity;
            intensityCount++;
        }
        else if(line[0] == 'o' || line[0] == 'r' || line[0] == 't')
        {
            char objectTypeSymbol;
            glm::dvec4 params;
            sscanf(line.c_str(), "%c %lf %lf %lf %lf", &objectTypeSymbol, &params.x, &params.y, &params.z, &params.w);

            ShapeType shapeType = params.w > 0 ? ShapeType::Sphere : ShapeType::Plane;
            ObjectType objectType;
            if(objectTypeSymbol == 'o') objectType = ObjectType::Object;
            else if(objectTypeSymbol == 'r') objectType = ObjectType::Reflective;
            else if(objectTypeSymbol == 't') objectType = ObjectType::Transparent;

            Material defaultMaterial{
                glm::dvec3(0.0f, 0.0f, 0.0f),
                glm::dvec3(0.0f, 0.0f, 0.0f),
                glm::dvec3(0.7f, 0.7f, 0.7f),
                objectType == ObjectType::Reflective ? glm::dvec3(1.0f, 1.0f, 1.0f) : glm::dvec3(0.0f, 0.0f, 0.0f),
                objectType == ObjectType::Transparent ? glm::dvec3(1.0f, 1.0f, 1.0f) : glm::dvec3(0.0f, 0.0f, 0.0f),
            };
            sceneInfo.Shapes.push_back({
                shapeType,
                objectType,
                params,
                defaultMaterial
            });
        }
        else if(line[0] == 'c')
        {
            glm::dvec3 color;
            double shininess;
            sscanf(line.c_str(), "c %lf %lf %lf %lf", &color.x, &color.y, &color.z, &shininess);
            int32_t i = normalObjectCount;
            normalObjectCount++;
            sceneInfo.Shapes[i].Material.Ka = color;
            sceneInfo.Shapes[i].Material.Kd = color;
            sceneInfo.Shapes[i].Material.Shininess = shininess;
        }
    }
    printf("Camera:\n");
    printf("\tCamera position: %lf %lf %lf\n", cameraPosition.x, cameraPosition.y, cameraPosition.z);
    printf("\tCamera up: %lf %lf %lf\n", cameraUp.x, cameraUp.y, cameraUp.z);
    printf("\tCamera forward: %lf %lf %lf\n", cameraForward.x, cameraForward.y, cameraForward.z);
    printf("\tCamera distance: %lf\n", cameraDistance);
    printf("\tScreen (width, height): (%lf, %lf)\n", screenWidth, screenHeight);
    printf("Scene:\n");
    printf("\tGlobal ambient intensity: (%lf %lf %lf)\n", sceneInfo.GlobalAmbient.x, sceneInfo.GlobalAmbient.y, sceneInfo.GlobalAmbient.z);
    printf("Lights:\n");
    for(int32_t i = 0; i < sceneInfo.Lights.size(); i++)
    {
        const Light& light = sceneInfo.Lights[i];
        printf("\tLight %d\n", i);
        if(light.Type == LightType::Directional)
        {
            printf("\t\tType: Directional\n");
        }
        else if(light.Type == LightType::Spot)
        {
            printf("\t\tType: Spotlight\n");
            printf("\t\tPosition: %lf %lf %lf\n", light.Position.x, light.Position.y, light.Position.z);
            printf("\t\tCutoff cosine: %lf\n", light.CutoffAngle);
        }
        printf("\t\tDirection: %lf %lf %lf\n", light.Direction.x, light.Direction.y, light.Direction.z);
        printf("\t\tIntensity: %lf %lf %lf\n", light.Intensity.x, light.Intensity.y, light.Intensity.z);
    }
    printf("Shapes:\n");
    for(int32_t i = 0; i < sceneInfo.Shapes.size(); i++)
    {
        const Shape& shape = sceneInfo.Shapes[i];
        printf("\tShape %d\n", i);
        printf("\t\tShapeType: %s\n", shape.ShapeType == ShapeType::Plane ? "Plane" : "Sphere");
        printf("\t\tObjectType: %s\n", shape.ObjectType == ObjectType::Object ? "Object" : (shape.ObjectType == ObjectType::Transparent ? "Transparent" : "Reflective"));
        printf("\t\tParams: %lf %lf %lf %lf\n", shape.Params.x, shape.Params.y, shape.Params.z, shape.Params.w);
        printf("\t\tMaterial:\n");
        printf("\t\t\tKa: %lf %lf %lf\n", shape.Material.Ka.r, shape.Material.Ka.g, shape.Material.Ka.b);
        printf("\t\t\tKd: %lf %lf %lf\n", shape.Material.Kd.r, shape.Material.Kd.g, shape.Material.Kd.b);
        printf("\t\t\tKs: %lf %lf %lf\n", shape.Material.Ks.r, shape.Material.Ks.g, shape.Material.Ks.b);
        printf("\t\t\tKr: %lf %lf %lf\n", shape.Material.Kr.r, shape.Material.Kr.g, shape.Material.Kr.b);
        printf("\t\t\tKt: %lf %lf %lf\n", shape.Material.Kt.r, shape.Material.Kt.g, shape.Material.Kt.b);
    }

    Camera camera(cameraPosition, cameraUp, cameraForward, cameraDistance, screenWidth, screenHeight, samplesX, samplesY);

    std::vector<Ray> samples = camera.GenerateSamples();
    uint8_t* buffer = new uint8_t[samples.size() * 3];
    for(uint32_t i = 0; i < samples.size(); i++)
    {
        glm::dvec3 color = RayTrace(sceneInfo, samples[i], 5, 0);
        buffer[3 * i + 0] = color.r * 255;
        buffer[3 * i + 1] = color.g * 255;
        buffer[3 * i + 2] = color.b * 255;
    }
    return buffer;
}


glm::dvec3 Renderer::RayTrace(const SceneInfo& sceneInfo, const Ray& ray, int32_t depth, bool medium) const
{
    if(depth == 0) return glm::dvec3(0.0f, 0.0f, 0.0f);

    HitResult hitResult = TestHit(sceneInfo, ray);
    if(hitResult.Hit)
    {
        glm::dvec3 color = CalculateColor(sceneInfo, ray, hitResult, depth-1, medium);
        return color;
    }else
    {
        return glm::dvec3(0.0f, 0.0f, 0.0f);
    }
}

HitResult Renderer::TestHit(const SceneInfo& sceneInfo, const Ray& ray) const
{
    HitResult result = NoHit;
    double dist = INFINITY;
    for(const auto& shape : sceneInfo.Shapes)
    {
        if(shape.ShapeType == ShapeType::Sphere)
        {
            glm::dvec3 center(shape.Params.x, shape.Params.y, shape.Params.z);
            double r = shape.Params.w;

            glm::dvec3 L = center - ray.Position;

            double a = glm::dot(ray.Direction, ray.Direction);
            double b = 2 * glm::dot(ray.Direction, (ray.Position - center));
            double c = glm::dot(L, L) - r * r;

            double discr = b * b - 4.0f * a * c;
            if (discr < 0.0f) continue;

            double t0 = 0.0f;
            double t1 = 0.0f;

            if (discr == 0.0f) {
                t0 = t1 = -b / (2 * a);
            } else {
                double sqrtDiscr = glm::sqrt(discr);

                t0 = (-b + sqrtDiscr) / (2 * a);
                t1 = (-b - sqrtDiscr) / (2 * a);
            }

            if (t0 > t1) std::swap(t0, t1);

            if (t0 < 0.0f) {
                t0 = t1;
                if (t0 < 0.0f) continue;;
            }

            glm::dvec3 hitPoint = ray.Position + t0 * ray.Direction;
            glm::dvec3 N = glm::normalize(hitPoint - center);
            if(glm::dot(N, ray.Direction) > 0.0f) {
                N = -N;
            }

            if(t0 < dist && t0 > 1e-4f)
            {
                result = {
                    true,
                    shape,
                    hitPoint,
                    N
                };
                dist = t0;
            }
            
        }
        else
        {
            double a = shape.Params.x;
            double b = shape.Params.y;
            double c = shape.Params.z;
            double d = shape.Params.w;
            glm::dvec3 q0;
            if(a != 0) {
                q0 = glm::dvec3(-d/a, 0, 0);
            } else if(b != 0) {
                q0 = glm::dvec3(0, -d/b, 0);
            } else if(c != 0) {
                q0 = glm::dvec3(0, 0, -d/c);
            } else {
                q0 = glm::dvec3(0.0, 0.0, 0.0);
            }
            glm::dvec3 N = glm::normalize(glm::dvec3(a, b, c));
            if(glm::dot(N, ray.Direction) > 0.0f) {
                N = -N;
            }
            double nDotV = glm::dot(ray.Direction, N);
            if(nDotV == 0) continue;
            double t = glm::dot(N, (q0 - ray.Position) / nDotV);
            if(t < 0) continue;
            
            if(t < dist && t > 1e-4f)
            {
                glm::dvec3 hitPoint = ray.Position + t * ray.Direction;
                result = {
                    true,
                    shape,
                    hitPoint,
                    N
                };
                dist = t;
            }
        }
    }
    return result;
}


glm::dvec3 Renderer::CalculateColor(const SceneInfo& scene, const Ray& ray, const HitResult& hitResult, int32_t depth, bool medium) const
{
    Material m = hitResult.HitShape.Material;
    glm::dvec3 baseColor = m.Kd;
    if(hitResult.HitShape.ShapeType == ShapeType::Plane) {
        baseColor = CheckerboardColor(baseColor, hitResult.HitPoint);
    }

    glm::dvec3 accIntensity(0.0f, 0.0f, 0.0f);
    
    glm::dvec3 ia = scene.GlobalAmbient;
    glm::dvec3 N = hitResult.Normal;
    
    if(hitResult.HitShape.ObjectType == ObjectType::Object)
    {
        for(const auto& light : scene.Lights)
        {
            glm::dvec3 L = glm::normalize(light.Direction);
            glm::dvec3 R = glm::reflect(L, N);

            if(light.Type == LightType::Spot)
            {
                L = glm::normalize(hitResult.HitPoint - light.Position);
            }

            HitResult shadowRay = TestHit(scene, {hitResult.HitPoint + 1e-4 * (-L) , -L});

            if(shadowRay.Hit) {
                if(light.Type == LightType::Directional) continue;
                
                double distToHit = glm::sqrt(glm::dot(shadowRay.HitPoint - hitResult.HitPoint, shadowRay.HitPoint - hitResult.HitPoint));
                double distToLight = glm::sqrt(glm::dot(light.Position - hitResult.HitPoint, light.Position - hitResult.HitPoint));
                if(distToHit < distToLight)
                    continue;
            }

            glm::dvec3 V = -ray.Direction;
            double n = m.Shininess;
            glm::dvec3 lightIntensity = light.Intensity;
            if(light.Type == LightType::Spot)
            {
                R = glm::reflect(L, N);
                double cosineAngle = glm::dot(glm::normalize(light.Direction), L);
                if(cosineAngle < light.CutoffAngle) {
                    lightIntensity = glm::dvec3(0.0f, 0.0f, 0.0f);
                }
            }

            glm::dvec3 diffuse = baseColor * glm::max(glm::dot(N, -L), 0.0);
            glm::dvec3 specular = m.Ks * glm::pow(glm::max(glm::dot(V, R), 0.0), n);
            accIntensity += (diffuse + specular) * lightIntensity;
        }

        glm::dvec3 i = ia * baseColor + accIntensity;

        return glm::clamp(i, 0.0, 1.0);
    }
    else if(hitResult.HitShape.ObjectType == ObjectType::Reflective)
    {
        glm::dvec3 reflect = glm::reflect(ray.Direction, N);
        glm::dvec3 color = RayTrace(scene, {hitResult.HitPoint + 1e-4 * reflect, reflect}, depth, medium);
        return color;
    }
    else if(hitResult.HitShape.ObjectType == ObjectType::Transparent)
    {
        const double refractiveIndexAir = 1.0f;
        const double refractiveIndexGlass = 1.5f;
        double n1 = medium ? refractiveIndexGlass : refractiveIndexAir;
        double n2 = medium ? refractiveIndexAir : refractiveIndexGlass;
        double eta = n1 / n2;
        glm::dvec3 N = hitResult.Normal; 
        double cosI = glm::dot(-ray.Direction, N);

        double sinThetRSq = eta * eta * (1 - cosI * cosI);
        if(sinThetRSq > 1)
        {
            glm::dvec3 reflect = glm::reflect(ray.Direction, N);
            glm::dvec3 color = RayTrace(scene, {hitResult.HitPoint + 1e-4 * reflect, reflect}, depth, medium);
            return color;
        }

        double cosR = glm::sqrt(glm::max(0.0, 1 - sinThetRSq));

        glm::dvec3 trans = glm::normalize((eta * cosI - cosR) * N - eta * -ray.Direction);
        glm::dvec3 color = RayTrace(scene, {hitResult.HitPoint + 1e-4 * trans, trans}, depth, !medium);
        return color;
    }
    return glm::dvec3(0.0f, 0.0f, 0.0f);
}

glm::dvec3 Renderer::CheckerboardColor(const glm::dvec3& color, const glm::dvec3& hitPoint) const
{
    double scaleParameter = 0.5f;
    double checkerboard = 0;
    if(hitPoint.x < 0)
    {
        checkerboard += glm::floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else
    {
        checkerboard += glm::floor(hitPoint.x / scaleParameter);
    }
    if(hitPoint.y < 0)
    {
        checkerboard += floor((0.5 - hitPoint.y) / scaleParameter);
    }
    else
    {
        checkerboard += floor(hitPoint.y / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - static_cast<int>(checkerboard * 0.5);
    checkerboard *= 2;
    if(checkerboard > 0.5) {
        return 0.5 * color;
    }
    return color;
}