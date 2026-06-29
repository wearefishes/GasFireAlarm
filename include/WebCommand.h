#pragma once

#include <Arduino.h>
#include "AlarmManager.h"
#include "config.h"

// ============================================================
// Module xử lý lệnh từ nút bấm vật lý (BUTTON_PIN)
// Dễ mở rộng thêm Web Server local hoặc MQTT sau này
// ============================================================

class WebCommand {
public:
    WebCommand();

    // Khởi tạo. Gọi một lần trong setup().
    void begin();

    // Kiểm tra nút bấm. Gọi mỗi loop().
    // Trả về true nếu có lệnh reset từ nút bấm vật lý.
    bool checkPhysicalReset();

private:
    bool _lastButtonState;
    unsigned long _debounceTime;

    static const unsigned long DEBOUNCE_MS = 50;
};
