# PicoWConnect

Biblioteca C++ para Raspberry Pi Pico W (RP2040, 2 MiB) con Arduino-Pico. Permite configurar una red Wi-Fi desde el móvil, crear un punto de acceso WPA2 y actualizar el firmware desde el navegador. El panel está dentro de la placa y funciona sin Internet.

## Primer arranque

Necesitas Python 3.9 o posterior, OpenSSL, Arduino CLI y [Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/install.html). El proyecto usa la versión 6.3.1 del núcleo y sus bibliotecas incluidas. Los comandos siguientes son para macOS y Linux.

```sh
git clone https://github.com/laullon/PicoWConnect.git
cd PicoWConnect
INDEX=https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core update-index --additional-urls "$INDEX"
arduino-cli core install rp2040:rp2040@6.3.1 --additional-urls "$INDEX"
python3 tools/device.py init
python3 tools/device.py build
```

Si ya tienes el núcleo instalado puedes omitir los dos comandos de Arduino CLI. En macOS el script también busca la CLI incluida en Arduino IDE. Puedes indicar su ruta con `ARDUINO_CLI`.

1. Ejecuta `init` una sola vez. Guarda una copia privada de `DeviceSecrets.h`, `public.key` y `private.key` en `examples/Portal/`. Cada instalación genera sus propias claves.
2. Mantén pulsado BOOTSEL al conectar la Pico por USB. Suelta el botón y copia `dist/Portal/Portal.uf2` a la unidad `RPI-RP2`. El ejemplo puede formatear LittleFS si no se puede montar. Haz copia de los datos anteriores si necesitas conservarlos.
3. Escanea [el QR que generes para tu placa](#generar-un-qr-wi-fi) o conéctate a la red `PicoW-XXXXXX` con el valor de `AP_PASSWORD` de `DeviceSecrets.h`. Acepta seguir conectado sin Internet. El LED parpadea en modo AP.
4. Abre [el panel de la placa](http://192.168.4.1/). Introduce `ADMIN_KEY` y los datos de tu red WPA2 de 2,4 GHz. El SSID admite de 1 a 32 bytes y la contraseña de 8 a 63 bytes.
5. Al guardar, la placa se reinicia. Vuelve a tu red y consulta la IP asignada en el router o en el monitor serie USB a 115200 baudios. Con la conexión activa el LED se queda encendido.

Si la red falla, vuelve a conectarte al AP y corrige los datos. El ejemplo intenta volver a la red guardada cada tres minutos si nadie está conectado al AP. Para cambiar de router mientras la red anterior sigue disponible, llama a `forgetWiFi()` desde tu aplicación y reinicia la placa, o arranca con la red anterior fuera de alcance.

## Generar un QR Wi-Fi

Sustituye `PicoW-XXXXXX` por el nombre exacto de la red que anuncia la placa por USB. El generador usa la contraseña local creada por `init`. Solo hace falta instalar Segno para esta función.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install segno==1.6.6
.venv/bin/python tools/device.py qr --ssid PicoW-XXXXXX
```

Abre `dist/Portal/wifi.png` y escanéalo. Git ignora esta carpeta porque cada QR incluye la contraseña del AP. Si usas otro sketch, añade `--sketch ../MiSensor`.

**Ejemplo con una red ficticia**

Este QR representa la red `PicoW-DEMO`. Para conectarte a tu Pico usa el archivo que generaste en el paso anterior.

<img src="docs/wifi-demo.png" width="264" alt="QR de ejemplo para la red ficticia PicoW-DEMO">

## Actualización por Wi-Fi

1. Cambia el sketch y ejecuta `python3 tools/device.py build` conservando las claves originales.
2. Abre el panel en la IP de la Pico, desde su AP o desde tu red local. Escribe la clave de administración y elige `dist/Portal/Portal.bin.signed`.
3. Pulsa **Instalar actualización**. Mantén la alimentación hasta que termine el reinicio. El archivo UF2 se utiliza para USB.

El script comprueba la firma y que el contenido coincide con el binario compilado. La placa escribe por bloques en LittleFS y usa [Updater de Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/ota.html) con RSA-2048 y SHA-256. Solo se admite firmware firmado sin comprimir. Se reservan 32 KiB libres para el sistema de archivos. El límite superior de la imagen firmada es 992 KiB y puede ser menor si ya hay otros archivos.

**Seguridad.** El panel usa HTTP local. Las claves viajan sin cifrado de aplicación y los datos de red se guardan en la flash sin cifrar. Usa una red de confianza y evita exponer el puerto a Internet. La firma permite comprobar la procedencia del firmware. No impide reinstalar una versión anterior firmada ni protege de alguien con acceso físico. Si pierdes la clave privada o instalas un sketch sin OTA, recupera la placa por USB. Mantén privados los binarios porque contienen las claves del AP y del panel.

## Integración en otro proyecto

Incluye esta carpeta como biblioteca de Arduino. El script admite un sketch externo mediante `--sketch`. La carpeta y el archivo .ino deben compartir nombre. Añade `DeviceSecrets.h`, `*.key`, `build/` y `dist/` al .gitignore del proyecto externo **antes de generar claves**.

```cpp
#include <PicoWConnect.h>
#include "DeviceSecrets.h"

PicoWConnect red;  // Usa red(8080) si el puerto 80 está ocupado.

void setup() {
  Serial.begin(115200);
  if (!red.begin("MiSensor", AP_PASSWORD, ADMIN_KEY,
                 PicoWConnect::Mode::Auto, true)) {
    Serial.println("No se pudo iniciar la red");
  }
}

void loop() {
  red.poll();
  // Ejecuta aquí la lógica del sensor sin esperas largas.
}
```

```sh
python3 tools/device.py init --sketch ../MiSensor
python3 tools/device.py build --sketch ../MiSensor
```

Para sustituir el ejemplo por tu propia aplicación **mediante OTA**, copia primero los tres archivos locales del ejemplo a la carpeta del nuevo sketch y omite `init`. Una aplicación con otras claves requiere una primera instalación por USB. Para compilar con Arduino IDE selecciona Raspberry Pi Pico W y el reparto de 2 MB con 1 MB para el sketch y 1 MB para LittleFS.

| Modo | Comportamiento |
| --- | --- |
| `Mode::Auto` | Usa la red guardada y crea un AP si no puede conectarse. |
| `Mode::AccessPoint` | Mantiene el AP aunque haya una red guardada. |
| `Mode::Station` | Solo usa la red guardada. Si falla al arrancar, `begin()` devuelve `false`. |

- `begin(nombreAP, claveAP, claveAdmin, modo, formatOnFail)` monta LittleFS e inicia el servicio. El último parámetro es `false` por defecto. Usa `true` solo si aceptas formatear la partición ante un error de montaje.
- `saveWiFi(ssid, password)` y `forgetWiFi()` modifican la configuración con LittleFS montado. Reinicia para aplicarla. Se reservan `/pwc.wifi`, `/pwc.tmp` y `/firmware.bin`.
- `poll()` atiende una conexión a la vez. Llámalo desde el núcleo 0. La asociación Wi-Fi y los reintentos pueden bloquear el bucle varios segundos.
- `ip()`, `isAP()` y `updating()` exponen el estado. Diseña tu aplicación para dejar los actuadores en un estado seguro antes del reinicio.

## Pruebas

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/request.cpp -o /tmp/pwc-test
/tmp/pwc-test
python3 tools/device.py verify --image dist/Portal/Portal.bin.signed
```

GitHub Actions ejecuta las pruebas de peticiones HTTP y compila el ejemplo con claves temporales. Para una prueba en placa, comprueba que `GET /status` devuelve `AP` o `STA`, que una clave incorrecta devuelve HTTP 403, que una firma inválida devuelve 422 y que una imagen válida reinicia la placa. Verifica el nuevo firmware por USB.
