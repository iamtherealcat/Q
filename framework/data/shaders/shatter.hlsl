// The old page in pieces: every cell of an uneven Voronoi pattern is a flat piece of its own that is turned in space.
// Everything is counted in units from the corner of the area.
// box: the area in pixels, look.y: opacity, p0: pixels per unit, seconds, seed, side of a cell in units;
// p1: columns and rows of cells, seconds until the cracks have run down, seconds between the crack and the start of a piece;
// p2: seconds of the flight, height of the flight, units the open gap takes from every side;
// p3: how late the rise gets fast (exponent), part of the flight after which a piece fades
static const float turn = 6.2831853;
static const float jitter = .40;            // how far a middle leaves its place in the grid, in cells
static const float focus = 950;             // distance of the eye in units
static const float hair = .35;               // units a fresh crack takes from every side
static const float splinter = .15;          // length in cells
static const int spokes = 16;

struct Out {
    float4 pos : SV_Position;
    float2 at : TEXCOORD0;                  // place on the old page
    nointerpolation float2 cell : TEXCOORD1;
    nointerpolation float3 look2 : TEXCOORD2;       // opacity, light, 1 as long as it rests
};

float2 size() { return box.zw / p[0].x; }
float2 grid() { return size() / p[1].xy; }
float2 random(float2 cell, float k) { return hash2(cell + float2(17.3, 9.1) * k + p[0].z * float2(3.17, 7.41) + 50); }
float2 middle(float2 cell) { return (cell + .5 + (random(cell, 0) - .5) * 2 * jitter) * grid(); }
float front(float y) { return p[1].z * y / size().y; }

Out mesh(uint corner : SV_VertexID, uint piece : SV_InstanceID) {
    const float columns = p[1].x + 2;
    const float2 cell = float2(piece % (uint)columns, piece / (uint)columns) - 1, m = middle(cell);
    // a fan around the middle that reaches a little beyond the cell; the pixel shader cuts the torn edge
    const uint side = corner / 3, tip = corner % 3;
    float2 at = m;
    if (tip) {
        float2 way;
        sincos((side + tip - 1) * turn / spokes, way.y, way.x);
        float far = 2 * p[0].w;
        for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x || y) {
            const float2 d = middle(cell + float2(x, y)) - m;
            const float along = dot(d, way);
            if (along > 0) far = min(far, dot(d, d) / (2 * along));
        }
        at += way * (far * 1.12 + .3 * p[0].w);
    }
    const float2 r1 = random(cell, 1), r2 = random(cell, 2), r3 = random(cell, 3);
    const float start = front(clamp(m.y, 0, size().y)) + p[1].w * (.55 + .9 * r1.x);
    const float t = saturate((p[0].y - start) / p[2].x);
    // the piece turns around its middle and is seen from the middle of the page
    const float3 angle = float3((r2.x < .5 ? -1 : 1) * (.40 + .80 * r3.x) * pow(t, .95), (r2.y - .5) * 2.4 * pow(t, 1.25), (r1.y - .5) * 2.1 * pow(t, 1.35));
    float3 s, c;
    sincos(angle, s, c);
    float3 v = float3((at - m) * (1 - .06 * t), 0);
    v.xy = float2(v.x * c.z - v.y * s.z, v.x * s.z + v.y * c.z);
    v.yz = float2(v.y * c.x - v.z * s.x, v.y * s.x + v.z * c.x);
    v.xz = float2(v.x * c.y + v.z * s.y, v.z * c.y - v.x * s.y);
    v.xy += m + float2((r3.x - .5) * 2.2 * p[0].w * pow(t, 1.4), -p[2].y * (.82 + .42 * r3.y) * pow(t, p[3].x));
    const float2 eye = size() * .5;
    v.xy = eye + (v.xy - eye) * focus / (focus + v.z);
    Out o;
    const float2 q = box.xy + v.xy * p[0].x;
    o.pos = float4(q.x * screen.z * 2 - 1, 1 - q.y * screen.w * 2, 0, 1);
    if (t >= 1) o.pos = float4(-2, -2, 0, 1);
    o.at = at, o.cell = cell;
    o.look2 = float3(1 - smoothstep(p[3].y, 1, t), -s.x * .5 + s.y * .35, t <= 0);
    return o;
}

// what lies outside the picture that is drawn was never painted: there the old page goes on as in a mirror
float4 old(float2 at) { return tex0.SampleLevel(linearClamp, 1 - abs(1 - abs(at * screen.zw)), 0); }
float4 surface(Out i) : SV_Target {
    const float unit = p[0].w;
    const float2 right = ddx(i.at), down = ddy(i.at), f = abs(right) + abs(down);
    const float pixel = max(max(f.x, f.y), 1e-4);
    // the break runs in large bends and small teeth
    const float2 s = p[0].z * float2(11.7, 5.3) + 40;
    float2 w = i.at;
    w += (float2(noise(i.at / unit * 2.6 + s), noise(i.at / unit * 2.6 + s + 71)) - .5) * unit * .30;
    w += (float2(noise(i.at * .5 + s), noise(i.at * .5 + s + 37)) - .5) * unit * .13;
    w += (float2(noise(i.at * 1.9 + s), noise(i.at * 1.9 + s + 53)) - .5) * 1.4;
    const float2 m = middle(i.cell);
    float edge = 1e3;
    float3 side = 0;                        // the way to the nearest neighbour; 1 for one of the two, -1 for the other
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) if (x || y) {
        const float2 n = middle(i.cell + float2(x, y)), d = n - m;
        const float far = dot((m + n) * .5 - w, d) / length(d);
        if (far < edge) edge = far, side = float3(normalize(d), y * 8 + x > 0 ? 1 : -1);
    }
    const float open = p[0].y - front(i.at.y) - (noise(i.at / unit * 1.3 + s + 13) - .5) * .06;
    // long splinters across the crack: what stands out here is missing on the other piece
    const float along = dot(i.at, float2(-side.y, side.x) * side.z);
    edge += side.z * (noise(float2(along * .8, 7) + s) + .5 * noise(float2(along * 2.3, 31) + s) - .75) * splinter * unit
          * smoothstep(.35, .75, noise(i.at / unit * 3.1 + s + 5)) * smoothstep(0, .06, open);
    const float gap = open <= 0 ? -3 * pixel : hair * smoothstep(0, .05, open) + p[2].z * (1 - exp(-pow(open / .23, 2.2))) - .5 * pixel;
    // the edge of a warped field is steeper than the plain distance
    float cover = saturate((edge - gap) / (pixel * 1.6) + .5);
    const float2 in2 = min(i.at, size() - i.at) / pixel + .5;
    cover *= saturate(min(in2.x, in2.y)) * i.look2.x * look.y;
    if (cover <= 0) discard;
    if (i.look2.z > 0) return tex0.Load(int3(i.pos.xy, 0)) * cover;
    const float2 a = right * .25 * p[0].x, b = down * .25 * p[0].x, at = box.xy + i.at * p[0].x;
    float4 c = (old(at + a + b) + old(at + a - b) + old(at - a + b) + old(at - a - b)) * .25;
    c.rgb = i.look2.y < 0 ? c.rgb * (1 + .30 * i.look2.y) : c.rgb + (c.a - c.rgb) * .07 * i.look2.y;
    return c * cover;
}
