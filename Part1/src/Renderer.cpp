#include "Renderer.h"

#include <iostream>
#include <fstream>

const HitResult Renderer::NoHit = { false };

uint8_t* Renderer::RenderScene(const std::string& filename) const
{
    std::ifstream sceneFile(filename);

    std::string line;
    SceneInfo sceneInfo;
    
    glm::vec3 cameraPosition, cameraUp, cameraForward;
    float cameraDistance, screenHeight, screenWidth;
    // std::vector<Light> lights;
    // std::vector<glm::vec3> directionalLightDirections;
    // std::vector<glm::vec3> spotlightDirections;
    // std::vector<glm::vec3> spotlightPositions;
    int32_t spotlightPositionCount = 0;
    int32_t intensityCount = 0;
    int32_t normalObjectCount = 0;
    while(std::getline(sceneFile, line))
    {
        if(line[0] == 'e')
        {
            sscanf(line.c_str(), "e %f %f %f %f", &cameraPosition.x, &cameraPosition.y, &cameraPosition.z, &cameraDistance);
        }
        else if(line[0] == 'u')
        {
            sscanf(line.c_str(), "u %f %f %f %f", &cameraUp.x, &cameraUp.y, &cameraUp.z, &screenHeight);
        }
        else if(line[0] == 'f')
        {
            sscanf(line.c_str(), "f %f %f %f %f", &cameraForward.x, &cameraForward.y, &cameraForward.z, &screenWidth);
        }
        else if(line[0] == 'a')
        {
            sscanf(line.c_str(), "a %f %f %f", &sceneInfo.GlobalAmbient.x, &sceneInfo.GlobalAmbient.y, &sceneInfo.GlobalAmbient.z);
        }
        else if(line[0] == 'd')
        {
            glm::vec3 direction;
            float type;
            LightType lightType;
            sscanf(line.c_str(), "d %f %f %f %f", &direction.x, &direction.y, &direction.z, &type);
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
                glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, 0.0f),
                0.0f
            });
        }
        else if(line[0] == 'p')
        {
            glm::vec3 pos;
            float cutoffCosine;
            sscanf(line.c_str(), "p %f %f %f %f", &pos.x, &pos.y, &pos.z, &cutoffCosine);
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
            glm::vec3 intensity;
            sscanf(line.c_str(), "i %f %f %f", &intensity.x, &intensity.y, &intensity.z);
            sceneInfo.Lights[intensityCount].Intensity = intensity;
            intensityCount++;
        }
        else if(line[0] == 'o' || line[0] == 'r' || line[0] == 't')
        {
            char objectTypeSymbol;
            glm::vec4 params;
            sscanf(line.c_str(), "%c %f %f %f %f", &objectTypeSymbol, &params.x, &params.y, &params.z, &params.w);

            ShapeType shapeType = params.w > 0 ? ShapeType::Sphere : ShapeType::Plane;
            ObjectType objectType;
            if(objectTypeSymbol == 'o') objectType = ObjectType::Object;
            else if(objectTypeSymbol == 'r') objectType = ObjectType::Reflective;
            else if(objectTypeSymbol == 't') objectType = ObjectType::Transparent;

            Material defaultMaterial{
                glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 0.0f, 0.0f),
                glm::vec3(0.7f, 0.7f, 0.7f),
                objectType == ObjectType::Reflective ? glm::vec3(1.0f, 1.0f, 1.0f) : glm::vec3(0.0f, 0.0f, 0.0f),
                objectType == ObjectType::Transparent ? glm::vec3(1.0f, 1.0f, 1.0f) : glm::vec3(0.0f, 0.0f, 0.0f),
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
            glm::vec3 color;
            float shininess;
            sscanf(line.c_str(), "c %f %f %f %f", &color.x, &color.y, &color.z, &shininess);
            int32_t i = 0;
            int32_t objectCount = normalObjectCount;
            while(objectCount > 0)
            {
                i++;
                if(sceneInfo.Shapes[i].ObjectType == ObjectType::Object) objectCount--;
            }
            normalObjectCount++;
            sceneInfo.Shapes[i].Material.Ka = color;
            sceneInfo.Shapes[i].Material.Kd = color;
            sceneInfo.Shapes[i].Material.Shininess = shininess;
        }
    }
    printf("Camera:\n");
    printf("\tCamera position: %f %f %f\n", cameraPosition.x, cameraPosition.y, cameraPosition.z);
    printf("\tCamera up: %f %f %f\n", cameraUp.x, cameraUp.y, cameraUp.z);
    printf("\tCamera forward: %f %f %f\n", cameraForward.x, cameraForward.y, cameraForward.z);
    printf("\tCamera distance: %f\n", cameraDistance);
    printf("\tScreen (width, height): (%f, %f)\n", screenWidth, screenHeight);
    printf("Scene:\n");
    printf("\tGlobal ambient intensity: (%f %f %f)\n", sceneInfo.GlobalAmbient.x, sceneInfo.GlobalAmbient.y, sceneInfo.GlobalAmbient.z);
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
            printf("\t\tPosition: %f %f %f\n", light.Position.x, light.Position.y, light.Position.z);
            printf("\t\tCutoff cosine: %f\n", light.CutoffAngle);
        }
        printf("\t\tDirection: %f %f %f\n", light.Direction.x, light.Direction.y, light.Direction.z);
        printf("\t\tIntensity: %f %f %f\n", light.Intensity.x, light.Intensity.y, light.Intensity.z);
    }
    printf("Shapes:\n");
    for(int32_t i = 0; i < sceneInfo.Shapes.size(); i++)
    {
        const Shape& shape = sceneInfo.Shapes[i];
        printf("\tShape %d\n", i);
        printf("\t\tShapeType: %s\n", shape.ShapeType == ShapeType::Plane ? "Plane" : "Sphere");
        printf("\t\tObjectType: %s\n", shape.ObjectType == ObjectType::Object ? "Object" : (shape.ObjectType == ObjectType::Transparent ? "Transparent" : "Reflective"));
        printf("\t\tParams: %f %f %f %f\n", shape.Params.x, shape.Params.y, shape.Params.z, shape.Params.w);
        printf("\t\tMaterial:\n");
        printf("\t\t\tKa: %f %f %f\n", shape.Material.Ka.r, shape.Material.Ka.g, shape.Material.Ka.b);
        printf("\t\t\tKd: %f %f %f\n", shape.Material.Kd.r, shape.Material.Kd.g, shape.Material.Kd.b);
        printf("\t\t\tKs: %f %f %f\n", shape.Material.Ks.r, shape.Material.Ks.g, shape.Material.Ks.b);
        printf("\t\t\tKr: %f %f %f\n", shape.Material.Kr.r, shape.Material.Kr.g, shape.Material.Kr.b);
        printf("\t\t\tKt: %f %f %f\n", shape.Material.Kt.r, shape.Material.Kt.g, shape.Material.Kt.b);
    }

    Camera camera(cameraPosition, cameraUp, cameraForward, cameraDistance, screenWidth, screenHeight, 1000, 1000);

    std::vector<Ray> samples = camera.GenerateSamples();
    uint8_t* buffer = new uint8_t[samples.size() * 3];
    for(uint32_t i = 0; i < samples.size(); i++)
    {
        glm::vec3 color = RayTrace(sceneInfo, samples[i], 5, 0);
        buffer[3 * i + 0] = color.r * 255; //glm::abs(hitResult.Normal.x) * 255;
        buffer[3 * i + 1] = color.g * 255; //glm::abs(hitResult.Normal.y) * 255;
        buffer[3 * i + 2] = color.b * 255; //glm::abs(hitResult.Normal.z) * 255;
    }
    return buffer;
}


glm::vec3 Renderer::RayTrace(const SceneInfo& sceneInfo, const Ray& ray, int32_t depth, bool medium) const
{
    if(depth == 0) return glm::vec3(0.0f, 0.0f, 0.0f);

    HitResult hitResult = TestHit(sceneInfo, ray);
    if(hitResult.Hit)
    {
        glm::vec3 color = CalculateColor(sceneInfo, ray, hitResult, depth-1, medium);
        return color;
    }else
    {
        return glm::vec3(0.0f, 0.0f, 0.0f);
    }
}

HitResult Renderer::TestHit(const SceneInfo& sceneInfo, const Ray& ray) const
{
    HitResult result = NoHit;
    float dist = INFINITY;
    for(const auto& shape : sceneInfo.Shapes)
    {
        if(shape.ShapeType == ShapeType::Sphere)
        {
            glm::vec3 center(shape.Params.x, shape.Params.y, shape.Params.z);
            float r = shape.Params.w;

            // TODO: Remove this and rewrite
            glm::vec3 L = center - ray.Position;

            float a = glm::dot(ray.Direction, ray.Direction);
            float b = -2.0f * glm::dot(ray.Direction, L);
            float c = glm::dot(L, L) - r * r;

            float discr = b * b - 4.0f * a * c;
            if (discr < 0.0f) continue;

            float t0 = 0.0f;
            float t1 = 0.0f;

            if (discr == 0.0f) {
                t0 = t1 = -0.5f * b / a;
            } else {
                float sqrtDiscr = glm::sqrt(discr);
                float signB = (b >= 0.0f) ? 1.0f : -1.0f;
                float q = -0.5f * (b + signB * sqrtDiscr);

                t0 = q / a;
                t1 = (q != 0.0f) ? (c / q) : (b / a);
            }

            if (t0 > t1) std::swap(t0, t1);

            if (t0 < 0.0f) {
                t0 = t1;
                if (t0 < 0.0f) continue;;
            }

            glm::vec3 hitPoint = ray.Position + t0 * ray.Direction;
            glm::vec3 N = glm::normalize(hitPoint - center);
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
            // ax + by + cz + d = 0 => cz + d = 0 => z = -d/c
            // x = -d/a
            // y = -d/b
            // z = -d/c
            float a = shape.Params.x;
            float b = shape.Params.y;
            float c = shape.Params.z;
            float d = shape.Params.w;
            glm::vec3 q0;
            if(a != 0) {
                q0 = glm::vec3(-d/a, 0, 0);
            } else if(b != 0) {
                q0 = glm::vec3(0, -d/b, 0);
            } else if(c != 0) {
                q0 = glm::vec3(0, 0, -d/c);
            } else { // TODO: Check
                q0 = glm::vec3(0.0, 0.0, 0.0);
            }
            glm::vec3 N = glm::normalize(glm::vec3(a, b, c));
            if(glm::dot(N, ray.Direction) > 0.0f) {
                N = -N;
            }
            float nDotV = glm::dot(ray.Direction, N);
            if(nDotV == 0) continue;
            float t = glm::dot(N, (q0 - ray.Position) / nDotV);
            if(t < 0) continue;
            
            if(t < dist && t > 1e-4f)
            {
                glm::vec3 hitPoint = ray.Position + t * ray.Direction;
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


glm::vec3 Renderer::CalculateColor(const SceneInfo& scene, const Ray& ray, const HitResult& hitResult, int32_t depth, bool medium) const
{
    Material m = hitResult.HitShape.Material;
    glm::vec3 baseColor = m.Kd;
    if(hitResult.HitShape.ShapeType == ShapeType::Plane) {
        baseColor = CheckerboardColor(baseColor, hitResult.HitPoint);
    }

    glm::vec3 accIntensity(0.0f, 0.0f, 0.0f);
    
    glm::vec3 ia = scene.GlobalAmbient;
    glm::vec3 N = hitResult.Normal;
    // TODO: Remove Ka from material
    if(hitResult.HitShape.ObjectType == ObjectType::Object)
    {
        for(const auto& light : scene.Lights)
        {
            glm::vec3 L = glm::normalize(light.Direction);
            glm::vec3 R = glm::reflect(L, N);

            if(light.Type == LightType::Spot)
            {
                L = glm::normalize(hitResult.HitPoint - light.Position);
            }

            HitResult shadowRay = TestHit(scene, {hitResult.HitPoint , -L});

            if(shadowRay.Hit) {
                if(light.Type == LightType::Directional) continue;
                
                float distToHit = glm::sqrt(glm::dot(shadowRay.HitPoint - hitResult.HitPoint, shadowRay.HitPoint - hitResult.HitPoint));
                float distToLight = glm::sqrt(glm::dot(light.Position - hitResult.HitPoint, light.Position - hitResult.HitPoint));
                if(distToHit < distToLight)
                    continue;
            }

            glm::vec3 V = -ray.Direction;
            float n = m.Shininess;
            glm::vec3 lightIntensity = light.Intensity;
            if(light.Type == LightType::Spot)
            {
                R = glm::reflect(L, N);
                float cosineAngle = glm::dot(glm::normalize(light.Direction), L);
                if(cosineAngle < light.CutoffAngle) {
                    lightIntensity = glm::vec3(0.0f, 0.0f, 0.0f);
                }
            }

            glm::vec3 diffuse = baseColor * glm::max(glm::dot(N, -L), 0.0f);
            glm::vec3 specular = m.Ks * glm::pow(glm::max(glm::dot(V, R), 0.0f), n);
            accIntensity += (diffuse + specular) * lightIntensity;
        }

        glm::vec3 i = ia * baseColor + accIntensity;

        return glm::clamp(i, 0.0f, 1.0f);
    }
    else if(hitResult.HitShape.ObjectType == ObjectType::Reflective)
    {
        glm::vec3 reflect = glm::reflect(ray.Direction, N);
        glm::vec3 color = RayTrace(scene, {hitResult.HitPoint, reflect}, depth, medium);
        return color;
    }
    else if(hitResult.HitShape.ObjectType == ObjectType::Transparent)
    {
        const float refractiveIndexAir = 1.0f;
        const float refractiveIndexGlass = 1.5f;
        float n1 = medium ? refractiveIndexGlass : refractiveIndexAir;
        float n2 = medium ? refractiveIndexAir : refractiveIndexGlass;
        float eta = n1 / n2;
        glm::vec3 N = hitResult.Normal; 
        float cosI = glm::dot(-ray.Direction, N);

        float sinThetRSq = eta * eta * (1 - cosI * cosI);
        if(sinThetRSq > 1)
        {
            glm::vec3 reflect = glm::reflect(ray.Direction, N);
            glm::vec3 color = RayTrace(scene, {hitResult.HitPoint, reflect}, depth, medium);
            return color;
        }

        float cosR = glm::sqrt(1 - sinThetRSq);

        glm::vec3 trans = (eta * cosI - cosR) * N - eta * -ray.Direction;
        glm::vec3 color = RayTrace(scene, {hitResult.HitPoint + 1e-4f * trans, trans}, depth, !medium);
        return color;
    }
    return glm::vec3(0.0f, 0.0f, 0.0f);
}

glm::vec3 Renderer::CheckerboardColor(const glm::vec3& color, const glm::vec3& hitPoint) const
{
    float scaleParameter = 0.5f;
    float checkerboard = 0;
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
        return 0.5f * color;
    }
    return color;
}