#include "../headers/metal.hpp"
#include "../headers/metal_light.hpp"
#include "../headers/host.hpp"
#include "../data/ids.h"
#include "../data/metal_ids.h"
#pragma warning(push, 0)
#pragma warning(disable : 4505 5262)
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "imstb_truetype.h"
#pragma warning(pop)

namespace q {
using rez::Canvas;
namespace {
constexpr float rate = 59.94f;                          // the light counts time in frames of the video
using Phase = std::array<float, 15>;
constexpr size_t cubic[]{0, 1, 2, 3, 5, 6, 7, 9, 10, 12};       // the terms of the polynomial up to the third degree

Phase At(const light::Field& f, float seconds) {
    const double frames = double(seconds) * rate - 1;             // the first picture is drawn at the end of its frame
    Phase p = f.still;
    p[0] += float(std::fmod(frames / f.turn, 1.));
    for (int h = 0; h < f.count; h++) {
        const double a = std::fmod(frames / f.wobble * (h + 1), 1.) * 2 * IM_PI;
        const float c = float(std::cos(a)), s = float(std::sin(a));
        for (size_t i = 0; i < 10; i++) p[cubic[i]] += f.wave[size_t(h)].even[i] * c + f.wave[size_t(h)].odd[i] * s;
    }
    return p;
}
// The bevel: it rises between two depths, the rim shines between two others, both in the unit of the object. In a small picture
// the reflections of the rim run together to an even light grey; the larger it is drawn, the more of them is seen.
struct Bevel { float from, to, rimFrom, rimTo, shine, tone, haze, mist; };
constexpr Bevel openingBevel{.1125f, .0085f, .118f, .04f, .575f, .933f, 0, 0}, panelBevel{.066f, .008f, .086f, .026f, .85f, .785f, .075f, .84f}, headingBevel{.044f, .004f, .057f, .027f, .87f, .85f, .13f, .545f};
void Put(rez::Quad& q, const Bevel& b, float pixels) {
    const float close = rez::smooth(rez::ramp(110, 420, pixels));
    q.Set(7, b.from, b.to, b.rimFrom, b.rimTo).Set(8, rez::lerp(b.shine, std::min(b.shine, .5f), close), rez::lerp(b.tone, std::max(b.tone, .92f), close), b.haze * (1 - close), b.mist);
}
void Put(rez::Quad& q, const Phase& p) { std::copy(p.begin(), p.end(), q.p + 4); }
// the borders of the bands get harder when the object is large, so that it stays crisp in a close view
float Softness(float pixels) { return rez::lerp(.022f, .008f, rez::smooth(rez::ramp(260, 1400, pixels))); }

void DrawQ(const Canvas& c, float x, float y, float size, const Phase& phase, const Bevel& bevel, int shader) {
    const float r = size / 2;
    rez::Quad q = c.Make({x - r * 1.03f, y - r * 1.03f, r * 2.1f, r * 2.14f}, 0, shader);
    q.Set(0, r * 1.03f * c.z, r * 1.03f * c.z, r * c.z, Softness(size * c.z));
    Put(q, phase), Put(q, bevel, size * c.z);
    c.Effect(q);
}
} // namespace

// ---------------------------------------------------------------- the letters: exact distances to their outlines
struct Metal::Letters {
    struct Glyph { float u = 0, v = 0, x = 0, y = 0, w = 0, h = 0; };       // place in the picture; box in em, y down from the line
    static constexpr int first = 32, last = 126, width = 1024, height = 1024;
    static constexpr float texels = 96, room = .05f;    // per em; around each letter, in em
    stbtt_fontinfo font{};
    float scale = 0, capital = 0;
    std::array<Glyph, last - first + 1> glyphs{};
    rez::Ptr<ID3D11ShaderResourceView> picture;

    struct Piece { ImVec2 a, b; };
    static int Winding(const std::vector<Piece>& all, ImVec2 p) {
        int n = 0;
        for (const Piece& s : all) {
            const float side = (s.b.x - s.a.x) * (p.y - s.a.y) - (p.x - s.a.x) * (s.b.y - s.a.y);
            if (s.a.y <= p.y) n += s.b.y > p.y && side > 0;
            else n -= s.b.y <= p.y && side < 0;
        }
        return n;
    }
    std::vector<Piece> Outline(int glyph) const {
        std::vector<Piece> out;
        stbtt_vertex* v = nullptr;
        const int n = stbtt_GetGlyphShape(&font, glyph, &v);
        ImVec2 at{};
        const auto to = [&](ImVec2 p) { if (p.x != at.x || p.y != at.y) out.push_back({at, p}); at = p; };
        const auto point = [&](float x, float y) { return ImVec2{x * scale, -y * scale}; };
        for (int i = 0; i < n; i++) {
            const ImVec2 e = point(v[i].x, v[i].y), a = at, m = point(v[i].cx, v[i].cy), k = point(v[i].cx1, v[i].cy1);
            if (v[i].type == STBTT_vmove) { at = e; continue; }
            const int parts = v[i].type == STBTT_vline ? 1 + int(std::hypot(e.x - a.x, e.y - a.y) / .05f) : 10;
            for (int j = 1; j <= parts; j++) {
                const float t = float(j) / float(parts), u = 1 - t;
                if (v[i].type == STBTT_vcurve) to({u * u * a.x + 2 * u * t * m.x + t * t * e.x, u * u * a.y + 2 * u * t * m.y + t * t * e.y});
                else if (v[i].type == STBTT_vcubic) to({u * u * u * a.x + 3 * u * u * t * m.x + 3 * u * t * t * k.x + t * t * t * e.x, u * u * u * a.y + 3 * u * u * t * m.y + 3 * u * t * t * k.y + t * t * t * e.y});
                else to(rez::lerp(a, e, t));
            }
        }
        stbtt_FreeShape(&font, v);
        return out;
    }
    bool Make(rez::Gpu& gpu, std::span<const std::byte> file) {
        const auto* data = reinterpret_cast<const unsigned char*>(file.data());
        if (file.size() < 100 || !stbtt_InitFont(&font, data, stbtt_GetFontOffsetForIndex(data, 0))) return false;
        scale = stbtt_ScaleForMappingEmToPixels(&font, 1);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        if (stbtt_GetCodepointBox(&font, 'H', &x0, &y0, &x1, &y1)) capital = float(y1) * scale;
        std::vector<float> field(size_t(width) * height, -room);
        int penX = 0, penY = 0, row = 0;
        for (int code = first; code <= last; code++) {
            Glyph& g = glyphs[size_t(code - first)];
            const int index = stbtt_FindGlyphIndex(&font, code);
            if (!stbtt_GetGlyphBox(&font, index, &x0, &y0, &x1, &y1)) continue;
            g.x = float(x0) * scale - room, g.y = float(-y1) * scale - room;
            const int w = int(std::ceil((float(x1 - x0) * scale + 2 * room) * texels)), h = int(std::ceil((float(y1 - y0) * scale + 2 * room) * texels));
            if (penX + w > width) penX = 0, penY += row, row = 0;
            if (penY + h > height) return false;
            g.u = float(penX), g.v = float(penY), g.w = float(w) / texels, g.h = float(h) / texels;
            const std::vector<Piece> all = Outline(index);
            std::vector<Piece> rim;                     // without the parts that lie inside of another part of the letter
            for (const Piece& s : all) {
                const ImVec2 m = rez::lerp(s.a, s.b, .5f);
                const float l = std::hypot(s.b.x - s.a.x, s.b.y - s.a.y), nx = -(s.b.y - s.a.y) / l * .002f, ny = (s.b.x - s.a.x) / l * .002f;
                if (!Winding(all, {m.x + nx, m.y + ny}) || !Winding(all, {m.x - nx, m.y - ny})) rim.push_back(s);
            }
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                const ImVec2 p{g.x + (float(x) + .5f) / texels, g.y + (float(y) + .5f) / texels};
                float best = 1e9f;
                for (const Piece& s : rim) {
                    const float dx = s.b.x - s.a.x, dy = s.b.y - s.a.y, px = p.x - s.a.x, py = p.y - s.a.y;
                    const float t = rez::unit((px * dx + py * dy) / (dx * dx + dy * dy)), ex = px - dx * t, ey = py - dy * t;
                    best = std::min(best, ex * ex + ey * ey);
                }
                field[size_t(penY + y) * width + size_t(penX + x)] = Winding(all, p) ? std::sqrt(best) : -std::sqrt(best);
            }
            penX += w, row = std::max(row, h);
        }
        D3D11_TEXTURE2D_DESC d{};
        d.Width = width, d.Height = height, d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
        d.Format = DXGI_FORMAT_R32_FLOAT, d.Usage = D3D11_USAGE_IMMUTABLE, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA from{field.data(), width * 4, 0};
        rez::Ptr<ID3D11Texture2D> t;
        return SUCCEEDED(gpu.device->CreateTexture2D(&d, &from, &t)) && SUCCEEDED(gpu.device->CreateShaderResourceView(t.Get(), nullptr, picture.ReleaseAndGetAddressOf()));
    }
};

bool Metal::Start(rez::Gpu& gpu) {
    const std::string base(rez::ResourceText(SHADER_METAL));
    if (!gpu.AddShader("q.metal", base + std::string(rez::ResourceText(SHADER_METAL_LOGO))) || !gpu.AddShader("q.metal.text", base + std::string(rez::ResourceText(SHADER_METAL_TEXT)))) return false;
    logo = gpu.Shader("q.metal"), heading = gpu.Shader("q.metal.text");
    letters = std::make_shared<Letters>();
    return letters->Make(gpu, rez::Resource(FONT_ROUND_900));
}
void Metal::Logo(const Canvas& c, float x, float y, float size, float clock, float opacity) const { DrawQ(c.Fade(opacity), x, y, size, At(light::panel, clock), panelBevel, logo); }
void Metal::Opening(const Canvas& c, float x, float y, float size, float t, float opacity) const { DrawQ(c.Fade(opacity), x, y, size, At(light::opening, t), openingBevel, logo); }

float Metal::Text(const Canvas& c, float x, float y, std::string_view text, int face, float clock) const {
    const float width = c.Width(text, face);
    if (!letters || size_t(face) >= c.ctx->faces.size() || width <= 0) return width;
    const Letters& l = *letters;
    const rez::Face& f = c.ctx->faces[size_t(face)];
    const float em = f.size, wide = em * f.em / f.font->FontSize;      // the widths come from the font of the role, as in Canvas::Text
    const float middle = x + width / 2, line = y + l.capital * em / 2, half = l.capital * em / 2;
    const Phase phase = At(light::heading, clock);
    float pen = 0;
    int before = 0;
    for (const char raw : text) {
        const int code = static_cast<unsigned char>(raw);
        if (code < Letters::first || code > Letters::last) continue;
        if (before && f.kern) pen += f.kern->Pair(unsigned(before), unsigned(code));
        before = code;
        const Letters::Glyph& g = l.glyphs[size_t(code - Letters::first)];
        if (g.w > 0) {
            const rez::Box b{x + (pen + g.x) * em, line + g.y * em, g.w * em, g.h * em};
            rez::Quad q = c.Make(b, 0, heading);
            const float pixel = 1 / (em * c.z);         // in em
            q.texture[0] = reinterpret_cast<ImTextureID>(l.picture.Get());
            q.Set(0, em * c.z, Softness(em * 6 * c.z)).Set(5, g.u / Letters::width, g.v / Letters::height, pixel * Letters::texels / Letters::width, pixel * Letters::texels / Letters::height);
            q.Set(6, (b.x - middle) / (width / 2), (b.y - y) / half, 1 / (width / 2 * c.z), 1 / (half * c.z));
            Put(q, phase), Put(q, headingBevel, em * 1.8f * c.z);
            c.Effect(q);
        }
        pen += (f.font->FindGlyph(ImWchar(code))->AdvanceX * wide + f.track) / em;
    }
    return width;
}
} // namespace q
