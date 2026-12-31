#include "PicoWConnect.h"
#include <LittleFS.h>
#include <pico/cyw43_arch.h>
#include <Updater.h>
#include <Updater_Signing.h>
#if !ARDUINO_SIGNING
#error "Run python3 tools/device.py init to enable signed builds"
#endif
#include "Request.h"
#include "Portal.h"
#include "OtaPassword.h"
#include <pico/time.h>

using namespace picowconnect;
static_assert(FS_END - FS_START == 1048576 && FS_START == 269479936,
              "Select Pico W, 2 MB (Sketch: 1 MB, FS: 1 MB)");
namespace esp8266 {
extern UpdaterVerifyClass& updaterSigningVerifier;
}

namespace {
constexpr char nameFile[] = "/pwc.name";
constexpr char wifiFile[] = "/pwc.wifi";
constexpr char nextFile[] = "/pwc.tmp";

bool splitCredentials(char* data, size_t size, char*& password) {
    if (memchr(data, 0, size)) return false;
    data[size] = 0;
    password = strchr(data, '\n');
    if (!password) return false;
    *password++ = 0;
    return printable(data, 1, 32) && printable(password, 8, 63);
}
}

bool PicoWConnect::saveName(const char* name) {
    if (!name || !validName(name, strlen(name))) return false;
    if (defaultName_ == name) return !LittleFS.exists(nameFile) || LittleFS.remove(nameFile);
    File f = LittleFS.open(nextFile, "w");
    if (!f) return false;
    bool ok = f.print(name) == strlen(name);
    f.close();
    if (ok && LittleFS.rename(nextFile, nameFile)) return true;
    LittleFS.remove(nextFile);
    return false;
}

bool PicoWConnect::saveWiFi(const char* ssid, const char* password) {
    if (!printable(ssid, 1, 32) || !printable(password, 8, 63)) return false;
    File f = LittleFS.open(nextFile, "w");
    if (!f) return false;
    bool ok = f.print(ssid) == strlen(ssid) && f.write('\n') == 1 &&
              f.print(password) == strlen(password);
    f.close();
    if (ok && LittleFS.rename(nextFile, wifiFile)) return true;
    LittleFS.remove(nextFile);
    return false;
}

bool PicoWConnect::forgetWiFi() {
    return !LittleFS.exists(wifiFile) || LittleFS.remove(wifiFile);
}

bool PicoWConnect::connect() {
    File f = LittleFS.open(wifiFile, "r");
    char data[97], *password;
    if (!f) {
        info_ = LittleFS.exists(wifiFile) ? "Error de lectura de la red guardada." : "Sin red guardada.";
        return false;
    }
    info_ = "Datos de red guardados no válidos.";
    if (f.size() > 96) return false;
    size_t size = f.size();
    if (f.read(reinterpret_cast<uint8_t*>(data), size) != size ||
        !splitCredentials(data, size, password)) return false;
    f.close();
    WiFi.disconnectAP();
    WiFi.disconnect();
    WiFi.mode(WIFI_STA);
    WiFi.setTimeout(12000);
    WiFi.begin(data, password);
    uint32_t start = millis();
    int link = CYW43_LINK_DOWN;
    while (!WiFi.connected() && millis() - start < 15000) {
        link = cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA);
        if (link == CYW43_LINK_BADAUTH || link == CYW43_LINK_NONET) break;
        delay(50);
    }
    ap_ = false;
    if (WiFi.connected()) {
        info_ = "Conectada al router.";
        return true;
    }
    if (link == CYW43_LINK_BADAUTH)
        info_ = "Falló la autenticación. Revisa la contraseña y el modo WPA2.";
    else if (link == CYW43_LINK_NONET)
        info_ = "No se encontró la red guardada. Comprueba el nombre y la banda de 2,4 GHz.";
    else if (link == CYW43_LINK_JOIN && cyw43_state.wifi_join_state == 1)
        info_ = "Wi-Fi asociado, sin dirección IP. Comprueba el DHCP del router.";
    else
        info_ = "No se pudo conectar a la red guardada. Revisa la señal, WPA2 y la contraseña.";
    WiFi.disconnect();
    return false;
}

bool PicoWConnect::startAP() {
    WiFi.disconnect();
    WiFi.disconnectAP();
    // Take one snapshot before starting the AP, so scanning never interrupts setup.
    networks_ = "";
    int count = WiFi.scanNetworks();
    for (int i = 0; i < count && i < 32; ++i) {
        const char* ssid = WiFi.SSID(i);
        if (!ssid) continue;
        char name[33] = {};
        strncpy(name, ssid, 32);
        if (!printable(name, 1, 32)) continue;
        networks_ += name;
        networks_ += '\n';
    }
    WiFi.scanDelete();
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    IPAddress address(192, 168, 4, 1);
    WiFi.softAPConfig(address, address, IPAddress(255, 255, 255, 0));
    ap_ = WiFi.softAP(name_.c_str());
    if (ap_ && server_.port() == 80) {
        dns_.setTTL(0);
        captive_ = dns_.start(53, "*", address);
    }
    return ap_;
}

bool PicoWConnect::begin(const char* name, Mode mode, bool formatOnFail) {
    if (running_ || !printable(name, 1, 32) ||
        esp8266::updaterSigningVerifier.length() != 256)
        return false;
    LittleFS.setConfig(LittleFSConfig(formatOnFail));
    if (!LittleFS.begin()) return false;
    defaultName_ = name;
    name_ = name;
    File saved = LittleFS.open(nameFile, "r");
    if (saved) {
        char data[25] = {};
        size_t n = saved.size();
        if (n < sizeof(data) && saved.read(reinterpret_cast<uint8_t*>(data), n) == n &&
            validName(data, n)) name_ = data;
        saved.close();
    }
    if (validName(deviceName(), name_.length())) WiFi.setHostname(deviceName());
    mode_ = mode;
    if (mode == Mode::AccessPoint || !connect()) {
        if (mode == Mode::Station || !startAP()) return false;
    }
    server_.begin();
    lastTry_ = millis();
    running_ = bool(server_);
    return running_;
}

void PicoWConnect::poll() {
    if (!running_) return;
    if (restart_) {
        delay(300);
        rp2040.restart();
        return;
    }
    if (openSetup_) {
        openSetup_ = false;
        server_.end();
        if (!startAP()) {
            if (!connect()) startAP();
        }
        server_.begin();
        lastTry_ = millis();
        return;
    }
    const bool lost = !ap_ && !WiFi.connected() && millis() - lastTry_ > 5000;
    const bool retry = ap_ && mode_ == Mode::Auto && !active_ &&
                       millis() - lastTry_ > 180000;
    if (lost || retry) {
        lastTry_ = millis();
        if (retry && (!LittleFS.exists(wifiFile) || WiFi.softAPgetStationNum())) return;
        closeClient();
        server_.end();
        if (captive_) {
            dns_.stop();
            captive_ = false;
        }
        if (!connect() && mode_ == Mode::Auto) startAP();
        server_.begin();
        lastTry_ = millis();
        return;
    }
    if (captive_) dns_.processNextRequest();
    serve();
}

void PicoWConnect::closeClient() {
    if (uploading_) {
        Update.end(); // Incomplete transfers cannot be committed.
        LittleFS.remove("/firmware.bin");
    }
    client_.stop(300);
    changingPassword_ = false;
    active_ = uploading_ = renaming_ = readingBody_ = false;
    used_ = remaining_ = 0;
}

void PicoWConnect::reply(int code, const char* message, const char* type) {
    client_.printf("HTTP/1.1 %d %s\r\nConnection: close\r\nCache-Control: no-store\r\n"
                   "X-Frame-Options: DENY\r\nContent-Type: %s; charset=utf-8\r\n"
                   "Content-Length: %u\r\n\r\n", code, code == 200 ? "OK" : "Error",
                   type, unsigned(strlen(message)));
    client_.print(message);
    closeClient();
}

namespace {
String jsonString(const char* raw) {
    String value;
    value += '"';
    if (raw) for (; *raw; ++raw) {
        if (*raw == '"' || *raw == '\\') value += '\\';
        value += uint8_t(*raw) < 32 ? '?' : *raw;
    }
    value += '"';
    return value;
}
}

void PicoWConnect::sendStats() {
    FSInfo fs = {};
    if (!LittleFS.info(fs)) return reply(500, "LittleFS no disponible.");
    const bool linked = !ap_ && WiFi.connected();
    String ssid = linked ? String(WiFi.SSID()) : String("");
    char signal[16] = "null";
    if (linked) snprintf(signal, sizeof(signal), "%ld", long(WiFi.RSSI()));
    // Headers have been consumed. Reuse the receive buffer instead of the stack.
    int n = snprintf(buffer_, sizeof(buffer_),
        "{\"version\":\"%s\",\"name\":%s,\"mode\":\"%s\",\"ip\":\"%s\","
        "\"ssid\":%s,\"rssi\":%s,\"uptime\":%lu,\"cpuMHz\":%u,"
        "\"heapFree\":%u,\"heapTotal\":%u,\"fsUsed\":%u,\"fsTotal\":%u,"
        "\"otaProtected\":%s,\"autoMode\":%s,\"info\":%s}",
        version(), jsonString(deviceName()).c_str(), ap_ ? "AP" : "STA", ip().toString().c_str(),
        jsonString(ssid.c_str()).c_str(), signal, (unsigned long)(time_us_64() / 1000000ULL),
        unsigned(rp2040.f_cpu() / 1000000), unsigned(rp2040.getFreeHeap()), unsigned(rp2040.getTotalHeap()),
        unsigned(fs.usedBytes), unsigned(fs.totalBytes), ota::enabled() ? "true" : "false",
        mode_ == Mode::Auto ? "true" : "false", jsonString(info_).c_str());
    if (n < 0 || size_t(n) >= sizeof(buffer_)) return reply(500, "Error de estadísticas.");
    reply(200, buffer_, "application/json");
}

void PicoWConnect::dispatch() {
    const char* password = nullptr;
    Route route = parse(buffer_, remaining_, &password);
    if (route == Route::Update || route == Route::Password) {
        bool ok = ota::authorized(password);
        memset(buffer_, 0, used_);
        if (!ok) return reply(403, "Contraseña OTA incorrecta o ausente.");
    }
    used_ = 0;
    switch (route) {
    case Route::Home:
        if (render_) {
            String page = render_();
            return reply(200, page.c_str(), "text/html");
        }
        return reply(200, home_ ? home_ : defaultHomeHTML, "text/html");
    case Route::Setup:
        return reply(200, setupHTML, "text/html");
    case Route::Stats:
        return sendStats();
    case Route::Password:
        changingPassword_ = true;
        break;
    case Route::Configure:
        if (ap_ || mode_ != Mode::Auto) return reply(409, "Modo no compatible.");
        openSetup_ = true;
        return reply(200, "Abriendo la red de configuración…");
    case Route::Name:
        return reply(200, deviceName());
    case Route::Version:
        return reply(200, version());
    case Route::Rename:
        renaming_ = true;
        break;
    case Route::Info:
        return reply(200, info_);
    case Route::Status:
        return reply(200, ap_ ? "AP" : "STA");
    case Route::Networks:
        if (!ap_) return reply(403, "Solo disponible durante la configuración.");
        return reply(200, networks_.c_str());
    case Route::Probe:
        if (!captive_) return reply(404, "Ruta desconocida.");
        client_.print("HTTP/1.1 302 Found\r\nLocation: http://192.168.4.1/setup\r\n"
                      "Cache-Control: no-store\r\nConnection: close\r\nContent-Length: 0\r\n\r\n");
        return closeClient();
    case Route::WiFi:
        if (!ap_) return reply(403, "Conéctate al punto de acceso para configurar la red.");
        break;
    case Route::Update: {
        if (Update.isRunning()) return reply(409, "Hay otra actualización en curso.");
        LittleFS.remove("/firmware.bin");
        FSInfo info;
        if (!LittleFS.info(info) || info.usedBytes + remaining_ + 32768 > info.totalBytes ||
            !Update.begin(remaining_, U_FLASH))
            return reply(507, "Espacio insuficiente para el firmware.");
        uploading_ = true;
        break;
    }
    default:
        return reply(400, "Petición o tamaño incorrecto.");
    }
    readingBody_ = true;
}

void PicoWConnect::serve() {
    if (!active_) {
        client_ = server_.accept();
        if (!client_) return;
        started_ = lastByte_ = millis();
        active_ = true;
    }
    if (millis() - lastByte_ > 8000 || millis() - started_ > 180000 ||
        (!client_.connected() && !client_.available())) return closeClient();

    if (!readingBody_) {
        for (int i = 0; i < 512 && client_.available(); ++i) {
            int c = client_.read();
            if (c <= 0 || used_ >= sizeof(buffer_) - 1) return reply(400, "Cabecera inválida.");
            lastByte_ = millis();
            buffer_[used_++] = char(c);
            if (used_ >= 4 && !memcmp(buffer_ + used_ - 4, "\r\n\r\n", 4)) {
                buffer_[used_] = 0;
                return dispatch();
            }
        }
        return;
    }
    if (!client_.available()) return;
    size_t count = remaining_ < sizeof(buffer_) ? remaining_ : sizeof(buffer_);
    int n = client_.read(buffer_ + used_, count);
    if (n <= 0) return;
    lastByte_ = millis();
    remaining_ -= n;
    if (uploading_) {
        if (Update.write(reinterpret_cast<uint8_t*>(buffer_), n) != size_t(n))
            return reply(500, "Error de escritura.");
        if (remaining_) return;
        uploading_ = false;
        if (!Update.end()) {
            LittleFS.remove("/firmware.bin");
            return reply(422, "Firmware o firma inválidos.");
        }
        restart_ = true;
        return reply(200, "Firma verificada. Reiniciando la Pico…");
    }
    used_ += n;
    if (remaining_) return;
    if (changingPassword_) {
        bool remove = used_ == 1 && buffer_[0] == '-';
        bool valid = remove || validPassword(buffer_, used_);
        buffer_[used_] = 0;
        bool saved = valid && ota::save(remove ? nullptr : buffer_);
        memset(buffer_, 0, used_);
        if (!valid) return reply(400, "La contraseña debe tener entre 8 y 64 caracteres ASCII sin espacios.");
        if (!saved) return reply(500, "No se pudo guardar la contraseña OTA.");
        return reply(200, remove ? "Contraseña OTA desactivada." : "Contraseña OTA guardada.");
    }
    if (renaming_) {
        if (!validName(buffer_, used_)) return reply(400, "Nombre no válido.");
        buffer_[used_] = 0;
        if (name_ == buffer_) return reply(200, "El nombre ya está en uso en esta Pico.");
        if (!saveName(buffer_)) return reply(500, "No se pudo guardar el nombre.");
        restart_ = true;
        return reply(200, "Nombre guardado. Reiniciando la Pico…");
    }
    char* password;
    if (!splitCredentials(buffer_, used_, password)) return reply(400, "SSID o contraseña inválidos.");
    if (!saveWiFi(buffer_, password)) return reply(500, "Error al guardar la red.");
    restart_ = true;
    reply(200, "Red guardada. La Pico se reiniciará. Consulta la IP por USB o en el router.");
}
