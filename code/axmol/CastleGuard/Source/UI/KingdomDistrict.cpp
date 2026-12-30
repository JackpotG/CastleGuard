#include "UI/KingdomDistrict.h"
#include "UI/CityBuildingView.h"
#include "UI/CityFountain.h"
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

    if (!layout.HasMember("doors") || !layout["doors"].IsArray()) return false;
    for (const auto& entry : layout["doors"].GetArray())
    {
        if (!entry.IsArray() || entry.Size() != 3 || !entry[0].IsNumber() ||
            !entry[1].IsNumber() || !entry[2].IsString()) return false;
        const std::string_view kind = entry[2].GetString();
        const auto place = kind == "workshop-court" ? Place::Workshop :
                           kind == "clocktower-court" ? Place::Tower :
                           kind == "archive-court" ? Place::Archive :
                           kind == "stall" ? Place::Stall : Place::Home;
        _doors.push_back({{entry[0].GetFloat(), -entry[1].GetFloat()}, place});
    }

    KingdomArt::place(this, "town-ground", 0, -kingdom_layout::depth);
    _canal.init(this);
    if (!layout.HasMember("floating") || !layout["floating"].IsArray()) return false;
    for (const auto& row : layout["floating"].GetArray())
    {
        if (!row.IsArray() || row.Size() != 3 || !row[0].IsString() || !row[1].IsNumber() || !row[2].IsNumber())
            return false;
        _canal.addLily(this, row[0].GetString(), row[1].GetFloat(), row[2].GetFloat());
    }
    auto* props = Node::create();
    auto* streetSigns = Node::create();
    addChild(props, 1);
    // 地面光照在建筑之上、名牌之下。居民窗灯与泉心汇光只属于祈愿。
    // 各时段光图以城内原点为锚，图集已记录裁掉的城墙高度。
    _moon = KingdomArt::place(this, "home-moonlight", 0, 0, 2);
    _horizon = KingdomArt::place(this, "home-horizon", 0, 0, 2);
    _night = KingdomArt::place(this, "town-vigil", 0, -kingdom_layout::depth, 2);
    _night->setOpacity(0);
    _canal.initReflections(this);
    setPeriod(CityTime::Day);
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
        if (key == "workshop-court")
        {
            _workshop = building(Kind::Workshop);
            _air.chimney(props, x - 46 * scale, -y + 151 * scale, scale, order);
        }
        else if (key == "clocktower-court") _tower = building(Kind::OathTower);
        else if (key == "archive-court") _archive = building(Kind::Academy);
        else
        {
            const auto frame = key.substr(0,6) == "banner" ? "street-pole" : key;
            auto* sprite = KingdomArt::place(props, frame, x, -y, order);
            sprite->setScale(sprite->getScale() * scale);
            _air.attach(props, sprite, key, scale, order);
            if (key == "fountain")
            {
                _fountain = CityFountain::create();
                addChild(_fountain, 2);
                _fountain->setPosition(sprite->getPosition());
                _fountain->setScale(scale);
            }
        }
    }
    _street.init(props, this);
    return _workshop && _tower && _archive && _fountain;
}

void KingdomDistrict::advanceStreet(float dt, CityTime period, float greetingTime)
{
    _street.advance(dt, period, greetingTime, night());
}

void KingdomDistrict::sampleEnvironment(float elapsed, CityTime period)
{
    _air.sample(elapsed, period, night());
    _canal.sample(elapsed, period, night());
    _tower->samplePennant(elapsed);
    _fountain->sample(elapsed, period, night());
}

void KingdomDistrict::setPeriod(CityTime period)
{
    const bool dawn = period == CityTime::Dawn;
    _moon->setVisible(period == CityTime::Night);
    if (dawn || period == CityTime::Dusk)
        KingdomArt::frame(_horizon, dawn ? "home-dawn" : "home-horizon");
    _horizon->setVisible(dawn || period == CityTime::Dusk);
    _horizon->setColor(dawn ? Color3B(242,212,255) : Color3B::WHITE);
    _sunlight = dawn ? 167 : 216;
    setNight(night());
    switch (period)
    {
    case CityTime::Day:   _stone = Color3B::WHITE; break;
    case CityTime::Dawn:  _stone = Color3B(255,218,213); break;
    case CityTime::Dusk:  _stone = Color3B(255,194,144); break;
    case CityTime::Night: _stone = Color3B(125,151,203); break;
    }
}

void KingdomDistrict::setNight(uint8_t value)
{
    _night->setOpacity(value);
    _moon->setOpacity(255 - value);
    _horizon->setOpacity(_sunlight * (255 - value) / 255);
}

Color3B KingdomDistrict::wallTint() const
{
    const auto mix = [v = night()](int base, int prayer) {
        return uint8_t(base + (prayer - base) * v / 255);
    };
    return {mix(_stone.r,139), mix(_stone.g,153), mix(_stone.b,191)};
}
