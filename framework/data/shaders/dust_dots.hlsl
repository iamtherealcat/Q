// The particles: one soft dot for each entry of the buffer, added to the picture. The light of a dot does not depend on the scale
cbuffer Place : register(b0) {
    float4 place;     // corner of the card in pixels, pixels per unit of the field across and down
    float4 grain;     // sigma of a dot and of a pixel in pixels, light, reach in sigmas
    float4 screen;    // 2 / width, 2 / height of the target
    float4 field;     // size of the field, how far it fades in from the borders
};
struct Grain { float2 at; float light; };
StructuredBuffer<Grain> grains : register(t0);
struct Vx { float4 pos : SV_Position; float2 at : TEXCOORD0; nointerpolation float light : TEXCOORD1; };

Vx place_dot(uint corner : SV_VertexID, uint one : SV_InstanceID) {
    Grain g = grains[one];
    float s2 = grain.x * grain.x, w2 = s2 + grain.y * grain.y, reach = sqrt(w2) * grain.w;
    Vx o;
    o.at = (float2(corner & 1, corner >> 1) * 2 - 1) * grain.w;
    float2 p = place.xy + g.at * place.zw + o.at / grain.w * reach;
    o.pos = float4(p.x * screen.x - 1, 1 - p.y * screen.y, 0, 1);
    float2 edge = saturate(min(g.at, field.xy - g.at) / field.zw);
    edge *= edge * (3 - 2 * edge);
    o.light = g.light * edge.x * edge.y * grain.z * s2 / w2;
    if (g.light <= 0) o.pos = float4(-2, -2, 0, 1);
    return o;
}
float4 light_dot(Vx i) : SV_Target {
    float v = i.light * max(0, exp(-.5 * dot(i.at, i.at)) - .011);
    return float4(v, v, v, 0);
}
