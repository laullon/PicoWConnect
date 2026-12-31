# Firmar e instalar firmware OTA

Ejecuta los comandos desde la raíz de PicoWConnect. Necesitas Python 3.9+, OpenSSL y Arduino-Pico 6.3.1. Consulta la [instalación de herramientas](../README.md#primer-arranque).

## Actualizar una Pico que ya usa Portal

Conserva `examples/Portal/private.key` y `examples/Portal/public.key` del primer arranque. **Omite `init`**. Para firmar basta con compilar.

```sh
python3 tools/device.py build &&
python3 tools/device.py verify --image dist/Portal/Portal.bin.signed
```

1. Comprueba que ambos comandos terminan correctamente y que aparece `Verified OK`. Si falla la compilación, en `dist/` puede quedar una imagen anterior.
2. En la misma red, abre `http://<nombre>.local/setup` o usa la IP de la placa. En su AP abre [Setup](http://192.168.4.1/setup). Comprueba el nombre del dispositivo.
3. En **Actualización OTA**, elige **`dist/Portal/Portal.bin.signed`**. Introduce la contraseña OTA solo si está activada. Pulsa **Instalar actualización** y mantén la alimentación durante el reinicio.
4. Vuelve a abrir Home y comprueba el cambio esperado. Consulta `/stats` para comprobar el tiempo desde el arranque y el modo de red. `/version` indica la versión de la biblioteca. Dos aplicaciones distintas pueden mostrar la misma versión.

El comando `verify` usa la clave pública local. Un resultado correcto solo garantiza que la imagen corresponde a esa clave. La Pico debe tener integrada la misma clave pública.

## Elegir las claves

| Situación | Qué hacer |
| --- | --- |
| Primera instalación con claves nuevas | Ejecuta `python3 tools/device.py init` una vez y luego `python3 tools/device.py build`. Conecta por USB con BOOTSEL pulsado y copia `dist/Portal/Portal.uf2` a `RPI-RP2`. |
| Clon nuevo para una placa existente | Restaura las dos claves originales junto al archivo `.ino`. Git y los trabajos de GitHub Actions carecen de las claves de tu placa. |
| Otra aplicación para la misma Pico | Usa la misma pareja junto al nuevo sketch y sigue el ejemplo de abajo. |
| Falta la privada y no hay copia | Genera una pareja nueva en un sketch limpio e instala por USB el UF2 resultante. Conserva una copia de los datos de LittleFS antes de reinstalar. |
| Solo falta la pública | Desde la raíz, si conservas la privada original y falta el archivo de salida, ejecuta `openssl rsa -in examples/Portal/private.key -pubout -out examples/Portal/public.key`. |

Guarda una copia privada de ambas claves asociada a la placa. **Nunca subas `private.key` a la Pico, al repositorio, a un chat ni a un registro de pruebas.** La contraseña OTA se configura en Setup y autoriza la carga. La firma siempre es obligatoria, incluso sin contraseña. El panel usa HTTP sin cifrar. Úsalo en una red de confianza.

## Firmar otra aplicación para la misma placa

Crea `../MiSensor/MiSensor.ino` con el [ejemplo de integración](../README.md#integración-en-otro-proyecto). Conserva el servicio OTA y la llamada frecuente a `poll()`. Añade `*.key` al `.gitignore` del proyecto de destino y comprueba que las claves quedan fuera de Git antes de copiarlas. En macOS o Linux, si el destino está vacío de claves, ejecuta este bloque.

```sh
test -f ../MiSensor/MiSensor.ino &&
test ! -e ../MiSensor/private.key &&
test ! -e ../MiSensor/public.key &&
install -m 600 examples/Portal/private.key ../MiSensor/private.key &&
install -m 600 examples/Portal/public.key ../MiSensor/public.key
```

Si ya existen claves en el destino, comprueba su procedencia antes de continuar. Compila y verifica también contra la clave del Portal original.

```sh
python3 tools/device.py build --sketch ../MiSensor &&
python3 tools/device.py verify --sketch ../MiSensor --image dist/MiSensor/MiSensor.bin.signed &&
python3 tools/device.py verify --sketch examples/Portal --image dist/MiSensor/MiSensor.bin.signed
```

Selecciona `dist/MiSensor/MiSensor.bin.signed` en Setup. La salida se genera dentro de PicoWConnect incluso si el sketch está en otro repositorio.

## Qué hace la firma

- `init` genera una clave RSA de 2048 bits y extrae su parte pública con OpenSSL. Se niega a sobrescribir claves existentes.
- `build` llama a Arduino CLI. El [firmador de Arduino-Pico 6.3.1](https://github.com/earlephilhower/arduino-pico/blob/6.3.1/tools/signing.py) firma el binario con `openssl dgst -sha256 -sign`. Añade al binario la firma de 256 bytes y su longitud en cuatro bytes en orden little-endian. La clave pública queda integrada en el firmware.
- [device.py](../tools/device.py) verifica la firma con OpenSSL y compara la parte firmada con el binario recién compilado antes de copiar los archivos a `dist/`. El comando independiente `verify` comprueba tamaño, formato y firma. Solo necesita la clave pública junto al sketch.
- Durante la carga, [Updater](https://arduino-pico.readthedocs.io/en/latest/ota.html#automatic-signing) valida la imagen con la clave pública del firmware que está ejecutándose. La firma permite detectar modificaciones. El contenido sigue siendo legible y se pueden reinstalar versiones anteriores firmadas.

## Diagnóstico de una carga fallida

| Respuesta | Comprobación |
| --- | --- |
| 400 | Comprueba formato y tamaño. Usa el archivo `.bin.signed` sin comprimir. El límite es 992 KiB. |
| 403 | Revisa la contraseña OTA en Setup. Cambiar las claves RSA no resuelve este error. |
| 409 | Comprueba si hay otra actualización en curso. |
| 422 | Verifica la firma contra la clave original de la placa y confirma que has elegido el firmware correcto. |
| 507 | Consulta `fsTotal - fsUsed` en `/stats`. Debe caber la imagen y quedar 32 KiB de reserva. |
