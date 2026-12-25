// Polished metal. All lengths are parts of the size of the object, `phase` counts the turns of the mirrored studio.
// p7: depths between which the bevel rises, and the rim gets brighter; p8: how much brighter, towards which grey, haze over all and its grey
// p1 to p4: the phase over the object, a polynomial of the fourth degree in x and y (y down)
static const float2 tilt = float2(.236, -.395);     // turns by which a bevel that looks along x and y moves the reflection
static const float whiteEnd = .15, darkEnd = .297;  // where the bands of the studio end
float field(float2 v) {
    float4 y = float4(v.y, v.y * v.y, v.y * v.y * v.y, v.y * v.y * v.y * v.y);
    float a = p[1].x + dot(p[1].yzw, y.xyz) + p[2].x * y.w;
    float b = p[2].y + dot(float3(p[2].zw, p[3].x), y.xyz), c = p[3].y + dot(p[3].zw, y.xy), d = p[4].x + p[4].y * v.y;
    return a + v.x * (b + v.x * (c + v.x * (d + v.x * p[4].z)));
}
// white, dark, light with a small step, and the slow way to the grey field that takes a third of the turn
float studio(float phase, float soft) {
    float t = frac(phase), u = (t - darkEnd) / (1 - darkEnd), grey = 118, light = 239;
    float v = light - 10 * smoothstep(.205 - soft, .205 + soft, u) - (229 - grey) * smoothstep(.23, .735, u);
    v = lerp(76, v, smoothstep(darkEnd - soft, darkEnd + soft, t));
    v = lerp(249, v, smoothstep(whiteEnd - soft, whiteEnd + soft, t));
    float start = smoothstep(-soft, soft, t > .5 ? t - 1 : t);
    return (t > .5 ? lerp(v, 249, start) : lerp(grey, v, start)) / 255;
}
float metal(float2 v, float2 normal, float depth, float soft) {
    float low = smoothstep(p[7].x, p[7].y, depth);                  // 1 at the rim, 0 on the flat top
    float wave = noise(v * 5 + 3) + .5 * noise(v * 11 + 31) - .75;   // the bevel is not perfectly even
    float c = studio(field(v) + dot(normal, tilt) * low + wave * .04 * low * (1 - low) * 4, soft);
    c = lerp(c, p[8].w, p[8].z);
    return lerp(c, p[8].y, p[8].x * smoothstep(p[7].z, p[7].w, depth));
}
