#include <Arduino.h>
#include <ArduinoJson.h>
#include <WiFiManager.h>

#include "LGFX.h"
#include "WiFiManagerHelpers.h"
#include "ConfigurationWebServer.h"
#include "HttpRequestManager.h"
#include "OpenSkyAuthTokenHandler.h"
#include "AircraftManager.h"
#include "DrawHelpers.h"
#include "models/Aircraft.h"
#include "models/TrackedAircraft.h"

// Optional hard-coded Wi-Fi credentials. Leave both blank to skip pre-baking them and use the setup hotspot instead.
const char* preconfiguredWifiSsid = "";
const char* preconfiguredWifiPassword = "";

constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);

LGFX tft;
LGFX_Sprite backbuffer(&tft);

WiFiManager wm;
ConfigurationWebServer configServer;
HttpRequestManager http;
OpenSkyAuthTokenHandler authHandler(http);

AircraftManager aircraftManager(configServer, authHandler, http, tft);

void setup()
{
  Serial.begin(115200);
  delay(5000);
  Serial.println("[BOOT] Serial logging ready");
  // delay(1000); // avoids immediate serial output being cut off - uncomment if needed

  // initialise LGFX + screen
  tft.init();
  tft.invertDisplay(true);
  pinMode(3, OUTPUT);
  digitalWrite(3, HIGH);
  pinMode(9, INPUT_PULLUP);

  backbuffer.setColorDepth(8);
  backbuffer.createSprite(SCREEN_SIZE, SCREEN_SIZE);

  // establish WiFi connection
  tft.fillScreen(lgfx::color888(0, 0, 0));
  tft.setTextColor(lgfx::color888(0, 255, 0));
  tft.drawCentreString("Connecting to WiFi...", SCREEN_SIZE / 2, SCREEN_SIZE / 2);

  WiFiManagerHelpers::ConfigureWiFiManager(wm, tft);

  if (strlen(preconfiguredWifiSsid) > 0) {
    WiFi.begin(preconfiguredWifiSsid, preconfiguredWifiPassword);
    WiFi.waitForConnectResult();
  }

  wm.autoConnect(WiFiManagerHelpers::WiFiManagerName);

  // begin background server for configuration
  configServer.Initialise();

  // initialise aircraft manager
aircraftManager.Initialise();

Serial.println("[TEST] About to start ADSBDB lookup");
Serial.flush();

// aircraftManager.TestFlightRouteLookup();

Serial.println("[TEST] ADSBDB lookup finished");
Serial.flush();
}

void loop()
{
   static bool adsbdbTestDone = false;

if (!adsbdbTestDone && millis() > 20000UL) {
    adsbdbTestDone = true;

    Serial.println("[TEST] Starting ADSBDB lookup from loop");
    Serial.flush();

    Serial.println("[TEST] ADSBDB lookup finished");
    Serial.flush();
}
 static unsigned long lastLog = 0;

    // BOOT button handling
    static bool lastRawState = HIGH;
    static bool stableState = HIGH;
    static unsigned long lastChange = 0;
    static unsigned long pressStart = 0;
    static bool longPressHandled = false;

    const unsigned long now = millis();
    const bool rawState = digitalRead(9);

    if (rawState != lastRawState) {
        lastChange = now;
        lastRawState = rawState;
    }

    // 40ms debounce
    if ((now - lastChange >= 40) && rawState != stableState) {
        stableState = rawState;

        if (stableState == LOW) {
            pressStart = now;
            longPressHandled = false;
        }
        else {
            // Short press on release
            if (!longPressHandled &&
                now - pressStart < 1500) {
                aircraftManager.NextAircraft();
            }
        }
    }

    // Long press
    if (stableState == LOW &&
        !longPressHandled &&
        now - pressStart >= 1500) {
        aircraftManager.CloseAircraftDetails();
        longPressHandled = true;
    }

    // Debug log every 5 seconds
    if (now - lastLog >= 5000) {
        lastLog = now;

        Serial.printf(
            "[DEBUG] Uptime: %lu sec | WiFi: %d | Heap: %lu\n",
            now / 1000UL,
            WiFi.status(),
            (unsigned long)ESP.getFreeHeap()
        );
    }

    // Keep OpenSky updates running
    aircraftManager.Update();

    // Draw cycle
    backbuffer.fillScreen(lgfx::color888(0, 0, 0));

    if (aircraftManager.IsShowingAircraftDetails()) {
        aircraftManager.DrawAircraftDetails(backbuffer);
    }
    else {
        String renderScanlines =
            configServer.GetStoredString("scanline");

        if (renderScanlines.isEmpty() ||
            renderScanlines == "true") {
            DrawScanLines(
                backbuffer,
                SCREEN_SIZE_DIV_2 - 1,
                SCREEN_SIZE_DIV_2 - 1,
                SCREEN_SIZE_DIV_2 - 1 +
                    (std::cos(millis() / 3000.0f) *
                     SCREEN_SIZE_DIV_2),
                SCREEN_SIZE_DIV_2 - 1 +
                    (std::sin(millis() / 3000.0f) *
                     SCREEN_SIZE_DIV_2),
                20, 128, 5
            );
        }

        aircraftManager.Draw(backbuffer);
    }

    backbuffer.pushSprite(0, 0);
}

