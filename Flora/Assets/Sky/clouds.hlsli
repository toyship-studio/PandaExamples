// A broken layer over the hills. Draw it with the air, into the map that lights the world.
// The foot of a cloud is in the shade. Where the cloud thins towards the sun the light
// reaches through, the more so when seen against the sun.
float cloudCorner(float2 p) {
    float3 q = frac(float3(p.x, p.y, p.x) * float3(0.1031, 0.11369, 0.13787));
    q += dot(q, q.yzx + 19.19);
    return frac((q.x + q.y) * q.z);
}

float cloudNoise(float2 p) {
    const float2 cell = floor(p);
    const float2 f = frac(p);
    const float2 t = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(cloudCorner(cell), cloudCorner(cell + float2(1.0, 0.0)), t.x),
                lerp(cloudCorner(cell + float2(0.0, 1.0)), cloudCorner(cell + 1.0), t.x), t.y);
}

float cloudField(float2 p) {
    p += 0.28 * float2(cloudNoise(p * 2.0 + 42.0), cloudNoise(p * 2.0 - 7.0));
    float value = 0.0;
    float weight = 0.48;
    for (int i = 0; i < 6; ++i) {
        value += weight * cloudNoise(p);
        p = float2(1.64 * p.x - 1.23 * p.y, 1.23 * p.x + 1.64 * p.y) + 11.0;
        weight *= 0.53;
    }
    return value;
}

float3 cloudySky(AirPixel pixel, float3 sky, float3 ray, float3 sun) {
    [branch]
    if (cloudCover <= 0.0 || ray.y <= 0.035) { return sky; }

    // Project onto the layer. Towards the horizon let the air hide the last bands.
    const float2 p = ray.xz * (2.4 / (0.26 + ray.y)) + float2(1.0, 18.0);
    const float threshold = 0.77 - 0.54 * saturate(cloudCover);
    const float field = cloudField(p);
    const float cap = cloudField(p + ray.xz * 0.23) - 0.04;
    const float depth = max(field, cap) - threshold;
    const float opacity = smoothstep(-0.013, 0.074, depth) * smoothstep(0.045, 0.33, ray.y);

    // Looking up through a cloud, the sunward rim and the tops above its base catch the light.
    const float toLight = cloudField(p + sun.xz * 0.21 - ray.xz * 0.10);
    const float lit = smoothstep(-0.10, 0.14, 0.42 * (field - toLight) + (cap - field) * 0.6 - depth * 0.58 + 0.07);
    const float forward = pow(saturate(dot(ray, sun)), 8.0);
    const float3 shade = sky * 0.55 + pixel.again1 * AIR_PI;
    const float3 light = shade + pixel.cloudSun * (0.055 + 0.47 * lit + 0.4 * forward * saturate(1.0 - depth * 3.4));
    return lerp(sky, light, opacity * smoothstep(0.0, 0.14, cloudCover));
}
