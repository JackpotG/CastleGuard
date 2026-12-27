#include "UI/KingdomArt.h"

#include "rapidjson/document.h"

#include <map>

using namespace ax;

namespace KingdomArt
{
namespace
{
struct Layer
{
    std::string texture;
    Rect rect;
    Vec2 anchor;
    float scale;
};
using Index = std::map<std::string, Layer, std::less<>>;

Index loadIndex()
{
    Index layers;
    rapidjson::Document doc;
    doc.Parse(FileUtils::getInstance()->getStringFromFile("kingdom/layers.json").c_str());
    if (!doc.IsObject())
    {
        AXLOGE("[OathTower][Art] cannot load kingdom/layers.json");
        return layers;
    }
    for (auto item = doc.MemberBegin(); item != doc.MemberEnd(); ++item)
    {
        const auto& a = item->value;
        if (!a.IsArray() || a.Size() != 8 || !a[0].IsString()) continue;
        bool valid = true;
        for (unsigned i = 1; i < 8; ++i) valid = valid && a[i].IsNumber();
        if (!valid || a[3].GetFloat() <= 0 || a[4].GetFloat() <= 0 || a[7].GetFloat() <= 0) continue;
        const Rect rect(a[1].GetFloat(), a[2].GetFloat(), a[3].GetFloat(), a[4].GetFloat());
        const Vec2 pivot(a[5].GetFloat() / rect.size.width, 1 - a[6].GetFloat() / rect.size.height);
        layers.emplace(item->name.GetString(), Layer{std::string("kingdom/") + a[0].GetString() + ".png",
                                                     rect, pivot, 1.f / a[7].GetFloat()});
    }
    AXLOGI("[OathTower][Art] loaded {} layers", layers.size());
    return layers;
}

// 部分平台的正式包会去掉开发工具使用的大字库。对话框与普通标签共用同一回退策略。
constexpr char typeface[] = "fonts/NotoSansSC-Regular.ttf";
bool hasTypeface()
{
    static const bool bundled = FileUtils::getInstance()->isFileExist(typeface);
    return bundled;
}
}

const char* fontName()
{
    return hasTypeface() ? typeface : "Arial";
}

Label* label(Node* parent, std::string_view text, float x, float y, int size, Color4B color, int z)
{
    auto* view = hasTypeface() ? Label::createWithTTF(std::string(text), typeface, size) : nullptr;
    if (!view) view = Label::createWithSystemFont(std::string(text), "Arial", size);
    view->setPosition(x, y);
    view->setTextColor(color);
    parent->addChild(view, z);
    return view;
}

void fit(Label* view, std::string_view text, float maxWidth)
{
    if (view->getString() != text) view->setString(text);
    view->setScale(std::min(1.f, maxWidth / std::max(1.f, view->getContentSize().width)));
}

void frame(Sprite* view, std::string_view key)
{
    static const auto index = loadIndex();
    const auto it = index.find(key);
    if (it == index.end())
    {
        AXLOGE("[OathTower][Art] missing layer {}", key);
        view->setVisible(false);
        return;
    }
    const auto& info = it->second;
    auto* texture = Director::getInstance()->getTextureCache()->addImage(info.texture);
    if (!texture)
    {
        AXLOGE("[OathTower][Art] missing texture {}", info.texture);
        view->setVisible(false);
        return;
    }
    view->setTexture(texture);
    view->setTextureRect(info.rect);
    view->setAnchorPoint(info.anchor);
    view->setScale(info.scale);
    view->setVisible(true);
}

Sprite* sprite(std::string_view key)
{
    auto* view = Sprite::create();
    frame(view, key);
    return view;
}

Sprite* place(Node* parent, std::string_view key, float x, float y, int z)
{
    auto* view = sprite(key);
    view->setPosition(x, y);
    parent->addChild(view, z);
    return view;
}
}  // namespace KingdomArt
