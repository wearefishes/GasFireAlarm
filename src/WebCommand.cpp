#include "WebCommand.h"
#include "pinout.h"

WebCommand::WebCommand() {
    _lastButtonState = HIGH;
    _debounceTime = 0;
}

void WebCommand::begin() {
    Serial.println("[WebCommand] Nut bam vat ly san sang.");
}

bool WebCommand::checkPhysicalReset() {
    bool currentState = digitalRead(BUTTON_PIN);
    bool triggered = false;

    // Chi bat su kien khi trang thai chuyen tu HIGH (nha) sang LOW (nhan)
    if (currentState == LOW && _lastButtonState == HIGH) {
        // Kiem tra xem da qua khoang thoi gian chong nhieu chua
        if (millis() - _debounceTime > DEBOUNCE_MS) {
            Serial.println("[WebCommand] Nut bam vat ly: Kich hoat lenh!");
            triggered = true;
            _debounceTime = millis();  // Cap nhat lai moc thoi gian
        }
    }

    _lastButtonState = currentState;
    return triggered;
}
