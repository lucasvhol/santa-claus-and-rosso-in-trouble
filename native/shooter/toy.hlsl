// Both stages explicitly agree on UV, view-space position and normal. The
// legacy fixed-function output lost the texture coordinates on some devices.
struct Toy {
    float4 colour : COLOR0;
    float2 uv : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 eye : TEXCOORD2;
};
#ifdef SCIT_VERTEX
row_major float4x4 projection : register(c0);
Toy vertex(float3 p : POSITION0, float3 n : NORMAL0, float4 colour : COLOR0,
           float2 uv : TEXCOORD0, out float4 position : POSITION0) {
    position = mul(float4(p,1), projection);
    Toy o;
    o.colour = colour;
    o.uv = uv;
    o.normal = n;
    o.eye = -p;
    return o;
}
#else
sampler2D paintMap : register(s0);
sampler2D room : register(s1);
float4 params : register(c0); // inverse viewport, texture present, highlight weight
float4 finish : register(c1); // metal, lacquer, ice
float4 material : register(c2); // brightness, gloss, power, flash (cold is negative)
float4 main(float2 pixel : VPOS, Toy surface) : COLOR0 {
    float3 n = normalize(surface.normal);
    float3 view = normalize(surface.eye);
    float3 sun = normalize(float3(-.33,.72,-.61));
    float3 rim = normalize(float3(-.75,-.25,.60));
    float3 ambient = float3(74,78,88) + max(0,material.w)*float3(46,24,3)
                     + max(0,-material.w)*float3(15,31,45);
    float3 diffuse = ambient/255 + saturate(dot(n,sun))*float3(.82,.78,.70)
                      + saturate(dot(n,rim))*float3(.16,.20,.28);
    float3 lit = surface.colour.rgb * diffuse * material.x;
    float3 shine = material.y * (pow(saturate(dot(n,normalize(view+sun))),material.z)*float3(1,.97,.9)
                  + pow(saturate(dot(n,normalize(view+rim))),material.z)*float3(.25,.30,.40));
    float2 pos = saturate(pixel * params.xy);
    float3 albedo = lerp(1, tex2D(paintMap, surface.uv).rgb * 2, params.z);
    float3 local = tex2D(room, pos).rgb;
    float3 bounce = tex2D(room, float2(pos.x, .84)).rgb;
    float3 key = tex2D(room, float2(.5, .42)).rgb;
    float3 tint = .48*local + .32*bounce + .20*key;
    float3 light = clamp(.56 + tint*.86, .58, 1.22);
    // Tinted reflections on metal, clear gloss on enamel and cool glints on ice.
    float3 base = albedo * lit.rgb;
    float3 pigment = base / max(.1,max(base.r,max(base.g,base.b)));
    float3 reflection = lerp(1,pigment,.42*finish.x);
    reflection *= 1 + finish.z*float3(-.16,.04,.22);
    float relief = clamp(albedo.g-1,-.2,.2);
    float3 glint = shine.rgb * (1 + relief*(finish.x*1.6+finish.y*.65));
    float3 coat = glint*glint*(finish.y*.65 + finish.z*.35);
    float3 rgb = base*light + (glint*params.w+coat)*reflection*(.4+.6*tint);
    // Compress highlights together to preserve the hue of lacquer and brass.
    float peak = max(rgb.r,max(rgb.g,rgb.b));
    return float4(rgb/(1+max(0,peak-.8)*.82),1);
}
#endif
