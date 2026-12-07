#include "UI/ProgressionIcons.h"
#include "rapidjson/document.h"

#include <algorithm>

using namespace ax;

namespace ProgressionIcons
{
namespace
{
const rapidjson::Document& catalog()
{
    static const auto document = [] {
        rapidjson::Document doc;
        const auto json = FileUtils::getInstance()->getStringFromFile("config/progression-icons.json");
        doc.Parse(json.c_str());
        return doc;
    }();
    return document;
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

void draw(DrawNode* art, const std::string& requested, const std::string& key,
          const std::string& attribute, float radius, float opacity)
{
    const auto& doc = catalog();
    if (doc.HasParseError() || !doc.IsObject() || !doc.HasMember("icons") || !doc["icons"].IsArray())
    {
        art->drawCircle(Vec2::ZERO, radius * .6f, 0, 24, false, Color4F(.8f,.7f,.4f,opacity),2);
        return;
    }
    const auto find = [&](const std::string& id, bool aliases) -> const rapidjson::Value* {
        if (id.empty()) return nullptr;
        for (const auto& icon : doc["icons"].GetArray())
        {
            if (id == icon["id"].GetString()) return &icon;
            if (aliases) for (const auto& alias : icon["aliases"].GetArray())
                if (id == alias.GetString()) return &icon;
        }
        return nullptr;
    };
    auto* icon = find(requested, false);
    if (!icon) icon = find(key, true);
    if (!icon) icon = find(attribute, true);
    if (!icon) icon = find("generic", false);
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
