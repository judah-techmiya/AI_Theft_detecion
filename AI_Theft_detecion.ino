#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_ADS1X15.h>

#define SAMPLES 200
#define VOLTAGE_PIN 34

Adafruit_ADS1115 ads;

// Calibration
double baseline_current = 1800;
double current_margin   = 300;
double crest_threshold  = 1.65;

void setup() {
  Serial.begin(115200);
  ads.begin();
  ads.setGain(GAIN_ONE);
}

void loop() {

  double v[SAMPLES];

  // ===== SAMPLE =====
  for (int i = 0; i < SAMPLES; i++) {
    v[i] = ads.readADC_Differential_0_1();
    delay(2);
  }

  // ===== OFFSET REMOVE =====
  double mean = 0;
  for (int i = 0; i < SAMPLES; i++) mean += v[i];
  mean /= SAMPLES;

  for (int i = 0; i < SAMPLES; i++) v[i] -= mean;

  // ===== RMS =====
  double sum = 0;
  for (int i = 0; i < SAMPLES; i++) sum += v[i] * v[i];
  double Irms = sqrt(sum / SAMPLES);

  // ===== PEAK =====
  double peak = 0;
  for (int i = 0; i < SAMPLES; i++) {
    if (abs(v[i]) > peak) peak = abs(v[i]);
  }

  double crest = peak / Irms;

  // ===== VOLTAGE =====
  int v_raw = analogRead(VOLTAGE_PIN);
  double voltage = (v_raw / 4095.0) * 3.3;
  double Vrms = voltage * 100;   // adjust this

  // ===== CURRENT (scaled) =====
  double current = Irms * 0.001; // adjust this

  // ===== POWER =====
  double power = Vrms * current;

  // ===== CLASSIFICATION =====
bool linear = (Irms > baseline_current + current_margin);
bool nonlinear = (crest > crest_threshold);

String status;

if (linear && nonlinear) {
    status = "MIXED THEFT";
}
else if (nonlinear) {
    status = "NON-LINEAR THEFT";
}
else if (linear) {
    status = "LINEAR THEFT";
}
else {
    status = "NORMAL";
}

  // ===== OUTPUT =====
  Serial.print("Irms: "); Serial.print(Irms);
  Serial.print(" | Crest: "); Serial.print(crest);
  Serial.print(" | Vrms: "); Serial.print(Vrms);
  Serial.print(" | Power: "); Serial.print(power);
  Serial.print(" | Status: "); Serial.println(status);

  delay(500);
}