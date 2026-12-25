// The Q: a ring and a short stroke with round ends. p0: middle of the ring and its outer radius in pixels, softness of the bands
static const float2 tailA = float2(.2593, .3800), tailB = float2(.8163, .8850);
static const float2 hole = float2(.0034, .0040);
float ring(float2 v) {                                      // depth below the surface, positive inside
    float2 w = v - hole;
    float r = length(v), s = length(w);
    float2 a = v / max(r, 1e-4), b = w / max(s, 1e-4);      // sine and minus cosine of the angle from the top
    float c2 = b.y * b.y - b.x * b.x, s2 = -2 * b.x * b.y;
    float outer = 1 - .0055 * (a.y * a.y - a.x * a.x) + .0026 * (-2 * a.x * a.y);
    float inner = .5751 + .0038 * c2 + .0009 * s2 - .0026 * (2 * c2 * c2 - 1);
    return min(outer - r, s - inner);
}
float tail(float2 v) {
    float2 d = tailB - tailA;
    float h = saturate(dot(v - tailA, d) / dot(d, d));
    return lerp(.1712, .1884, h) - length(v - tailA - d * h);
}
float depth(float2 v) {
    float a = ring(v), b = tail(v);
    return a > 0 && b > 0 ? length(float2(a, b)) : max(a, b);        // round about the inner corners
}
float4 effect(Px i) {
    float R = p[0].z;
    int n = R < 60 ? 5 : R < 160 ? 4 : R < 420 ? 3 : 2;
    float cover = 0, light = 0;
    [loop] for (int k = 0; k < n * n; k++) {
        float2 at = i.at + (float2(k % n, k / n) + .5) / n - .5, v = (at - p[0].xy) / R;
        float d = depth(v), a = saturate(d * R * n + .5);
        if (a <= 0) continue;
        const float e = .012;
        float2 g = float2(depth(v + float2(e, 0)) - depth(v - float2(e, 0)), depth(v + float2(0, e)) - depth(v - float2(0, e)));
        float2 normal = -g / max(length(g), 1e-5);
        light += a * metal(v, normal, d, p[0].w);
        cover += a;
    }
    return float4(light.xxx, cover) / (n * n);
}
