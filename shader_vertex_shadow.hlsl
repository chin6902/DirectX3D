cbuffer WorldBuffer : register(b0)
{
    float4x4 world;
    float4x4 worldIT;
};

cbuffer ShadowBuffer : register(b4)
{
    float4x4 light_view_proj;
    float shadow_strength;
    float shadow_bias;
    float2 shadow_pad;
};

struct VS_IN
{
    float4 position : POSITION0; 
};

float4 main(VS_IN input) : SV_POSITION
{
    float4 posW = mul(input.position, world);
    return mul(posW, light_view_proj);
}