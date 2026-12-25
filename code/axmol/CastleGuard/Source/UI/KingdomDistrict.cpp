#include "UI/KingdomDistrict.h"
#include "UI/CityBuildingView.h"
#include "UI/KingdomArt.h"
#include "Scene/KingdomLayout.h"
#include "rapidjson/document.h"

#include <cmath>
#include <string_view>

using namespace ax;

bool KingdomDistrict::init()
{
    if (!Node::init()) return false;
    rapidjson::Document layout;
    layout.Parse(FileUtils::getInstance()->getStringFromFile("kingdom/district.json").c_str());
    if (!layout.IsObject() || !layout.HasMember("pieces") || !layout["pieces"].IsArray() ||
        !layout.HasMember("windows") || !layout["windows"].IsArray() || layout["windows"].Empty())
        return false;
    for (const auto& point : layout["windows"].GetArray())
    {
        if (!point.IsArray() || point.Size() != 2 || !point[0].IsNumber() || !point[1].IsNumber()) return false;
        _windows.emplace_back(point[0].GetFloat(), -point[1].GetFloat());
    }

    KingdomArt::place(this, "town-ground", 0, -kingdom_layout::depth);
    auto* props = Node::create();
    auto* streetSigns = Node::create();
    addChild(props, 1);
    _night = KingdomArt::place(this, "town-vigil", 0, -kingdom_layout::depth, 2);
    setNight(0);
    addChild(streetSigns, 3);
    using Kind = CityBuildingView::Kind;
    // 每行使用和夜景遮挡图相同的 [帧名, 落脚横坐标, 落脚纵坐标, 比例]。
    // 纵坐标向屏幕下方递增。锚点在脚底，树冠和屋脊高度都不改变前后次序。
    for (const auto& entry : layout["pieces"].GetArray())
    {
        if (!entry.IsArray() || entry.Size() != 4 || !entry[0].IsString() ||
            !entry[1].IsNumber() || !entry[2].IsNumber() || !entry[3].IsNumber() || entry[3].GetFloat() <= 0)
            return false;
        const std::string_view key = entry[0].GetString();
        const float x = entry[1].GetFloat(), y = entry[2].GetFloat(), scale = entry[3].GetFloat();
        const int order = static_cast<int>(std::round(y * 10));
        const auto building = [&](Kind kind) {
            auto* node = CityBuildingView::createIllustrated(kind, CityBuildingView::Illustration::Courtyard,
                                                            streetSigns);
            props->addChild(node, order);
            node->layout({x - 88 * scale, -y, 176 * scale, 200 * scale});
            return node;
        };
        if (key == "workshop-court") _workshop = building(Kind::Workshop);
        else if (key == "clocktower-court") _tower = building(Kind::OathTower);
        else if (key == "archive-court") _archive = building(Kind::Academy);
        else
        {
            auto* sprite = KingdomArt::place(props, key, x, -y, order);
            sprite->setScale(sprite->getScale() * scale);
        }
    }
    return _workshop && _tower && _archive;
}
