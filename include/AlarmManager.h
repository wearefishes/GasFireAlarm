#pragma once

#include <Arduino.h>
#include "SensorManager.h"
#include "pinout.h"
#include "config.h"

// ============================================================
// ALARMMANAGER.H
// Module xử lý thuật toán cảnh báo và điều khiển relay
// ============================================================

enum class AlarmType {
    NONE,  // Không có cảnh báo
    GAS,   // Rò rỉ khí gas
    FIRE   // Cháy (nhiệt độ cao + không có người)
};

class AlarmManager {
public:
    AlarmManager();

    // Khởi tạo relay và LED. Gọi một lần trong setup().
    void begin();

    // Cập nhật thuật toán cảnh báo dựa trên SensorData.
    // Gọi mỗi vòng loop() sau sensor.update().
    void update(const SensorData& data);

    // Reset cảnh báo: tắt relay, xóa trạng thái.
    void reset();

    // Trả về true nếu đang có cảnh báo.
    bool isAlarm() const;

    // Trả về loại cảnh báo hiện tại.
    AlarmType getType() const;

    // Trả về chuỗi tên loại cảnh báo (dùng cho Firebase/Serial).
    const char* getTypeString() const;

    // Bật/tắt tính năng báo động (có thể điều khiển từ Firebase).
    void setEnabled(bool enabled);
    bool isEnabled() const;

    // Cập nhật ngưỡng từ xa (Firebase có thể ghi đè config.h).
    void setGasThreshold(int threshold);
    void setFireThreshold(float threshold);
    int getGasThreshold() const;
    float getFireThreshold() const;

private:
    void activateRelay();
    void deactivateRelay();

    AlarmType _alarmType;
    bool _alarmActive;
    bool _alarmEnabled;
    bool _relayState;

    // Bộ đếm thời gian xác nhận cháy
    bool _fireSuspected;
    unsigned long _fireStartTime;

    // Ngưỡng (có thể thay đổi từ Firebase)
    int _gasThreshold;
    float _fireThreshold;
};
