#version 300 es
precision highp float;
precision highp int;

struct Camera {
    vec3 pos;
    vec3 forward;
    vec3 right;
    vec3 up;
};

struct Plane {
    vec3 point;
    vec3 normal;
    vec3 color;
};

struct Sphere {
    vec3 center;
    float radius;
    vec3 color;
    int type; // 0: opaque, 1: reflective, 2: refractive
};

struct Light {
    vec3 position;
    vec3 direction;
    vec3 color;
    float shininess;
    float cutoff; // if > 0.0 then spotlight else directional light
};

struct HitInfo {
    vec3 rayOrigin;
    vec3 rayDir;
    float t;
    vec3 baseColor;
    int inside; // 1 if inside the sphere, 0 otherwise
    vec3 hitPoint;
    vec3 normal;
    int type; // 0: diffuse, 1: reflective
};

const int TYPE_DIFFUSE = 0;
const int TYPE_REFLECTIVE = 1;
const int TYPE_REFRACTIVE = 2;

const int MAX_SPHERES = 16;
const int MAX_LIGHTS = 4;
const int MAX_DEPTH = 5;

in vec2 vUV;
out vec4 FragColor;

uniform float uTime;
uniform ivec2 uResolution; // width and height of canvas


uniform Camera cam;
uniform Sphere uSpheres[MAX_SPHERES];
uniform int uNumSpheres;

uniform Light uLights[MAX_LIGHTS];
uniform int uNumLights;

uniform Plane uPlane;

vec3 checkerboardColor(vec3 rgbColor, vec3 hitPoint) {
    // Checkerboard pattern
    float scaleParameter = 2.0;
    float checkerboard = 0.0;
    if (hitPoint.x < 0.0) {
    checkerboard += floor((0.5 - hitPoint.x) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.x / scaleParameter);
    }
    if (hitPoint.z < 0.0) {
    checkerboard += floor((0.5 - hitPoint.z) / scaleParameter);
    }
    else {
    checkerboard += floor(hitPoint.z / scaleParameter);
    }
    checkerboard = (checkerboard * 0.5) - float(int(checkerboard * 0.5));
    checkerboard *= 2.0;
    if (checkerboard > 0.5) {
    return 0.5 * rgbColor;
    }
    return rgbColor;
}

float intersectSphere(vec3 rayOrigin, vec3 rayDir, vec3 center, float radius) {
    float a = 1.0;
    float b = 2.0 * dot(rayDir, rayOrigin - center);
    float c = dot(rayOrigin - center, rayOrigin - center) - radius * radius;

    float disc = b * b - 4.0 * a * c;

    if(disc < 0.0) return -1.0;
    if(disc == 0.0) return -b / (2.0 * a);
    else {
        float t0 = (-b + sqrt(disc)) / (2.0 * a);
        float t1 = (-b - sqrt(disc)) / (2.0 * a);

        if(t0 > 0.0 && t1 > 0.0) return min(t0, t1);
        if(t0 > 0.0 && t1 < 0.0) return t0;
        else return t1;
    }


    return -1.0;
}

// replace void to your hit data type
/* intersects scene. gets ray origin and direction, returns hit data*/
HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    float minDist = 0.0;
    bool first = true;
    int sphereIndex = -1;
    for(int i = 0; i < uNumSpheres; i++) {
        Sphere sphere = uSpheres[i];
        float t = intersectSphere(rayOrigin, rayDir, sphere.center, sphere.radius);

        if(t < 0.0) continue;

        vec3 hitPoint = rayOrigin + t * rayDir;
        vec3 normal = normalize(hitPoint - sphere.center);

        if(first || t < minDist) {
            minDist = t;
            first = false;
            sphereIndex = i;
        }
    }

    float nDotV = dot(uPlane.normal, rayDir);
    if(nDotV != 0.0) {
        float t = dot(uPlane.normal, (uPlane.point - rayOrigin) / nDotV);
        vec3 hitPoint = rayOrigin + t * rayDir;
        if(t > 0.0 && (t < minDist || first)) {
            return HitInfo(
                rayOrigin,
                rayDir,
                t,
                checkerboardColor(uPlane.color, hitPoint),
                0,
                hitPoint,
                normalize(dot(uPlane.normal, rayDir) > 0.0 ? -uPlane.normal : uPlane.normal),
                0
            );
        }
    }
    

    if(sphereIndex == -1) {
        return HitInfo(
            rayOrigin,  // vec3 rayOrigin;
            rayDir,     // vec3 rayDir;
            -1.0,          // float t;
            vec3(1.0),  // vec3 baseColor;
            0,          // int inside; // 1 if inside the sphere, 0 otherwise
            vec3(0.0),  // vec3 hitPoint;
            vec3(0.0),  // vec3 normal;
            0           // int type; // 0: diffuse, 1: reflective
        );
    }

    Sphere sphere = uSpheres[sphereIndex];
    vec3 hitPoint = rayOrigin + minDist * rayDir;
    vec3 normal = normalize(hitPoint - sphere.center);
    bool inside = dot(rayDir, normal) > 0.0;
    return HitInfo(
        rayOrigin,  // vec3 rayOrigin;
        rayDir,     // vec3 rayDir;
        minDist,          // float t;
        sphere.color,  // vec3 baseColor;
        inside ? 1 : 0,          // int inside; // 1 if inside the sphere, 0 otherwise
        hitPoint,  // vec3 hitPoint;
        dot(normal, rayDir) > 0.0 ? -normal : normal,  // vec3 normal;
        sphere.type           // int type; // 0: diffuse, 1: reflective
    );
}

vec3 diffuseColor(HitInfo hitInfo) {
    vec3 total = vec3(0.0);
    for(int i = 0; i < uNumLights; i++) {
        Light light = uLights[i];


        if(light.cutoff > 0.0) {
            vec3 toLight = light.position - hitInfo.hitPoint;
            vec3 L = normalize(toLight);
            float lightDist = length(toLight);
            HitInfo shadowRay = intersectScene(hitInfo.hitPoint + 1e-4 * L, L);

            if(shadowRay.t > 0.0 && shadowRay.t < lightDist) continue;

            if(dot(-L, normalize(light.direction)) < light.cutoff) continue;
            vec3 R = reflect(-L, hitInfo.normal);
            vec3 V = -hitInfo.rayDir;
            float dist = dot(toLight, toLight);
            total += light.color * max((hitInfo.baseColor * dot(hitInfo.normal, L) + pow(max(dot(V, R), 0.0), light.shininess)), 0.0);
        }else{
            vec3 toLight = -normalize(light.direction);
            vec3 L = toLight;
            float lightDist = length(toLight);
            HitInfo shadowRay = intersectScene(hitInfo.hitPoint + 1e-4 * L, L);

            if(shadowRay.t > 0.0) continue;

            vec3 R = reflect(-L, hitInfo.normal);
            vec3 V = -hitInfo.rayDir;
            total += light.color * max(hitInfo.baseColor * dot(hitInfo.normal, L) + pow(max(dot(V, R), 0.0), light.shininess), 0.0);
        }

    }
    vec3 ia = vec3(0.3);
    return ia * hitInfo.baseColor + clamp(total, 0.0, 1.0);
}

vec3 reflectiveColor(HitInfo hitInfo, int depth) {
    vec3 currentRayDir = hitInfo.rayDir;
    vec3 currentRayOrigin = hitInfo.rayOrigin;
    HitInfo currentHitInfo = hitInfo;
    vec3 color = vec3(0.0);
    while(depth > 0) {
        if(currentHitInfo.type == TYPE_DIFFUSE) {
            color = diffuseColor(currentHitInfo);
            break;
        } else {
            vec3 R = reflect(currentRayDir, currentHitInfo.normal);
            currentRayOrigin = currentHitInfo.hitPoint + 1e-4 * R;
            currentRayDir = R;
            currentHitInfo = intersectScene(currentRayOrigin, currentRayDir);
            if(currentHitInfo.t < 0.0) break;
        }
        depth--;
    }
    return color;
}

// replace int to your hit data type
/* calculates color based on hit data and uv coordinates */
vec3 calcColor(HitInfo hitInfo) {
    bool hit = hitInfo.t > 0.0;
    if(!hit) {
        return vec3(0.0);
    }
    if(hitInfo.type == TYPE_DIFFUSE) {
        return diffuseColor(hitInfo);
    }else if(hitInfo.type == TYPE_REFLECTIVE) {
        return reflectiveColor(hitInfo, 5);
    }else{

        const float refractiveIndexAir = 1.0f;
        const float refractiveIndexGlass = 1.5f;

        vec3 currentRayDir = hitInfo.rayDir;
        vec3 currentRayOrigin = hitInfo.rayOrigin;
        HitInfo currentHitInfo = hitInfo;
        int depth = 5;
        vec3 color = vec3(0.0);
        while(depth > 0) {
            if(currentHitInfo.type == TYPE_DIFFUSE) {
                color = diffuseColor(currentHitInfo);
                break;
            } else if(currentHitInfo.type == TYPE_REFLECTIVE) {
                color = reflectiveColor(currentHitInfo, depth);
                break;
            } else {
                float n1 = currentHitInfo.inside == 1 ? refractiveIndexGlass : refractiveIndexAir;
                float n2 = currentHitInfo.inside == 1 ? refractiveIndexAir : refractiveIndexGlass;
                float eta = n1 / n2;
                vec3 N = currentHitInfo.normal;
                float cosI = dot(-currentRayDir, N);
                float sinThetRSq = eta * eta * (1.0 - cosI * cosI);

                if(sinThetRSq > 1.0) {
                    vec3 reflectDir = reflect(currentRayDir, N);
                    currentRayDir = normalize(reflectDir);
                    currentRayOrigin = currentHitInfo.hitPoint + 1e-4 * reflectDir;
                }else {
                    float cosR = sqrt(max(0.0, 1.0 - sinThetRSq));
                    vec3 trans = (eta * cosI - cosR) * N - eta * -currentRayDir;
                    currentRayDir = normalize(trans);
                    currentRayOrigin = currentHitInfo.hitPoint + 1e-4 * trans;
                }
                currentHitInfo = intersectScene(currentRayOrigin, currentRayDir);
                if(currentHitInfo.t < 0.0) break;
            }
            depth--;
        }
        return color;
    }
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    float aspect = float(uResolution.x) / float(uResolution.y);
    vec2 newUV = (uv - 0.5) * 2.0;
    newUV.x *= aspect;
    return newUV;
}

void main() {
    vec2 uv = scaleUV(vUV);
    vec3 rayDir = normalize(cam.forward + uv.x * cam.right + uv.y * cam.up);

    HitInfo hitInfo = intersectScene(cam.pos, rayDir);

    vec3 color = calcColor(hitInfo);

    // test
    // remove when implementing raytracer
    // color = vec3(vUV.x, vUV.y, abs(sin(uTime)));
    FragColor = vec4(color, 1.0);
}

