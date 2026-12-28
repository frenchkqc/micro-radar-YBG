#pragma once

#include <map>

#include "models/TrackedAircraft.h"
#include "ConfigurationWebServer.h"
#include "OpenSkyAuthTokenHandler.h"
#include "LGFX.h"

class AircraftManager
{
private:
    double lat = 0.0;
    double lon = 0.0;
    double rad = 0.2;
    std::map<String, TrackedAircraft> trackedAircraft;
    float radarRadiusKm = 200.0f;


    bool displayInfoText = true;
    bool displayTriangles = true;

    unsigned long fetchInterval = 0;
    unsigned long lastFetch = 999999;

    ConfigurationWebServer& configServer;
    OpenSkyAuthTokenHandler& authHandler;
    HttpRequestManager& http;
    LGFX& tft;

    void DrawRadarCircles(LGFX_Sprite& backbuffer) const;
    void DrawAirports(LGFX_Sprite& backbuffer) const;

    std::pair<int, int> ProjectCoordinateToScreen(float predLat, float predLon) const;
    void DrawAircraftInfo(LGFX_Sprite& backbuffer, int x, int y, const TrackedAircraft& tracked) const;
    void DrawAircraftTriangle(LGFX_Sprite& backbuffer,int x,int y,const TrackedAircraft& tracked,uint32_t color) const;
    bool showingAircraftDetails = false;
String selectedAircraftIcao = "";
unsigned long lastDetailsInteraction = 0;

struct FlightRoute {
    String origin;
    String destination;
    String originName;
    String destinationName;
    bool available = false;
};

std::map<String, FlightRoute> routeCache;

String selectedRouteCallsign = "";
String selectedOrigin = "";
String selectedDestination = "";
String selectedOriginName = "";
String selectedDestinationName = "";

bool selectedRouteAvailable = false;

void LookupFlightRoute(const String& callsign);

void DrawRouteLoadingScreen(const String& callsign);

void DrawAircraftTrail(
    LGFX_Sprite& backbuffer,
    const TrackedAircraft& tracked,
    uint32_t color) const;

float GetAircraftDistanceKm(
const TrackedAircraft& tracked) const;

public:
    AircraftManager(ConfigurationWebServer& config, OpenSkyAuthTokenHandler& auth, HttpRequestManager& httpManager, LGFX& tftGfx)
        : configServer(config), authHandler(auth), http(httpManager), tft(tftGfx)
    {
    }
    ~AircraftManager() = default;

    void Initialise();
    void Update();
    void Draw(LGFX_Sprite& backbuffer);
    void NextAircraft();
void CloseAircraftDetails();
bool IsShowingAircraftDetails() const;
void DrawAircraftDetails(LGFX_Sprite& backbuffer);

};