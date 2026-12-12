#include <Arduino.h>
#include <WiFi.h>

bool scanPending = false;
uint32_t lastHeartbeat = 0;

enum JoinState { WAIT_FOR_SSID, WAIT_FOR_PASSWORD, CONNECTING, CONNECTED };
JoinState joinState = WAIT_FOR_SSID;
String ssid;
String input;
bool inputOverflow = false;
uint32_t startedAt;

void promptForNetwork() {
  joinState = WAIT_FOR_SSID;
  Serial.println("Enter your 2.4 GHz Wi-Fi name (SSID), then press Enter:");
}

void checkConnection() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || (joinState != WAIT_FOR_SSID && joinState != WAIT_FOR_PASSWORD)) continue;
    if (c != '\n') {
      if (input.length() < 64) input += c;
      else inputOverflow = true;
      continue;
    }
    if (inputOverflow || (joinState == WAIT_FOR_SSID && (input.isEmpty() || input.length() > 32))) {
      Serial.println("Invalid input length. Try again.");
    } else if (joinState == WAIT_FOR_SSID) {
      ssid = input;
      joinState = WAIT_FOR_PASSWORD;
      Serial.println("Enter the Wi-Fi password locally, then press Enter:");
    } else {
      WiFi.begin(ssid.c_str(), input.c_str());
      startedAt = millis();
      joinState = CONNECTING;
      Serial.println("Joining Wi-Fi...");
    }
    input.clear();
    inputOverflow = false;
  }
  if (joinState == CONNECTING) {
    if (WiFi.status() == WL_CONNECTED && uint32_t(WiFi.localIP()) != 0) {
      Serial.printf("Wi-Fi PASS | MAC %s | IP %s | RSSI %d dBm\n",
                    WiFi.macAddress().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
      joinState = CONNECTED;
    } else if (millis() - startedAt >= 30000) {
      Serial.printf("Wi-Fi timeout | status %d\n", int(WiFi.status()));
      WiFi.disconnect();
      promptForNetwork();
    }
  } else if (joinState == CONNECTED && WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi connection lost");
    promptForNetwork();
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\nESP32 hardware test");
  Serial.printf("Chip: %s | revision %u | %u core(s) | %u MHz\n",
                ESP.getChipModel(), unsigned(ESP.getChipRevision()),
                unsigned(ESP.getChipCores()), unsigned(ESP.getCpuFreqMHz()));
  WiFi.persistent(false);
  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("Wi-Fi station mode failed");
    return;
  }
  Serial.printf("Station MAC: %s\n", WiFi.macAddress().c_str());
  Serial.println("Scanning for nearby Wi-Fi networks...");
  scanPending = WiFi.scanNetworks(true) == WIFI_SCAN_RUNNING;
  if (!scanPending) { Serial.println("Wi-Fi scan failed to start"); promptForNetwork(); }
}

void loop() {
  const uint32_t now = millis();
  if (now - lastHeartbeat >= 2000) {
    lastHeartbeat = now;
    Serial.printf("Heartbeat | uptime %lu s\n", (unsigned long)(now / 1000));
  }
  if (scanPending) {
    const int count = WiFi.scanComplete();
    if (count != WIFI_SCAN_RUNNING) {
      scanPending = false;
      if (count >= 0) {
        Serial.printf("Scan complete: %d network(s)\n", count);
        for (int i = 0; i < count; ++i) {
          Serial.printf("  %s (%d dBm)\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i));
        }
      } else {
        Serial.println("Wi-Fi scan failed");
      }
      WiFi.scanDelete();
      promptForNetwork();
    }
  }
  if (!scanPending) checkConnection();
  delay(10);
}
