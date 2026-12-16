#include "Board.h"
#include <math.h>

int startC = 28;
bool paused = false;
bool spinning = false;
bool starting = false;
uint32_t startedAt = 0, previewAt = 0, lastLog = 0;
int preview = 0;  // 0 实时温度，1 启动温度，2 PWM 百分比
int outputPct = 0;

// 以较高占空比起转，转稳后再根据温度调速。
int speedFor(float t, uint32_t now) {
  if (isnan(t) || paused || t <= startC - 2) {
    spinning = false;
    starting = false;
    return 0;
  }
  if (!spinning && t >= startC) {
    spinning = true;
    starting = true;
    startedAt = now;
  }
  if (!spinning) return 0;
  if (starting && now - startedAt < 500) return 100;
  starting = false;
  if (t <= startC) return 45;
  if (t >= startC + 8) return 100;
  return 45 + int((t - startC) * 55.0f / 8.0f);
}

void setup() {
  Serial.begin(115200);
  board::beginFan();
  board::fan(0);
  board::beginKeys();
  board::beginDisplay();
  board::beginTemp();
  board::dashes();
  Serial.println("K1 -1 C, K2 +1 C, K3 pause/resume, K4 PWM %");
}

void loop() {
  uint32_t now = millis();
  float t = board::temperature();
  bool lower = board::pressed(0);
  bool higher = board::pressed(1);
  bool toggle = board::pressed(2);
  bool view = board::pressed(3);
  if (lower || higher) {
    if (lower && startC > 5) --startC;
    if (higher && startC < 45) ++startC;
    preview = 1;
    previewAt = now;
    Serial.printf("Start %d C, stop %d C\n", startC, startC - 2);
  }
  if (toggle) {
    paused = !paused;
    Serial.println(paused ? "Paused" : "Automatic");
  }
  if (view || toggle) {
    preview = 2;
    previewAt = now;
  }
  if (now - previewAt >= 2000) preview = 0;

  int requested = speedFor(t, now);
  if (requested != outputPct) {
    outputPct = requested;
    board::fan(outputPct);
    Serial.printf("PWM %d %%\n", outputPct);
  }
  if (isnan(t)) board::dashes();
  else if (preview == 1) board::showTemp(float(startC));
  else if (preview == 2) board::showNumber(outputPct);
  else board::showTemp(t);

  if (now - lastLog >= 1000) {
    lastLog = now;
    if (isnan(t)) Serial.println("No DS18B20 reading, fan off");
    else Serial.printf("%.1f C   start %d C   PWM %d %%   %s\n",
                       t, startC, outputPct, paused ? "paused" : "auto");
  }
  delay(5);
}
