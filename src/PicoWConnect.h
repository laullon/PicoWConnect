#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>

class PicoWConnect {
public:
    enum class Mode { Auto, AccessPoint, Station };
    explicit PicoWConnect(uint16_t port = 80) : server_(port) {}
    PicoWConnect(const PicoWConnect&) = delete;
    PicoWConnect& operator=(const PicoWConnect&) = delete;

    bool begin(const char* apName, Mode mode = Mode::Auto, bool formatOnFail = false);
    static constexpr const char* version() { return "0.4.0"; }
    const char* deviceName() const { return name_.c_str(); }
    // Keep static HTML alive for the lifetime of the server. Last registration wins.
    void setHomePage(const char* html) { home_ = html; render_ = nullptr; }
    void onHome(String (*render)()) { render_ = render; home_ = nullptr; }
    bool saveName(const char* name);
    bool saveWiFi(const char* ssid, const char* password);
    bool forgetWiFi();
    void poll();
    bool isAP() const { return ap_; }
    const char* connectionInfo() const { return info_; }
    bool updating() const { return uploading_; }
    IPAddress ip() const { return ap_ ? WiFi.softAPIP() : WiFi.localIP(); }

private:
    bool connect();
    bool startAP();
    void serve();
    void dispatch();
    void reply(int status, const char* message, const char* type = "text/plain");
    void sendStats();
    const char* home_ = nullptr;
    String (*render_)() = nullptr;
    bool changingPassword_ = false, openSetup_ = false;
    void closeClient();

    WiFiServer server_;
    WiFiClient client_;
    DNSServer dns_;
    bool captive_ = false;
    String name_, defaultName_, networks_;
    const char* info_ = "Punto de acceso";
    Mode mode_ = Mode::Auto;
    bool ap_ = false, running_ = false, uploading_ = false, active_ = false;
    bool renaming_ = false;
    bool readingBody_ = false, restart_ = false;
    uint32_t lastTry_ = 0, lastByte_ = 0, started_ = 0;
    size_t used_ = 0, remaining_ = 0;
    char buffer_[3072];
};
