#include "SensorManager.h"

SensorManager::SensorManager() : _oneWire(DS18B20_PIN), _tempSensor(&_oneWire) {
    _gasBufferIndex = 0;
    _gasSum = 0;
    _gasBufferFull = false;
    _tempSensorOk = false;
    _radarOk = false;
    _lastGasRead = 0;
    _lastTempRead = 0;
    _lastRadarRead = 0;

    memset(_gasBuffer, 0, sizeof(_gasBuffer));

    _data = {0.0f, 0, false, false};
}

// ─────────────────────────────────────────────────────────────
// begin() — Khởi tạo tất cả cảm biến
// ─────────────────────────────────────────────────────────────
void SensorManager::begin() {
    Serial.println("[Sensor] Khởi tạo SensorManager...");

    // --- MQ-2: ADC ---
    // GPIO34 là input-only, không cần pinMode
    analogReadResolution(12);        // 0–4095
    analogSetAttenuation(ADC_11db);  // Dải 0–3.3V
    Serial.println("[Sensor] MQ-2 sẵn sàng.");

    // --- DS18B20 ---
    _tempSensor.begin();
    int deviceCount = _tempSensor.getDeviceCount();
    if (deviceCount > 0) {
        _tempSensorOk = true;
        _tempSensor.setResolution(12);  // Độ phân giải 12-bit (0.0625°C)
        _tempSensor.setWaitForConversion(false);  // Non-blocking
        _tempSensor.requestTemperatures();        // Gửi lệnh đo đầu tiên
        Serial.printf("[Sensor] DS18B20 tìm thấy %d thiết bị.\n", deviceCount);
    } else {
        _tempSensorOk = false;
        Serial.println("[Sensor] CẢNH BÁO: Không tìm thấy DS18B20!");
    }

    // --- LD2410B (UART2) ---
    Serial2.begin(256000, SERIAL_8N1, LD2410_RX, LD2410_TX);
    if (_radar.begin(Serial2, true)) {
        _radarOk = true;
        Serial.println("[Sensor] LD2410B sẵn sàng.");
    } else {
        _radarOk = false;
        Serial.println("[Sensor] CẢNH BÁO: Không tìm thấy LD2410B!");
    }

    Serial.println("[Sensor] Khởi tạo xong.");
}

// ─────────────────────────────────────────────────────────────
// update() — Đọc cảm biến theo chu kỳ, KHÔNG dùng delay()
// ─────────────────────────────────────────────────────────────
void SensorManager::update() {
    unsigned long now = millis();

    if (now - _lastGasRead >= GAS_READ_INTERVAL_MS) {
        _lastGasRead = now;
        readGas();
    }

    if (now - _lastTempRead >= TEMP_READ_INTERVAL_MS) {
        _lastTempRead = now;
        readTemperature();
    }

    if (now - _lastRadarRead >= RADAR_READ_INTERVAL_MS) {
        _lastRadarRead = now;
        readRadar();
    }
}

// ─────────────────────────────────────────────────────────────
// readGas() — ADC + Moving Average + Gas Leak Detection
// ─────────────────────────────────────────────────────────────
void SensorManager::readGas() {
    int raw = analogRead(MQ2_PIN);

    // Loại mẫu cũ ra khỏi sum
    _gasSum -= _gasBuffer[_gasBufferIndex];

    // Thêm mẫu mới
    _gasBuffer[_gasBufferIndex] = raw;
    _gasSum += raw;

    _gasBufferIndex = (_gasBufferIndex + 1) % MOVING_AVG_SIZE;

    if (_gasBufferIndex == 0) _gasBufferFull = true;

    int count = _gasBufferFull ? MOVING_AVG_SIZE : _gasBufferIndex;
    if (count == 0) count = 1;  // Tránh chia 0

    int avg = (int)(_gasSum / count);

    _data.gas = avg;
    _data.gasLeak = (avg >= GAS_THRESHOLD);
}

// ─────────────────────────────────────────────────────────────
// readTemperature() — DS18B20 với kiểm tra CRC và lỗi
// ─────────────────────────────────────────────────────────────
void SensorManager::readTemperature() {
    if (!_tempSensorOk) {
        _data.temperature = -999.0f;
        return;
    }

    // Đọc kết quả đo từ lần requestTemperatures() trước
    float temp = _tempSensor.getTempCByIndex(0);

    if (temp == DEVICE_DISCONNECTED_C || temp == 85.0f) {
        // 85.0°C là giá trị mặc định khi DS18B20 chưa đo xong hoặc lỗi CRC
        Serial.println("[Sensor] DS18B20 lỗi hoặc chưa sẵn sàng.");
        _data.temperature = -999.0f;
    } else {
        _data.temperature = temp;
    }

    // Gửi lệnh đo tiếp cho chu kỳ sau
    _tempSensor.requestTemperatures();
}

// ─────────────────────────────────────────────────────────────
// readRadar() — LD2410B Presence Detection
// ─────────────────────────────────────────────────────────────
void SensorManager::readRadar() {
    if (!_radarOk) {
        _data.presence = false;
        return;
    }

    _radar.read();  // Cập nhật dữ liệu từ UART

    bool movingTarget = _radar.movingTargetDetected();
    bool stationaryTarget = _radar.stationaryTargetDetected();

    // Có người = có mục tiêu di chuyển HOẶC đứng yên
    _data.presence = (movingTarget || stationaryTarget);
}

// ─────────────────────────────────────────────────────────────
// getData() — Trả về SensorData
// ─────────────────────────────────────────────────────────────
SensorData SensorManager::getData() const {
    return _data;
}

bool SensorManager::isTemperatureSensorOk() const {
    return _tempSensorOk;
}

bool SensorManager::isRadarOk() const {
    return _radarOk;
}
