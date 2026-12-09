module grid;

#include "grid.h"

static const float2 gridPlane[6] = {
    float2(-1.0, -1.0), float2(1.0, -1.0), float2(1.0, 1.0), float2(1.0, 1.0), float2(-1.0, 1.0), float2(-1.0, -1.0)
};

struct VSOutput {
    float4 position : SV_Position;
    float3 nearPoint : TEXCOORD0;
    float3 farPoint : TEXCOORD1;
};

float3 unprojectPoint(GridPushConstants pushConstants, float x, float y, float z) {
    float4 unprojected = mul(pushConstants.invViewProj, float4(x, y, z, 1.0));
    return unprojected.xyz / unprojected.w;
}

[shader("vertex")]
VSOutput vertexMain(uint vertexID: SV_VertexID, uniform GridPushConstants pushConstants) {
    VSOutput output;
    float2 pos = gridPlane[vertexID];

    output.nearPoint = unprojectPoint(pushConstants, pos.x, pos.y, 1.0);
    output.farPoint = unprojectPoint(pushConstants, pos.x, pos.y, 0.0);
    output.position = float4(pos, 0.0, 1.0);

    return output;
}

// float4 grid(float3 fragPos3D, float scale) {
//     float2 coord = fragPos3D.xz * scale;
//     float2 derivative = fwidth(coord);
//     float2 gridUV = abs(frac(coord - 0.5) - 0.5) / derivative;
//     float line = min(gridUV.x, gridUV.y);

//     float minZ = min(derivative.y, 1.0);
//     float minX = min(derivative.x, 1.0);

//     float4 color = float4(0.35, 0.35, 0.35, 1.0 - min(line, 1.0));

//     if (abs(fragPos3D.x) < 0.1 * minX) color.rgb = float3(0.2, 0.4, 0.9);
//     if (abs(fragPos3D.z) < 0.1 * minZ) color.rgb = float3(0.9, 0.2, 0.2);

//     return color;
// }

// float computeDepth(float3 pos) {
//     float4 viewPos = mul(camera.view, float4(pos, 1.0));
//     float4 clipPos = mul(camera.proj, viewPos);
//     return clipPos.z / clipPos.w;
// }

// [shader("fragment")]
// float4 fragmentMain(VSOutput input, uniform GridPushConstants pushConstants) {
//     float t = -input.nearPoint.y / (input.farPoint.y - input.nearPoint.y);

//     if (t <= 0.0) discard;

//     float3 fragPos3D = input.nearPoint + t * (input.farPoint - input.nearPoint);

//     FSOutput output;
//     output.depth = computeDepth(fragPos3D);

//     float4 color = (grid(fragPos3D, 1.0) + grid(fragPos3D, 0.1)) * 0.5;

//     float dist = length(fragPos3D - camera.cameraPosition.xyz);
//     float fade = clamp(1.0 - dist / 100.0, 0.0, 1.0);
//     color.a *= fade;

//     if (color.a <= 0.001) discard;

//     output.color = color;
//     return output;
// }
