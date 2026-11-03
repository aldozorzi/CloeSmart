// hue_bridge.h
// Emulazione Philips Hue Bridge per Alexa locale
#pragma once
#include <Arduino.h>

void taskHueBridge(void *pvParameters);
void taskHueSSDP(void *pvParameters);