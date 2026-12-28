#include "HttpRequestManager.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// =====================================
// QUERY STRING BUILDER
// =====================================

String HttpRequestManager::BuildQueryString(
    const std::vector<std::pair<String, String>>& params
) const
{
    if (params.empty()) {
        return "";
    }

    String queryStream = "?";
    bool first = true;

    for (const auto& [key, value] : params) {
        if (!first) {
            queryStream += "&";
        }

        queryStream += key + "=" + value;
        first = false;
    }

    return queryStream;
}

// =====================================
// HTTP GET
// =====================================

HttpResult HttpRequestManager::Get(
    const String& url,
    const std::vector<std::pair<String, String>>& params,
    const std::vector<std::pair<String, String>>& headers)
{
    HttpResult result{false, 0, "", ""};

    const String fullUrl = url + BuildQueryString(params);

    Serial.println();
    Serial.println("========== HTTP GET DEBUG ==========");
    Serial.print("[HTTP] Endpoint: ");
    Serial.println(url);

    Serial.print("[WiFi] Status: ");
    Serial.println(WiFi.status());

    Serial.print("[WiFi] IP: ");
    Serial.println(WiFi.localIP());

    Serial.print("[MEM] Free heap: ");
    Serial.println(ESP.getFreeHeap());

    if (WiFi.status() != WL_CONNECTED) {
        result.errorMessage = "WiFi not connected";
        Serial.println("[HTTP] ERROR: WiFi not connected");
        return result;
    }

    IPAddress resolvedIP;

    if (WiFi.hostByName("opensky-network.org", resolvedIP)) {
        Serial.print("[DNS] Resolved: ");
        Serial.println(resolvedIP);
    } else {
        Serial.println("[DNS] FAILED");
    }

    // The secure client must outlive HTTPClient.
    WiFiClientSecure secureClient;
    HTTPClient http;

    // TEMPORARY DIAGNOSTIC ONLY.
    // Certificate verification is disabled.
    secureClient.setInsecure();

    secureClient.setTimeout(10000);
    http.setTimeout(10000);
    http.setConnectTimeout(10000);
    http.setReuse(false);

    Serial.println("[HTTPS] Initializing GET...");

    if (!http.begin(secureClient, fullUrl)) {
        result.errorMessage = "HTTPS initialization failed";
        Serial.println("[HTTPS] begin() FAILED");
        http.end();
        return result;
    }

    for (const auto& header : headers) {
        http.addHeader(header.first, header.second);
    }

    Serial.println("[HTTPS] Sending GET...");

    unsigned long startTime = millis();
    int responseCode = http.GET();
    unsigned long elapsed = millis() - startTime;

    result.statusCode = responseCode;

    Serial.print("[HTTP] Status: ");
    Serial.println(responseCode);

    Serial.print("[HTTP] Duration: ");
    Serial.print(elapsed);
    Serial.println(" ms");

    if (responseCode >= 200 && responseCode < 300) {
        result.success = true;
        result.response = http.getString();

        Serial.print("[HTTP] Response size: ");
        Serial.print(result.response.length());
        Serial.println(" bytes");

        Serial.println("[HTTP] GET successful");
    } else {
        result.success = false;

        if (responseCode > 0) {
            result.response = http.getString();
            result.errorMessage =
                "HTTP status " + String(responseCode);
        } else {
            result.errorMessage =
                http.errorToString(responseCode);
        }

        Serial.print("[HTTP] ERROR: ");
        Serial.println(result.errorMessage);

        if (responseCode > 0) {
            Serial.print("[HTTP] Body preview: ");
            Serial.println(result.response.substring(0, 200));
        }
    }

    http.end();

    Serial.println("====================================");
    return result;
}

// =====================================
// HTTP POST
// =====================================

HttpResult HttpRequestManager::Post(
    const String& url,
    const String& body,
    const std::vector<std::pair<String, String>>& headers)
{
    HttpResult result{false, 0, "", ""};

    Serial.println();
    Serial.println("========== HTTP POST DEBUG ==========");
    Serial.println("[HTTP] Starting POST request");

    if (WiFi.status() != WL_CONNECTED) {
        result.errorMessage = "WiFi not connected";
        Serial.println("[POST] ERROR: WiFi not connected");
        return result;
    }

    // Fresh clients for every request.
    WiFiClientSecure secureClient;
    HTTPClient http;

    // TEMPORARY DIAGNOSTIC ONLY.
    // Replace with proper CA certificate verification.
    secureClient.setInsecure();

    secureClient.setTimeout(10000);
    http.setTimeout(10000);
    http.setConnectTimeout(10000);
    http.setReuse(false);

    if (!http.begin(secureClient, url)) {
        result.errorMessage = "HTTPS POST initialization failed";
        Serial.println("[POST] begin() FAILED");
        http.end();
        return result;
    }

    for (const auto& header : headers) {
        http.addHeader(header.first, header.second);
    }

    Serial.println("[POST] Sending request...");

    unsigned long startTime = millis();
    int responseCode = http.POST(body);
    unsigned long elapsed = millis() - startTime;

    result.statusCode = responseCode;

    Serial.print("[POST] Status: ");
    Serial.println(responseCode);

    Serial.print("[POST] Duration: ");
    Serial.print(elapsed);
    Serial.println(" ms");

    if (responseCode >= 200 && responseCode < 300) {
        result.success = true;
        result.response = http.getString();

        Serial.println("[POST] Request successful");
        Serial.print("[POST] Response size: ");
        Serial.println(result.response.length());
    } else {
        result.success = false;

        if (responseCode > 0) {
            result.response = http.getString();
            result.errorMessage =
                "HTTP status " + String(responseCode);
        } else {
            result.errorMessage =
                http.errorToString(responseCode);
        }

        Serial.print("[POST] ERROR: ");
        Serial.println(result.errorMessage);

        // Do not print authentication response bodies,
        // tokens, secrets, or authorization headers.
    }

    http.end();

    Serial.println("====================================");
    return result;
}