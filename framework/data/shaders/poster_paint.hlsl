// Turns a picture into an oil painting, once when it is loaded: a generalised Kuwahara filter with eight sectors whose
// window is an ellipse along the strokes, found by the smoothed structure tensor. rgb: colour, a: direction of the stroke.
Texture2D tex0 : register(t0);
Texture2D tex1 : register(t1);
SamplerState smp : register(s0);
cbuffer Step : register(b0) { float2 texel; float2 way; };
static const int reach = 8;                 // pixels of the painting
float4 corners(uint id : SV_VertexID) : SV_Position { return float4((id & 1) * 4.0 - 1, 1 - (id >> 1) * 4.0, 0, 1); }
float3 at(float2 uv, float x, float y) { return tex0.SampleLevel(smp, uv + float2(x, y) * texel, 0).rgb; }
float4 tensor(float4 pos : SV_Position) : SV_Target {
    float2 uv = pos.xy * texel;
    float3 u = (at(uv, 1, -1) + 2 * at(uv, 1, 0) + at(uv, 1, 1) - at(uv, -1, -1) - 2 * at(uv, -1, 0) - at(uv, -1, 1)) / 4;
    float3 v = (at(uv, -1, 1) + 2 * at(uv, 0, 1) + at(uv, 1, 1) - at(uv, -1, -1) - 2 * at(uv, 0, -1) - at(uv, 1, -1)) / 4;
    return float4(dot(u, u), dot(v, v), dot(u, v), 1);
}
float4 soften(float4 pos : SV_Position) : SV_Target {
    float4 sum = 0; float all = 0;
    [unroll] for (int k = -9; k <= 9; k++) { float w = exp(-k * k / 32.0); sum += tex0.SampleLevel(smp, pos.xy * texel + way * texel * k, 0) * w; all += w; }
    return sum / all;
}
float4 paint(float4 pos : SV_Position) : SV_Target {
    float2 uv = pos.xy * texel;
    float3 g = tex1.SampleLevel(smp, uv, 0).xyz;
    float root = sqrt(max(0, (g.x - g.y) * (g.x - g.y) + 4 * g.z * g.z)), l1 = (g.x + g.y + root) * .5, l2 = (g.x + g.y - root) * .5;
    float2 t = float2(l1 - g.x, -g.z);
    t = dot(t, t) > 1e-14 ? normalize(t) : float2(0, 1);
    float strength = l1 + l2 > 1e-7 ? (l1 - l2) / (l1 + l2) : 0;
    float a = reach * (1 + strength), b = reach / (1 + strength);
    float2x2 turn = float2x2(t.x / a, t.y / a, -t.y / b, t.x / b);
    int mx = int(ceil(sqrt(a * a * t.x * t.x + b * b * t.y * t.y))), my = int(ceil(sqrt(a * a * t.y * t.y + b * b * t.x * t.x)));
    float4 m[8]; float3 s[8];
    [unroll] for (int k = 0; k < 8; k++) m[k] = 0, s[k] = 0;
    [loop] for (int y = -my; y <= my; y++) [loop] for (int x = -mx; x <= mx; x++) {
        float2 v = mul(turn, float2(x, y));
        float d = dot(v, v);
        if (d > 1) continue;
        float3 c = tex0.SampleLevel(smp, uv + float2(x, y) * texel, 0).rgb;
        float2 q = v * .70710678; q = float2(q.x - q.y, q.x + q.y);
        const float zeta = .12, eta = .63;
        float2 n = zeta - eta * v * v, o = zeta - eta * q * q;
        float w[8] = { max(0, v.y + n.x), max(0, q.y + o.x), max(0, v.x + n.y), max(0, q.x + o.y), max(0, -v.y + n.x), max(0, -q.y + o.x), max(0, -v.x + n.y), max(0, -q.x + o.y) };
        // the odd sectors lie between the even ones
        float sum = 0; [unroll] for (int i = 0; i < 8; i++) { w[i] *= w[i]; sum += w[i]; }
        float e = exp(-3.125 * d) / max(sum, 1e-5);
        [unroll] for (int j = 0; j < 8; j++) { float f = w[j] * e; m[j] += float4(c * f, f); s[j] += c * c * f; }
    }
    float4 o = 0;
    [unroll] for (int j = 0; j < 8; j++) {
        float3 mean = m[j].rgb / max(m[j].w, 1e-6), spread = abs(s[j] / max(m[j].w, 1e-6) - mean * mean);
        float w = 1 / (1 + pow(255 * sqrt(spread.r + spread.g + spread.b), 8) * 1e-6);
        o += float4(mean * w, w);
    }
    return float4(o.rgb / max(o.w, 1e-9), frac(atan2(t.y, t.x) / 3.14159265 + 1));
}
