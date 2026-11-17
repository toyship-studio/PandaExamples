// The sky of Neverland: the map of the time of day, and the sun or the moon over it.
//
// The maps are painted by Tools/make_sky.py (equirect: the top of the image is the zenith,
// u = atan2(z, x)): the air, the clouds, the glow of the sky where the sun of that time stands.
// While the time of day changes the map of the time that comes shows through the map of the time
// that goes (blend) — the sky turns into the next one, it does not go dark in between.
//
// The sun and the moon are no part of a map: a disc is drawn where the game says the body is
// (bodyDirection — the game turns it together with the light of the world, Game/Sky.cpp), so the
// sun is seen to cross the sky when the morning becomes the day. Under the horizon it is behind
// the sea of clouds. The moon shows its seas.
cbuffer MATERIAL_FIELDS {
    float4 bodyColor;     // @color
    float4 bodyDirection; // xyz — toward the sun or the moon; w — 0: the sun, 1: the moon
    float blend;          // 0 — skyTexture alone .. 1 — nextTexture alone
    float exposure;       // how bright the sky shows
    float bodySize;       // the disc across, degrees
    float bodyIntensity;  // how bright the disc is: the sun dazzles, the moon does not
};

Texture2D skyTexture;
SamplerState skyTextureSampler;
Texture2D nextTexture;
SamplerState nextTextureSampler;

// The PS input mirrors the VS output including SV_POSITION: DXBC links the stages by registers.
struct PSInput {
    float4 position : SV_POSITION;
    float3 texCoord : TEXCOORD0;
};

// Scene MRT: the second output is the emissive buffer (the bloom reads it: the sun glows).
struct PSOutput {
    float4 color : SV_Target0;
    float4 emissive : SV_Target1;
};

static const float2 invAtan = float2(0.1591549, 0.3183099);

// A soft dark spot of the moon at `center` of its disc (the disc is the unit circle).
float sea(float2 point, float2 center, float radius) {
    return 1.0 - smoothstep(radius * 0.45, radius, length(point - center));
}

PSOutput main(PSInput input) {
    const float3 direction = normalize(input.texCoord);
    const float2 uv = float2(atan2(direction.z, direction.x), asin(clamp(-direction.y, -1.0, 1.0))) * invAtan + 0.5;
    // The mip by the angle a pixel covers, not by the derivatives of uv: atan2 breaks at its seam,
    // and the hardware would draw a line there.
    float2 mapSize;
    skyTexture.GetDimensions(mapSize.x, mapSize.y);
    const float radiansPerPixel = max(length(ddx(direction)), length(ddy(direction)));
    const float lod = max(log2(max(radiansPerPixel * mapSize.x * 0.15915, 1.0e-6)), 0.0);
    float3 color = skyTexture.SampleLevel(skyTextureSampler, uv, lod).rgb;
    [branch]
    if (blend > 0.0) {
        color = lerp(color, nextTexture.SampleLevel(nextTextureSampler, uv, lod).rgb, saturate(blend));
    }
    color *= exposure;

    // The sun or the moon: a disc with a soft rim and a glow that falls away from it.
    float3 body = float3(0.0, 0.0, 0.0);
    const float3 toBody = normalize(bodyDirection.xyz);
    const float cosine = dot(direction, toBody);
    [branch]
    if (bodyIntensity > 0.0 && cosine > 0.9) {
        const float radius = radians(bodySize * 0.5);
        const float angle = acos(min(cosine, 1.0));
        const float disc = 1.0 - smoothstep(radius * 0.9, radius, angle);
        const float glow = exp(-max(angle - radius, 0.0) / (radius * 1.5));
        float face = 1.0;
        [branch]
        if (bodyDirection.w > 0.5 && disc > 0.0) {
            // The seas of the moon, in the plane of its disc.
            const float3 right = normalize(cross(float3(0.0, 1.0, 0.0), toBody));
            const float3 up = cross(toBody, right);
            const float2 point = float2(dot(direction, right), dot(direction, up)) / sin(radius);
            face -= 0.2 * sea(point, float2(-0.3, 0.28), 0.42);
            face -= 0.16 * sea(point, float2(0.3, 0.02), 0.34);
            face -= 0.13 * sea(point, float2(-0.08, -0.45), 0.3);
        }
        body = bodyColor.rgb * bodyIntensity * (disc * face + glow * (bodyDirection.w > 0.5 ? 0.1 : 0.22));
        // Under the horizon it is behind the sea of clouds.
        body *= smoothstep(-0.03, 0.02, direction.y);
    }

    PSOutput output;
    output.color = float4(color + body, 1.0);
    output.emissive = float4(body, 1.0);
    return output;
}
