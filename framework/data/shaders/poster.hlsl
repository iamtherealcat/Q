// The painting on the page: its patches wander, its rim is torn inwards.
// tex0: the painting; p0: left and top of the box in the quad, its size, all in units
// p1: pixels per unit, clock, 1 for the dark card below the painting, radius of its corners; p2: left, top, width, height of the cut in the painting
static const float3 ground = 9 / 255.;                      // of the card
static const float tear = 7, calm = .9;                    // units the paint is moved at the rim and in quiet places
float2 push(float2 u, float t) {                            // steps with short slopes: neighbouring patches of paint
    float2 q = u / 9 + float2(0, t * .22), w = float2(noise(q * .6 + 17 + t * .45), noise(q * .6 + 43 - t * .40)) * 1.6;
    float2 a = float2(noise(q + w), noise(q.yx + w + 71)), b = float2(noise(q * 2.7 + w.yx + 9 + t * .7), noise(q.yx * 2.7 - w + 27 - t * .6));
    return (smoothstep(.36, .64, a) - .5) + .55 * (smoothstep(.34, .66, b) - .5);
}
float rim(float2 u) { float2 d = min(u, p[0].zw - u); return min(d.x, d.y); }       // units from the edge, negative outside
float3 look_up(Texture2D t, float2 u, float2 at) {
    float2 uv = p[2].xy + saturate(u / p[0].zw) * p[2].zw;
    float4 c = t.SampleLevel(linearClamp, uv, 0);
    float turn = c.a * 3.14159265, z = p[1].x; float2 v = float2(cos(turn), sin(turn));
    float hair = noise(float2(dot(at, v) * .5, dot(at, float2(-v.y, v.x)) * 4.5)) - .5, weave = noise(at * 5) - .5;
    return c.rgb * (1 + (hair * .20 + weave * .08) * smoothstep(1, 2.5, z));
}
float shade(float y) { return lerp(1, .10, smoothstep(.50, .86, y)); }
float4 effect(Px i) {
    float z = p[1].x, clock = p[1].y, soft = max(.35, .8 / z);
    float2 u = i.at / z - p[0].xy, d = push(u, clock);
    float loose = smoothstep(.45, .75, noise(u / 46 + 5)), side = 1 - smoothstep(0, 26, rim(u));
    float amount = lerp(calm, 4, loose * .75) + (tear - calm) * side;
    float2 h = p[0].zw * .5, q = abs(u - h) - h + p[1].w;
    float inside = p[1].w - length(max(q, 0)) - min(max(q.x, q.y), 0);
    if (p[1].z > 0) return float4(ground, 1) * smoothstep(-1.6, 1.6, inside);
    float bite = tear * (.45 + 1.5 * smoothstep(.3, .7, noise(u / 21 + 60 + clock * .15)));      // the rim is torn more in some places
    float edge = smoothstep(-soft, soft, rim(u + d * bite) - 1) * smoothstep(-soft, soft, inside);
    float y = u.y / p[0].w, foot = 1 - smoothstep(.74, .985, y);
    return float4(lerp(ground, look_up(tex0, u + d * amount, u), shade(y)), 1) * (edge * foot);
}
