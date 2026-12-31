# PicoWConnect

Biblioteca C++ para Raspberry Pi Pico W (RP2040, 2 MiB) con Arduino-Pico. Permite configurar una red Wi-Fi desde el móvil, abrir un punto de acceso de configuración sin contraseña y actualizar el firmware desde el navegador. El panel está dentro de la placa y funciona sin Internet.

**[Guía para agentes](AGENTS.md)** · **[Firmar e instalar firmware OTA](docs/Firma-OTA.md)** · **[Crear una Home](docs/Home.md)**

## Home y Setup

| Página | Dirección | Contenido |
| --- | --- | --- |
| Home | `/` o `/home` | Interfaz propia de la aplicación. El ejemplo muestra un gráfico de señal Wi-Fi de los dos últimos minutos. |
| Setup | `/setup` | Red Wi-Fi, nombre DNS local, firmware firmado, contraseña OTA y estado de la placa. |
| Estadísticas | `/stats` | JSON para aplicaciones. Incluye la IP, la señal, la frecuencia de CPU, el tiempo encendida, la memoria dinámica y el espacio en LittleFS. |

**[Cómo crear la Home de tu aplicación](docs/Home.md)** explica cómo registrar HTML estático con `setHomePage()`, generar una página en C++ con `onHome()` y leer las estadísticas con JavaScript. Puedes sustituir [Home.h](examples/Portal/Home.h) sin modificar [Setup.h](src/Setup.h).

Setup actualiza las estadísticas cada diez segundos mientras está visible. El portal cautivo dirige el móvil a Setup. Al abrir la IP sin ruta se muestra Home.

## Conectar la Pico al router

1. Si el LED parpadea, conéctate a la red abierta `PicoW-XXXXXX`. Acepta mantener la conexión sin Internet.
2. Si el móvil no abre la configuración automáticamente, visita [http://192.168.4.1/setup](http://192.168.4.1/setup).
3. Elige tu Wi-Fi WPA2 de 2,4 GHz o selecciona **Otra red…** y escribe su nombre. Introduce solo la contraseña del router y pulsa **Guardar y conectar**.
4. La Pico se reinicia. Si conecta, el AP se apaga y el LED queda encendido. Vuelve a tu Wi-Fi y abre `http://PicoW-XXXXXX.local/` con el nombre de tu placa. El ejemplo usa ese nombre para DHCP y anuncia el panel mediante mDNS. Si tu red no resuelve nombres locales, busca la IP en el router o en el monitor serie USB a 115200 baudios.

**Configura la placa en un lugar de confianza.** El AP es abierto y usa HTTP. Una persona cercana podría leer la contraseña en tránsito o cambiar la red de destino mientras el AP esté activo.

## Cambiar el nombre de la Pico

En **Setup → Nombre DNS local**, busca **Nombre del dispositivo** y escribe un nombre único, por ejemplo `pico-salon`. Admite de 1 a 24 letras ASCII, números y guiones interiores. El panel muestra la dirección resultante. Pulsa **Guardar nombre y reiniciar** y espera a que vuelva a la red.

- Desde el router, abre la nueva dirección, por ejemplo `http://pico-salon.local/`. Si el router conserva el nombre anterior en su lista de clientes, consulta la IP por USB.
- En modo AP, conéctate al nuevo nombre de red. La dirección de configuración sigue siendo `http://192.168.4.1/setup`. Si usas un QR, vuelve a generarlo con el nuevo nombre.
- El cambio se conserva al reiniciar y al actualizar por OTA. Los datos del router se guardan por separado. Escribe el nombre original para volver al valor del sketch.

Cualquier persona con acceso al panel puede cambiar el nombre y provocar un reinicio. Mantén el panel en una red de confianza.

### QR de la placa PicoW-7B162B

<img src="docs/PicoW-7B162B.png" width="264" alt="Conectar al AP abierto PicoW-7B162B">

Este QR funciona mientras la placa conserve su nombre original. Una vez conectada al router, abre [Home](http://picow-7b162b.local/) o [Setup](http://picow-7b162b.local/setup) desde la misma red. Si tu móvil recuerda la versión anterior con contraseña, olvida esa red y vuelve a escanearlo. Para otra placa, [genera tu propio QR](#generar-un-qr-wi-fi).

## Primer arranque

Los siguientes comandos preparan una placa con claves nuevas. **Si la Pico ya está instalada, omite `init` y reutiliza sus claves originales.** Consulta [cómo firmar una actualización](docs/Firma-OTA.md).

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

1. Ejecuta `init` una sola vez. Guarda una copia de `public.key` y `private.key` en un lugar seguro. Solo se usan para firmar y verificar firmware OTA. Si actualizas desde la versión 0.1.0, conserva tus claves de firma y omite `init`.
2. Mantén pulsado BOOTSEL al conectar la Pico por USB. Suelta el botón y copia `dist/Portal/Portal.uf2` a la unidad `RPI-RP2`. El ejemplo puede formatear LittleFS si no se puede montar. Haz copia de los datos anteriores si necesitas conservarlos.
3. Sigue los pasos para [conectar la Pico al router](#conectar-la-pico-al-router). El SSID admite de 1 a 32 bytes y la contraseña de 8 a 63 bytes.

Si la red falla, vuelve a conectarte al AP. El panel muestra el último diagnóstico de conexión. También puedes consultarlo por USB o mediante `GET /info`. Si la red quedó guardada, la placa la vuelve a probar al arrancar. Si la asociación se completa, espera hasta 15 segundos para recibir una dirección IP. El ejemplo intenta volver a la red guardada cada tres minutos si nadie está conectado al AP.

### Cambiar de red

En modo automático, pulsa **Setup → Wi-Fi → Cambiar de red** y confirma. La Pico se desconectará del router y abrirá su AP sin borrar la red guardada. Conéctate al AP, abre `http://192.168.4.1/setup` y guarda la nueva red. Si cambias de idea, reinicia la placa antes de guardar. La lista se obtiene al iniciar el AP y muestra hasta 32 redes.

Cualquier cliente con acceso a Setup puede solicitar el cambio al AP. Limita el acceso a la placa a una red de confianza.

## Generar un QR Wi-Fi

Sustituye `PicoW-XXXXXX` por el nombre exacto de la red que anuncia la placa por USB. El QR solo contiene el nombre de la red y el tipo de acceso abierto. Solo hace falta instalar Segno para esta función.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install segno==1.6.6
.venv/bin/python tools/device.py qr --ssid PicoW-XXXXXX
```

Abre `dist/Portal/wifi.png` y escanéalo. Si usas otro sketch, añade `--sketch ../MiSensor`.

## Actualización por Wi-Fi

**La compilación firma automáticamente.** La [guía de firma OTA](docs/Firma-OTA.md) explica cómo verificar la imagen, usar las mismas claves en otra aplicación y resolver errores de carga.

1. Cambia el sketch y ejecuta `python3 tools/device.py build` conservando las claves originales.
2. Abre **Setup → Actualización OTA** desde el AP o tu red local. Elige `dist/Portal/Portal.bin.signed` e introduce la contraseña OTA si está activada.
3. Pulsa **Instalar actualización**. Mantén la alimentación hasta que termine el reinicio. El archivo UF2 se utiliza para USB. Tras el reinicio comprueba el cambio esperado en Home. La versión que aparece en Setup identifica la biblioteca.

El script comprueba la firma y que el contenido coincide con el binario compilado. La placa escribe por bloques en LittleFS y usa [Updater de Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/ota.html) con RSA-2048 y SHA-256. Solo se admite firmware firmado sin comprimir. Se reservan 32 KiB libres para el sistema de archivos. El límite superior de la imagen firmada es 992 KiB y puede ser menor si ya hay otros archivos.

### Contraseña OTA opcional

En **Setup → Contraseña OTA**, escribe y confirma de 8 a 64 caracteres ASCII visibles sin espacios. Pulsa **Activar contraseña**. Para cambiarla o desactivarla se requiere la clave actual. Se conserva al reiniciar y al instalar firmware con el mismo reparto de flash.

La clave controla las cargas OTA y los cambios de esa clave. Home, las estadísticas y el resto de Setup continúan accesibles sin inicio de sesión. El programa guarda en LittleFS un verificador PBKDF2-HMAC-SHA256 con sal aleatoria de 16 bytes y 10 000 iteraciones. No se incluye en `/stats`. Si olvidas la contraseña, puedes instalar por USB un sketch propio que elimine `/pwc.ota` de LittleFS y después restaurar el firmware por USB. Reinstalar el mismo UF2 conserva el archivo.

**Seguridad.** El panel usa HTTP local. Las contraseñas viajan sin cifrar. Usa una clave exclusiva. La configuración Wi-Fi solo se admite en modo AP. La contraseña del router se guarda en la flash sin cifrar. Por defecto cualquier cliente con acceso al panel puede iniciar una carga OTA. Usa una red de confianza y evita exponer el puerto a Internet. La firma permite comprobar la procedencia del firmware. No impide reinstalar una versión anterior firmada ni protege de alguien con acceso físico. Si pierdes la clave privada o instalas un sketch sin OTA, recupera la placa por USB.

## Integración en otro proyecto

Incluye esta carpeta como biblioteca de Arduino. El script admite un sketch externo mediante `--sketch`. La carpeta y el archivo .ino deben compartir nombre. Añade `*.key`, `build/` y `dist/` al .gitignore del proyecto externo **antes de generar claves**.

```cpp
#include <PicoWConnect.h>

PicoWConnect red;  // Usa red(8080) si el puerto 80 está ocupado.
constexpr char home[] = "<h1>Mi sensor</h1><a href='/setup'>Setup</a>";

void setup() {
  Serial.begin(115200);
  red.setHomePage(home);
  if (!red.begin("MiSensor", PicoWConnect::Mode::Auto, true)) {
    Serial.println("No se pudo iniciar la red");
  }
}

void loop() {
  red.poll();
  // Ejecuta aquí la lógica del sensor sin esperas largas.
}
```

Para un proyecto independiente con claves nuevas y primera instalación por USB, ejecuta estos comandos. Para actualizar una placa existente sigue [los pasos para reutilizar sus claves](docs/Firma-OTA.md#firmar-otra-aplicación-para-la-misma-placa).

```sh
python3 tools/device.py init --sketch ../MiSensor
python3 tools/device.py build --sketch ../MiSensor
```

Para sustituir el ejemplo por tu propia aplicación **mediante OTA**, copia primero las dos claves de firma del ejemplo a la carpeta del nuevo sketch y omite `init`. Una aplicación con otras claves requiere una primera instalación por USB. Para compilar con Arduino IDE selecciona Raspberry Pi Pico W y el reparto de 2 MB con 1 MB para el sketch y 1 MB para LittleFS.

| Modo | Comportamiento |
| --- | --- |
| `Mode::Auto` | Usa la red guardada y crea un AP si no puede conectarse. |
| `Mode::AccessPoint` | Mantiene el AP aunque haya una red guardada. |
| `Mode::Station` | Solo usa la red guardada. Si falla al arrancar, `begin()` devuelve `false`. |

- `begin(nombreAP, modo, formatOnFail)` monta LittleFS e inicia el servicio. El último parámetro es `false` por defecto. Usa `true` solo si aceptas formatear la partición ante un error de montaje.
- `deviceName()` devuelve el nombre activo. `saveName("pico-salon")` guarda una etiqueta válida en `/pwc.name` para el próximo arranque. La biblioteca configura el nombre DHCP y el SSID del AP. El ejemplo Portal anuncia `network.deviceName()` por mDNS mediante SimpleMDNS.
- `GET /name` y `GET /version` devuelven el nombre activo y la versión de la biblioteca. `POST /name` recibe el nombre sin salto de línea con `Content-Type: application/octet-stream` y reinicia la placa si cambia.
- `saveWiFi(ssid, password)` y `forgetWiFi()` modifican la configuración con LittleFS montado. Reinicia para aplicarla. Se reservan `/pwc.wifi`, `/pwc.name`, `/pwc.tmp`, `/pwc.ota`, `/pwc.ota.tmp` y `/firmware.bin`.
- Con el puerto 80, el AP responde a consultas DNS y redirige las comprobaciones HTTP de portal cautivo. Con otro puerto abre manualmente la dirección de la placa con ese puerto.
- `poll()` atiende una conexión a la vez. Llámalo desde el núcleo 0. La asociación Wi-Fi y los reintentos pueden bloquear el bucle varios segundos.
- `ip()`, `isAP()`, `connectionInfo()` y `updating()` exponen el estado. Diseña tu aplicación para dejar los actuadores en un estado seguro antes del reinicio.

## Pruebas

```sh
c++ -std=c++17 -Wall -Wextra -Werror tests/request.cpp -o /tmp/pwc-test
/tmp/pwc-test
python3 tools/device.py verify --image dist/Portal/Portal.bin.signed
```

GitHub Actions ejecuta las pruebas de peticiones HTTP y compila el ejemplo con claves temporales. Para una prueba en placa, comprueba que `GET /status` devuelve `AP` o `STA`, que la configuración de red solo está disponible en modo AP, que una firma inválida devuelve 422 y que una imagen válida reinicia la placa. Verifica el nuevo firmware con `GET /version` o por USB.
