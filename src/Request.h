#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <strings.h>

namespace picowconnect {
enum class Route { Invalid, Home, Setup, Stats, Password, Configure, Status, Info, Version, Name, Rename, WiFi, Update, Networks, Probe };

inline bool printable(const char* value, size_t minLen, size_t maxLen) {
    if (!value || strlen(value) < minLen || strlen(value) > maxLen) return false;
    for (; *value; ++value)
        if (uint8_t(*value) < 32 || *value == 127) return false;
    return true;
}

// A single ASCII label that works as an SSID, DHCP hostname and mDNS name.
inline bool validName(const char* name, size_t size) {
    if (!name || size == 0 || size > 24 || name[0] == '-' || name[size-1] == '-') return false;
    for (size_t i = 0; i < size; ++i) {
        char c = name[i];
        if (c != '-' && !(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') &&
            !(c >= '0' && c <= '9')) return false;
    }
    return true;
}

inline bool validPassword(const char* data, size_t length) {
    if (!data || length < 8 || length > 64) return false;
    for (size_t i = 0; i < length; ++i)
        if (data[i] < '!' || data[i] > '~') return false;
    return true;
}

// The input is a NUL-terminated header block. Parse in place, without allocations.
inline Route parse(char* request, size_t& length, const char** password = nullptr) {
    length = 0;
    if (password) *password = nullptr;
    char* line = strstr(request, "\r\n");
    if (!line) return Route::Invalid;
    *line = 0;
    Route route = Route::Invalid;
    if (!strncmp(request, "GET /", 5) &&
        (strstr(request, " HTTP/1.1") || strstr(request, " HTTP/1.0"))) route = Route::Probe;
    if (!strcmp(request, "GET /networks HTTP/1.1")) route = Route::Networks;
    if (!strcmp(request, "GET / HTTP/1.1") || !strcmp(request, "GET / HTTP/1.0")) route = Route::Home;
    if (!strcmp(request, "GET /home HTTP/1.1")) route = Route::Home;
    if (!strcmp(request, "GET /setup HTTP/1.1") || !strcmp(request, "GET /setup/ HTTP/1.1") ||
        !strcmp(request, "GET /setup HTTP/1.0")) route = Route::Setup;
    if (!strcmp(request, "GET /stats HTTP/1.1")) route = Route::Stats;
    if (!strcmp(request, "POST /ota-password HTTP/1.1")) route = Route::Password;
    if (!strcmp(request, "POST /setup-ap HTTP/1.1")) route = Route::Configure;
    if (!strcmp(request, "GET /name HTTP/1.1")) route = Route::Name;
    if (!strcmp(request, "POST /name HTTP/1.1")) route = Route::Rename;
    if (!strcmp(request, "GET /version HTTP/1.1")) route = Route::Version;
    if (!strcmp(request, "GET /info HTTP/1.1")) route = Route::Info;
    if (!strcmp(request, "GET /status HTTP/1.1")) route = Route::Status;
    if (!strcmp(request, "POST /wifi HTTP/1.1")) route = Route::WiFi;
    if (!strcmp(request, "POST /update HTTP/1.1")) route = Route::Update;
    if (route == Route::Invalid) return route;

    bool binary = false, sizeSeen = false;
    for (line += 2; *line && *line != '\r';) {
        char* next = strstr(line, "\r\n");
        if (!next) return Route::Invalid;
        *next = 0;
        char* value = strchr(line, ':');
        if (!value) return Route::Invalid;
        *value++ = 0;
        while (*value == ' ' || *value == '\t') ++value;
        if (!strcasecmp(line, "X-OTA-Password")) {
            if (!password || *password || !validPassword(value, strlen(value))) return Route::Invalid;
            *password = value;
        }
        if (!strcasecmp(line, "Transfer-Encoding")) return Route::Invalid;
        // Browser cross-origin forms cannot send this type without a preflight.
        if (!strcasecmp(line, "Content-Type")) {
            if (binary || strcasecmp(value, "application/octet-stream")) return Route::Invalid;
            binary = true;
        }
        if (!strcasecmp(line, "Content-Length")) {
            if (sizeSeen || !*value) return Route::Invalid;
            sizeSeen = true;
            for (; *value; ++value) {
                if (*value < '0' || *value > '9') return Route::Invalid;
                length = length * 10 + (*value - '0');
                if (length > 1048576) return Route::Invalid;
            }
        }
        line = next + 2;
    }
    if (strcmp(line, "\r\n")) return Route::Invalid;
    if (route == Route::Password)
        return binary && (length == 1 || (length >= 8 && length <= 64)) ? route : Route::Invalid;
    if (route == Route::Configure)
        return binary && sizeSeen && length == 0 ? route : Route::Invalid;
    if (route != Route::WiFi && route != Route::Update && route != Route::Rename)
        return length == 0 ? route : Route::Invalid;
    if (!binary) return Route::Invalid;
    if (route == Route::Rename && (length == 0 || length > 24)) return Route::Invalid;
    if (route == Route::WiFi && (length < 10 || length > 96)) return Route::Invalid;
    if (route == Route::Update && (length < 4356 || length > 1015808)) return Route::Invalid;
    return route;
}
}  // namespace picowconnect
