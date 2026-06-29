#pragma once

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <ld2410.h>
#include "pinout.h"
#include "config.h"

// ============================================================
// Module đọc toàn bộ cảm biến: MQ-2, DS18B20, LD2410B
// ============================================================

struct SensorData {
    float temperature;  // Độ C. -999.0f nếu lỗi cảm biến
    int gas;            // Giá trị ADC sau Moving Average (0–4095)
    bool gasLeak;       // true nếu gas vượt ngưỡng GAS_THRESHOLD
    bool presence;      // true nếu radar phát hiện có người
};

class SensorManager {
public:
    SensorManager();

    // Khởi tạo tất cả cảm biến. Gọi một lần trong setup().
    void begin();

    // Cập nhật tất cả cảm biến theo chu kỳ millis(). Gọi mỗi vòng loop().
    void update();

    // Trả về bản sao SensorData mới nhất (thread-safe với single-core)
    SensorData getData() const;

    // Kiểm tra DS18B20 có hoạt động không
    bool isTemperatureSensorOk() const;

    // Kiểm tra radar LD2410 có phản hồi không
    bool isRadarOk() const;

private:
    // --- MQ-2 ---
    void readGas();
    int _gasBuffer[MOVING_AVG_SIZE];
    int _gasBufferIndex;
    long _gasSum;
    bool _gasBufferFull;
    unsigned long _lastGasRead;

    // --- DS18B20 ---
    void readTemperature();
    bool _tempSensorOk;
    unsigned long _lastTempRead;
    OneWire _oneWire;
    DallasTemperature _tempSensor;

    // --- LD2410B ---
    void readRadar();
    bool _radarOk;
    unsigned long _lastRadarRead;
    ld2410 _radar;

    // Dữ liệu nội bộ
    SensorData _data;
};
