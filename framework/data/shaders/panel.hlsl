// A rounded panel: a fill that fades downwards, an outline that is gone at the lower edge, and two opposite streaks of light
// that lie on the outline and glow to both sides.
// p0: the box in the rectangle (left, top, width, height), p1: radius, width of the line, pixels per unit, half length of a streak
// p2: outline, fill at the upper and at the lower edge, streaks (opacities), p3: place of the first streak in turns
static const float quarter = 1.5707963;
// the way along the outline from the middle of the upper edge, clockwise, for the nearest point of the outline
float along(float2 q, float2 h, float r) {
    float2 in_ = h - r, a = abs(q);
    float T = 2 * in_.x, V = 2 * in_.y, A = quarter * r;
    bool side = a.x > in_.x && a.y > in_.y;
    if (side) {
        float2 d = a - in_;
        float t = atan2(d.x, d.y) * r;                          // 0 at the horizontal edge
        if (q.y < 0) return q.x > 0 ? in_.x + t : -in_.x - t;
        return q.x > 0 ? in_.x + A + V + (A - t) : -in_.x - A - V - (A - t);
    }
    if (h.y - a.y < h.x - a.x) {
        if (q.y < 0) return q.x;
        return in_.x + 2 * A + V + (in_.x - q.x);
    }
    return q.x > 0 ? in_.x + A + (q.y + in_.y) : -in_.x - A - (q.y + in_.y);
}
float4 effect(Px i) {
    float2 h = p[0].zw * .5, q = i.at - p[0].xy - h;
    float r = min(p[1].x, min(h.x, h.y)), line_ = p[1].y, z = p[1].z, len = p[1].w;
    float d = corner(q + h, p[0].zw, r), low = saturate((q.y + h.y) / p[0].w);
    float inside = saturate(.5 - d), rim = saturate(.5 - d) * saturate(.5 + d + line_);
    float round_ = 4 * (h.x + h.y - 2 * r) + 4 * quarter * r;
    float s = along(q, h, r) - p[3].x * round_;
    s = abs(s - round_ * .5 * round(s / (round_ * .5)));        // to the nearer of the two
    float lamp = smoothstep(0, 1, 1 - s / len) * p[2].w;
    float away = max(abs(d + line_ * .5) - line_ * .5, 0) / z;  // units from the line
    float halo = lamp * lerp(1, lamp, .35) * .2 * exp(-away / 2.8) * saturate(1 - away / 9);
    float base = p[2].x * (1 - low);
    float edge = rim * saturate(base + lamp * (1 - base));
    float fill = lerp(p[2].y, p[2].z, low) * inside;
    float a = 1 - (1 - fill) * (1 - edge) * (1 - halo);
    a = saturate(a + (grain(i.pos.xy) - .5) / 255 * step(.0005, a));
    return float4(a.xxx, a);
}
