// Board: ESP32 DevKit | Baud Rate: 115200

const int SENSOR_PWR_PIN = 25;  // Powers LM393 VCC (30ms pulse to prevent corrosion)
const int SENSOR_ADC_PIN = 34;  // Analog input (AO) from LM393 module
const int RED_LED_PIN    = 26;  // Alert LED (> 300 PPM)
const int GREEN_LED_PIN  = 33;  // Safe LED (<= 300 PPM)
const int BUZZER_PIN     = 32;  // Active buzzer (> 300 PPM)

const float SAFE_PPM_LIMIT = 300.0;
const float SIM_FLOW_LPM   = 1.85;  // Nominal flow rate (L/min) when water is active

float totalLiters = 0.0;

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_PWR_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(SENSOR_PWR_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  delay(500);
}

void loop() {
  // 1. 30 ms pulsed excitation to prevent probe electrolysis & scaling
  digitalWrite(SENSOR_PWR_PIN, HIGH);
  delay(30);
  int rawAdc = analogRead(SENSOR_ADC_PIN);
  digitalWrite(SENSOR_PWR_PIN, LOW);

  // 2. Map inverted LM393 analog value (4095 in dry air -> lower in conductive water) to PPM
  // Adjust calibration bounds (3800 dry/clean, 800 high-TDS salt water) if needed
  int clampedAdc = constrain(rawAdc, 800, 3800);
  float ppm = map(clampedAdc, 3800, 800, 0, 500);

  // 3. Flow & cumulative volume tracking when probe is submerged (ppm > 10)
  float flowLpm = (ppm > 10.0) ? SIM_FLOW_LPM : 0.0;
  totalLiters += (flowLpm / 60.0);

  // 4. Local fail-safe LED & buzzer control at 300 PPM limit
  if (ppm > SAFE_PPM_LIMIT) {
    digitalWrite(GREEN_LED_PIN, LOW);
    digitalWrite(RED_LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(GREEN_LED_PIN, HIGH);
    digitalWrite(RED_LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  // 5. Stream JSON packet to Streamlit dashboard
  Serial.print("{\"ppm\":");
  Serial.print(ppm, 1);
  Serial.print(",\"flow_lpm\":");
  Serial.print(flowLpm, 2);
  Serial.print(",\"total_liters\":");
  Serial.print(totalLiters, 2);
  Serial.println("}");

  // Remaining 970 ms off-time (1 second total cycle)
  delay(970);
}
