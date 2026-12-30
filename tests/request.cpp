#include "../src/Request.h"
#include <cassert>
#include <string>

using namespace picowconnect;
static constexpr char key[] = "0123456789abcdef";

static Route request(std::string text) {
    size_t bytes = 0;
    return parse(text.data(), key, bytes);
}

int main() {
    const std::string auth = "X-Pico-Key: " + std::string(key) + "\r\n";
    const std::string post = "POST /update HTTP/1.1\r\n";
    const std::string wifi = "POST /wifi HTTP/1.1\r\n";
    const std::string size = "Content-Length: ";
    assert(request("GET / HTTP/1.1\r\nHost: pico\r\n\r\n") == Route::Home);
    assert(request("GET /status HTTP/1.1\r\n\r\n") == Route::Status);
    assert(request("GET /update HTTP/1.1\r\n\r\n") == Route::Invalid);
    assert(request(post + size + "8000\r\n\r\n") == Route::Denied);
    assert(request(post + "X-Pico-Key: wrong\r\n\r\n") == Route::Denied);
    assert(request(post + auth + auth + size + "6000\r\n\r\n") == Route::Denied);
    assert(request(post + auth + "content-length: 1015808\r\n\r\n") == Route::Update);
    assert(request(wifi + auth + size + "96\r\n\r\n") == Route::WiFi);
    assert(request(wifi + auth + size + "97\r\n\r\n") == Route::Invalid);
    assert(request(wifi + auth + size + "9\r\n\r\n") == Route::Invalid);
    for (auto bad : {"", "-1", "4355", "1015809", "429496729600", "5a55", "9999\r\nContent-Length: 9999",
                     "9999\r\nTransfer-Encoding: chunked"}) {
        assert(request(post + auth + size + bad + "\r\n\r\n") == Route::Invalid);
    }
    assert(!printable(nullptr, 1, 32));
    assert(!printable("bad\nname", 1, 32));
    assert(printable("Mi Wi-Fi", 1, 32));
}
