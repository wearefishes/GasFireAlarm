#pragma once

// Cảm biến khí MQ-2 (ADC)
#define MQ2_PIN 34  // GPIO34 — ADC1_CH6 (input only)

// Cảm biến nhiệt độ DS18B20 (OneWire)
#define DS18B20_PIN 26  // GPIO26

// Radar LD2410B (UART2)
#define LD2410_RX 16  // GPIO16 — UART2 RX
#define LD2410_TX 17  // GPIO17 — UART2 TX

// Relay điều khiển còi/van gas
#define RELAY_PIN 23  // GPIO23 — Active LOW

// Nút bấm reset thủ công
#define BUTTON_PIN 4  // GPIO4 — Boot button (INPUT_PULLUP)

// LED trạng thái
#define LED_PIN 22  // GPIO22 — Onboard LED
