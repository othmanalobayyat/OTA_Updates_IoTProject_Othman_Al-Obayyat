#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include "mbedtls/aes.h"
#include "mbedtls/sha256.h"

// ================== WIFI ==================
const char* WIFI_SSID = "Othman";
const char* WIFI_PASS = "M7md2@@2";

// ================== SERVER ==================
const char* OTA_URL = "http://192.168.1.8:5000/firmware_v1.1.enc";

// ================== EXPECTED HASH ==================
// انسخها من firmware_v1.1.json (sha256)
const char* EXPECTED_SHA256 =
"b2387678a46a6113982126b5b12a5fd056baca019830e935a94e06eb6c082254";

// ================== AES-256 KEY ==================
const uint8_t AES_KEY[32] = {
  0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,
  0x38,0x39,0x41,0x42,0x43,0x44,0x45,0x46,
  0x30,0x31,0x32,0x33,0x34,0x35,0x36,0x37,
  0x38,0x39,0x41,0x42,0x43,0x44,0x45,0x46
};

void connectWiFi() {
  Serial.print("Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

bool secureOTA() {
  HTTPClient http;
  http.begin(OTA_URL);
  int code = http.GET();
  if (code != HTTP_CODE_OK) {
    Serial.println("HTTP GET failed");
    http.end();
    return false;
  }

  int total = http.getSize();
  WiFiClient *stream = http.getStreamPtr();

  // ---- read nonce (8 bytes) ----
  uint8_t nonce[8];
  if (stream->readBytes(nonce, 8) != 8) {
    Serial.println("Failed to read nonce");
    http.end();
    return false;
  }

  // ---- init AES-CTR ----
  mbedtls_aes_context aes;
  mbedtls_aes_init(&aes);
  mbedtls_aes_setkey_enc(&aes, AES_KEY, 256);

  uint8_t stream_block[16] = {0};
  size_t nc_off = 0;
  uint8_t nonce_counter[16] = {0};
  memcpy(nonce_counter, nonce, 8);

  // ---- init SHA-256 ----
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);

  // ---- OTA begin ----
  if (!Update.begin(total - 8)) {
    Serial.println("Update begin failed");
    http.end();
    return false;
  }

  uint8_t enc_buf[512], dec_buf[512];
  int remaining = total - 8;

  while (remaining > 0) {
    int toRead = stream->readBytes(enc_buf, min(512, remaining));
    if (toRead <= 0) break;

    mbedtls_aes_crypt_ctr(
      &aes, toRead, &nc_off,
      nonce_counter, stream_block,
      enc_buf, dec_buf
    );

    mbedtls_sha256_update(&sha, dec_buf, toRead);
    Update.write(dec_buf, toRead);
    remaining -= toRead;
  }

  Update.end();

  // ---- finalize hash ----
  uint8_t hash[32];
  mbedtls_sha256_finish(&sha, hash);

  char hash_hex[65];
  for (int i = 0; i < 32; i++) sprintf(hash_hex + i*2, "%02x", hash[i]);
  hash_hex[64] = 0;

  Serial.print("Computed SHA-256: ");
  Serial.println(hash_hex);

  if (strcmp(hash_hex, EXPECTED_SHA256) != 0) {
    Serial.println("❌ Hash mismatch — Update rejected");
    return false;
  }

  Serial.println("✅ Hash verified — Update accepted");
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  connectWiFi();

  if (secureOTA()) {
    Serial.println("Rebooting to new firmware...");
    delay(2000);
    ESP.restart();
  } else {
    Serial.println("OTA failed");
  }
}

void loop() {}
