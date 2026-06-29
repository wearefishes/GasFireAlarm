#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include "SensorManager.h"
#include "AlarmManager.h"
#include "config.h"

struct RemoteCommand {
    bool resetAlarm;
    bool alarmEnabled;
    int gasThreshold;
    float fireThreshold;
    int cooldownTime;
    bool hasNewThreshold;

    bool testModeActive;
    SensorData testData;
};

class FirebaseManager {
public:
    FirebaseManager();

    void begin();
    void reconnect();

    // Upload dữ liệu lên Firebase
    void upload(const SensorData& sensorData, const AlarmManager& alarm);

    // download() đọc Firebase theo chu kỳ và lưu vào _lastCmd.
    // Luôn trả về _lastCmd — kể cả khi chưa đến chu kỳ đọc mới.
    // Nhờ vậy main.cpp luôn có dữ liệu mới nhất, không bao giờ nhận giá trị
    // rỗng.
    RemoteCommand download();

    void clearReset();
    void setEnableState(bool enabled);

    bool isWifiConnected() const;
    bool isFirebaseReady() const;

private:
    void connectWiFi();

    FirebaseData _fbdo;
    FirebaseAuth _auth;
    FirebaseConfig _config;

    // Lưu kết quả download cuối cùng — đây là fix chính
    RemoteCommand _lastCmd;

    unsigned long _lastUpload;
    unsigned long _lastDownload;
    unsigned long _lastReconnect;

    bool _firebaseReady;
};
