# Feature System (White Bot v4)

## Mục tiêu
Thay thế hàng loạt `if (g.xxx)` / `if (Global::get().frameStepper)` bằng hệ thống đăng ký feature rõ ràng.

## Cách hoạt động

1. Mỗi tính năng kế thừa `Feature`.
2. Tự đăng ký bằng macro `REGISTER_FEATURE(ClassName);` ở cuối file `.cpp`.
3. `FeatureManager` giữ danh sách và broadcast event.
4. Các hook trung tâm (`GameHooks.cpp`) chỉ gọi Manager, **không** chứa if-else theo từng feature.

## Tạo feature mới

```cpp
// MyCoolFeature.hpp
#pragma once
#include "Feature.hpp"

class MyCoolFeature : public Feature {
public:
    std::string_view id() const override { return "my-cool"; }
    std::string_view name() const override { return "My Cool Feature"; }
    FeatureCategory category() const override { return FeatureCategory::Utility; }

    void onEnable() override { /* ... */ }
    void onProcessCommands(GJBaseGameLayer* layer, int frame) override {
        // logic mỗi frame
    }
};
```

```cpp
// MyCoolFeature.cpp
#include "MyCoolFeature.hpp"
#include "FeatureManager.hpp"

void MyCoolFeature::onEnable() {
    log::info("MyCoolFeature enabled");
}

REGISTER_FEATURE(MyCoolFeature);
```

## Bật / tắt từ UI hoặc keybind

```cpp
FeatureManager::get().setEnabled("frame-stepper", true);
FeatureManager::get().toggle("autoclicker");

if (FeatureManager::get().isEnabled("layout-mode")) {
    // ...
}

// Lấy typed pointer nếu cần gọi API riêng
if (auto* fs = FeatureManager::get().getAs<FrameStepperFeature>("frame-stepper")) {
    fs->stepForward(5);
}
```

## Các event hiện có

| Event                    | Khi nào được gọi              |
|--------------------------|-------------------------------|
| `onRegister`             | Ngay khi register             |
| `onInit`                 | Sau khi tất cả feature đã register |
| `onEnable` / `onDisable` | Khi bật/tắt                   |
| `onUpdate(dt)`           | Mỗi frame (chỉ feature đang bật) |
| `onPlayLayerInit`        | Vào level                     |
| `onPlayLayerReset`       | Reset level                   |
| `onPlayLayerQuit`        | Thoát level                   |
| `onPlayLayerPause`       | Pause                         |
| `onProcessCommands`      | Mỗi physics tick              |
| `onHandleButton`         | Khi có input button           |
| `onPauseLayer`           | Mở pause menu                 |
| `onEditorInit`           | Vào editor                    |

## Category

- `Core` – hệ thống cốt lõi (không nên tắt)
- `Bot` – macro / replay related
- `Practice` – frame stepper, practice tools
- `Visual` – trajectory, layout mode, noclip tint…
- `Input` – autoclicker, swift click…
- `Render` – renderer related
- `Utility` – còn lại

## Lưu ý khi migrate từ v3

- Xóa dần các bool trong `Global` (`frameStepper`, `autoclicker`, `layoutMode`…).
- Logic cũ nằm trong `$modify` → chuyển vào method tương ứng của Feature.
- Keybind và setting vẫn có thể nằm trong `registerKeybinds()` / `registerSettings()` của từng feature.
