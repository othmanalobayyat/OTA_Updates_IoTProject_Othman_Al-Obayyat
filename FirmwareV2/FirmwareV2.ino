#define FW_VERSION "1.1"

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("================================");
  Serial.println("  ESP32 Secure OTA Demo");
  Serial.print  ("  Firmware Version: ");
  Serial.println(FW_VERSION);
  Serial.println("  OTA UPDATE SUCCESSFUL");
  Serial.println("================================");
}

void loop() {
  delay(5000);
  Serial.println("Firmware v1.1 running...");
}
