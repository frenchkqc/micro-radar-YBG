#include "AircraftManager.h"

constexpr int SCREEN_SIZE = 240;
constexpr int SCREEN_SIZE_DIV_2 = (SCREEN_SIZE / 2);

#include <cmath>
#include <algorithm>
#include <vector>

// Draw an orange arrow at the radar edge pointing
// toward an aircraft outside the circular display.

static uint32_t GetAircraftColor(const String& icao)
{
    static const uint32_t colors[] = {
        lgfx::color888(0, 255, 255),    // Cyan
        lgfx::color888(255, 150, 0),    // Orange
        lgfx::color888(200, 80, 255),   // Purple
        lgfx::color888(100, 255, 0),    // Lime
        lgfx::color888(255, 70, 150),   // Pink
        lgfx::color888(80, 150, 255),   // Sky blue
        lgfx::color888(255, 255, 0),    // Yellow
        lgfx::color888(255, 0, 255),    // Magenta
        lgfx::color888(0, 255, 200),    // Turquoise
        lgfx::color888(255, 100, 80),   // Coral
        lgfx::color888(150, 100, 255),  // Violet
        lgfx::color888(100, 255, 150),  // Mint
        lgfx::color888(255, 200, 0),    // Gold
        lgfx::color888(255, 120, 200),  // Rose
        lgfx::color888(0, 180, 255),    // Azure
        lgfx::color888(200, 255, 50)    // Chartreuse
    };

    uint32_t hash = 2166136261UL;

    for (size_t i = 0; i < icao.length(); ++i) {
        hash ^= static_cast<uint8_t>(icao[i]);
        hash *= 16777619UL;
    }

    return colors[hash % 16];
}

static void DrawEdgeIndicator(
    LGFX_Sprite& backbuffer,
    int x,
    int y,
    uint32_t color)
{
    constexpr float CENTER = 119.0f;
    constexpr float EDGE_RADIUS = 106.0f;

    const float dx = static_cast<float>(x) - CENTER;
    const float dy = static_cast<float>(y) - CENTER;

    const float distance = sqrtf(dx * dx + dy * dy);

    if (distance < 0.001f) {
        return;
    }

    const float ux = dx / distance;
    const float uy = dy / distance;

    // Perpendicular vector
    const float px = -uy;
    const float py = ux;

    // Arrow tip points outward.
    const float tipX = CENTER + ux * (EDGE_RADIUS + 6.0f);
    const float tipY = CENTER + uy * (EDGE_RADIUS + 6.0f);

    const float baseX = CENTER + ux * (EDGE_RADIUS - 5.0f);
    const float baseY = CENTER + uy * (EDGE_RADIUS - 5.0f);

    backbuffer.fillTriangle(
        static_cast<int>(tipX),
        static_cast<int>(tipY),
        static_cast<int>(baseX + px * 5.0f),
        static_cast<int>(baseY + py * 5.0f),
        static_cast<int>(baseX - px * 5.0f),
        static_cast<int>(baseY - py * 5.0f),
        color
    );
}

#include <ArduinoJson.h>

void AircraftManager::Initialise()
{
    // get centre point + radius
    lat = configServer.GetStoredString("latitude").toDouble();
    lon = configServer.GetStoredString("longitude").toDouble();
    rad = configServer.GetStoredString("radius").toDouble();

    // configuration
    const String renderText = configServer.GetStoredString("infotext");
    const String renderTris = configServer.GetStoredString("triangle");
    if (!renderText.isEmpty()) displayInfoText = renderText == "true" ? true : false;
    if (!renderTris.isEmpty()) displayTriangles = renderTris == "true" ? true : false;

    // calculate how often we can call OpenSky API before being rate limited
    constexpr int MS_PER_DAY = 24 * 60 * 60 * 1000;
    constexpr int ANONYMOUS_TOKENS_PER_DAY = 400;
    constexpr int AUTHED_TOKENS_PER_DAY = 4000;
    constexpr int TOKEN_BUFFER = 3;
    int dailyRequestBudget = ANONYMOUS_TOKENS_PER_DAY - TOKEN_BUFFER; // non-authed tokens minus buffer

    const String token = authHandler.GetValidToken(configServer.GetStoredString("opensky-id"), configServer.GetStoredString("opensky-secret"));
    Serial.printf(
    "[AUTH] OpenSky authentication: %s\n",
    token.isEmpty() ? "FAILED / ANONYMOUS" : "SUCCESS"
);

    if (!token.isEmpty())
        dailyRequestBudget = AUTHED_TOKENS_PER_DAY - TOKEN_BUFFER; // authed tokens minus buffer

    fetchInterval = MS_PER_DAY / dailyRequestBudget;
    Serial.printf(
    "[API] Fetch interval: %lu seconds\n",
    (unsigned long)(fetchInterval / 1000)
);
}

void AircraftManager::Update()
{
    unsigned long now = millis();

    // fetch cycle
    if (now - lastFetch >= fetchInterval) {
        lastFetch = now;

        // auth
        const String token = authHandler.GetValidToken(
            configServer.GetStoredString("opensky-id"),
            configServer.GetStoredString("opensky-secret")
        );

        std::vector<std::pair<String, String>> headers = {};
        if (!token.isEmpty()) headers.push_back({ "Authorization", "Bearer " + token });

        // request
Serial.println("\n========== OPENSKY REQUEST ==========");
Serial.printf("WiFi connected: %s\n",
              WiFi.status() == WL_CONNECTED ? "YES" : "NO");
Serial.print("ESP32 IP: ");
Serial.println(WiFi.localIP());

Serial.printf("Latitude: %.6f\n", lat);
Serial.printf("Longitude: %.6f\n", lon);
Serial.printf(
    "Radar radius: %.1f km\n",
    radarRadiusKm
);

Serial.printf("Bounds: lat %.4f to %.4f, lon %.4f to %.4f\n",
              lat - rad, lat + rad,
              lon - rad, lon + rad);

Serial.printf("Authenticated: %s\n",
              token.isEmpty() ? "NO" : "YES");

Serial.printf("Free heap: %lu bytes\n",
              (unsigned long)ESP.getFreeHeap());

        const float latitudeRadius =
    radarRadiusKm / 111.195f;

    const float longitudeRadius =
    radarRadiusKm / (111.195f * cosf(radians(static_cast<float>(lat))));
              HttpResult result = http.Get(
    "https://opensky-network.org/api/states/all",
    {
        {"lamin", String(lat - latitudeRadius, 6)},
        {"lamax", String(lat + latitudeRadius, 6)},
        {"lomin", String(lon - longitudeRadius, 6)},
        {"lomax", String(lon + longitudeRadius, 6)}
    },
    headers
);

Serial.println("========== OPENSKY RESPONSE ==========");
Serial.printf("Request success: %s\n",
              result.success ? "YES" : "NO");

if (!result.success) {
    Serial.print("Error: ");
    Serial.println(result.errorMessage);
} else {
    Serial.printf("Response length: %u bytes\n",
                  (unsigned int)result.response.length());

    Serial.println("Response preview:");
    Serial.println(result.response.substring(0, 350));
}

        // If request failed, skip this update
        if (!result.success) {
            Serial.print("[WARN] OpenSky API request failed: ");
            Serial.println(result.errorMessage);
            return;
        }

        // track
        JsonDocument doc;

DeserializationError jsonError =
    deserializeJson(doc, result.response);

if (jsonError) {
    Serial.print("[ERROR] JSON parsing failed: ");
    Serial.println(jsonError.c_str());
    return;
}

if (!doc["states"].is<JsonArray>()) {
    Serial.println("[WARN] No aircraft states array in response");
    return;
}

Serial.printf("[API] Aircraft returned: %u\n",
              (unsigned int)doc["states"].size());

        auto aircraft = JsonParser::ParseArray<Aircraft>(doc["states"]);
        now = millis(); // override with post-parse timestamp

        for (auto& ac : aircraft) {
            auto it = trackedAircraft.find(ac.icao24);
            if (it == trackedAircraft.end())
                trackedAircraft.emplace(ac.icao24, TrackedAircraft{ ac, now });
            else
                it->second.Update(ac, now);
        }

        // remove any planes that disappeared from the feed
        for (auto it = trackedAircraft.begin(); it != trackedAircraft.end(); ) {
            bool aircraftPresent = std::any_of(aircraft.begin(), aircraft.end(), [&](const Aircraft& ac) { return ac.icao24 == it->first; });
            if (!aircraftPresent)
                it = trackedAircraft.erase(it);
            else
                ++it;
        }
    }
}

void AircraftManager::Draw(LGFX_Sprite& backbuffer)
{
    DrawRadarCircles(backbuffer);
    DrawAirports(backbuffer);


    // Compass indicators
    const uint32_t compassColor = lgfx::color888(0, 180, 0);

    backbuffer.setTextDatum(middle_center);
    backbuffer.setTextColor(compassColor);

    backbuffer.drawString("N", 120, 12);
    backbuffer.drawString("E", 228, 120);
    backbuffer.drawString("S", 120, 228);
    backbuffer.drawString("W", 12, 120);

    constexpr float CENTER = 119.0f;
    constexpr float VISIBLE_RADIUS = 108.0f;

    for (auto& [icao, tracked] : trackedAircraft) {

        // Ignore aircraft on the ground
        if (tracked.state.onGround) {
            continue;
        }

        // Give each aircraft its own color
        const uint32_t aircraftColor =
            GetAircraftColor(icao);

        // Draw its historical flight trail
        DrawAircraftTrail(
            backbuffer,
            tracked,
            aircraftColor
        );

        // Update predicted aircraft position
        tracked.Tick();

        auto [predLat, predLon] =
            tracked.GetDisplayPosition();

        auto [x, y] =
            ProjectCoordinateToScreen(predLat, predLon);

        const float dx = x - CENTER;
        const float dy = y - CENTER;

        const float distanceSquared =
            dx * dx + dy * dy;

        // Aircraft outside the visible circle
        if (distanceSquared >
            VISIBLE_RADIUS * VISIBLE_RADIUS) {

            DrawEdgeIndicator(backbuffer, x, y, aircraftColor);
            continue;
        }

        // Aircraft information text
        if (displayInfoText) {
            DrawAircraftInfo(
                backbuffer,
                x,
                y,
                tracked
            );
        }

        // Airplane silhouette or simple dot
        if (displayTriangles) {
            DrawAircraftTriangle(
                backbuffer,
                x,
                y,
                tracked,
                aircraftColor
            );
        }
        else {
            backbuffer.fillCircle(
                x,
                y,
                3,
                aircraftColor
            );
        }
    }
}

void AircraftManager::DrawRadarCircles(
    LGFX_Sprite& backbuffer) const
{
    constexpr int CENTER = 119;
    constexpr int OUTER = 119;

    const uint32_t outerColor = lgfx::color888(0, 200, 0);
    const uint32_t ringColor = lgfx::color888(0, 65, 0);
    const uint32_t labelColor = lgfx::color888(100, 190, 100);

    // 200 km outer ring
    backbuffer.drawCircle(
        CENTER, CENTER, OUTER, outerColor
    );

    // 50 km inner ring
    backbuffer.drawCircle(
        CENTER, CENTER, OUTER / 4, ringColor
    );

    // 100 km middle ring
    backbuffer.drawCircle(
        CENTER, CENTER, OUTER / 2, ringColor
    );

    backbuffer.setTextSize(1);
    backbuffer.setTextDatum(top_left);
    backbuffer.setTextColor(labelColor);

    // Ring labels
    backbuffer.drawString("50km", 145, 91);
    backbuffer.drawString("100km", 175, 64);
    backbuffer.drawString("200km", 163, 27);
}

std::pair<int, int> AircraftManager::ProjectCoordinateToScreen(
    float predLat,
    float predLon) const
{
    constexpr float CENTER = 119.0f;
    constexpr float SCREEN_RADIUS = 119.0f;
    constexpr float KM_PER_DEG_LAT = 111.195f;

    const float latRad = radians(static_cast<float>(lat));

    // Convert geographic differences to kilometres.
    const float northKm =
        (predLat - static_cast<float>(lat)) * KM_PER_DEG_LAT;

    const float eastKm =
        (predLon - static_cast<float>(lon)) *
        KM_PER_DEG_LAT * cosf(latRad);

    // Convert kilometres to screen pixels.
    const float pixelsPerKm =
        SCREEN_RADIUS / radarRadiusKm;

    const int x = static_cast<int>(
        roundf(CENTER + eastKm * pixelsPerKm)
    );

    const int y = static_cast<int>(
        roundf(CENTER - northKm * pixelsPerKm)
    );

    return {x, y};
}

void AircraftManager::DrawAircraftInfo(
    LGFX_Sprite& backbuffer,
    int x,
    int y,
    const TrackedAircraft& tracked) const
{
    String callsign = tracked.state.callsign;
    callsign.trim();

    // No label when OpenSky doesn't provide a callsign
    if (callsign.isEmpty()) {
        return;
    }

    const uint32_t labelColor =
        lgfx::color888(120, 220, 120);

    backbuffer.setTextSize(1);
    backbuffer.setTextDatum(top_left);
    backbuffer.setTextColor(labelColor);

    // Draw callsign beside the aircraft
    backbuffer.drawString(
        callsign,
        x + 9,
        y - 6
    );
}

void AircraftManager::DrawAircraftTriangle(
    LGFX_Sprite& backbuffer,
    int x,
    int y,
    const TrackedAircraft& tracked,
    uint32_t color) const
{
    const float heading = radians(tracked.state.trueTrack);

    const float fx = sinf(heading);
    const float fy = -cosf(heading);
    const float px = -fy;
    const float py = fx;

    const uint32_t green = color;
    const uint32_t yellow = lgfx::color888(255, 220, 0);

    // Fuselage
    const int noseX = roundf(x + fx * 11);
    const int noseY = roundf(y + fy * 11);

    const int rearLeftX = roundf(x - fx * 9 - px * 2);
    const int rearLeftY = roundf(y - fy * 9 - py * 2);

    const int rearRightX = roundf(x - fx * 9 + px * 2);
    const int rearRightY = roundf(y - fy * 9 + py * 2);

    backbuffer.fillTriangle(
        noseX, noseY,
        rearLeftX, rearLeftY,
        rearRightX, rearRightY,
        green
    );

    // Main wings: swept backward
    const int leftTipX = roundf(x - fx * 3 - px * 10);
    const int leftTipY = roundf(y - fy * 3 - py * 10);

    const int rightTipX = roundf(x - fx * 3 + px * 10);
    const int rightTipY = roundf(y - fy * 3 + py * 10);

    const int wingFrontX = roundf(x + fx * 3);
    const int wingFrontY = roundf(y + fy * 3);

    const int wingBackX = roundf(x - fx * 5);
    const int wingBackY = roundf(y - fy * 5);

    backbuffer.fillTriangle(
        wingFrontX, wingFrontY,
        leftTipX, leftTipY,
        wingBackX, wingBackY,
        green
    );

    backbuffer.fillTriangle(
        wingFrontX, wingFrontY,
        rightTipX, rightTipY,
        wingBackX, wingBackY,
        green
    );

    // Tail stabilizers
    const int tailX = roundf(x - fx * 8);
    const int tailY = roundf(y - fy * 8);

    const int leftTailX = roundf(x - fx * 10 - px * 5);
    const int leftTailY = roundf(y - fy * 10 - py * 5);

    const int rightTailX = roundf(x - fx * 10 + px * 5);
    const int rightTailY = roundf(y - fy * 10 + py * 5);

    backbuffer.drawLine(
        leftTailX, leftTailY,
        tailX, tailY,
        green
    );

    backbuffer.drawLine(
        rightTailX, rightTailY,
        tailX, tailY,
        green
    );

    // Bright yellow nose to show direction
    const int markerX = roundf(x + fx * 10);
    const int markerY = roundf(y + fy * 10);

    backbuffer.fillCircle(
        markerX, markerY,
        2,
        yellow
    );
}

void AircraftManager::NextAircraft()
{
    if (trackedAircraft.empty()) {
        CloseAircraftDetails();
        return;
    }

    // Collect airborne aircraft with their distances
    std::vector<std::pair<float, String>> sortedAircraft;

    for (const auto& entry : trackedAircraft) {
        const String& icao = entry.first;
        const TrackedAircraft& tracked = entry.second;

        if (tracked.state.onGround) {
            continue;
        }

        float distanceKm =
            GetAircraftDistanceKm(tracked);

        sortedAircraft.push_back({
            distanceKm,
            icao
        });
    }

    if (sortedAircraft.empty()) {
        CloseAircraftDetails();
        return;
    }

    // Sort nearest to farthest
    std::sort(
        sortedAircraft.begin(),
        sortedAircraft.end()
    );

    size_t nextIndex = 0;

    // Find currently selected aircraft
    if (showingAircraftDetails) {
        for (size_t i = 0; i < sortedAircraft.size(); ++i) {
            if (sortedAircraft[i].second == selectedAircraftIcao) {
                nextIndex = (i + 1) % sortedAircraft.size();
                break;
            }
        }
    }

    selectedAircraftIcao = sortedAircraft[nextIndex].second;
    showingAircraftDetails = true;
    lastDetailsInteraction = millis();

    auto it = trackedAircraft.find(selectedAircraftIcao);

    if (it == trackedAircraft.end()) {
        CloseAircraftDetails();
        return;
    }

    Serial.printf(
        "[AIRCRAFT] Selected: %s | Distance: %.1f km\n",
        selectedAircraftIcao.c_str(),
        sortedAircraft[nextIndex].first
    );

    // Keep your working ADSBDB lookup
    LookupFlightRoute(it->second.state.callsign);

    // Reset timeout after HTTPS request
    lastDetailsInteraction = millis();
}

void AircraftManager::CloseAircraftDetails()
{
    showingAircraftDetails = false;
    selectedAircraftIcao = "";
}

bool AircraftManager::IsShowingAircraftDetails() const
{
    return showingAircraftDetails;
}

void AircraftManager::DrawAircraftDetails(LGFX_Sprite& backbuffer)
{
    if (!showingAircraftDetails) {
        return;
    }

    if (millis() - lastDetailsInteraction >= 15000UL) {
        CloseAircraftDetails();
        return;
    }

    auto it = trackedAircraft.find(selectedAircraftIcao);

    if (it == trackedAircraft.end()) {
        CloseAircraftDetails();
        return;
    }

    const auto& aircraft = it->second.state;
    const float distanceKm = GetAircraftDistanceKm(it->second);

    const uint32_t green = lgfx::color888(0, 255, 0);
    const uint32_t dimGreen = lgfx::color888(0, 140, 0);
    const uint32_t yellow = lgfx::color888(255, 220, 0);

    backbuffer.fillScreen(lgfx::color888(0, 0, 0));
    backbuffer.drawCircle(119, 119, 118, dimGreen);
    backbuffer.setTextSize(1);
    backbuffer.setTextDatum(top_center);

    // Header and callsign
    backbuffer.setTextColor(dimGreen);
    backbuffer.drawString("FLIGHT DETAILS", 120, 18);

    String callsign = aircraft.callsign;
    callsign.trim();

    backbuffer.setTextColor(green);
    backbuffer.drawString(
        callsign.isEmpty() ? selectedAircraftIcao : callsign,
        120, 40
    );

    // Airport route
    if (selectedRouteAvailable) {
        backbuffer.setTextColor(yellow);
        backbuffer.setTextSize(2);

        backbuffer.drawString(
            selectedOrigin + " > " + selectedDestination,
            120, 64
        );

        backbuffer.setTextSize(1);
        backbuffer.setTextColor(dimGreen);

        // Shorten long airport names to fit
        String originName = selectedOriginName;
        String destinationName = selectedDestinationName;

        if (originName.length() > 25)
            originName = originName.substring(0, 22) + "...";

        if (destinationName.length() > 25)
            destinationName = destinationName.substring(0, 22) + "...";

        backbuffer.drawString(originName, 120, 92);
        backbuffer.drawString(destinationName, 120, 106);
    }
    else {
        backbuffer.setTextColor(yellow);
        backbuffer.drawString("Route unavailable", 120, 75);
    }

    // Flight metrics
    backbuffer.setTextDatum(top_left);
    backbuffer.setTextColor(green);
    backbuffer.setTextSize(1);

    backbuffer.drawString("DIST:", 38, 130);
    backbuffer.drawString(
        String(distanceKm, 1) + " km",
        102, 130
    );

    backbuffer.drawString("ALT:", 38, 150);
    backbuffer.drawString(
        String(aircraft.baroAltitude, 0) + " m",
        102, 150
    );

    backbuffer.drawString("SPEED:", 38, 170);
    backbuffer.drawString(
        String(aircraft.velocity * 3.6f, 0) + " km/h",
        102, 170
    );

    backbuffer.drawString("HDG:", 38, 190);
    backbuffer.drawString(
        String(aircraft.trueTrack, 0) + " deg",
        102, 190
    );

    backbuffer.setTextDatum(top_center);
    backbuffer.setTextColor(dimGreen);
    backbuffer.drawString("Hold BOOT to return", 120, 218);
}

void AircraftManager::LookupFlightRoute(const String& callsign)
{
    selectedRouteCallsign = callsign;
    selectedOrigin = "";
    selectedDestination = "";
    selectedOriginName = "";
    selectedDestinationName = "";
    selectedRouteAvailable = false;

    String cleanCallsign = callsign;
    cleanCallsign.trim();
    cleanCallsign.toUpperCase();

    if (cleanCallsign.isEmpty()) {
        return;
    }

    auto cached = routeCache.find(cleanCallsign);

    if (cached != routeCache.end()) {
        selectedOrigin = cached->second.origin;
        selectedDestination = cached->second.destination;
        selectedOriginName = cached->second.originName;
        selectedDestinationName = cached->second.destinationName;
        selectedRouteAvailable = cached->second.available;
        return;
    }

    Serial.print("[ROUTE] Looking up: ");
    Serial.println(cleanCallsign);

    // Show loading screen before the blocking HTTPS request.
    DrawRouteLoadingScreen(cleanCallsign);

    HttpResult result = http.Get(
        "https://api.adsbdb.com/v0/callsign/" + cleanCallsign,
        {},
        {}
    );

    FlightRoute route;

    if (result.success) {
        JsonDocument doc;

        DeserializationError error =
            deserializeJson(doc, result.response);

        if (!error) {
            JsonVariant origin =
                doc["response"]["flightroute"]["origin"];

            JsonVariant destination =
                doc["response"]["flightroute"]["destination"];

            if (!origin.isNull() && !destination.isNull()) {
                route.origin = origin["iata_code"].as<String>();
                route.destination = destination["iata_code"].as<String>();

                if (route.origin.isEmpty())
                    route.origin = origin["icao_code"].as<String>();

                if (route.destination.isEmpty())
                    route.destination = destination["icao_code"].as<String>();

                // Airport names from ADSBDB
                route.originName = origin["name"].as<String>();
                route.destinationName = destination["name"].as<String>();

                route.available =
                    !route.origin.isEmpty() &&
                    !route.destination.isEmpty();
            }
        }
    }

    selectedOrigin = route.origin;
    selectedDestination = route.destination;
    selectedOriginName = route.originName;
    selectedDestinationName = route.destinationName;
    selectedRouteAvailable = route.available;

    if (routeCache.size() >= 20) {
        routeCache.erase(routeCache.begin());
    }

    routeCache[cleanCallsign] = route;

    if (route.available) {
        Serial.printf(
            "[ROUTE] %s -> %s\n",
            route.origin.c_str(),
            route.destination.c_str()
        );
    } else {
        Serial.println("[ROUTE] Route unavailable");
    }
}
void AircraftManager::DrawRouteLoadingScreen(const String& callsign)
{
    const uint32_t green = lgfx::color888(0, 255, 80);
    const uint32_t dimGreen = lgfx::color888(0, 110, 0);
    const uint32_t yellow = lgfx::color888(255, 220, 0);

    // Draw directly to the physical display because
    // the normal sprite rendering loop is blocked.
    tft.fillScreen(lgfx::color888(0, 0, 0));
    tft.drawCircle(119, 119, 118, dimGreen);

    tft.setTextSize(1);
    tft.setTextDatum(top_center);

    tft.setTextColor(green);
    tft.drawString("FLIGHT DETAILS", 120, 42);

    tft.setTextColor(yellow);
    tft.drawString(callsign, 120, 82);

    tft.setTextColor(green);
    tft.drawString("LOOKING UP ROUTE...", 120, 125);

    // Simple three-dot loading indicator.
    tft.fillCircle(100, 155, 3, green);
    tft.fillCircle(120, 155, 3, yellow);
    tft.fillCircle(140, 155, 3, green);
}

void AircraftManager::DrawAircraftTrail(
    LGFX_Sprite& backbuffer,
    const TrackedAircraft& tracked,
    uint32_t color) const
{
    if (tracked.trail.size() < 2) {
        return;
    }

    for (size_t i = 1; i < tracked.trail.size(); ++i) {
        const auto& a = tracked.trail[i - 1];
        const auto& b = tracked.trail[i];

        auto [x1, y1] =
            ProjectCoordinateToScreen(a.latitude, a.longitude);

        auto [x2, y2] =
            ProjectCoordinateToScreen(b.latitude, b.longitude);

        // Brightness increases toward newest positions.
        float brightness =
            static_cast<float>(i) / (tracked.trail.size() - 1);

        uint8_t r = ((color >> 16) & 0xFF) * brightness;
        uint8_t g = ((color >> 8) & 0xFF) * brightness;
        uint8_t bl = (color & 0xFF) * brightness;

        uint32_t fadedColor = lgfx::color888(r, g, bl);

        backbuffer.drawLine(
            x1, y1,
            x2, y2,
            fadedColor
        );
    }
}
float AircraftManager::GetAircraftDistanceKm(
    const TrackedAircraft& tracked) const
{
    auto [aircraftLat, aircraftLon] =
        tracked.GetDisplayPosition();

    constexpr float KM_PER_DEG = 111.195f;

    const float northKm =
        (aircraftLat - static_cast<float>(lat)) *
        KM_PER_DEG;

    const float eastKm =
        (aircraftLon - static_cast<float>(lon)) *
        KM_PER_DEG *
        cosf(radians(static_cast<float>(lat)));

    return sqrtf(
        northKm * northKm +
        eastKm * eastKm
    );
}

void AircraftManager::DrawAirports(LGFX_Sprite& backbuffer) const
{
    struct Airport {
        const char* code;
        float latitude;
        float longitude;
    };

    const Airport airports[] = {
        {"YBG", 48.3301f, -70.9920f},
        {"YQB", 46.7911f, -71.3933f}
    };

    const uint32_t red = lgfx::color888(255, 50, 50);
    const uint32_t white = lgfx::color888(255, 220, 220);

    constexpr int CENTER = 119;
    constexpr int VISIBLE_RADIUS = 117;

    for (const auto& airport : airports) {
        auto [x, y] = ProjectCoordinateToScreen(
            airport.latitude,
            airport.longitude
        );

        const float dx = x - CENTER;
        const float dy = y - CENTER;

        // Don't draw outside the visible radar.
        if (dx * dx + dy * dy >
            VISIBLE_RADIUS * VISIBLE_RADIUS) {
            continue;
        }

        backbuffer.fillCircle(x, y, 3, red);

        backbuffer.setTextSize(1);
        backbuffer.setTextDatum(top_left);
        backbuffer.setTextColor(white);

        backbuffer.drawString(
        airport.code,
        x + 5,
        y - 14
        );
    }
}