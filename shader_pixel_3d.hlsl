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

cbuffer CameraVectorBuffer : register(b2)
{
    float4 camera_frontW;
}


struct PS_IN
{
    float4 position : SV_POSITION;
    float4 normalW  : NORMAL0;
    float4 color    : COLOR0;
    float2 uv       : TEXCOORD0;
};

float4 main(PS_IN input) : SV_TARGET
{
    // Calculate directional light
    float L = (dot(normalize(input.normalW), -light_directionW) + 1.0f) * 0.5f;
    //float3 light_color = diffuse_color.rgb * max(dot(normalize(input.normalW.xyz), -light_directionW.xyz), 0.0f);
    float3 light_color = diffuse_color.rgb * L;
    
    float4 tex = major_texture.Sample(major_sampler, input.uv); 
    float3 albedo = tex.rgb * color.rgb;
    
    float rim = 1.0f - max(dot(normalize(input.normalW).xyz, -camera_frontW.xyz), 0.0f); // change to only use xyz

    float3 diffuse = albedo * input.color.rgb * light_color;
    float3 ambient = albedo * ambient_color.rgb;
    float  alpha = tex.a * input.color.a * color.a; // texture * vertex * constant
    
    float3 ri = float3(rim, rim, rim) * camera_frontW.w;

    return float4(diffuse + ambient + ri, alpha);
}
