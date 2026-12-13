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

bool intersectSphere(vec3 rayOrigin, vec3 rayDir, vec3 center, float radius) {
    float a = 1.0;
    float b = 2.0 * dot(rayDir, rayOrigin - center);
    float c = dot(rayOrigin - center, rayOrigin - center) - radius * radius;

    // (-b +- sqrt(b^2-4ac))/2a
    float disc = b * b - 4.0 * a * c;

    if(disc < 0.0) return false;

    return true;
}

// replace void to your hit data type
/* intersects scene. gets ray origin and direction, returns hit data*/
HitInfo intersectScene(vec3 rayOrigin, vec3 rayDir) {
    vec3 center = vec3(0.0, 0.0, -50.0);

    return HitInfo(
        rayOrigin,  // vec3 rayOrigin;
        rayDir,     // vec3 rayDir;
        intersectSphere(rayOrigin, rayDir, center, 3.0) ? 1.0 : 0.0, // float t;
        vec3(1.0),  // vec3 baseColor;
        0,          // int inside; // 1 if inside the sphere, 0 otherwise
        vec3(0.0),  // vec3 hitPoint;
        vec3(0.0),  // vec3 normal;
        0           // int type; // 0: diffuse, 1: reflective
    );
}

// replace int to your hit data type
/* calculates color based on hit data and uv coordinates */
vec3 calcColor(HitInfo hitInfo) {
    return vec3(hitInfo.t);
}

/* scales UV coordinates based on resolution
 * uv given uv are [0, 1] range
 * returns new coordinates where y range [-1, 1] and x scales according to window resolution
 */
vec2 scaleUV(vec2 uv) {
    return (uv - 0.5) * 2.0;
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

