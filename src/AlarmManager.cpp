#include "AlarmManager.h"

AlarmManager::AlarmManager() {
    _alarmType = AlarmType::NONE;
    _alarmActive = false;
    _alarmEnabled = true;
    _relayState = false;
    _fireSuspected = false;
    _fireStartTime = 0;
    _gasThreshold = GAS_THRESHOLD;
    _fireThreshold = FIRE_THRESHOLD;
}

void AlarmManager::begin() {
    Serial.println("[Alarm] Khoi tao AlarmManager...");
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(LED_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    deactivateRelay();

    // LED luon sang ngay khi thiet bi duoc bat len va khoi tao thanh cong
    digitalWrite(LED_PIN, HIGH);
    Serial.println("[Alarm] Relay va LED da san sang.");
}

void AlarmManager::update(const SensorData& data) {
    // Logic dieu khien LED khong blocking dat o dau ham de tranh bi anh huong
    // boi cac lenh return som
    if (_alarmActive) {
        static unsigned long lastBlinkTime = 0;
        static bool ledState = LOW;
        if (millis() - lastBlinkTime >= 1000) {  // Chu ky nhap nhay 250ms
            lastBlinkTime = millis();
            ledState = !ledState;
            digitalWrite(LED_PIN, ledState);
        }
    } else {
        // Tra lai trang thai sang binh thuong khi khong co canh bao
        digitalWrite(LED_PIN, HIGH);
    }

    if (!_alarmEnabled) {
        if (_alarmActive) reset();
        return;
    }

    // Uu tien 1: Ro ri gas
    if (data.gasLeak) {
        if (!_alarmActive || _alarmType != AlarmType::GAS) {
            Serial.printf("[Alarm] BAO DONG GAS! Gia tri: %d (nguong: %d)\n",
                          data.gas,
                          _gasThreshold);
            _alarmType = AlarmType::GAS;
            _alarmActive = true;
            activateRelay();
        }
        _fireSuspected = false;
        return;
    }

    if (_alarmActive && _alarmType == AlarmType::GAS) {
        Serial.println("[Alarm] Gas da giam. Tat canh bao gas.");
        reset();
    }

    // Uu tien 2: Kiem tra chay
    if (data.presence) {
        _fireSuspected = false;
        return;
    }

    bool tempValid = (data.temperature > -998.0f);
    bool tempHigh = tempValid && (data.temperature >= _fireThreshold);

    if (tempHigh) {
        if (!_fireSuspected) {
            _fireSuspected = true;
            _fireStartTime = millis();
            Serial.printf(
                "[Alarm] Nhiet do cao (%.1fC). Bat dau dem thoi gian xac nhan "
                "chay...\n",
                data.temperature);
        } else {
            unsigned long elapsed = millis() - _fireStartTime;
            if (elapsed >= FIRE_CONFIRM_DELAY_MS) {
                if (!_alarmActive || _alarmType != AlarmType::FIRE) {
                    Serial.printf(
                        "[Alarm] BAO DONG CHAY! Nhiet do: %.1fC, Lien tuc: %lu "
                        "ms\n",
                        data.temperature,
                        elapsed);
                    _alarmType = AlarmType::FIRE;
                    _alarmActive = true;
                    activateRelay();
                }
            }
        }
    } else {
        if (_fireSuspected) {
            Serial.println("[Alarm] Nhiet do giam. Huy dem thoi gian chay.");
            _fireSuspected = false;
        }
        if (_alarmActive && _alarmType == AlarmType::FIRE) {
            Serial.println("[Alarm] Nhiet do binh thuong. Tat canh bao chay.");
            reset();
        }
    }
}

void AlarmManager::reset() {
    _alarmActive = false;
    _alarmType = AlarmType::NONE;
    _fireSuspected = false;
    deactivateRelay();

    // Thiet lap LED sang tro lai ngay lap tuc khi chu dong reset
    digitalWrite(LED_PIN, HIGH);
    Serial.println("[Alarm] Da reset canh bao.");
}

void AlarmManager::activateRelay() {
    digitalWrite(RELAY_PIN, RELAY_ACTIVE_LEVEL);
    _relayState = true;
}

void AlarmManager::deactivateRelay() {
    digitalWrite(RELAY_PIN, RELAY_INACTIVE_LEVEL);
    _relayState = false;
}

bool AlarmManager::isAlarm() const {
    return _alarmActive;
}

AlarmType AlarmManager::getType() const {
    return _alarmType;
}

const char* AlarmManager::getTypeString() const {
    switch (_alarmType) {
        case AlarmType::GAS:
            return "GAS";
        case AlarmType::FIRE:
            return "FIRE";
        default:
            return "NONE";
    }
}

void AlarmManager::setEnabled(bool enabled) {
    if (enabled != _alarmEnabled) {
        _alarmEnabled = enabled;
        Serial.printf("[Alarm] Tinh nang bao dong: %s\n",
                      enabled ? "BAN" : "TAT");
    } else {
        _alarmEnabled = enabled;
    }
}

bool AlarmManager::isEnabled() const {
    return _alarmEnabled;
}

void AlarmManager::setGasThreshold(int threshold) {
    if (threshold != _gasThreshold) {
        _gasThreshold = threshold;
        Serial.printf("[Alarm] Nguong gas moi: %d\n", threshold);
    }
}

void AlarmManager::setFireThreshold(float threshold) {
    if (threshold != _fireThreshold) {
        _fireThreshold = threshold;
        Serial.printf("[Alarm] Nguong nhiet do moi: %.1fC\n", threshold);
    }
}

int AlarmManager::getGasThreshold() const {
    return _gasThreshold;
}

float AlarmManager::getFireThreshold() const {
    return _fireThreshold;
}
