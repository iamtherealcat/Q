// The ground of the card. p0: colour, p1.x: width of the soft edge in pixels
float4 effect(Px i) {
    float inside = saturate(-corner(i.at, box.zw, look.x) / p[1].x);
    float a = 1 - (1 - inside) * (1 - inside);
    return float4(p[0].rgb * a, a) * p[0].a;
}
