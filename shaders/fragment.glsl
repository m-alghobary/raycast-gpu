#version 330

uniform vec2 resolution;
uniform vec3 cameraPos;
uniform vec3 cameraForward;
uniform vec3 cameraRight;
uniform vec3 cameraUp;
uniform float fovy;

out vec4 finalColor;

float infinity = 1.0 / 0.0;

struct Ray {
    vec3 origin;
    vec3 direction;
};

struct RayHit {
    vec3 position;
    vec3 normal;
    float distance;
    int objectIndex;
};

struct Sphere {
    vec3 center;
    float radius;
    int matIndex;
};

struct Material {
    vec3 color;
    float roughness;
    float metallic;
};

vec3 skyColor = {0.6f, 0.7f, 0.9f};
vec3 lightPos = {3.0, 10.0, 5.0};

Sphere spheres[2] = {
    Sphere(vec3(0.0, 2.5, 0.0), 2.0, 0),
    Sphere(vec3(0.0, -101.0, 0.0), 100.0, 1)
};

Material materials[2] = {
    Material(vec3(1.0, 0.5, 0.5), 0.0, 0.0),
    Material(vec3(0.5, 0.0, 0.5), 0.0, 0.0),
};

vec2 to_ndc(vec2 coord) {
    vec2 uv = (gl_FragCoord.xy / resolution) * 2.0 - 1.0; // Normalize to range [-1, 1]
    uv.x *= resolution.x / resolution.y; // Correct aspect ratio.

    return uv;
}

RayHit trace_ray(Ray ray) {
    float hitDistance = infinity;
    int objectIndex = -1;

    for(int i = 0; i < 2; i++) {
        Sphere sphere = spheres[i];

        vec3 oc = ray.origin - sphere.center;
        float a = dot(ray.direction, ray.direction);
        float b = 2.0 * dot(oc, ray.direction);
        float c = dot(oc, oc) - sphere.radius * sphere.radius;
        float discriminant = b * b - 4.0 * a * c;
        if (discriminant < 0.0) {
            continue;
        }

        float hit = (-b - sqrt(discriminant)) / (2.0 * a);
        if (hit > 0.0f && hit < hitDistance) {
            hitDistance = hit;
            objectIndex = i;
        }
    }

    if (objectIndex < 0) {
        RayHit hit; 
        hit.objectIndex = -1;
        hit.distance = -1;

        return hit;
    }

    Sphere sphere = spheres[objectIndex];

    RayHit hit;
    vec3 origin = ray.origin - sphere.center;
    hit.position = origin + ray.direction * hitDistance;
    hit.normal = normalize(hit.position);
    hit.position = hit.position + sphere.center;
    hit.distance = hitDistance;
    hit.objectIndex = objectIndex;

    return hit;
}

vec3 trace_color(vec2 uv) {
    float focalLength = 1.0 / tan(radians(fovy) * 0.5);
    vec3 rayDir = normalize(uv.x * cameraRight + uv.y * cameraUp + focalLength * cameraForward);
    Ray ray = Ray(cameraPos, rayDir);

    vec3 color = vec3(0);
    int bounces = 5;
    float multiplier = 1.0;

    for(int i = 0; i < bounces; i++) {
        RayHit hit = trace_ray(ray);
        if (hit.objectIndex < 0) {
            color += skyColor * multiplier;
            break;
        }

        Sphere sphere = spheres[hit.objectIndex];
        Material material = materials[sphere.matIndex];

        vec3 lightDir = normalize(lightPos - hit.position);
        float light = max(dot(hit.normal, lightDir), 0.1f); // Ensure a minimum brightness to avoid complete darkness.
        
        color += material.color * light * multiplier;
        multiplier *= 0.5f;

        ray.origin = hit.position + hit.normal * 0.0001; // the small offset to prevent self-intersection.
        ray.direction = reflect(ray.direction, hit.normal);
    }

    return color;
}

void main()
{
    vec2 uv = to_ndc(gl_FragCoord.xy);

    vec3 color = trace_color(uv);
    finalColor = vec4(color, 1.0);
}
