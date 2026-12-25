// A letter. tex0: distance to its outline in parts of the em, positive inside. p0: em in pixels, softness of the bands
// p5: from pixels of the box to the picture: offset and factor; p6: the same to the place in the line of text, -1 to 1
float dist(float2 uv) {                             // cubic B-spline, so that the normals have no steps
    float2 size;
    tex0.GetDimensions(size.x, size.y);
    float2 t = uv * size - .5, f = frac(t), b = floor(t);
    float2 w0 = (1 - f) * (1 - f) * (1 - f) / 6, w1 = (4 - 6 * f * f + 3 * f * f * f) / 6, w3 = f * f * f / 6, w2 = 1 - w0 - w1 - w3;
    float2 g0 = w0 + w1, g1 = w2 + w3, h0 = (b - .5 + w1 / g0) / size, h1 = (b + 1.5 + w3 / g1) / size;
    return (tex0.SampleLevel(linearClamp, float2(h0.x, h0.y), 0).r * g0.x + tex0.SampleLevel(linearClamp, float2(h1.x, h0.y), 0).r * g1.x) * g0.y
         + (tex0.SampleLevel(linearClamp, float2(h0.x, h1.y), 0).r * g0.x + tex0.SampleLevel(linearClamp, float2(h1.x, h1.y), 0).r * g1.x) * g1.y;
}
float4 effect(Px i) {
    float em = p[0].x, cover = 0, light = 0;
    int n = em < 60 ? 4 : em < 160 ? 3 : 2;
    [loop] for (int k = 0; k < n * n; k++) {
        float2 at = i.at + (float2(k % n, k / n) + .5) / n - .5, uv = p[5].xy + at * p[5].zw;
        float d = dist(uv), a = saturate(d * em * n + .5);
        if (a <= 0) continue;
        float2 e = .02 * em * p[5].zw;
        float2 g = float2(dist(uv + float2(e.x, 0)) - dist(uv - float2(e.x, 0)), dist(uv + float2(0, e.y)) - dist(uv - float2(0, e.y)));
        float2 normal = -g / max(length(g), 1e-5);
        light += a * metal(clamp(p[6].xy + at * p[6].zw, -1.25, 1.25), normal, d, p[0].y);
        cover += a;
    }
    return float4(light.xxx, cover) / (n * n);
}
