#include <Arduino.h>
#include "SensorManager.h"
#include "AlarmManager.h"
#include "FirebaseManager.h"
#include "WebCommand.h"

SensorManager sensor;
AlarmManager alarmMgr;
FirebaseManager firebase;
WebCommand webCmd;

unsigned long cooldownStartTime = 0;
unsigned long cooldownDuration = 5 * 60 * 1000;
bool isCooldownActive = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n========================================");
    Serial.println("  GasFireAlarm - ESP32 DevKit 32D");
    Serial.println("========================================\n");

    sensor.begin();
    alarmMgr.begin();
    webCmd.begin();
    firebase.begin();

    Serial.println("\n[Main] Hệ thống sẵn sàng. Bắt đầu vòng lặp.\n");
}

void loop() {
    // 1. Kết nối lại nếu mất mạng
    firebase.reconnect();

    // 2. Download Firebase
    RemoteCommand cmd = firebase.download();

    // 3. Cập nhật ngưỡng, enable và thời gian cooldown
    if (cmd.hasNewThreshold) {
        if (cmd.gasThreshold > 0) alarmMgr.setGasThreshold(cmd.gasThreshold);
        if (cmd.fireThreshold > 0.0f)
            alarmMgr.setFireThreshold(cmd.fireThreshold);
        if (cmd.cooldownTime > 0)
            cooldownDuration = cmd.cooldownTime * 60 * 1000;
    }

    // Nếu có tác động bật/tắt còi từ giao diện web thì đồng bộ xuống
    if (cmd.alarmEnabled != alarmMgr.isEnabled()) {
        alarmMgr.setEnabled(cmd.alarmEnabled);
        if (cmd.alarmEnabled) {
            isCooldownActive = false;
        }
    }

    // 4. Chọn nguồn dữ liệu
    SensorData data;
    if (cmd.testModeActive) {
        data = cmd.testData;
        data.gasLeak = (data.gas >= alarmMgr.getGasThreshold());
    } else {
        sensor.update();
        data = sensor.getData();
    }

    // 5. Thuật toán cảnh báo + relay
    alarmMgr.update(data);

    // 6. Lệnh reset tĩnh từ Firebase
    if (cmd.resetAlarm) {
        alarmMgr.reset();
        firebase.clearReset();
    }

    // 7. Xử lý nút bấm vật lý (Tắt tạm thời / Bật lại)
    if (webCmd.checkPhysicalReset()) {
        if (alarmMgr.isEnabled()) {
            // Đang bật -> Bấm nút để tắt trong 5 phút
            alarmMgr.reset();
            alarmMgr.setEnabled(false);
            isCooldownActive = true;
            cooldownStartTime = millis();
            firebase.setEnableState(false);
            Serial.println("[Main] Nút bấm: TẮT báo động. Kích hoạt Cooldown.");
        } else {
            // Đang tắt (đang trong cooldown) -> Bấm lần nữa để bật ngay
            alarmMgr.setEnabled(true);
            isCooldownActive = false;
            firebase.setEnableState(true);
            Serial.println("[Main] Nút bấm: BẬT báo động. Hủy Cooldown.");
        }
        firebase.clearReset();
    }

    // 8. Tự động kích hoạt lại sau khi hết thời gian Cooldown
    if (isCooldownActive && !alarmMgr.isEnabled()) {
        if (millis() - cooldownStartTime >= cooldownDuration) {
            alarmMgr.setEnabled(true);
            isCooldownActive = false;
            firebase.setEnableState(true);
            Serial.println(
                "[Main] Hết thời gian Cooldown. Tự động BẬT lại báo động.");
        }
    }

    // 9. Upload kết quả lên Firebase
    firebase.upload(data, alarmMgr);
}
