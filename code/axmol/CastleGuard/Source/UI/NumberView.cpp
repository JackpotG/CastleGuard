#include "UI/NumberView.h"

#include "UI/IconSheet.h"
#include "UI/IconView.h"

#include <array>
#include <cmath>
#include <memory>

using namespace ax;

namespace
{
using Style = NumberView::Style;

struct NumberStyle
{
    const char* framePrefix;
    float fontSize;
    int outlineSize;
    Color4B fill;
    Color4B outline;
    std::string_view symbols;
};

const std::array<NumberStyle, 4> STYLES{{
    {"number/wall/",    11, 1, {255, 255, 255, 255}, { 0,  0,  0, 220}, "0123456789/-"},
    {"number/coins/",   11, 1, {255, 220,  95, 255}, {12, 26, 29, 220}, "0123456789"},
    {"number/crystal/", 11, 1, {110, 225, 255, 255}, {12, 26, 29, 220}, "0123456789-"},
    {"number/pickup/",  22, 2, {255, 222, 105, 255}, {36, 25, 13, 230}, "0123456789+-"},
}};

const NumberStyle& numberStyle(Style style)
{
    return STYLES[static_cast<std::size_t>(style)];
}

std::string glyphFrame(const NumberStyle& style, char symbol)
{
    const char* name = nullptr;
    switch (symbol)
    {
    case '/': name = "slash"; break;
    case '+': name = "plus"; break;
    case '-': name = "minus"; break;
    }
    return name ? std::string(style.framePrefix) + name : std::string(style.framePrefix) + symbol;
}

float glyphAdvance(float fontSize, char symbol)
{
    // Arial supplies tabular digits. The advance comes from the bundled font's hmtx table.
    switch (symbol)
    {
    case '+': return fontSize * (1196.0f / 2048.0f);
    case '-': return fontSize * (682.0f / 2048.0f);
    case '/':
    case ' ': return fontSize * (569.0f / 2048.0f);
    default:  return fontSize * (1139.0f / 2048.0f);
    }
}

Node* makeGlyphSource(const NumberStyle& style, char symbol, float bakeScale)
{
    const int outlineSize = static_cast<int>(style.outlineSize * bakeScale);
    auto* font = FontFreeType::create("fonts/arial.ttf", static_cast<int>(style.fontSize * bakeScale),
                                     GlyphCollection::DYNAMIC, {}, false, outlineSize);
    if (!font) return nullptr;

    int width = 0, height = 0, advance = 0;
    Rect bounds;
    // For an outlined glyph FreeType returns an owned buffer with two coverage channels.
    const std::unique_ptr<unsigned char[]> mask(font->getGlyphBitmap(symbol, width, height, bounds, advance));
    if (!mask) return nullptr;

    // The scene's label shader is designed for an opaque framebuffer. Composite the two
    // glyph masks into premultiplied RGBA before handing them to the transparent atlas.
    std::vector<Color4B> pixels(static_cast<std::size_t>(width) * height);
    for (std::size_t i = 0; i < pixels.size(); ++i)
    {
        const float fillCoverage = mask[i * 2 + 1] / 255.0f;
        const float fill = fillCoverage * (style.fill.a / 255.0f);
        const float edge = (1.0f - fillCoverage) * (1.0f - fill) * (mask[i * 2] / 255.0f) *
                           (style.outline.a / 255.0f);
        const auto blend = [fill, edge](uint8_t foreground, uint8_t background) {
            return static_cast<uint8_t>(std::lround(foreground * fill + background * edge));
        };
        pixels[i] = Color4B(blend(style.fill.r, style.outline.r), blend(style.fill.g, style.outline.g),
                           blend(style.fill.b, style.outline.b), blend(255, 255));
    }

    auto* texture = new Texture2D();
    texture->autorelease();
    if (!texture->initWithData(pixels.data(), pixels.size() * sizeof(Color4B),
                               backend::PixelFormat::RGBA8, width, height, true))
        return nullptr;
    auto* glyph = Sprite::createWithTexture(texture);
    glyph->setScale(1.0f / bakeScale);
    const float baseline = font->getFontMaxHeight() * 0.5f - font->getFontAscender();
    glyph->setPosition(Vec2(bounds.origin.x + (width - advance) * 0.5f,
                            baseline - bounds.origin.y + outlineSize - height * 0.5f) / bakeScale);
    auto* source = Node::create();
    source->addChild(glyph);
    return source;
}
}

NumberView* NumberView::create(Style style, TextHAlignment alignment)
{
    auto* view = utils::createInstance<NumberView>();
    view->_style = style;
    view->_alignment = alignment;
    view->_text = Node::create();
    view->addChild(view->_text);
    return view;
}

void NumberView::setString(std::string_view text)
{
    if (_value == text) return;
    _value = text;
    layoutGlyphs();
}

void NumberView::setMaxWidth(float width)
{
    if (_maxWidth == width) return;
    _maxWidth = width;
    layoutGlyphs();
}

void NumberView::layoutGlyphs()
{
    const auto& style = numberStyle(_style);
    float width = 0.0f;
    std::size_t visible = 0;
    for (const char symbol : _value)
    {
        const float advance = glyphAdvance(style.fontSize, symbol);
        if (style.symbols.find(symbol) != std::string_view::npos)
        {
            if (visible == _glyphs.size())
            {
                auto* glyph = IconView::create();
                _text->addChild(glyph);
                _glyphs.push_back(glyph);
            }
            auto* glyph = _glyphs[visible++];
            glyph->show(glyphFrame(style, symbol));
            glyph->setPosition(Vec2(width + advance * 0.5f, 0.0f));
        }
        width += advance;
    }

    for (std::size_t i = visible; i < _glyphs.size(); ++i)
        _glyphs[i]->setVisible(false);
    const float scale = _maxWidth > 0.0f && width > _maxWidth ? _maxWidth / width : 1.0f;
    const float offset = _alignment == TextHAlignment::LEFT ? 0.0f : -width * 0.5f;
    _text->setScale(scale);
    _text->setPositionX(offset * scale);
}

namespace number_art
{
std::vector<IconSheet::Entry> sheetEntries()
{
    std::vector<IconSheet::Entry> result;
    for (const auto& style : STYLES)
    {
        for (const char symbol : style.symbols)
        {
            IconSheet::Entry entry;
            entry.frame = glyphFrame(style, symbol);
            entry.halfX = style.fontSize * 0.5f + 3.0f;
            entry.half = style.fontSize * 0.8f + 3.0f;
            entry.page = IconSheet::PAGE_NUMBER;
            entry.makeBakeSource = [style, symbol](float bakeScale) {
                return makeGlyphSource(style, symbol, bakeScale);
            };
            result.push_back(std::move(entry));
        }
    }
    return result;
}
}
