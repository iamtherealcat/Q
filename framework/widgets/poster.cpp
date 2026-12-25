#include "../headers/poster.hpp"
#include "../headers/host.hpp"
#include "../data/poster_ids.h"
#include "../headers/model.hpp"

namespace q {
using rez::Box, rez::Canvas, rez::Shape, rez::hex;
namespace {
constexpr UINT paintW = 1200, paintH = 1560;            // pixels of a finished painting
constexpr float cutTop = .0f;                           // the narrow box of the details shows the middle of the picture
constexpr float margin = 3, corner = 8;                 // units: room for the soft edge of the card, its corners
constexpr float pieceSize = 34, beyond = 18;            // units: width of a piece of the old picture, how far they fly beyond the rim
constexpr Shatter::Flight flight{.6f, 248, 2.55f, .76f};     // they leave slowly and stay solid for long
constexpr float signFade = .30f;                        // part of the change in which one sign gives way to the other
constexpr float signWide = 238;                         // units at size 1: widest line of a name

// The emblems are drawn for this program, on a grid of 24: one per game, up to three layers with a colour each
struct Emblem { ImU32 from, to; Shape layer[3]; ImU32 colour[3]; };
const Emblem emblems[Poster::count]{
    // a sight around a spark
    {hex(0xe9a02c), hex(0x274a86), {{24, 24, {{"M12 4.2a7.8 7.8 0 1 0 0 15.6a7.8 7.8 0 0 0 0-15.6", 1.9f}, {"M12 1.6V6.6M12 17.4V22.4M1.6 12H6.6M17.4 12H22.4", 1.9f}}},
        {24, 24, {{"M12 8.2L13.2 10.8L15.8 12L13.2 13.2L12 15.8L10.8 13.2L8.2 12L10.8 10.8Z"}}}}, {hex(0xffffff), hex(0xffd68a)}},
    // a split crystal
    {hex(0x2a1420), hex(0x160c14), {{24, 24, {{"M11.2 1.8L5 10.2L11.2 22.2Z"}}}, {24, 24, {{"M12.8 1.8L19 10.2L12.8 22.2Z"}}}, {24, 24, {{"M12.8 8.2L19 10.2L12.8 22.2Z"}}}},
        {hex(0xff5a66), hex(0xff8b8a), hex(0xc93350)}},
    // two summits under a star
    {hex(0xd8331f), hex(0x8f1512), {{24, 24, {{"M1.8 20L8.6 8.6L12.2 14.4L15 10.6L22.2 20Z"}}}, {24, 24, {{"M16.8 2.4L17.7 4.9L20.2 5.8L17.7 6.7L16.8 9.2L15.9 6.7L13.4 5.8L15.9 4.9Z"}}}}, {hex(0xffffff), hex(0xffd9a8)}},
    // a cog that is eaten away on one side
    {hex(0xb9552c), hex(0x74301a), {{24, 24, {{"M12 5.4a6.6 6.6 0 1 0 6.6 6.6", 3.4f}, {"M12 1.6V5M4.65 4.65L7 7M1.6 12H5M4.65 19.35L7 17M12 22.4V19M19.35 19.35L17 17M22.4 12H19", 2.8f}}},
        {24, 24, {{"M16.2 3.4h2.4v2.4h-2.4zM19.6 6.9h1.8v1.8h-1.8zM14.2 7.4h1.9v1.9h-1.9z"}}}}, {hex(0x2b1510), hex(0x2b1510)}},
    // a cube of glass
    {hex(0x3b2b57), hex(0x1e1832), {{24, 24, {{"M12 1.8L21 6.9L12 12L3 6.9Z"}}}, {24, 24, {{"M3 8.1L11.4 12.9V22.2L3 17.3Z"}}}, {24, 24, {{"M21 8.1L12.6 12.9V22.2L21 17.3Z"}}}}, {hex(0xffb765), hex(0x8f6be0), hex(0x5a3fa6)}},
    // a palm before the evening sun
    {hex(0x4a2a6e), hex(0xe0603f), {{24, 24, {{"M15.4 9.6a5.6 5.6 0 1 0 0 11.2a5.6 5.6 0 0 0 0-11.2"}}},
        {24, 24, {{"M8.2 22.4C10.6 17.6 11.2 12.6 10.4 7.6", 2}, {"M10.4 7.6C7.8 5.6 4.6 6.4 2.6 10M10.4 7.6C8.8 4.2 6 2.2 3 2.8M10.4 7.6C11.4 4 14.2 1.8 17.6 2.6M10.4 7.6C13.2 5.4 17 6 19.4 9", 2}}}}, {hex(0xffc866), hex(0x1c1026)}},
};
// one colour on the picture and beside the Q
constexpr ImU32 plain[Poster::count]{hex(0xf2ab3c), hex(0xff5a66), hex(0xff5038), hex(0xe0683a), hex(0xa98af2), hex(0xffa850)};
struct Lines { const char* first; const char* second; };
constexpr Lines names[Poster::count]{{"COUNTER-STRIKE", "2"}, {"VALORANT", nullptr}, {"APEX", "LEGENDS"}, {"RUST", nullptr}, {"MINECRAFT", nullptr}, {"GRAND THEFT", "AUTO V"}};

struct Step { float texel[2], way[2]; };
} // namespace

bool Poster::Start(rez::Gpu& g) {
    using rez::Ptr;
    if (!g.AddShader("q.poster", rez::ResourceText(POSTER_SHADER))) return false;
    shader = g.Shader("q.poster");
    const auto source = rez::ResourceText(POSTER_PAINT);
    Ptr<ID3DBlob> code;
    Ptr<ID3D11VertexShader> corners;
    Ptr<ID3D11PixelShader> pass[3];
    if (!g.Compile(source, "corners", "vs_5_0", code) || FAILED(g.device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &corners))) return false;
    static constexpr const char* entry[]{"tensor", "soften", "paint"};
    for (int i = 0; i < 3; i++)
        if (!g.Compile(source, entry[i], "ps_5_0", code) || FAILED(g.device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &pass[i]))) return false;
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP, s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = sizeof(Step), b.Usage = D3D11_USAGE_DEFAULT, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
    Ptr<ID3D11SamplerState> linear;
    Ptr<ID3D11Buffer> constants;
    Ptr<ID3D11RasterizerState> flat;
    rez::Target tensor[2];
    if (FAILED(g.device->CreateSamplerState(&s, &linear)) || FAILED(g.device->CreateBuffer(&b, nullptr, &constants)) || FAILED(g.device->CreateRasterizerState(&r, &flat)) ||
        !g.MakeTarget(tensor[0], paintW, paintH) || !g.MakeTarget(tensor[1], paintW, paintH)) return false;
    auto* d = g.context.Get();
    const auto run = [&](const rez::Target& to, int shaderAt, ID3D11ShaderResourceView* a, ID3D11ShaderResourceView* second, float dx, float dy) {
        const Step step{{1.f / paintW, 1.f / paintH}, {dx, dy}};
        ID3D11ShaderResourceView* const in[2]{a, second};
        ID3D11ShaderResourceView* const nothing[2]{};
        const D3D11_VIEWPORT port{0, 0, float(to.w), float(to.h), 0, 1};
        d->PSSetShaderResources(0, 2, nothing);
        d->UpdateSubresource(constants.Get(), 0, nullptr, &step, 0, 0);
        d->OMSetRenderTargets(1, to.view.GetAddressOf(), nullptr);
        d->OMSetBlendState(nullptr, nullptr, ~0u);
        d->OMSetDepthStencilState(nullptr, 0);
        d->RSSetViewports(1, &port);
        d->RSSetState(flat.Get());
        d->IASetInputLayout(nullptr);
        d->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        d->VSSetShader(corners.Get(), nullptr, 0);
        d->PSSetShader(pass[shaderAt].Get(), nullptr, 0);
        d->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
        d->PSSetSamplers(0, 1, linear.GetAddressOf());
        d->PSSetShaderResources(0, 2, in);
        d->Draw(3, 0);
        d->PSSetShaderResources(0, 2, nothing);
        d->OMSetRenderTargets(0, nullptr, nullptr);
    };
    for (int i = 0; i < count; i++) {
        const ImTextureID file = g.Load(rez::Resource(POSTER_FIRST + i));
        if (!file || !g.MakeTarget(painting[i], paintW, paintH, DXGI_FORMAT_R8G8B8A8_UNORM)) return false;
        run(tensor[0], 0, g.View(file), nullptr, 0, 0);
        run(tensor[1], 1, tensor[0].picture.Get(), nullptr, 1, 0);
        run(tensor[0], 1, tensor[1].picture.Get(), nullptr, 0, 1);
        run(painting[i], 2, g.View(file), tensor[0].picture.Get(), 0, 0);
    }
    return true;
}

void Poster::Paint(const Canvas& c, Box box, int game, float clock) const {
    const float share = std::min(1.f, box.w / box.h * float(paintH) / float(paintW));       // of the width of the picture
    rez::Quad quad = c.Make(box.Grow(margin), 0, shader);
    quad.texture[0] = reinterpret_cast<ImTextureID>(painting[std::clamp(game, 0, count - 1)].picture.Get());
    quad.Set(0, margin, margin, box.w, box.h).Set(1, c.z, clock, game < 0 ? 1.f : 0.f, corner).Set(2, (1 - share) / 2, cutTop, share, 1);
    c.Effect(quad);
}
void Poster::Draw(const Canvas& c, const Place& at, int game, float clock) const {
    Paint(c, at.box, -1, clock), Paint(c, at.box, game, clock);
    Sign(c, at, game, 1);
}
void Poster::Change(const Canvas& c, const Place& at, int from, int to, float t, float clock, const Shatter& shatter) const {
    if (from == to || t >= 1) return Draw(c, at, to, clock);
    Paint(c, at.box, -1, clock);
    Canvas k = c;
    shatter.Draw(k, at.box, t * Shatter::length, 1 + from * count + to, [&](Canvas& o) { Paint(o, at.box, from, clock); }, [&](Canvas& o) { Paint(o, at.box, to, clock); },
                 pieceSize, at.box.Grow(beyond), flight);
    if (t < signFade) Sign(c, at, from, 1 - t / signFade);
    Sign(c, at, to, rez::ramp(.06f, signFade, t));
}

void Poster::Sign(const Canvas& stage, const Place& at, int game, float opacity) const {
    if (opacity <= 0) return;
    game = std::clamp(game, 0, count - 1);
    const Canvas c = stage.At(at.box.x + at.box.w / 2, at.signY).Scaled(at.signSize).Fade(opacity).Moving();
    const Lines& n = names[game];
    const float gap = 3;                                                                    // units between the letters
    const auto width = [&](std::string_view s, float size) { float w = -gap; for (const char& l : s) w += c.Width({&l, 1}, Heading, size) + gap; return w; };
    const auto line = [&](std::string_view s, float y, float size) {
        float x = -width(s, size) / 2;
        for (const char& l : s) x += c.Text(x, y, {&l, 1}, hex(0xf3efe8), Heading, 0, size) + gap;
    };
    const auto fit = [&](std::string_view s, float most) { return std::min(most, most * (signWide + gap) / (width(s, most) + gap)); };
    const bool two = n.second != nullptr;
    const float size = fit(n.first, two ? 34.f : 44.f), top = two ? -13.f : 0.f;
    Mark(c, 0, top - size * .36f - 25, 32, game);
    line(n.first, top, size);
    if (two) {
        const float wide = width(n.second, size), arm = std::max(0.f, (width(n.first, size) - wide) / 2 - 12);
        line(n.second, top + size * .98f, size);
        for (const float s : {-1.f, 1.f}) if (arm > 4) c.Line(s * (wide / 2 + 12), top + size * .98f, s * (wide / 2 + 12 + arm), top + size * .98f, hex(0xf3efe8, .55f), 1.4f);
    }
}
void Poster::Icon(const Canvas& c, Box box, int game) const {
    if (game < 0 || game >= count) return;
    const Emblem& e = emblems[game];
    const float r = box.w * 5 / 34;
    c.Gradient(box, e.from, e.to, r, .6f, 1);
    for (int i = 0; i < 3; i++) if (e.layer[i].parts[0].d) c.Symbol(box.x + box.w / 2, box.y + box.h / 2, e.layer[i], e.colour[i], box.w * .74f);
}
void Poster::Mark(const Canvas& c, float x, float y, float size, int game) const {
    if (game < 0 || game >= count) return;
    const Emblem& e = emblems[game];
    // dark parts of a tile would vanish on the dark page, they take the bright colour here
    for (int i = 0; i < 3; i++) if (e.layer[i].parts[0].d) {
        const ImU32 v = e.colour[i];
        const bool dark = (v & 255) + (v >> 8 & 255) + (v >> 16 & 255) < 200;
        c.Symbol(x, y, e.layer[i], dark ? game == 5 ? hex(0xf0704a) : plain[game] : v, size);
    }
}
} // namespace q
