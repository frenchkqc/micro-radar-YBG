#pragma once

#include "Aircraft.h"
#include <deque>


struct TrackedAircraft {
    Aircraft state;
    unsigned long lastSeen;

    // blending state
    float blendFromLat = 0.0f;
    float blendFromLon = 0.0f;
    float blendAlpha = 1.0f;  // 1.0 = blend complete, no interpolation active

    unsigned long lastTick = 0;
    struct TrailPoint {
        float latitude;
        float longitude;
    };

    std::deque<TrailPoint> trail;
    static constexpr size_t MAX_TRAIL_POINTS = 20;

    // first appearance, no blend needed
    TrackedAircraft(const Aircraft& ac, unsigned long now)
    : state(ac),
      lastSeen(now),
      blendFromLat(ac.latitude),
      blendFromLon(ac.longitude),
      blendAlpha(1.0f)
{
    trail.push_back({ac.latitude, ac.longitude});
}


    // subsequent update — blend from current visual position
    void Update(const Aircraft& newState, unsigned long now)
{
    auto [curLat, curLon] = GetDisplayPosition();

    blendFromLat = curLat;
    blendFromLon = curLon;
    blendAlpha = 0.0f;

    state = newState;
    lastSeen = now;

    // Store only actual reported positions.
    if (trail.empty() ||
        trail.back().latitude != newState.latitude ||
        trail.back().longitude != newState.longitude) {

        trail.push_back({
            newState.latitude,
            newState.longitude
        });

        if (trail.size() > MAX_TRAIL_POINTS) {
            trail.pop_front();
        }
    }
}

    void Tick() {
        unsigned long now = millis();
        float deltaSeconds = (now - lastTick) / 1000.0f;
        lastTick = now;

        const float blendSpeed = 0.15f; // lower = slower, higher = faster
        blendAlpha = min(blendAlpha + deltaSeconds * blendSpeed, 1.0f);
    }

    std::pair<float, float> GetDisplayPosition() const {
        auto [deadLat, deadLon] = PredictPosition();

        if (blendAlpha >= 1.0f)
            return { deadLat, deadLon };

        // ease-in-out for smoother feel
        float t = blendAlpha * blendAlpha * (3.0f - 2.0f * blendAlpha);

        return {
            blendFromLat + t * (deadLat - blendFromLat),
            blendFromLon + t * (deadLon - blendFromLon)
        };
    }

    std::pair<float, float> PredictPosition() const {
        float dataAgeOnArrival = 0.0f;
        if (state.timePosition > 0 && state.lastContact > 0)
            dataAgeOnArrival = (float)(state.lastContact - state.timePosition);

        float localElapsed = (millis() - lastSeen) / 1000.0f;
        float dt = localElapsed + dataAgeOnArrival;

        float headingRad = radians(state.trueTrack);
        const float latMetersPerDeg = 111320.0f;
        float deltaLat = (state.velocity * dt * cos(headingRad)) / latMetersPerDeg;
        float deltaLon = (state.velocity * dt * sin(headingRad)) / (latMetersPerDeg * cos(radians(state.latitude)));

        return { state.latitude + deltaLat, state.longitude + deltaLon };
    }
};