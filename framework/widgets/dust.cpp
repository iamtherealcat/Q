#include "../headers/dust.hpp"
#include "../headers/host.hpp"
#include "../data/dust_ids.h"
#include <xmmintrin.h>
#include <algorithm>
#include <cmath>
#include <cstring>

// Particles drift upwards through a field of directions that sways from side to side. Where the ways meet they gather in veils; a part
// of them also clings to the level lines of a slowly changing noise, which gives the rings, curls and threads. Each particle lives a few
// seconds and is born again where the field wants them. All this happens on a grid of `cell` units in the space of the wide card.
// The pointer drives the particles out of its way, and stirs a small incompressible fluid that carries them round behind it.
namespace q {
namespace {
constexpr int count = 40000;
constexpr float W = Dust::wide, H = Dust::tall;
constexpr float cell = 4;
constexpr int gw = int(W / cell) + 2, gh = int(H / cell) + 2, tileH = 2 * (gh - 2);    // nodes; the noises repeat after two heights
constexpr float tau = 6.2831853f;

namespace look {
constexpr ImU32 card = rez::hex(0x0a0a0a);
constexpr float radius = 11, soft = 5.5f;
constexpr float sigma = .37f, pixel = .30f;     // of a dot in units, of a pixel in pixels
constexpr float reach = 3;                      // the rectangle of a dot in sigmas
constexpr float narrower = 2.5f;                // the light of a dot falls with this power of the width of the card
constexpr float fadeY = 40, fadeX = 9;          // the field ends softly at the borders
constexpr float veil = .135f, veilSpread = .45f, thread = .455f, threadSpread = .7f;     // light of the two kinds (median) and its scatter
}
namespace flow {
constexpr float speed = 31;                     // units per second
constexpr float swayFrom = 335.5f, swayLength = 222, sway = .82f, turn = .42f;    // of the direction: radians, along the height
constexpr float lean = .13f;                    // each particle strays from the direction by this angle, so that veils stay wide
constexpr float rise = 8;                       // the pattern itself climbs, units per second
constexpr float change = .11f;                  // and changes, radians per second
constexpr uint32_t seed = 213;                  // of the noises: this one begins with a veil in the shape of an S
constexpr float threads = .52f;                 // share of the particles that cling to lines
constexpr float rings = .62f, ring = 1.2f;     // share of these on the higher level, whose lines close to rings
constexpr float cling = 2.6f, clingMost = 46;   // 1 / second, units per second
constexpr float warm = 9;                       // seconds before the first frame
}
namespace stir {
constexpr float radius = 80, push = 24, follow = 70, calm = 42;     // units, the rest 1 / second
constexpr float less = .3f;                     // how much smaller the radius gets with the card
constexpr float quick = 340;                    // speed of the pointer that has most of the effect
constexpr float drag = .5f, width = 26, fade = 1.3f, curl = 9;
constexpr int rounds = 14, parts = 4;
}

struct Random {
    uint32_t s = 1;
    uint32_t Next() { s ^= s << 13, s ^= s >> 17; return s ^= s << 5; }
    float One() { return float(Next() >> 8) * (1.f / 16777216); }
    float Bell() { const float r = std::sqrt(-2 * std::log(One() + 1e-7f)); return r * std::cos(tau * One()); }
};
using Tile = std::vector<float>;                // tileH rows of gw nodes
using Sheet = std::vector<float>;               // gh rows of gw nodes

// waves of about this length in all directions, as strong as a standard deviation of 1
Tile Waves(uint32_t seed, float length, float stretch = 1) {
    Random r{seed};
    Tile t(size_t(tileH) * gw);
    const float period = tileH * cell;
    constexpr int waves = 44;
    for (int k = 0; k < waves; k++) {
        const float a = tau * (float(k) + r.One()) / waves, f = tau / (length * (.75f + .6f * r.One()));
        const float ky = tau / period * std::round(f * std::sin(a) / stretch * period / tau), kx = f * std::cos(a), at = tau * r.One();
        for (int y = 0; y < tileH; y++)
            for (int x = 0; x < gw; x++) t[size_t(y) * gw + size_t(x)] += std::cos(kx * float(x) * cell + ky * float(y) * cell + at) * std::sqrt(2.f / waves);
    }
    return t;
}
float Smooth(float a, float b, float v) { v = std::clamp((v - a) / (b - a), 0.f, 1.f); return v * v * (3 - 2 * v); }

struct Node { float flow[2], level[2], line[2], birth, gate; };      // velocity; the way to level 0 and what a level of 1 adds to it
struct Mote { float x, y, vx, vy, age, span, light, speed, cling, level, room, lean; };
struct Grain { float x, y, light; };
struct Place { float place[4], grain[4], screen[4], field[4]; };

struct Sim {
    std::vector<Mote> motes;
    Sheet u, v;                                 // the stirred fluid, units per second
    float energy = 0, time = 0, act = 0;
    ImVec2 pointer{};
    bool there = false;
    Random random{0x2f6e2b1};
};
} // namespace

struct Dust::State {
    rez::Gpu* gpu = nullptr;
    rez::Ptr<ID3D11VertexShader> vertex;
    rez::Ptr<ID3D11PixelShader> pixel;
    rez::Ptr<ID3D11Buffer> buffer, constants;
    rez::Ptr<ID3D11ShaderResourceView> view;
    rez::Ptr<ID3D11BlendState> add;
    rez::Ptr<ID3D11RasterizerState> raster;
    rez::Ptr<ID3D11DepthStencilState> flat;
    int card = -1;

    Tile turn[2], level[2], birth[2], gate[2];
    Sim now, first;
    std::vector<Node> nodes = std::vector<Node>(size_t(gw) * gh);
    Sheet level0 = Sheet(size_t(gw) * gh), curl = level0, spareU = level0, spareV = level0;

    struct Op { const State* state; Place place; rez::Box clip; };

    bool Create(rez::Gpu& g);
    void Begin();
    void Fields(float t);
    void Fluid(float dt, ImVec2 from, ImVec2 to, bool moved);
    void Move(float dt, float k, ImVec2 from, ImVec2 to);
    void Born(Mote& m, bool middle);
    void Advance(float dt, float k, ImVec2 pointer, bool there);
    void Upload();
    static void Paint(const ImDrawList*, const ImDrawCmd* cmd);
};

bool Dust::State::Create(rez::Gpu& g) {
    gpu = &g;
    if (!g.AddShader("dust.card", rez::ResourceText(SHADER_DUST_CARD))) return false;
    card = g.Shader("dust.card");
    rez::Ptr<ID3DBlob> vs, ps;
    const std::string_view text = rez::ResourceText(SHADER_DUST_DOTS);
    if (!g.Compile(text, "place_dot", "vs_5_0", vs) || !g.Compile(text, "light_dot", "ps_5_0", ps) ||
        FAILED(g.device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &vertex)) ||
        FAILED(g.device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &pixel))) return false;
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = sizeof(Grain) * count, b.Usage = D3D11_USAGE_DYNAMIC, b.BindFlags = D3D11_BIND_SHADER_RESOURCE, b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    b.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED, b.StructureByteStride = sizeof(Grain);
    if (FAILED(g.device->CreateBuffer(&b, nullptr, &buffer)) || FAILED(g.device->CreateShaderResourceView(buffer.Get(), nullptr, &view))) return false;
    b = {};
    b.ByteWidth = sizeof(Place), b.Usage = D3D11_USAGE_DYNAMIC, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER, b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(g.device->CreateBuffer(&b, nullptr, &constants))) return false;
    D3D11_BLEND_DESC d{};
    auto& t = d.RenderTarget[0];
    t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL, t.BlendEnable = TRUE, t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t.SrcBlend = t.DestBlend = t.DestBlendAlpha = D3D11_BLEND_ONE, t.SrcBlendAlpha = D3D11_BLEND_ZERO;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = r.ScissorEnable = TRUE;
    const D3D11_DEPTH_STENCIL_DESC z{};
    return SUCCEEDED(g.device->CreateBlendState(&d, &add)) && SUCCEEDED(g.device->CreateRasterizerState(&r, &raster)) && SUCCEEDED(g.device->CreateDepthStencilState(&z, &flat));
}

// the noises, and the field after its first seconds
void Dust::State::Begin() {
    for (int i = 0; i < 2; i++) {
        const auto seed = [&](uint32_t s) { return (s * 2 + uint32_t(i) + 8 * flow::seed) * 2654435761u + 77; };
        turn[i] = Waves(seed(1), 170), level[i] = Waves(seed(2), 68), birth[i] = Waves(seed(3), 170), gate[i] = Waves(seed(4), 120);
    }
    now = {};
    now.u = now.v = Sheet(size_t(gw) * gh), now.motes.resize(count);
    now.time = -flow::warm;
    Fields(now.time);
    for (Mote& m : now.motes) Born(m, true);
    while (now.time < -1e-3f) Advance(1 / 30.f, 1, {}, false);
    now.time = 0;
    first = now;
}

// what the particles find at every node at this time
void Dust::State::Fields(float t) {
    const float phase = flow::change * t, c = std::cos(phase), s = std::sin(phase);
    const auto lay = [&](const Tile (&two)[2], int y, float shift, float* to) {
        float at = (float(y) + shift) / tileH;
        at = (at - std::floor(at)) * tileH;
        const int a = int(at) % tileH, b = (a + 1) % tileH;
        const float f = at - std::floor(at), wa = 1 - f;
        const float *p = &two[0][size_t(a) * gw], *q = &two[0][size_t(b) * gw], *m = &two[1][size_t(a) * gw], *n = &two[1][size_t(b) * gw];
        for (int x = 0; x < gw; x++) to[x] = c * (wa * p[x] + f * q[x]) + s * (wa * m[x] + f * n[x]);
    };
    const float climb = flow::rise * t / cell;
    for (int y = 0; y < gh; y++) lay(level, y, climb, &level0[size_t(y) * gw]);
    float a[gw], b[gw], g[gw];
    for (int y = 0; y < gh; y++) {
        lay(turn, y, climb * .5f, a), lay(birth, y, climb, b), lay(gate, y, climb, g);
        const float base = flow::sway * std::sin(tau * (float(y) * cell - flow::swayFrom) / flow::swayLength);
        for (int x = 0; x < gw; x++) {
            const size_t i = size_t(y) * gw + size_t(x);
            Node& n = nodes[i];
            const float way = base + flow::turn * a[x], n0 = level0[i];
            n.flow[0] = flow::speed * std::sin(way) + now.u[i], n.flow[1] = -flow::speed * std::cos(way) + now.v[i];
            const float dx = (level0[x < gw - 1 ? i + 1 : i] - level0[x ? i - 1 : i]) / (cell * (x && x < gw - 1 ? 2 : 1));
            const float dy = (level0[y < gh - 1 ? i + gw : i] - level0[y ? i - gw : i]) / (cell * (y && y < gh - 1 ? 2 : 1));
            const float steep = dx * dx + dy * dy, k = flow::cling * steep / ((steep + .0012f) * (steep + .0025f));     // none on the tops, where they would clump
            n.line[0] = k * dx, n.line[1] = k * dy, n.level[0] = -n0 * n.line[0], n.level[1] = -n0 * n.line[1];
            n.birth = Smooth(-.1f, 1.7f, b[x]), n.gate = Smooth(-.35f, .45f, g[x]);
        }
    }
}

void Dust::State::Born(Mote& m, bool middle) {
    Random& r = now.random;
    m.cling = r.One() < flow::threads ? .75f + .25f * r.One() : 0;
    m.level = (r.One() < flow::rings ? flow::ring : 0) + r.Bell() * (r.One() < .5f ? .05f : .28f);      // on a line or in a loose band along it
    bool wanted = false;
    for (int k = 0; k < 6 && !wanted; k++) {    // a few tries for a place where they are wanted
        m.x = r.One() * W, m.y = r.One() * H;
        const size_t i = size_t(m.y / cell) * gw + size_t(m.x / cell);
        const Node& n = nodes[i];
        const float off = level0[i] - m.level;
        const float want = m.cling > 0 ? .0012f + n.gate * std::exp(-off * off * 9) * (.2f + .8f * n.birth) : .0015f + n.birth * n.birth;
        wanted = r.One() < want;
        if (wanted && m.cling > 0) m.level += .35f * off;      // nearer to where it is: a top that stays below its level draws nothing together
    }
    m.vx = m.vy = 0;
    m.span = !wanted ? .2f + .4f * r.One() : m.cling > 0 ? 3 + 5 * r.One() : 2.5f + 4 * r.One();
    m.age = middle ? r.One() * m.span : 0;
    m.speed = .72f + .5f * r.One();
    m.room = .94f + .09f * r.One();             // how far the pointer keeps it away, times the usual
    m.lean = flow::lean * r.Bell();
    m.light = !wanted ? 0 : m.cling > 0 ? look::thread * std::exp(look::threadSpread * r.Bell()) : look::veil * std::exp(look::veilSpread * r.Bell());
}

// One step of the fluid: the pointer drags it along, it carries itself, keeps its eddies and is made free of sources
void Dust::State::Fluid(float dt, ImVec2 from, ImVec2 to, bool moved) {
    Sheet &u = now.u, &v = now.v;
    if (moved) {
        const float mx = to.x - from.x, my = to.y - from.y, l2 = std::max(mx * mx + my * my, 1e-6f);
        const float share = stir::drag * std::min(1.f, dt * 40), sx = std::clamp(mx / dt, -900.f, 900.f), sy = std::clamp(my / dt, -900.f, 900.f);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) {
            const float px = float(x) * cell - from.x, py = float(y) * cell - from.y, f = std::clamp((px * mx + py * my) / l2, 0.f, 1.f);
            const float dx = px - f * mx, dy = py - f * my, w = share * std::exp(-(dx * dx + dy * dy) / (stir::width * stir::width));
            if (w < .002f) continue;
            const size_t i = size_t(y) * gw + size_t(x);
            u[i] += (sx - u[i]) * w, v[i] += (sy - v[i]) * w;
        }
        now.energy = 1e3f;
    }
    if (now.energy < .4f) {
        if (now.energy > 0) std::fill(u.begin(), u.end(), 0.f), std::fill(v.begin(), v.end(), 0.f), now.energy = 0;
        return;
    }
    const auto at = [](int x, int y) { return size_t(y) * gw + size_t(x); };
    const float decay = std::exp(-stir::fade * dt);
    for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) {
        const size_t i = at(x, y);
        const float px = std::clamp(float(x) - u[i] * dt / cell, 0.f, gw - 1.001f), py = std::clamp(float(y) - v[i] * dt / cell, 0.f, gh - 1.001f);
        const int ix = int(px), iy = int(py);
        const float fx = px - float(ix), fy = py - float(iy);
        const size_t j = at(ix, iy);
        const auto mix = [&](const Sheet& s) { return (s[j] * (1 - fx) + s[j + 1] * fx) * (1 - fy) + (s[j + gw] * (1 - fx) + s[j + gw + 1] * fx) * fy; };
        spareU[i] = mix(u) * decay, spareV[i] = mix(v) * decay;
    }
    u.swap(spareU), v.swap(spareV);
    for (int y = 1; y < gh - 1; y++) for (int x = 1; x < gw - 1; x++) curl[at(x, y)] = .5f * (v[at(x + 1, y)] - v[at(x - 1, y)] - u[at(x, y + 1)] + u[at(x, y - 1)]);
    for (int y = 2; y < gh - 2; y++) for (int x = 2; x < gw - 2; x++) {
        const size_t i = at(x, y);
        const float dx = std::abs(curl[i + 1]) - std::abs(curl[i - 1]), dy = std::abs(curl[i + gw]) - std::abs(curl[i - gw]);
        const float k = stir::curl * dt * curl[i] / (std::sqrt(dx * dx + dy * dy) + 1e-3f);
        u[i] += dy * k, v[i] -= dx * k;
    }
    // the pressure, in place; spareU holds the sources, spareV the pressure
    std::fill(spareV.begin(), spareV.end(), 0.f);
    for (int y = 1; y < gh - 1; y++) for (int x = 1; x < gw - 1; x++) spareU[at(x, y)] = .5f * (u[at(x + 1, y)] - u[at(x - 1, y)] + v[at(x, y + 1)] - v[at(x, y - 1)]);
    for (int k = 0; k < stir::rounds; k++)
        for (int y = 1; y < gh - 1; y++) for (int x = 1 + ((y + k) & 1); x < gw - 1; x += 2) {
            const size_t i = at(x, y);
            const float p = .25f * (spareV[i + 1] + spareV[i - 1] + spareV[i + gw] + spareV[i - gw] - spareU[i]);
            spareV[i] += 1.6f * (p - spareV[i]);
        }
    float most = 0;
    for (int y = 1; y < gh - 1; y++) for (int x = 1; x < gw - 1; x++) {
        const size_t i = at(x, y);
        u[i] -= .5f * (spareV[i + 1] - spareV[i - 1]), v[i] -= .5f * (spareV[i + gw] - spareV[i - gw]);
        most = std::max(most, std::abs(u[i]) + std::abs(v[i]));
    }
    now.energy = most;
}

// k: width of the card over the wide one; the pointer in units from the corner of the card
void Dust::State::Move(float dt, float k, ImVec2 from, ImVec2 to) {
    const float mx = to.x - from.x, my = to.y - from.y, l2 = std::max(mx * mx + my * my, 1e-6f);
    const float reach = stir::radius * (.6f + .4f * now.act) * (1 - stir::less * (1 - k)), push = stir::push * now.act, part = dt / stir::parts, follow = 1 - std::exp(-stir::follow * part), calm = std::exp(-stir::calm * dt);
    const bool stirs = now.act > .01f;
    for (Mote& m : now.motes) {
        m.age += dt;
        if (m.age >= m.span) { Born(m, false); continue; }
        if (m.light <= 0) continue;
        const float gx = std::clamp(m.x, 0.f, W - .01f) * (1 / cell), gy = std::clamp(m.y, 0.f, H - .01f) * (1 / cell);
        const int ix = int(gx), iy = int(gy);
        const float fx = gx - float(ix), fy = gy - float(iy);
        const Node* n = &nodes[size_t(iy) * gw + size_t(ix)];
        const __m128 a = _mm_set1_ps((1 - fx) * (1 - fy)), b = _mm_set1_ps(fx * (1 - fy)), c = _mm_set1_ps((1 - fx) * fy), d = _mm_set1_ps(fx * fy);
        const auto mix = [&](int part) {
            const auto load = [&](const Node& o) { return _mm_loadu_ps(o.flow + part); };
            return _mm_add_ps(_mm_add_ps(_mm_mul_ps(load(n[0]), a), _mm_mul_ps(load(n[1]), b)), _mm_add_ps(_mm_mul_ps(load(n[gw]), c), _mm_mul_ps(load(n[gw + 1]), d)));
        };
        alignas(16) float p[4], q[4];
        _mm_store_ps(p, mix(0));
        float vx = (p[0] - p[1] * m.lean) * m.speed, vy = (p[1] + p[0] * m.lean) * m.speed;
        if (m.cling > 0) {
            _mm_store_ps(q, mix(4));
            const float hold = m.cling * q[3];
            float lx = p[2] + m.level * q[0], ly = p[3] + m.level * q[1];
            const float l = std::sqrt(lx * lx + ly * ly);
            if (l > flow::clingMost) lx *= flow::clingMost / l, ly *= flow::clingMost / l;
            vx += (lx + vx * -.72f) * hold, vy += (ly - (vy + flow::rise) * .72f) * hold;
        }
        if (stirs) {
            const float px = m.x * k - from.x, py = m.y - from.y, f = std::clamp((px * mx + py * my) / l2, 0.f, 1.f);
            const float ex = px - f * mx, ey = py - f * my, own = reach * m.room;
            if (ex * ex + ey * ey < own * own) {        // in short steps along the way of the pointer, else its places show as stripes
                for (int i = 0; i < stir::parts; i++) {
                    const float g0 = (float(i) + .5f) / stir::parts, dx = m.x * k - from.x - g0 * mx, dy = m.y - from.y - g0 * my;
                    const float away = std::sqrt(dx * dx + dy * dy) + .01f;
                    if (away < own) {
                        const float w = push * (own - away) / away;
                        m.vx += (dx * w / k - m.vx) * follow, m.vy += (dy * w - m.vy) * follow;
                    }
                    m.x += m.vx * part, m.y += m.vy * part;
                }
                m.x -= m.vx * dt, m.y -= m.vy * dt;     // the common step below
            }
        }
        m.x += (vx + m.vx) * dt, m.y += (vy + m.vy) * dt;
        m.vx *= calm, m.vy *= calm;
        if (m.x < -3 || m.x > W + 3 || m.y < -3 || m.y > H + 3) Born(m, false);
    }
}

void Dust::State::Advance(float dt, float k, ImVec2 pointer, bool there) {
    const bool moved = there && now.there && (pointer.x != now.pointer.x || pointer.y != now.pointer.y);
    const ImVec2 from = there && now.there ? now.pointer : pointer;
    const float way = std::hypot(pointer.x - from.x, pointer.y - from.y), goal = there ? 1 - std::exp(-way / dt / stir::quick) : 0;
    now.act += (goal - now.act) * (1 - std::exp(-dt * (goal > now.act ? 60.f : 16.f)));
    now.time += dt;
    Fluid(dt, {from.x / k, from.y}, {pointer.x / k, pointer.y}, moved);
    Fields(now.time);
    Move(dt, k, from, pointer);
    now.pointer = pointer, now.there = there;
}

void Dust::State::Upload() {
    D3D11_MAPPED_SUBRESOURCE to{};
    if (FAILED(gpu->context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &to))) return;
    const auto ramp = [](float v) { return v >= 1 ? 1 : v * v * (3 - 2 * v); };
    Grain* out = static_cast<Grain*>(to.pData);
    for (const Mote& m : now.motes) *out++ = {m.x, m.y, m.light > 0 ? m.light * ramp(m.age * 2) * ramp((m.span - m.age) * 1.4f) : 0};
    gpu->context->Unmap(buffer.Get(), 0);
}

// runs while the draw list is worked through; the target of the moment stays bound
void Dust::State::Paint(const ImDrawList*, const ImDrawCmd* cmd) {
    Op op;
    std::memcpy(static_cast<void*>(&op), cmd->UserCallbackData, sizeof op);
    const State& s = *op.state;
    ID3D11DeviceContext* c = s.gpu->context.Get();
    const D3D11_RECT cut{LONG(std::max(cmd->ClipRect.x, op.clip.x)), LONG(std::max(cmd->ClipRect.y, op.clip.y)), LONG(std::min(cmd->ClipRect.z, op.clip.x + op.clip.w)),
                         LONG(std::min(cmd->ClipRect.w, op.clip.y + op.clip.h))};
    D3D11_MAPPED_SUBRESOURCE to{};
    if (cut.right <= cut.left || cut.bottom <= cut.top || FAILED(c->Map(s.constants.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &to))) return;
    std::memcpy(to.pData, &op.place, sizeof op.place);
    c->Unmap(s.constants.Get(), 0);
    const D3D11_VIEWPORT port{0, 0, float(s.gpu->width), float(s.gpu->height), 0, 1};
    c->RSSetViewports(1, &port);
    c->RSSetState(s.raster.Get());
    c->RSSetScissorRects(1, &cut);
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    c->VSSetShader(s.vertex.Get(), nullptr, 0);
    c->VSSetConstantBuffers(0, 1, s.constants.GetAddressOf());
    c->VSSetShaderResources(0, 1, s.view.GetAddressOf());
    c->PSSetShader(s.pixel.Get(), nullptr, 0);
    c->OMSetBlendState(s.add.Get(), nullptr, ~0u);
    c->OMSetDepthStencilState(s.flat.Get(), 0);
    c->DrawInstanced(4, count, 0, 0);
    ID3D11ShaderResourceView* const none = nullptr;
    c->VSSetShaderResources(0, 1, &none);
}

bool Dust::Start(rez::Gpu& gpu) {
    state = std::make_shared<State>();
    if (!state->Create(gpu)) return false;
    state->Begin();
    state->Upload();
    return true;
}
void Dust::Restart() { if (state) state->now = state->first; }


void Dust::Step(rez::Gpu&, rez::Box panel, ImVec2 pointer, float dt, float) {
    if (!state || panel.w <= 1) return;
    const float k = panel.w / W, down = H / std::max(panel.h, 1.f);
    const ImVec2 to{pointer.x - panel.x, (pointer.y - panel.y) * down};
    const float away = 2 * stir::radius;
    const bool there = to.x > -away && to.y > -away && to.x < panel.w + away && to.y < H + away;
    dt = std::clamp(dt, 0.f, .1f);
    const int parts = int(std::ceil(dt / .0175f));
    const ImVec2 from = state->now.there ? state->now.pointer : to;
    for (int i = 1; i <= parts; i++) {
        const float f = float(i) / float(parts);
        state->Advance(dt / float(parts), k, {from.x + (to.x - from.x) * f, from.y + (to.y - from.y) * f}, there);
    }
    state->Upload();
}

void Dust::Draw(const rez::Canvas& c, rez::Box panel, float opacity) const {
    if (!state || c.opacity * opacity <= 0) return;
    rez::Quad q = c.Fade(opacity).Make(panel, look::radius, state->card);
    q.Set(0, look::card).Set(1, look::soft * c.z);
    c.Effect(q);
    const rez::Box b = c.Pixels(panel);
    const float light = c.opacity * opacity * std::pow(panel.w / W, look::narrower);
    State::Op op{state.get(), {{b.x, b.y, b.w / W, b.h / H}, {look::sigma * c.z, look::pixel, light, look::reach},
                               {2.f / float(state->gpu->width), 2.f / float(state->gpu->height), 0, 0}, {W, H, look::fadeX, look::fadeY}}, b};
    c.dl->AddCallback(State::Paint, &op, sizeof op);
    c.dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
}
} // namespace q
