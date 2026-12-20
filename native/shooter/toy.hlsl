// The fixed-function vertex stage supplies material lighting and specular.
sampler2D paintMap : register(s0);
sampler2D room : register(s1);
float4 params : register(c0); // inverse viewport, texture present, highlight weight
float4 main(float2 pixel : VPOS, float4 lit : COLOR0, float4 shine : COLOR1, float2 uv : TEXCOORD0) : COLOR0 {
    float2 pos = saturate(pixel * params.xy);
    float3 albedo = lerp(1, tex2D(paintMap, uv).rgb * 2, params.z);
    float3 local = tex2D(room, pos).rgb;
    float3 bounce = tex2D(room, float2(pos.x, .84)).rgb;
    float3 key = tex2D(room, float2(.5, .42)).rgb;
    float3 tint = .48*local + .32*bounce + .20*key;
    float3 light = clamp(.56 + tint*.86, .58, 1.22);
    float3 rgb = albedo * lit.rgb * light + shine.rgb * params.w * (.4+.6*tint);
    // Compress highlights together to preserve the hue of lacquer and brass.
    float peak = max(rgb.r,max(rgb.g,rgb.b));
    return float4(rgb/(1+max(0,peak-.8)*.82),1);
}
