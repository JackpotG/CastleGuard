#pragma once

#if defined(__EMSCRIPTEN__)
#include "platform/RenderViewImpl.h"
#include <emscripten/html5.h>

// Axmol 2.11.5 的 Web 入口把 touchend / touchcancel 中仍按住的手指也交给了释放逻辑。
// 仅替换触屏的这两个回调，保留引擎的坐标换算、触点编号和鼠标路径。
class WebRenderView final : public ax::RenderViewImpl
{
public:
    bool init(const ax::Rect& rect)
    {
        if (!initWithRect("CastleGuard", rect, 1.f, false)) return false;
        if (_isTouchDevice)
        {
            removeReleaseCallbacks();
            emscripten_set_touchend_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, true, releaseTouches);
            emscripten_set_touchcancel_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, this, true, releaseTouches);
        }
        return true;
    }

    ~WebRenderView() override
    {
        if (_isTouchDevice) removeReleaseCallbacks();
    }

private:
    static void removeReleaseCallbacks()
    {
        emscripten_set_touchend_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, nullptr);
        emscripten_set_touchcancel_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, true, nullptr);
    }

    static bool releaseTouches(int type, const EmscriptenTouchEvent* event, void* context)
    {
        auto& view = *static_cast<WebRenderView*>(context);
        // Emscripten 合并了 touches 与 changedTouches，只有后者在本次结束。
        EmscriptenTouchEvent ended = *event;
        ended.numTouches = 0;
        for (int i = 0; i < event->numTouches; ++i)
            if (event->touches[i].isChanged)
                ended.touches[ended.numTouches++] = event->touches[i];
        if (ended.numTouches) view.onWebTouchCallback(type, &ended);
        // 引擎在一次抬手后会关闭整组拖动。剩余的手指仍要能移动。
        view._captured = ended.numTouches < event->numTouches;
        return false;
    }
};
#endif
