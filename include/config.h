#pragma once

// --- WiFi ---
#define WIFI_SSID     ""
#define WIFI_PASSWORD ""

// --- Firebase ---
#define FIREBASE_HOST          ""
#define FIREBASE_API_KEY       ""
#define FIREBASE_USER_EMAIL    "esp32@gasalarm.com"
#define FIREBASE_USER_PASSWORD "esp32pass123"

// --- Đường dẫn Firebase Realtime Database ---
#define FB_PATH_ROOT         "/device"
#define FB_PATH_GAS_VALUE    "/device/gas/value"
#define FB_PATH_GAS_LEAK     "/device/gas/leak"
#define FB_PATH_TEMP_VALUE   "/device/temperature/value"
#define FB_PATH_PRESENCE     "/device/presence/detected"
#define FB_PATH_ALARM_ACTIVE "/device/alarm/active"
#define FB_PATH_ALARM_SOURCE "/device/alarm/source"
#define FB_PATH_CTRL_RESET   "/device/control/reset"
#define FB_PATH_CTRL_ENABLE  "/device/control/enable"
#define FB_PATH_SET_GAS_THR  "/device/setting/gasThreshold"
#define FB_PATH_SET_FIRE_THR "/device/setting/fireThreshold"
#define FB_PATH_SET_COOLDOWN "/device/setting/cooldownTime"

// --- Test Mode ---
#define FB_PATH_TEST_MODE     "/device/testMode/active"
#define FB_PATH_TEST_GAS      "/device/testMode/gas"
#define FB_PATH_TEST_TEMP     "/device/testMode/temperature"
#define FB_PATH_TEST_PRESENCE "/device/testMode/presence"

// --- Ngưỡng cảnh báo ---
#define GAS_THRESHOLD  1500   // Giá trị ADC (0–4095) để kích hoạt báo động gas
#define FIRE_THRESHOLD 60.0f  // Độ C để kích hoạt kiểm tra cháy
#define FIRE_CONFIRM_DELAY_MS \
    5000  // Thời gian nhiệt độ vượt ngưỡng liên tục (ms) trước khi báo cháy

// --- Chu kỳ đọc cảm biến (ms) ---
#define GAS_READ_INTERVAL_MS   200
#define TEMP_READ_INTERVAL_MS  1000
#define RADAR_READ_INTERVAL_MS 100

// --- Chu kỳ Firebase (ms) ---
#define FIREBASE_UPLOAD_INTERVAL_MS   3000
#define FIREBASE_DOWNLOAD_INTERVAL_MS 2000
#define WIFI_RECONNECT_INTERVAL_MS    10000

// --- Moving Average cho MQ-2 ---
#define MOVING_AVG_SIZE 10  // Số mẫu trung bình động

// --- Relay ---
#define RELAY_ACTIVE_LEVEL   HIGH
#define RELAY_INACTIVE_LEVEL LOW
