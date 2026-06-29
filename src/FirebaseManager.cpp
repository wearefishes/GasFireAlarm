#include "FirebaseManager.h"

FirebaseManager::FirebaseManager() {
    _lastUpload = 0;
    _lastDownload = 0;
    _lastReconnect = 0;
    _firebaseReady = false;

    // Khởi tạo _lastCmd với giá trị an toàn
    SensorData emptyData = {0.0f, 0, false, false};
    _lastCmd.resetAlarm = false;
    _lastCmd.alarmEnabled = true;
    _lastCmd.gasThreshold = 0;
    _lastCmd.fireThreshold = 0.0f;
    _lastCmd.cooldownTime = 5;
    _lastCmd.hasNewThreshold = false;
    _lastCmd.testModeActive = false;
    _lastCmd.testData = emptyData;
}

void FirebaseManager::begin() {
    Serial.println("[Firebase] Đang kết nối WiFi...");
    connectWiFi();

    if (!isWifiConnected()) {
        Serial.println("[Firebase] Không có WiFi. Bỏ qua khởi tạo Firebase.");
        return;
    }

    Serial.println("[Firebase] Đang khởi tạo Firebase...");

    _config.host = FIREBASE_HOST;
    _config.api_key = FIREBASE_API_KEY;
    _auth.user.email = FIREBASE_USER_EMAIL;
    _auth.user.password = FIREBASE_USER_PASSWORD;
    _config.timeout.serverResponse = 10 * 1000;

    Firebase.begin(&_config, &_auth);
    Firebase.reconnectWiFi(true);

    Serial.print("[Firebase] Đang xác thực");
    unsigned long timeout = millis();
    while (!Firebase.ready() && millis() - timeout < 10000) {
        Serial.print(".");
        delay(300);
    }
    Serial.println();

    if (Firebase.ready()) {
        _firebaseReady = true;
        Serial.println("[Firebase] Sẵn sàng.");
    } else {
        _firebaseReady = false;
        Serial.println("[Firebase] CẢNH BÁO: Không kết nối được Firebase!");
    }
}

void FirebaseManager::reconnect() {
    unsigned long now = millis();
    if (now - _lastReconnect < WIFI_RECONNECT_INTERVAL_MS) return;
    _lastReconnect = now;

    if (!isWifiConnected()) {
        Serial.println("[Firebase] WiFi mất kết nối. Đang kết nối lại...");
        connectWiFi();
    }

    _firebaseReady = Firebase.ready();
}

void FirebaseManager::upload(const SensorData& data,
                             const AlarmManager& alarmMgr) {
    if (!_firebaseReady) return;

    unsigned long now = millis();
    if (now - _lastUpload < FIREBASE_UPLOAD_INTERVAL_MS) return;
    _lastUpload = now;

    FirebaseJson json;
    json.set("gas/value", data.gas);
    json.set("gas/leak", data.gasLeak);
    json.set("presence/detected", data.presence);
    json.set("alarm/active", alarmMgr.isAlarm());
    json.set("alarm/source", alarmMgr.getTypeString());

    if (data.temperature > -998.0f)
        json.set("temperature/value", data.temperature);

    if (Firebase.RTDB.updateNode(&_fbdo, FB_PATH_ROOT, &json))
        Serial.printf(
            "[Firebase] Upload OK: Gas=%d Leak=%d Temp=%.1f Presence=%d "
            "Alarm=%s\n",
            data.gas,
            data.gasLeak,
            data.temperature,
            data.presence,
            alarmMgr.getTypeString());
    else
        Serial.printf("[Firebase] Upload lỗi: %s\n",
                      _fbdo.errorReason().c_str());
}

// ─────────────────────────────────────────────────────────────
// download() — Đọc Firebase theo chu kỳ, lưu vào _lastCmd.
// Luôn trả về _lastCmd dù có đọc mới hay không.
// ─────────────────────────────────────────────────────────────
RemoteCommand FirebaseManager::download() {
    // Xóa flag một lần dùng để không giữ mãi
    _lastCmd.resetAlarm = false;
    _lastCmd.hasNewThreshold = false;

    if (!_firebaseReady) return _lastCmd;

    unsigned long now = millis();
    if (now - _lastDownload < FIREBASE_DOWNLOAD_INTERVAL_MS) return _lastCmd;
    _lastDownload = now;

    if (Firebase.RTDB.getJSON(&_fbdo, FB_PATH_ROOT)) {
        FirebaseJson& result = _fbdo.jsonObject();
        FirebaseJsonData data;

        // Reset flag
        result.get(data, "control/reset");
        if (data.success) _lastCmd.resetAlarm = data.boolValue;

        // Enable/disable
        result.get(data, "control/enable");
        if (data.success && (data.type == "bool" || data.type == "boolean"))
            _lastCmd.alarmEnabled = data.boolValue;

        // Ngưỡng gas
        result.get(data, "setting/gasThreshold");
        if (data.success && data.intValue > 0) {
            _lastCmd.gasThreshold = data.intValue;
            _lastCmd.hasNewThreshold = true;
        }

        // Ngưỡng nhiệt độ
        result.get(data, "setting/fireThreshold");
        if (data.success && data.floatValue > 0.0f) {
            _lastCmd.fireThreshold = data.floatValue;
            _lastCmd.hasNewThreshold = true;
        }

        // Thời gian Cooldown
        result.get(data, "setting/cooldownTime");
        if (data.success && data.intValue > 0) {
            _lastCmd.cooldownTime = data.intValue;
            _lastCmd.hasNewThreshold = true;
        }

        // Test Mode — luôn cập nhật toàn bộ
        result.get(data, "testMode/active");
        if (data.success) _lastCmd.testModeActive = data.boolValue;

        if (_lastCmd.testModeActive) {
            result.get(data, "testMode/gas");
            if (data.success) _lastCmd.testData.gas = data.intValue;

            result.get(data, "testMode/temperature");
            if (data.success) _lastCmd.testData.temperature = data.floatValue;

            result.get(data, "testMode/presence");
            if (data.success) _lastCmd.testData.presence = data.boolValue;

            Serial.printf("[TestMode] Gas=%d Temp=%.1f Presence=%d\n",
                          _lastCmd.testData.gas,
                          _lastCmd.testData.temperature,
                          _lastCmd.testData.presence);
        }
    } else {
        Serial.printf("[Firebase] Download lỗi: %s\n",
                      _fbdo.errorReason().c_str());
    }

    return _lastCmd;
}

void FirebaseManager::clearReset() {
    Firebase.RTDB.setBool(&_fbdo, FB_PATH_CTRL_RESET, false);
    _lastCmd.resetAlarm = false;
}

void FirebaseManager::connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    unsigned long timeout = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - timeout < 15000) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED)
        Serial.printf("[Firebase] WiFi kết nối. IP: %s\n",
                      WiFi.localIP().toString().c_str());
    else
        Serial.println("[Firebase] CẢNH BÁO: WiFi thất bại!");
}

bool FirebaseManager::isWifiConnected() const {
    return WiFi.status() == WL_CONNECTED;
}
bool FirebaseManager::isFirebaseReady() const {
    return _firebaseReady;
}

void FirebaseManager::setEnableState(bool enabled) {
    if (!_firebaseReady) return;
    Firebase.RTDB.setBool(&_fbdo, FB_PATH_CTRL_ENABLE, enabled);
}
