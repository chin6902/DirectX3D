Texture2D major_texture : register(t0);
SamplerState major_sampler : register(s0);

cbuffer LightBuffer : register(b0)
{
    float4 light_directionW;
    float4 diffuse_color;
    float4 ambient_color;
};

cbuffer ColorBuffer : register(b1)
{
    float4 color;
}

cbuffer RimBuffer : register(b2)
{
    float3 camera_frontW; 
    float rim_strength;
};

// highlight
cbuffer SpecularBuffer : register(b3)
{
    float4 eye_pos;
};

struct PS_IN
{
    float4 position : SV_POSITION;
    float4 normalW  : NORMAL0;
    float4 color    : COLOR0;
    float2 uv       : TEXCOORD0;
};

static const float  RIM_POWER = 3.0f; 
static const float3 RIM_COLOR = float3(1.0f, 1.0f, 1.0f);

float4 main(PS_IN input) : SV_TARGET
{
    float3 N = normalize(input.normalW.xyz);

    // half-Lambert: the dark side is 0.5 instead of black
    float L = (dot(N, -light_directionW.xyz) + 1.0f) * 0.5f;
    float3 light_color = diffuse_color.rgb * L;

    float4 tex = major_texture.Sample(major_sampler, input.uv);
    float3 albedo = tex.rgb * color.rgb;

    float3 diffuse = albedo * input.color.rgb * light_color;
    float3 ambient = albedo * ambient_color.rgb;

    // rim: bright where the surface turns away from the camera
    float facing = saturate(dot(N, -camera_frontW));
    float rim = pow(1.0f - facing, RIM_POWER) * rim_strength;

    float alpha = tex.a * input.color.a * color.a; // texture * vertex * constant
    return float4(diffuse + ambient + RIM_COLOR * rim, alpha);
}
