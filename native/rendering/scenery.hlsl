// v85 (rendering/backdrop.cpp): what the mod adds to a level's picture, drawn right after the game's world and before
// its snow flakes and interface, into the game's own picture and depth buffer:
//  - the bases under floating props (solid: lit in their corners, then the game's fog over them, as its own pieces);
//  - the mist layer: a few soft, slowly drifting sheets at the top of the mist.
// The camera and the fog are the game's own, as its lit pieces had them this picture (their c3..c8), so everything
// meets the level exactly. Registers c249..c254 (vertex) and c218..c220 (pixel): the game uses neither, and the
// state is put back after the draw.
struct V {
    float4 colour : COLOR0;
    float3 world : TEXCOORD0;
    float visible : TEXCOORD1;
};
#ifdef SCIT_VERTEX
float4 rowX : register(c249);
float4 rowY : register(c250);
float4 rowZ : register(c251);
float4 rowW : register(c252);
float4 eye : register(c253);
float4 fog : register(c254);   // the game's c8: seen = min(1 - sat(y * z + w), sat(distance * x + y))
V vertex(float3 p : POSITION0, float4 c : COLOR0, out float4 position : POSITION0) {
    float4 at = float4(p, 1);
    position = float4(dot(at, rowX), dot(at, rowY), dot(at, rowZ), dot(at, rowW));
    V o;
    o.colour = c;
    o.world = p;
    o.visible = min(1 - saturate(p.y * fog.z + fog.w), saturate(length(p - eye.xyz) * fog.x + fog.y));
    return o;
}
#else
sampler2D cloud : register(s0);
float4 fogColour : register(c218);
float4 sheet : register(c219);    // x time (s), y strength, z radius (m), w eye height
float4 eyeAt : register(c220);

float4 solid(V v) : COLOR0 {
    float2 u = float2((v.world.x + v.world.z) / 5.5, v.world.y / 6.5);
    float n = tex2D(cloud, u).r * 0.6 + tex2D(cloud, float2(u.x * 2.7, u.y * 1.4)).r * 0.4;
    float3 c = v.colour.rgb * (0.72 + 0.56 * n);
    return float4(lerp(fogColour.rgb, c, v.visible), 1);
}

// v86: the valley's snow: its light in the corners, a little grain from the cloud picture, then the game's fog.
float4 ground(V v) : COLOR0 {
    float n = tex2D(cloud, v.world.xz / 9).r * 0.6 + tex2D(cloud, v.world.xz / 2.3).r * 0.4;
    float3 c = v.colour.rgb * (0.86 + 0.28 * n);
    return float4(lerp(fogColour.rgb, c, v.visible), 1);
}

float4 mist(V v) : COLOR0 {
    float2 d = v.world.xz - eyeAt.xz;
    float edge = 1 - smoothstep(0.55, 1.0, length(d) / sheet.z);
    float a = tex2D(cloud, v.world.xz / 27 + sheet.x * float2(0.0105, 0.0061)).r;
    float b = tex2D(cloud, v.world.xz / 11 - sheet.x * float2(0.0072, 0.0127)).r;
    float wisp = saturate(a * 0.8 + b * 0.55 - 0.3);
    float apart = saturate(abs(v.world.y - sheet.w) / 2.5);   // no flat sheet cutting the view when the eye is in it
    float alpha = sheet.y * v.colour.a * wisp * edge * apart;
    return float4(fogColour.rgb * 1.35 + 0.015, alpha);
}
#endif
