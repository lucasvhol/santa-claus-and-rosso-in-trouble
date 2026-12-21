// The whole sky (rendering/backdrop.cpp). The game's own sky is a ring 11 degrees up and down with a flat lid and no
// floor, made for a camera that never looks up or down. This draws a ball round the eye instead, with the game's own
// sky picture, colours and sun glow: the ring looks as it did, the stars go on overhead, and below the mountains lies
// the mist the level's fog fades into.
//
// Every number comes from what the game has already set for its own sky draw (the registers of its shaders), so
// nothing is set here that a later draw of the game could miss:
//   vertex: c3, c4, c6 = rows of view x projection, c7 = the eye
//   pixel:  c0 = to the sun, c1 / c2 = glow colours with their powers in w, c3 = low sky colour, c4 = high sky colour,
//           s0 = the sky picture (stars above, black mountains along the bottom)
// The mist's colour rides in the vertices (alpha 0: no mist, black below as in the original).
struct Sky {
    float3 dir : TEXCOORD0;
    float2 around : TEXCOORD1;
    float4 mist : COLOR0;
};
#ifdef SCIT_VERTEX
float4 rowX : register(c3);
float4 rowY : register(c4);
float4 rowW : register(c6);
float4 eye : register(c7);
Sky vertex(float3 p : POSITION0, float2 uv : TEXCOORD0, float4 mist : COLOR0, out float4 position : POSITION0) {
    float4 at = float4(eye.xyz + p * 100, 1);
    float w = dot(at, rowW);
    position = float4(dot(at, rowX), dot(at, rowY), w * 0.99999, w);
    Sky o;
    o.dir = p;
    o.around = uv;
    o.mist = mist;
    return o;
}
#else
sampler2D picture : register(s0);
float4 toSun : register(c0);
float4 glowNear : register(c1);
float4 glowWide : register(c2);
float4 low : register(c3);
float4 high : register(c4);
float4 main(Sky s) : COLOR0 {
    float3 d = normalize(s.dir);
    float flat = max(length(d.xz), 1e-4);
    // The game's ring: its top edge is 0, its bottom edge 1 (0.2 up and down at 1 away).
    float v = 0.5 - 2.5 * d.y / flat;
    float vIn = clamp(v, 0.004, 0.996);
    float3 base = tex2D(picture, float2(s.around.x, vIn)).rgb;
    float facing = saturate(dot(toSun.xyz, d));
    float3 glow = glowNear.rgb * pow(facing, glowNear.w) + glowWide.rgb * pow(facing, glowWide.w);
    float3 colour = base * (lerp(high.rgb, low.rgb, vIn) + glow);

    // Overhead: the stars of the picture's upper part, laid flat over the top and folded so its mountains never show.
    float2 over = d.xz / (abs(d.y) + 0.35);
    float2 starUv = float2(over.x * 0.41, 0.05 + 0.6 * abs(frac(over.y * 2.2) * 2 - 1));
    float star = saturate((tex2D(picture, starUv).g - 0.24) * 1.7);
    colour += star * saturate(-v * 4) * step(0, d.y) * (low.rgb * 0.22 + 0.05);

    // Below: the mist. It rises over the mountains' feet and is the fog's own colour from the ring's bottom edge down.
    float misty = smoothstep(0.8, 1.0, v) * s.mist.a;
    colour = lerp(colour, s.mist.rgb, misty);
    return float4(colour, 1);
}
#endif
