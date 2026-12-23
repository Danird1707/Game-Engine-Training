Texture2D colourTex : register(t0);
SamplerState colourSampler : register(s0);
float4 mainPS(float2 coords : TEXCOORD) : SV_TARGET
{
    return colourTex.Sample(colourSampler, coords); // colour from the sampled texture
}