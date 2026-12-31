#include "../src/Request.h"
#include <cassert>
#include <string>

using namespace picowconnect;
static Route request(std::string text) {
    size_t bytes = 0;
    return parse(text.data(), bytes);
}

int main() {
    const std::string binary = "Content-Type: application/octet-stream\r\n";
    const std::string post = "POST /update HTTP/1.1\r\n";
    const std::string wifi = "POST /wifi HTTP/1.1\r\n";
    const std::string size = "Content-Length: ";
    assert(request("GET / HTTP/1.1\r\nHost: pico\r\n\r\n") == Route::Home);
    assert(request("GET /home HTTP/1.1\r\n\r\n") == Route::Home);
    assert(request("GET /setup HTTP/1.1\r\n\r\n") == Route::Setup);
    assert(request("GET /setup/ HTTP/1.1\r\n\r\n") == Route::Setup);
    assert(request("GET /stats HTTP/1.1\r\n\r\n") == Route::Stats);
    const auto setKey = "POST /ota-password HTTP/1.1\r\n" + binary;
    assert(request(setKey + size + "1\r\n\r\n") == Route::Password);
    assert(request(setKey + size + "8\r\n\r\n") == Route::Password);
    assert(request(setKey + size + "7\r\n\r\n") == Route::Invalid);
    assert(request(setKey + size + "65\r\n\r\n") == Route::Invalid);
    assert(request("POST /setup-ap HTTP/1.1\r\n" + binary + size + "0\r\n\r\n") == Route::Configure);
    assert(request("POST /setup-ap HTTP/1.1\r\nContent-Length: 0\r\n\r\n") == Route::Invalid);
    const std::string auth = "X-OTA-Password: example-1\r\n";
    const char* password = nullptr;
    size_t count = 0;
    auto upload = post + auth + binary + size + "9000\r\n\r\n";
    assert(parse(upload.data(), count, &password) == Route::Update);
    assert(count == 9000 && password && !strcmp(password, "example-1"));
    auto twice = setKey + auth + auth + size + "10\r\n\r\n";
    assert(parse(twice.data(), count, &password) == Route::Invalid);
    auto noKey = post + binary + size + "9000\r\n\r\n";
    assert(parse(noKey.data(), count, &password) == Route::Update && !password);
    assert(!validPassword("contains space", 14));
    assert(!validPassword("a\0bcdefgh", 9));
    assert(request("GET /name HTTP/1.1\r\n\r\n") == Route::Name);
    assert(request("GET /version HTTP/1.1\r\n\r\n") == Route::Version);
    const auto rename = "POST /name HTTP/1.1\r\n" + binary + size;
    assert(request(rename + "24\r\n\r\n") == Route::Rename);
    assert(request(rename + "0\r\n\r\n") == Route::Invalid);
    assert(request(rename + "25\r\n\r\n") == Route::Invalid);
    assert(request("POST /name HTTP/1.1\r\nContent-Length: 3\r\n\r\n") == Route::Invalid);
    for (auto good : {"a", "Sala-2", "PicoW-7B162B", "abcdefghijklmnopqrstuvwx"})
        assert(validName(good, strlen(good)));
    for (auto bad : {"", "-pico", "pico-", "mi pico", "pico.local", "a/b", "abcdefghijklmnopqrstuvwxy"})
        assert(!validName(bad, strlen(bad)));
    assert(!validName("aa\0bb", 5));
    assert(request("GET /info HTTP/1.1\r\n\r\n") == Route::Info);
    assert(request("GET /status HTTP/1.1\r\n\r\n") == Route::Status);
    assert(request("GET /generate_204 HTTP/1.1\r\n\r\n") == Route::Probe);
    assert(request("GET /hotspot-detect.html HTTP/1.0\r\n\r\n") == Route::Probe);
    assert(request("GET /networks HTTP/1.1\r\n\r\n") == Route::Networks);
    assert(request("OPTIONS /wifi HTTP/1.1\r\n\r\n") == Route::Invalid);
    assert(request(wifi + binary + size + "12\r\n\r\n") == Route::WiFi);
    assert(request(post + size + "8000\r\n\r\n") == Route::Invalid);
    assert(request(post + "Content-Type: text/plain\r\n\r\n") == Route::Invalid);
    assert(request(post + binary + binary + size + "6000\r\n\r\n") == Route::Invalid);
    assert(request(post + binary + "content-length: 1015808\r\n\r\n") == Route::Update);
    assert(request(wifi + binary + size + "96\r\n\r\n") == Route::WiFi);
    assert(request(wifi + binary + size + "97\r\n\r\n") == Route::Invalid);
    assert(request(wifi + binary + size + "9\r\n\r\n") == Route::Invalid);
    for (auto bad : {"", "-1", "4355", "1015809", "429496729600", "5a55", "9999\r\nContent-Length: 9999",
                     "9999\r\nTransfer-Encoding: chunked"}) {
        assert(request(post + binary + size + bad + "\r\n\r\n") == Route::Invalid);
    }
    assert(!printable(nullptr, 1, 32));
    assert(!printable("bad\nname", 1, 32));
    assert(printable("Mi Wi-Fi", 1, 32));
}
