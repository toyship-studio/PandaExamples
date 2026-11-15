// The air of the Earth: the sky of Flora (air.vert.hlsl, air.frag.hlsl; panda/sky.hlsli tells how a
// sky is drawn). Lengths are kilometers. The planet is a sphere around the origin: a point is known
// by its distance from the center `r`, a direction by the cosine `mu` of its angle with the
// vertical of the point. What a kilometer of the air does to light is the published data of the
// Earth (Bruneton and Neyret 2008, Hillaire 2020). The molecules scatter the blue most (Rayleigh)
// and thin out with the height. The haze — dust, moisture — scatters every color alike and mostly
// forward (Mie), takes some of the light for itself, and lies low. The ozone, a layer around
// 25 km, only takes light away, the green most: it keeps the sky of a low sun blue. The same
// numbers live in Scripts/Flora/src/SunThroughAir.cpp, which gives the sun the color it has
// after its way down.

// The fields of air.mat.
cbuffer MATERIAL_FIELDS {
    float4 ground;    // @color what the land under the horizon gives back of its light
    float haze;       // the dust and moisture: 1 — a clear day, 4 — a summer day, 10 — a hazy one
    float sunSize;    // the disc of the sun across, degrees: 0.53 — the sun of the Earth; 0 — none
    float cloudCover; // 0 — clear sky, 1 — nearly overcast
};

static const float AIR_PI = 3.14159265359;
static const float AIR_GROUND = 6360.0; // the radius of the planet
static const float AIR_TOP = 6460.0;    // … and of the top of its air
static const float3 AIR_RAYLEIGH = float3(5.802e-3, 13.558e-3, 33.1e-3); // scattered per km at the ground
static const float AIR_RAYLEIGH_HEIGHT = 8.0; // the density falls e times every this many km
static const float AIR_MIE_SCATTERING = 3.996e-3;
static const float AIR_MIE_ABSORPTION = 4.40e-3;
static const float AIR_MIE_HEIGHT = 1.2;
static const float AIR_MIE_FORWARD = 0.8; // how much of the haze's light keeps its way
static const float3 AIR_OZONE = float3(0.650e-3, 1.881e-3, 0.085e-3); // absorbed per km in the middle of the layer
static const float AIR_OZONE_CENTER = 25.0;
static const float AIR_OZONE_HALF_WIDTH = 15.0;
// The eye of the sky stands this high over the ground: a hill, from which the land under the
// horizon fades into its haze.
static const float AIR_EYE_HEIGHT = 0.2;
// A sun of 1 above the air: the intensity of a sun is its light at the zenith of a clear day
// (haze 1) on the ground, and the air takes a little of it on the way — 1 over the luminance of
// what it lets through there.
static const float AIR_SUN_ABOVE = 1.1414840;
// Half the disc of the sun of the Earth, radians: its light goes out over its own height.
static const float AIR_SUN_RADIUS = 0.004625;
// The middle of the disc, in the lights of its sun on the ground. Not the radiance of the real
// one — tens of thousands of its light, which no frame holds — but enough to burn through any
// exposure and to feed the bloom.
static const float AIR_DISC_BRIGHTNESS = 60.0;
// The heights the light scattered more than once is known at (AirPixel): in between it is
// interpolated, over the last one it stays.
static const float4 AIR_LEVELS = float4(0.0, 1.5, 5.0, 15.0);

// What the vertex gives every pixel of a draw besides the ray of the sky — the same for all of its
// vertices: what does not depend on the direction is computed once, not per pixel.
struct AirPixel {
    float4 position : SV_POSITION;
    float3 ray : TEXCOORD0;
    nointerpolation float3 again0 : TEXCOORD1; // the light scattered more than once at AIR_LEVELS
    nointerpolation float3 again1 : TEXCOORD2;
    nointerpolation float3 again2 : TEXCOORD3;
    nointerpolation float3 again3 : TEXCOORD4;
    nointerpolation float3 groundLight : TEXCOORD5; // what the land under the horizon sends to the eye
    nointerpolation float3 sunThrough : TEXCOORD6;  // what is left of the sun at the eye
    nointerpolation float3 cloudSun : TEXCOORD7;    // the sun above the clouds
};

// What a kilometer of the air at a height does to a ray.
struct Air {
    float3 rayleigh;   // the share the molecules scatter
    float mie;         // the share the haze scatters
    float3 extinction; // the share the ray loses in all
};

Air airAt(float height) {
    const float molecules = exp(-height / AIR_RAYLEIGH_HEIGHT);
    const float particles = exp(-height / AIR_MIE_HEIGHT) * haze;
    const float ozone = max(1.0 - abs(height - AIR_OZONE_CENTER) / AIR_OZONE_HALF_WIDTH, 0.0);
    Air air;
    air.rayleigh = AIR_RAYLEIGH * molecules;
    air.mie = AIR_MIE_SCATTERING * particles;
    air.extinction = air.rayleigh + (AIR_MIE_SCATTERING + AIR_MIE_ABSORPTION) * particles + AIR_OZONE * ozone;
    return air;
}

// The way along a ray to the top of the air.
float airToTop(float r, float mu) {
    const float discriminant = r * r * (mu * mu - 1.0) + AIR_TOP * AIR_TOP;
    return max(-r * mu + sqrt(max(discriminant, 0.0)), 0.0);
}

// The way along a ray to the ground; negative — the ray passes over it.
float airToGround(float r, float mu) {
    const float discriminant = r * r * (mu * mu - 1.0) + AIR_GROUND * AIR_GROUND;
    return mu < 0.0 && discriminant >= 0.0 ? max(-r * mu - sqrt(discriminant), 0.0) : -1.0;
}

// What is left of the sun at a point (its distance from the center, the cosine of the sun over its
// horizon): the air along the way to the top, summed in `steps` that are shorter near the point,
// where the air is the densest; nothing when the planet stands in the way.
float3 airSunlight(float r, float mu, int steps) {
    if (airToGround(r, mu) >= 0.0) { return float3(0.0, 0.0, 0.0); }
    const float way = airToTop(r, mu);
    float3 depth = float3(0.0, 0.0, 0.0);
    for (int index = 0; index < steps; ++index) {
        const float begin = float(index) / float(steps);
        const float end = float(index + 1) / float(steps);
        const float middle = (begin + end) * 0.5;
        const float along = way * middle * middle;
        const float height = sqrt(max(r * r + along * along + 2.0 * r * mu * along, 0.0)) - AIR_GROUND;
        depth += airAt(max(height, 0.0)).extinction * (way * (end * end - begin * begin));
    }
    return exp(-depth);
}

// How the molecules spread the light they scatter over the angle between the ray of the light
// and the ray of the eye, per steradian.
float airRayleighPhase(float cosine) {
    return 3.0 / (16.0 * AIR_PI) * (1.0 + cosine * cosine);
}

// … and the haze: a forward lobe (Cornette and Shanks).
float airMiePhase(float cosine) {
    const float g = AIR_MIE_FORWARD;
    const float scale = 3.0 / (8.0 * AIR_PI) * (1.0 - g * g) / (2.0 + g * g);
    return scale * (1.0 + cosine * cosine) / pow(max(1.0 + g * g - 2.0 * g * cosine, 1.0e-4), 1.5);
}

// The light that reaches a point at `height` after it was scattered more than once, for a sun of 1
// whose height over the horizon has the sine `muSun` (Hillaire 2020): what arrives after two
// scatterings is summed over the sphere around the point — the air, and the ground at the end of
// a ray down, lit by the sun — and every scattering after that takes the same share of the one
// before, a geometric series. It has no direction worth keeping: one color per point.
float3 airMultiple(float height, float muSun, float3 albedo) {
    const int ROWS = 8;    // over the height of the sphere: the air changes with it
    const int COLUMNS = 4; // around: only the shadow of the planet changes with it
    const int STEPS = 10;
    const int SUN_STEPS = 8;
    const float r = AIR_GROUND + clamp(height, 0.01, AIR_TOP - AIR_GROUND - 0.01);
    const float3 sun = float3(sqrt(max(1.0 - muSun * muSun, 0.0)), muSun, 0.0);
    const float3 origin = float3(0.0, r, 0.0);
    float3 arrived = float3(0.0, 0.0, 0.0);  // the light scattered twice, towards the point
    float3 passedOn = float3(0.0, 0.0, 0.0); // the share of a light at the point that comes back to it scattered
    for (int row = 0; row < ROWS; ++row) {
        for (int column = 0; column < COLUMNS; ++column) {
            // Evenly over the sphere: the cosine of the polar angle is spread evenly.
            const float cosine = 1.0 - 2.0 * (float(row) + 0.5) / float(ROWS);
            const float sine = sqrt(max(1.0 - cosine * cosine, 0.0));
            const float around = 2.0 * AIR_PI * (float(column) + 0.5) / float(COLUMNS);
            const float3 direction = float3(sine * cos(around), cosine, sine * sin(around));
            const float toGround = airToGround(r, direction.y);
            const float way = toGround >= 0.0 ? toGround : airToTop(r, direction.y);
            const float stride = way / float(STEPS);
            float3 through = float3(1.0, 1.0, 1.0);
            for (int index = 0; index < STEPS; ++index) {
                const float3 position = origin + direction * ((float(index) + 0.3) * stride);
                const float distance = length(position);
                const Air air = airAt(max(distance - AIR_GROUND, 0.0));
                const float3 scattering = air.rayleigh + air.mie;
                const float3 segment = exp(-air.extinction * stride);
                const float3 sent = (1.0 - segment) / air.extinction; // with the loss inside the step itself
                const float3 sunlight = airSunlight(distance, dot(position, sun) / distance, SUN_STEPS);
                arrived += through * scattering * sunlight * sent / (4.0 * AIR_PI);
                passedOn += through * scattering * sent;
                through *= segment;
            }
            if (toGround >= 0.0) {
                // The ground at the end of the ray is lit by the sun and sends its share back.
                const float3 position = origin + direction * way;
                const float sunHeight = dot(normalize(position), sun);
                const float3 sunlight = airSunlight(AIR_GROUND, sunHeight, SUN_STEPS);
                arrived += through * sunlight * saturate(sunHeight) * albedo / AIR_PI;
            }
        }
    }
    const float directions = float(ROWS * COLUMNS);
    return (arrived / directions) / max(1.0 - passedOn / directions, 1.0e-3);
}

// The light scattered more than once at a height, from the levels the vertex knows it at.
float3 airAgain(AirPixel pixel, float height) {
    [flatten]
    if (height < AIR_LEVELS.y) { return lerp(pixel.again0, pixel.again1, height / AIR_LEVELS.y); }
    [flatten]
    if (height < AIR_LEVELS.z) { return lerp(pixel.again1, pixel.again2, (height - AIR_LEVELS.y) / (AIR_LEVELS.z - AIR_LEVELS.y)); }
    return lerp(pixel.again2, pixel.again3, saturate((height - AIR_LEVELS.z) / (AIR_LEVELS.w - AIR_LEVELS.z)));
}

// The light of the sky along a direction from the eye, for a sun of 1 above the air: the light of
// the sun the air scatters into the ray is summed along it — scattered once (the sun as the point
// sees it, by the angle to the sun) and scattered more than once — each step with what the air
// before it lets through. Under the horizon the ray ends on the ground, which sends back the
// light it gets, and the air on the way hazes it: the lower half of the sky is the land seen from
// a hill, and it meets the upper half in the haze of the horizon.
float3 airLight(AirPixel pixel, float3 direction, float3 toSun, int steps, int sunSteps) {
    const float r = AIR_GROUND + AIR_EYE_HEIGHT;
    const float3 origin = float3(0.0, r, 0.0);
    const float toGround = airToGround(r, direction.y);
    const float way = toGround >= 0.0 ? toGround : airToTop(r, direction.y);
    const float towardsSun = dot(direction, toSun);
    const float byMolecules = airRayleighPhase(towardsSun);
    const float byHaze = airMiePhase(towardsSun);
    float3 light = float3(0.0, 0.0, 0.0);
    float3 through = float3(1.0, 1.0, 1.0);
    for (int index = 0; index < steps; ++index) {
        // The steps grow with the distance: the air next to the eye is the densest, and it is
        // where a ray along the ground spends its light.
        const float begin = float(index) / float(steps);
        const float end = float(index + 1) / float(steps);
        const float stride = way * (end * end - begin * begin);
        const float3 position = origin + direction * (way * begin * begin + stride * 0.3);
        const float distance = length(position);
        const float height = max(distance - AIR_GROUND, 0.0);
        const Air air = airAt(height);
        const float3 sunlight = airSunlight(distance, dot(position, toSun) / distance, sunSteps);
        const float3 source =
            sunlight * (air.rayleigh * byMolecules + air.mie * byHaze) + airAgain(pixel, height) * (air.rayleigh + air.mie);
        const float3 segment = exp(-air.extinction * stride);
        light += through * source * (1.0 - segment) / air.extinction;
        through *= segment;
    }
    // The light of a sun of 1 is pi of irradiance (a white surface facing it shows 1).
    light *= AIR_PI;
    if (toGround >= 0.0) { light += through * pixel.groundLight; }
    return light;
}

// The air between the eye and the top of the air towards the sun, and what it makes of the sun:
// what is left of it at the eye (the disc), and what the land under the horizon sends back, lit
// by the sun and by the sky over it (the clear sky of Bird and Hulstrom). For a sun of 1 above the
// air.
void airAtEye(float3 toSun, float3 albedo, out float3 sunThrough, out float3 groundLight) {
    const int STEPS = 24;
    const float sine = clamp(toSun.y, -1.0, 1.0);
    const float r = AIR_GROUND + AIR_EYE_HEIGHT;
    const float stride = (-r * sine + sqrt(max(r * r * (sine * sine - 1.0) + AIR_TOP * AIR_TOP, 0.0))) / float(STEPS);
    float molecules = 0.0;
    float particles = 0.0;
    float ozone = 0.0;
    for (int index = 0; index < STEPS; ++index) {
        const float along = (float(index) + 0.5) * stride;
        const float height = max(sqrt(r * r + along * along + 2.0 * r * sine * along) - AIR_GROUND, 0.0);
        molecules += exp(-height / AIR_RAYLEIGH_HEIGHT) * stride;
        particles += exp(-height / AIR_MIE_HEIGHT) * stride;
        ozone += max(1.0 - abs(height - AIR_OZONE_CENTER) / AIR_OZONE_HALF_WIDTH, 0.0) * stride;
    }
    particles *= haze;
    const float shown = smoothstep(-AIR_SUN_RADIUS, AIR_SUN_RADIUS, asin(sine));
    sunThrough = exp(-(AIR_RAYLEIGH * molecules + (AIR_MIE_SCATTERING + AIR_MIE_ABSORPTION) * particles + AIR_OZONE * ozone)) * shown;
    // The sky over the land is the share of the sunlight the air scattered on its way and sent
    // down: half of what the molecules scattered, most of what the haze did — it scatters
    // forward. What the ozone and the haze took for themselves is gone from it.
    const float3 kept = exp(-(AIR_OZONE * ozone + AIR_MIE_ABSORPTION * particles));
    const float3 sky = kept * (0.5 * (1.0 - exp(-AIR_RAYLEIGH * molecules)) + 0.84 * (1.0 - exp(-AIR_MIE_SCATTERING * particles)));
    groundLight = sine > 0.0 ? albedo * (sunThrough + sky) * sine : float3(0.0, 0.0, 0.0);
}
