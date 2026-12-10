#include "App/AtlasBakeExperiment.h"

#if CG_ATLAS_EXPERIMENT

#include "UI/ProgressionIcons.h"
#include "rapidjson/document.h"
#include "renderer/backend/DriverBase.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>

using namespace ax;

namespace
{
constexpr int ATLAS_SIZE = 1024;
constexpr float BAKE_SCALE = 2.0f;  // 烘焙分辨率为逻辑尺寸的 2 倍，显示时缩小到 0.5
constexpr float MONSTER_R = 11.0f;  // 与 MainScene 的默认体型半径一致
constexpr int ISOLATED_ROUTES = 6;  // DrawNode、读回路线 B、直取路线 A 的四种取样/翻转组合
constexpr int STRESS_WARMUP = 15;
constexpr int STRESS_MEASURE = 120;

// 渲染纹理的行序随图形后端而不同：OpenGL/WebGL 自下而上存放（引擎在 GL 下给 RenderTexture 的精灵
// 加了垂直翻转），Metal 自上而下存放。直接取渲染纹理做图集（路线 A）必须按后端区分取样和翻转。
#if defined(AX_USE_GL)
constexpr bool RT_BOTTOM_UP = true;
#else
constexpr bool RT_BOTTOM_UP = false;
#endif

struct DiffStat
{
    double meanAbs = 0;   // RGB 三通道平均绝对差，0~255
    double pctOver32 = 0; // 任一通道差超过 32 的像素占比，%
};

// 读回的图像是否有内容：背景色非零，整张全零说明读回没有真正取到像素
bool hasPixels(Image* image)
{
    if (!image || !image->getData())
        return false;
    const uint8_t* data = image->getData();
    const ssize_t length = image->getDataLen();
    for (ssize_t i = 0; i < length; i += 97)
        if (data[i] != 0)
            return true;
    return false;
}

DiffStat diffRegion(Image* a, Image* b, int x0, int y0, int x1, int y1)
{
    DiffStat stat;
    if (!a || !b || a->getWidth() != b->getWidth() || a->getHeight() != b->getHeight())
        return stat;
    const uint8_t* pa = a->getData();
    const uint8_t* pb = b->getData();
    const int width = a->getWidth();
    double sum = 0;
    long over = 0, pixels = 0;
    for (int y = y0; y < y1; ++y)
    {
        for (int x = x0; x < x1; ++x)
        {
            const size_t i = (static_cast<size_t>(y) * width + x) * 4;
            int worst = 0;
            for (int c = 0; c < 3; ++c)
            {
                const int d = std::abs(static_cast<int>(pa[i + c]) - static_cast<int>(pb[i + c]));
                sum += d;
                worst = std::max(worst, d);
            }
            over += worst > 32 ? 1 : 0;
            ++pixels;
        }
    }
    if (pixels > 0)
    {
        stat.meanAbs = sum / (3.0 * pixels);
        stat.pctOver32 = 100.0 * over / pixels;
    }
    return stat;
}

// ---- 与生产代码相同的图元（弓、箭、普通怪）----
// 弓和箭复制自 PlayerArcher，普通怪复制自 MainScene::applyMonsterSkin 的 Normal 分支，
// 因为这两处是私有实现；这里只用来烘焙与对比，不替换生产绘制。
void drawBow(DrawNode* bow)
{
    const Color4F outline(0.16f, 0.09f, 0.04f, 1.0f);
    const Color4F wood(0.72f, 0.40f, 0.14f, 1.0f);
    const Color4F highlight(0.94f, 0.68f, 0.26f, 1.0f);
    const Color4F stringColor(0.88f, 0.90f, 0.86f, 0.95f);
    const Vec2 leftTip(-36.0f, 13.0f);
    const Vec2 leftMid(-23.0f, 23.0f);
    const Vec2 center(0.0f, 29.0f);
    const Vec2 rightMid(23.0f, 23.0f);
    const Vec2 rightTip(36.0f, 13.0f);
    bow->drawLine(leftTip, leftMid, outline, 9.0f);
    bow->drawLine(leftMid, center, outline, 9.0f);
    bow->drawLine(center, rightMid, outline, 9.0f);
    bow->drawLine(rightMid, rightTip, outline, 9.0f);
    bow->drawLine(leftTip, leftMid, wood, 5.0f);
    bow->drawLine(leftMid, center, highlight, 5.0f);
    bow->drawLine(center, rightMid, highlight, 5.0f);
    bow->drawLine(rightMid, rightTip, wood, 5.0f);
    bow->drawLine(leftTip, rightTip, stringColor, 2.0f);
    bow->drawSolidRect(Vec2(-5.0f, 23.0f), Vec2(5.0f, 35.0f), Color4F(0.24f, 0.14f, 0.07f, 1.0f));
}

void drawArrow(DrawNode* node)
{
    node->drawSolidRect(Vec2(-12, -1.5f), Vec2(8, 1.5f), Color4F(0.85f, 0.72f, 0.40f, 1.0f));
    node->drawSolidTriangle(Vec2(8, 4.5f), Vec2(8, -4.5f), Vec2(18, 0), Color4F(0.92f, 0.90f, 0.85f, 1.0f),
                            Color4F(0.92f, 0.90f, 0.85f, 1.0f));
}

void drawMonster(DrawNode* node)
{
    const float r = MONSTER_R;
    const Color4F body(0.72f, 0.22f, 0.18f, 1.0f);
    const Color4F horn(0.50f, 0.12f, 0.10f, 1.0f);
    node->drawSolidCircle(Vec2(0, r), r, 0.0f, 20, body);
    node->drawSolidTriangle(Vec2(-r * 0.7f, r * 1.7f), Vec2(-r * 0.2f, r * 1.8f), Vec2(-r * 0.5f, r * 2.3f), horn,
                            horn);
    node->drawSolidTriangle(Vec2(r * 0.7f, r * 1.7f), Vec2(r * 0.2f, r * 1.8f), Vec2(r * 0.5f, r * 2.3f), horn, horn);
    node->drawSolidCircle(Vec2(-5, r + 3), 2.5f, 0.0f, 8, Color4F::WHITE);
    node->drawSolidCircle(Vec2(5, r + 3), 2.5f, 0.0f, 8, Color4F::WHITE);
}

void drawHpBar(DrawNode* node)
{
    node->drawSolidRect(Vec2(-9, 0), Vec2(9, 3), Color4F(0.2f, 0.85f, 0.3f, 1.0f));
}

std::vector<std::string> loadIconIds()
{
    std::vector<std::string> ids;
    rapidjson::Document doc;
    doc.Parse(FileUtils::getInstance()->getStringFromFile("config/progression-icons.json").c_str());
    if (doc.HasParseError() || !doc.IsObject() || !doc.HasMember("icons"))
        return ids;
    for (const auto& icon : doc["icons"].GetArray())
        ids.emplace_back(icon["id"].GetString());
    return ids;
}

struct Entry
{
    std::string name;
    int cellW = 0;
    int cellH = 0;
    Vec2 pivot;  // 逻辑原点在格子里的位置，单位像素，自格子左下角起
    std::function<void(DrawNode*)> draw;
    int x = 0;  // 格子左下角在图集里的位置（自图集左下角起）
    int y = 0;
};

enum class Mode
{
    DrawNodes,
    SpritesBatched,
    SpritesInterleaved,
};

const char* modeName(Mode mode)
{
    switch (mode)
    {
    case Mode::DrawNodes: return "DrawNode";
    case Mode::SpritesBatched: return "Sprite(atlas)";
    case Mode::SpritesInterleaved: return "Sprite(atlas)+DrawNode interleaved";
    }
    return "";
}

struct StressResult
{
    Mode mode;
    int count = 0;
    double cpuMs = 0;
    double batches = 0;
    double vertices = 0;
    double fps = 0;
};

struct Sample
{
    double cpuMs = 0;
    double batches = 0;
    double vertices = 0;
    double dt = 0;
};

class Experiment : public Node
{
public:
    CREATE_FUNC(Experiment);

    bool init() override
    {
        if (!Node::init())
            return false;
        scheduleUpdate();
        return true;
    }

    void onEnter() override
    {
        Node::onEnter();
        auto* dispatcher = _director->getEventDispatcher();
        _listeners.push_back(dispatcher->addCustomEventListener(Director::EVENT_BEFORE_UPDATE, [this](EventCustom*) {
            _frameStart = std::chrono::steady_clock::now();
        }));
        _listeners.push_back(dispatcher->addCustomEventListener(Director::EVENT_AFTER_DRAW, [this](EventCustom*) {
            if (!_measuring)
                return;
            auto* renderer = _director->getRenderer();
            Sample s;
            s.cpuMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - _frameStart).count();
            s.batches = static_cast<double>(renderer->getDrawnBatches());
            s.vertices = static_cast<double>(renderer->getDrawnVertices());
            s.dt = _director->getDeltaTime();
            _samples.push_back(s);
        }));
    }

    void onExit() override
    {
        for (auto* listener : _listeners)
            _director->getEventDispatcher()->removeEventListener(listener);
        _listeners.clear();
        Node::onExit();
    }

    void update(float) override
    {
        switch (_phase)
        {
        case Phase::Bake:
            logEnvironment();
            bake();
            _phase = Phase::WaitBake;
            break;
        case Phase::WaitBake:
            if (_readbackImage && _savedAtlas)
            {
                buildFrames();
                renderIsolated();
                _phase = Phase::WaitIsolated;
            }
            break;
        case Phase::WaitIsolated:
            if (_isolatedDone == ISOLATED_ROUTES)
            {
                computeFidelity();
                _phase = Phase::Compare;
            }
            break;
        case Phase::Compare:
            renderCompare();
            _phase = Phase::WaitCompare;
            break;
        case Phase::WaitCompare:
            if (_compareSaved)
            {
                startStress();
                _phase = Phase::Stress;
            }
            break;
        case Phase::Stress:
            stepStress();
            break;
        case Phase::Report:
            report();
            _phase = Phase::Idle;
            break;
        case Phase::Idle:
            break;
        }
    }

private:
    enum class Phase
    {
        Bake,
        WaitBake,
        Compare,
        WaitCompare,
        WaitIsolated,
        Stress,
        Report,
        Idle
    };

    // ---------------------------------------------------------------- 环境与日志
    void logEnvironment()
    {
        auto* driver = backend::DriverBase::getInstance();
        _env = std::string("vendor=") + driver->getVendor() + "; renderer=" + driver->getRenderer() +
               "; version=" + driver->getVersion();
        AXLOGI("[AtlasExp] {}", _env);
        AXLOGI("[AtlasExp] writable path: {}", FileUtils::getInstance()->getWritablePath());
    }

    // ---------------------------------------------------------------- 烘焙
    void buildEntries()
    {
        for (const auto& id : loadIconIds())
        {
            Entry e;
            e.name = "icon/" + id;
            e.cellW = e.cellH = 128;
            e.pivot = Vec2(64, 64);
            e.draw = [id](DrawNode* node) { ProgressionIcons::draw(node, id, "", "", 29.0f, 1.0f); };
            _entries.push_back(e);
        }
        _iconCount = static_cast<int>(_entries.size());
        // 弓：逻辑坐标 x∈[-48,48]，y∈[-12,52]，原点在格子内 (96,24) 像素
        _entries.push_back({"bow", 192, 128, Vec2(96, 24), drawBow});
        _entries.push_back({"arrow", 80, 32, Vec2(30, 16), drawArrow});
        _entries.push_back({"monster", 48, 64, Vec2(24, 6), drawMonster});

        // 简单分层摆放：从左到右，装不下就换行，行高取该行最高的格子
        int cx = 0, cy = 0, rowH = 0;
        for (auto& e : _entries)
        {
            if (cx + e.cellW > ATLAS_SIZE)
            {
                cx = 0;
                cy += rowH;
                rowH = 0;
            }
            e.x = cx;
            e.y = cy;
            cx += e.cellW;
            rowH = std::max(rowH, e.cellH);
        }
        _atlasUsedHeight = cy + rowH;
    }

    void bake()
    {
        buildEntries();
        AXLOGI("[AtlasExp] entries={} (icons={}), atlas {}x{}, used height {}", _entries.size(), _iconCount,
               ATLAS_SIZE, ATLAS_SIZE, _atlasUsedHeight);
        auto* renderer = _director->getRenderer();
        _rt = RenderTexture::create(ATLAS_SIZE, ATLAS_SIZE, backend::PixelFormat::RGBA8);
        _rt->retain();
        _rt->beginWithClear(0, 0, 0, 0);
        for (auto& e : _entries)
        {
            auto* node = DrawNode::create();
            e.draw(node);
            node->setScale(BAKE_SCALE);
            node->setPosition(Vec2(e.x + e.pivot.x, e.y + e.pivot.y));
            node->retain();
            _bakeNodes.push_back(node);
            node->visit(renderer, Mat4::IDENTITY, 0);
        }
        _rt->end();

        // 路线 B：读回 CPU 图像，再上传为普通纹理——等价于“离线导出 PNG 再加载”
        _rt->newImage([this](RefPtr<Image> image) {
            _readbackImage = image;
            AXLOGI("[AtlasExp] readback image {}x{} premultiplied={}", image->getWidth(), image->getHeight(),
                   image->hasPremultipliedAlpha());
        });
        // 同时把图集导出成 PNG，供肉眼检查和离线管线使用
        _rt->saveToFileAsNonPMA("atlas-experiment-atlas.png", Image::Format::PNG, true,
                                [this](RenderTexture*, std::string_view path) {
                                    _savedAtlas = true;
                                    AXLOGI("[AtlasExp] atlas exported: {}", path);
                                });
    }

    void buildFrames()
    {
        for (auto* node : _bakeNodes)
            node->release();
        _bakeNodes.clear();

        // 路线 B：读回的图像 → 普通纹理，行序为图像行序（自上而下）
        _texB = new Texture2D();
        _texB->initWithImage(_readbackImage.get());
        const float pixelRatio = static_cast<float>(_readbackImage->getWidth()) / ATLAS_SIZE;
        // 路线 A：直接使用渲染目标的纹理，不经过 CPU
        _texA = _rt->getSprite()->getTexture();

        for (const auto& e : _entries)
        {
            const float w = static_cast<float>(e.cellW) * pixelRatio;
            const float h = static_cast<float>(e.cellH) * pixelRatio;
            const float x = static_cast<float>(e.x) * pixelRatio;
            const float yFromTop = (ATLAS_SIZE - e.y - e.cellH) * pixelRatio;
            const float yFromBottom = static_cast<float>(e.y) * pixelRatio;
            auto* cache = SpriteFrameCache::getInstance();
            cache->addSpriteFrame(SpriteFrame::createWithTexture(_texB, Rect(x, yFromTop, w, h)), "B/" + e.name);
            // 路线 A 的行序约定因后端而异，四种组合都登记（bit0：从下往上取样，bit1：垂直翻转显示），
            // 之后用像素差自动选出与 DrawNode 最接近的一种
            for (int mode = 0; mode < 4; ++mode)
                cache->addSpriteFrame(
                    SpriteFrame::createWithTexture(_texA, Rect(x, (mode & 1) ? yFromBottom : yFromTop, w, h)),
                    "A" + std::to_string(mode) + "/" + e.name);
        }
        AXLOGI("[AtlasExp] frames registered: {} per route", _entries.size());
    }

    const Entry& entry(const std::string& name) const
    {
        for (const auto& e : _entries)
            if (e.name == name)
                return e;
        return _entries.front();
    }

    // route: 'B'（读回后上传）、'A'（直取渲染纹理，用自动选出的最佳组合）、'0'~'3'（指定 A 的组合）
    Sprite* makeSprite(char route, const std::string& name)
    {
        const auto& e = entry(name);
        std::string frame = "B/" + name;
        bool flip = false;
        if (route != 'B')
        {
            const int mode = route == 'A' ? _bestA : route - '0';
            frame = "A" + std::to_string(mode) + "/" + name;
            flip = (mode & 2) != 0;
        }
        auto* sprite = Sprite::createWithSpriteFrameName(frame);
        sprite->setAnchorPoint(Vec2(e.pivot.x / e.cellW, e.pivot.y / e.cellH));
        sprite->setScale(1.0f / BAKE_SCALE);
        sprite->setFlippedY(flip);
        return sprite;
    }

    // ---------------------------------------------------------------- 外观与动画对比
    // 与 PlayerArcher 的结构一致：weapon(旋转) → visual(发射缩放) → 外观
    Node* makeBow(char route, float rotation, const Vec2& scale, bool track)
    {
        auto* weapon = Node::create();
        auto* visual = Node::create();
        if (route == 'D')
        {
            auto* art = DrawNode::create();
            drawBow(art);
            visual->addChild(art);
        }
        else
        {
            visual->addChild(makeSprite(route, "bow"));
        }
        weapon->addChild(visual);
        weapon->setRotation(rotation);
        visual->setScale(scale.x, scale.y);
        if (track)
            _bowVisuals.push_back(visual);
        return weapon;
    }

    static Action* fireAction()
    {
        // 与 PlayerArcher::animateFire 相同的参数
        return Sequence::create(ScaleTo::create(0.055f, 0.94f, 1.10f), ScaleTo::create(0.105f, 1.0f, 1.0f), nullptr);
    }

    // 把一条路线的全部内容放进 root，slot（0~2）决定它在对比图里占的列和行。
    // 路线：'D' = DrawNode，'B' = 读回后上传的图集，'A' = 直取渲染纹理的图集。
    void addRouteContent(Node* root, char route, int slot, bool track)
    {
        const auto ids = loadIconIds();
        const float top = 1280.0f - 36.0f;

        // 图标网格：34 个养成图标，每列 4 个
        for (size_t i = 0; i < ids.size(); ++i)
        {
            Node* icon = nullptr;
            if (route == 'D')
            {
                auto* art = DrawNode::create();
                ProgressionIcons::draw(art, ids[i], "", "", 29.0f, 1.0f);
                icon = art;
            }
            else
            {
                icon = makeSprite(route, "icon/" + ids[i]);
            }
            icon->setPosition(Vec2(30.0f + slot * 240.0f + (i % 4) * 60.0f, top - 30.0f - static_cast<float>(i / 4) * 60.0f));
            root->addChild(icon);
        }

        // 弓的六个姿态（旋转 × 发射缩放）
        struct Pose
        {
            float rotation;
            Vec2 scale;
        };
        const Pose poses[6] = {{0, Vec2(1, 1)},       {0, Vec2(1.14f, 0.82f)},  {0, Vec2(0.94f, 1.10f)},
                               {35, Vec2(1, 1)},      {35, Vec2(1.14f, 0.82f)}, {-35, Vec2(0.94f, 1.10f)}};
        for (int i = 0; i < 6; ++i)
        {
            auto* bow = makeBow(route, poses[i].rotation, poses[i].scale, track);
            bow->setPosition(Vec2(60.0f + i * 120.0f, 640.0f - slot * 110.0f));
            root->addChild(bow);
        }

        // 普通怪与箭，1 倍和 3 倍放大
        for (int zoom = 1; zoom <= 3; zoom += 2)
        {
            Node* monster = nullptr;
            Node* arrow = nullptr;
            if (route == 'D')
            {
                auto* a = DrawNode::create();
                drawMonster(a);
                monster = a;
                auto* b = DrawNode::create();
                drawArrow(b);
                arrow = b;
            }
            else
            {
                monster = makeSprite(route, "monster");
                arrow = makeSprite(route, "arrow");
            }
            const float baseX = 50.0f + slot * 240.0f + (zoom == 1 ? 0.0f : 90.0f);
            monster->setScale(monster->getScale() * zoom);
            monster->setPosition(Vec2(baseX, 190.0f));
            arrow->setScale(arrow->getScale() * zoom);
            arrow->setPosition(Vec2(baseX + 15.0f * zoom, 100.0f));
            root->addChild(monster);
            root->addChild(arrow);
        }
    }

    // 三条路线并排的对比图，导出成 PNG 供肉眼检查；留在屏幕上时弓会循环播放发射动画
    Node* buildCompareScene()
    {
        auto* root = Node::create();
        auto* title = Label::createWithSystemFont("DrawNode | Sprite B (readback) | Sprite A (direct RT)", "Arial", 18);
        title->setPosition(Vec2(360, 1262));
        root->addChild(title);
        const char routes[3] = {'D', 'B', 'A'};
        for (int slot = 0; slot < 3; ++slot)
            addRouteContent(root, routes[slot], slot, true);
        return root;
    }

    void renderCompare()
    {
        _compareRoot = buildCompareScene();
        _compareRoot->retain();
        _compareRt = RenderTexture::create(720, 1280, backend::PixelFormat::RGBA8);
        _compareRt->retain();
        _compareRt->beginWithClear(0.15f, 0.17f, 0.21f, 1.0f);
        _compareRoot->visit(_director->getRenderer(), Mat4::IDENTITY, 0);
        _compareRt->end();
        _compareRt->saveToFileAsNonPMA("atlas-experiment-compare.png", Image::Format::PNG, true,
                                       [this](RenderTexture*, std::string_view path) {
                                           _compareSaved = true;
                                           AXLOGI("[AtlasExp] comparison exported: {}", path);
                                       });
    }

    // 每条路线单独渲染一次（版式相同、只换实现），读回像素后和 DrawNode 版逐区域比较
    void renderIsolated()
    {
        const char routes[ISOLATED_ROUTES] = {'D', 'B', '0', '1', '2', '3'};
        for (int i = 0; i < ISOLATED_ROUTES; ++i)
        {
            auto* root = Node::create();
            root->retain();
            addRouteContent(root, routes[i], 0, false);
            auto* rt = RenderTexture::create(720, 1280, backend::PixelFormat::RGBA8);
            rt->retain();
            rt->beginWithClear(0.15f, 0.17f, 0.21f, 1.0f);
            root->visit(_director->getRenderer(), Mat4::IDENTITY, 0);
            rt->end();
            rt->newImage([this, i](RefPtr<Image> image) {
                _routeImage[i] = image;
                ++_isolatedDone;
            });
            _isolatedKeep.push_back(root);
            _isolatedKeep.push_back(rt);
        }
    }

    void computeFidelity()
    {
        for (auto* node : _isolatedKeep)
            node->release();
        _isolatedKeep.clear();
        _readbackUsable = hasPixels(_routeImage[0].get()) && hasPixels(_readbackImage.get());
        AXLOGI("[AtlasExp] render-target readback usable={}", _readbackUsable);
        if (!_readbackUsable)
        {
            // 读回不可用时既不能逐像素比较，路线 B 的图集也是空的；路线 A 退回按后端的预期组合
            _bestA = RT_BOTTOM_UP ? 3 : 2;
            AXLOGI("[AtlasExp] readback unavailable: route B and pixel diff skipped, route A uses hinted mode {}",
                   _bestA);
            return;
        }
        struct Region
        {
            const char* name;
            int x0, y0, x1, y1;  // 图像坐标，自上而下
        };
        const Region regions[3] = {{"icons", 0, 30, 240, 580},
                                   {"bows", 0, 585, 720, 700},
                                   {"monsters+arrows", 0, 1000, 240, 1210}};
        double bestDiff = 1e9;
        for (const auto& region : regions)
        {
            for (int route = 1; route < ISOLATED_ROUTES; ++route)
            {
                Fidelity f;
                f.region = region.name;
                f.route = route == 1 ? "B" : "A" + std::to_string(route - 2);
                f.stat = diffRegion(_routeImage[0].get(), _routeImage[route].get(), region.x0, region.y0, region.x1,
                                    region.y1);
                _fidelity.push_back(f);
                AXLOGI("[AtlasExp] fidelity {} DrawNode vs Sprite {}: mean abs diff {:.2f}/255, {:.2f}% pixels differ >32",
                       f.region, f.route, f.stat.meanAbs, f.stat.pctOver32);
                if (route >= 2 && std::string(region.name) == "icons" && f.stat.meanAbs < bestDiff)
                {
                    bestDiff = f.stat.meanAbs;
                    _bestA = route - 2;
                }
            }
        }
        AXLOGI("[AtlasExp] route A best mode {} (rect from {}, flipY={}); engine-hinted bottom-up={}", _bestA,
               (_bestA & 1) ? "bottom" : "top", (_bestA & 2) != 0, RT_BOTTOM_UP);
    }

    // ---------------------------------------------------------------- 压测
    void startStress()
    {
        for (int count : {100, 300, 600, 1200})
            for (Mode mode : {Mode::DrawNodes, Mode::SpritesBatched, Mode::SpritesInterleaved})
                _plan.push_back({mode, count});
        _planIndex = 0;
        _stressFrame = -1;
    }

    void buildEntities(Mode mode, int count)
    {
        _stressRoot = Node::create();
        addChild(_stressRoot);
        const auto size = _director->getVisibleSize();
        const auto origin = _director->getVisibleOrigin();
        uint32_t seed = 12345;
        const auto next = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        _entities.clear();
        for (int i = 0; i < count; ++i)
        {
            const Vec2 pos(origin.x + 20 + next() * (size.width - 40), origin.y + 20 + next() * (size.height - 60));
            Node* body = nullptr;
            if (mode == Mode::DrawNodes)
            {
                auto* art = DrawNode::create();
                drawMonster(art);
                body = art;
            }
            else
            {
                body = makeSprite('B', "monster");
            }
            body->setPosition(pos);
            _stressRoot->addChild(body);
            _entities.push_back({body, next() * 6.28f});
            if (mode == Mode::SpritesInterleaved)
            {
                auto* bar = DrawNode::create();
                drawHpBar(bar);
                bar->setPosition(pos + Vec2(0, 30));
                _stressRoot->addChild(bar);
            }
        }
    }

    void stepStress()
    {
        if (_planIndex >= _plan.size())
        {
            _measuring = false;
            _phase = Phase::Report;
            return;
        }
        const auto& step = _plan[_planIndex];
        if (_stressFrame < 0)
        {
            buildEntities(step.first, step.second);
            _samples.clear();
            _stressFrame = 0;
            return;
        }
        // 与怪物呼吸动画同类的每帧变换（缩放），两种实现走同一套更新
        const float t = static_cast<float>(_stressFrame) / 60.0f * 2.5f;
        const float baseScale = step.first == Mode::DrawNodes ? 1.0f : 1.0f / BAKE_SCALE;
        for (auto& entity : _entities)
        {
            const float p = entity.second + t;
            entity.first->setScale(baseScale * (1.0f + 0.04f * std::sin(p)), baseScale * (1.0f + 0.08f * std::sin(p + 3.14f)));
        }
        ++_stressFrame;
        _measuring = _stressFrame > STRESS_WARMUP;  // 预热帧不计入样本
        if (_stressFrame >= STRESS_WARMUP + STRESS_MEASURE)
        {
            _measuring = false;
            StressResult result;
            result.mode = step.first;
            result.count = step.second;
            const double n = static_cast<double>(_samples.size());
            for (const auto& s : _samples)
            {
                result.cpuMs += s.cpuMs / n;
                result.batches += s.batches / n;
                result.vertices += s.vertices / n;
                result.fps += (s.dt > 0 ? 1.0 / s.dt : 0.0) / n;
            }
            _results.push_back(result);
            AXLOGI("[AtlasExp] {} x{}: cpu {:.2f} ms/frame, {:.1f} batches, {:.0f} vertices, {:.1f} fps", modeName(result.mode),
                   result.count, result.cpuMs, result.batches, result.vertices, result.fps);
            _stressRoot->removeFromParent();
            _stressRoot = nullptr;
            ++_planIndex;
            _stressFrame = -1;
        }
    }

    // ---------------------------------------------------------------- 报告
    void report()
    {
        std::string json = "{\n  \"environment\": \"" + _env + "\",\n  \"readbackUsable\": " +
                           (_readbackUsable ? "true" : "false") + ",\n  \"routeAMode\": " + std::to_string(_bestA) +
                           ",\n  \"fidelity\": [\n";
        for (size_t i = 0; i < _fidelity.size(); ++i)
        {
            const auto& f = _fidelity[i];
            char line[256];
            std::snprintf(line, sizeof(line),
                          "    {\"region\": \"%s\", \"route\": \"%s\", \"meanAbsDiff\": %.3f, \"pctOver32\": %.3f}%s\n",
                          f.region, f.route.c_str(), f.stat.meanAbs, f.stat.pctOver32,
                          i + 1 < _fidelity.size() ? "," : "");
            json += line;
        }
        json += "  ],\n  \"results\": [\n";
        for (size_t i = 0; i < _results.size(); ++i)
        {
            const auto& r = _results[i];
            char line[256];
            std::snprintf(line, sizeof(line),
                          "    {\"mode\": \"%s\", \"count\": %d, \"cpuMsPerFrame\": %.3f, \"batches\": %.1f, "
                          "\"vertices\": %.0f, \"fps\": %.1f}%s\n",
                          modeName(r.mode), r.count, r.cpuMs, r.batches, r.vertices, r.fps,
                          i + 1 < _results.size() ? "," : "");
            json += line;
        }
        json += "  ]\n}\n";
        const auto path = FileUtils::getInstance()->getWritablePath() + "atlas-experiment-result.json";
        FileUtils::getInstance()->writeStringToFile(json, path);
        AXLOGI("[AtlasExp] result written: {}", path);
        AXLOGI("[AtlasExp] done");

        // 留下对比画面，并让两种弓循环播放同一段发射动画，便于肉眼对照
        addChild(_compareRoot);
        for (auto* visual : _bowVisuals)
            visual->runAction(RepeatForever::create(Sequence::create(DelayTime::create(0.6f), fireAction(), nullptr)));

#if (AX_TARGET_PLATFORM == AX_PLATFORM_MAC) || (AX_TARGET_PLATFORM == AX_PLATFORM_WIN32) || \
    (AX_TARGET_PLATFORM == AX_PLATFORM_LINUX)
        if (std::getenv("CG_ATLAS_EXPERIMENT_EXIT"))
            _director->end();
#endif
    }

    Phase _phase = Phase::Bake;
    std::string _env;
    std::vector<Entry> _entries;
    int _iconCount = 0;
    int _atlasUsedHeight = 0;
    RenderTexture* _rt = nullptr;
    RefPtr<Image> _readbackImage;
    Texture2D* _texA = nullptr;
    Texture2D* _texB = nullptr;
    std::vector<Node*> _bakeNodes;
    bool _savedAtlas = false;

    Node* _compareRoot = nullptr;
    RenderTexture* _compareRt = nullptr;
    bool _compareSaved = false;
    std::vector<Node*> _bowVisuals;
    struct Fidelity
    {
        const char* region = "";
        std::string route = "B";
        DiffStat stat;
    };
    int _bestA = 0;
    bool _readbackUsable = true;
    RefPtr<Image> _routeImage[ISOLATED_ROUTES];
    int _isolatedDone = 0;
    std::vector<Object*> _isolatedKeep;
    std::vector<Fidelity> _fidelity;

    std::vector<std::pair<Mode, int>> _plan;
    size_t _planIndex = 0;
    int _stressFrame = -1;
    Node* _stressRoot = nullptr;
    std::vector<std::pair<Node*, float>> _entities;
    std::vector<Sample> _samples;
    std::vector<StressResult> _results;
    bool _measuring = false;
    std::chrono::steady_clock::time_point _frameStart;
    std::vector<EventListenerCustom*> _listeners;
};
}  // namespace

ax::Scene* AtlasBakeExperiment::createScene()
{
    auto* scene = Scene::create();
    scene->addChild(Experiment::create());
    return scene;
}

#else

ax::Scene* AtlasBakeExperiment::createScene()
{
    return nullptr;
}

#endif
