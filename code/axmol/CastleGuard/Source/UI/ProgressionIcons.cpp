#include "UI/ProgressionIcons.h"
#include "rapidjson/document.h"

#include <algorithm>
#include <cstdint>

using namespace ax;

namespace ProgressionIcons
{
namespace
{
struct Catalog
{
    std::string text;
    rapidjson::Document document;

    bool usable() const
    {
        return !document.HasParseError() && document.IsObject() && document.HasMember("icons") &&
               document["icons"].IsArray();
    }
};

const Catalog& catalog()
{
    static const auto loaded = [] {
        Catalog result;
        result.text = FileUtils::getInstance()->getStringFromFile("config/progression-icons.json");
        result.document.Parse(result.text.c_str());
        return result;
    }();
    return loaded;
}

const rapidjson::Value* findIcon(const rapidjson::Document& doc, const std::string& id, bool aliases)
{
    if (id.empty()) return nullptr;
    for (const auto& icon : doc["icons"].GetArray())
    {
        if (id == icon["id"].GetString()) return &icon;
        if (aliases) for (const auto& alias : icon["aliases"].GetArray())
            if (id == alias.GetString()) return &icon;
    }
    return nullptr;
}

// draw 与 resolve 共用的解析顺序，保证图集帧和矢量图选中同一个图标。
const rapidjson::Value* lookup(const rapidjson::Document& doc, const std::string& requested,
                               const std::string& key, const std::string& attribute)
{
    auto* icon = findIcon(doc, requested, false);
    if (!icon) icon = findIcon(doc, key, true);
    if (!icon) icon = findIcon(doc, attribute, true);
    if (!icon) icon = findIcon(doc, "generic", false);
    return icon;
}

Color4F color(const rapidjson::Value& icon, const std::string& tone, float opacity)
{
    if (tone == "shadow") return Color4F(.08f,.14f,.13f,opacity);
    const auto* key = tone == "light" ? "highlight" : "color";
    const std::string hex = icon[key].GetString();
    return Color4F(std::stoi(hex.substr(1,2),nullptr,16)/255.0f,
        std::stoi(hex.substr(3,2),nullptr,16)/255.0f, std::stoi(hex.substr(5,2),nullptr,16)/255.0f,opacity);
}
}

std::string resolve(const std::string& icon, const std::string& key, const std::string& attribute)
{
    const auto& data = catalog();
    if (!data.usable()) return {};
    const auto* found = lookup(data.document, icon, key, attribute);
    return found ? std::string((*found)["id"].GetString()) : std::string();
}

std::vector<std::string> ids()
{
    std::vector<std::string> result;
    const auto& data = catalog();
    if (!data.usable()) return result;
    for (const auto& icon : data.document["icons"].GetArray()) result.emplace_back(icon["id"].GetString());
    return result;
}

std::string catalogHash()
{
    // FNV-1a 64 位；跳过回车符，使 Windows 与 macOS 的换行设置不影响结果。
    std::uint64_t hash = 1469598103934665603ULL;
    for (const char c : catalog().text)
    {
        if (c == '\r') continue;
        hash = (hash ^ static_cast<unsigned char>(c)) * 1099511628211ULL;
    }
    static constexpr char digits[] = "0123456789abcdef";
    std::string hex(16, '0');
    for (int i = 15; i >= 0; --i, hash >>= 4) hex[i] = digits[hash & 0xF];
    return hex;
}

void draw(DrawNode* art, const std::string& requested, const std::string& key,
          const std::string& attribute, float radius, float opacity)
{
    const auto& data = catalog();
    if (!data.usable())
    {
        art->drawCircle(Vec2::ZERO, radius * .6f, 0, 24, false, Color4F(.8f,.7f,.4f,opacity),2);
        return;
    }
    const auto* icon = lookup(data.document, requested, key, attribute);
    if (!icon) return;
    const float scale = radius / 29;
    for (const auto& shape : (*icon)["shapes"].GetArray())
    {
        const auto tint = color(*icon, shape["tone"].GetString(), opacity);
        const std::string type = shape["type"].GetString();
        const auto point = [&](const auto& p) { return Vec2(p[0].GetFloat(),p[1].GetFloat()) * scale; };
        if (type == "circle")
        {
            const auto center = point(shape["center"]);
            const float r = shape["radius"].GetFloat()*scale;
            if (shape["fill"].GetBool()) art->drawSolidCircle(center,r,0,32,tint);
            else art->drawCircle(center,r,0,32,false,tint,shape["width"].GetFloat()*scale);
        }
        else
        {
            std::vector<Vec2> points;
            for (const auto& p : shape["points"].GetArray()) points.push_back(point(p));
            if (type == "polygon") art->drawSolidPoly(points.data(),points.size(),tint);
            else for (size_t i=1;i<points.size();++i)
                art->drawLine(points[i-1],points[i],tint,shape["width"].GetFloat()*scale);
        }
    }
}
}
