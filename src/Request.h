#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <strings.h>

namespace picowconnect {
enum class Route { Invalid, Home, Status, WiFi, Update, Denied };

inline bool printable(const char* value, size_t minLen, size_t maxLen) {
    if (!value || strlen(value) < minLen || strlen(value) > maxLen) return false;
    for (; *value; ++value)
        if (uint8_t(*value) < 32 || *value == 127) return false;
    return true;
}

// The input is a NUL-terminated header block. Parse in place, without allocations.
inline Route parse(char* request, const char* key, size_t& length) {
    length = 0;
    char* line = strstr(request, "\r\n");
    if (!line) return Route::Invalid;
    *line = 0;
    Route route = Route::Invalid;
    if (!strcmp(request, "GET / HTTP/1.1")) route = Route::Home;
    if (!strcmp(request, "GET /status HTTP/1.1")) route = Route::Status;
    if (!strcmp(request, "POST /wifi HTTP/1.1")) route = Route::WiFi;
    if (!strcmp(request, "POST /update HTTP/1.1")) route = Route::Update;
    if (route == Route::Invalid) return route;

    bool authenticated = false, sizeSeen = false;
    for (line += 2; *line && *line != '\r';) {
        char* next = strstr(line, "\r\n");
        if (!next) return Route::Invalid;
        *next = 0;
        char* value = strchr(line, ':');
        if (!value) return Route::Invalid;
        *value++ = 0;
        while (*value == ' ' || *value == '\t') ++value;
        if (!strcasecmp(line, "Transfer-Encoding")) return Route::Invalid;
        if (!strcasecmp(line, "X-Pico-Key")) {
            if (authenticated || strcmp(value, key)) return Route::Denied;
            authenticated = true;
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
    if (route == Route::Home || route == Route::Status)
        return length == 0 ? route : Route::Invalid;
    if (!authenticated) return Route::Denied;
    if (route == Route::WiFi && (length < 10 || length > 96)) return Route::Invalid;
    if (route == Route::Update && (length < 4356 || length > 1015808)) return Route::Invalid;
    return route;
}
}  // namespace picowconnect
