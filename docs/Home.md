# Crear la página de tu aplicación

En PicoWConnect 0.4.0, Home ocupa `/` y `/home`. Setup se mantiene en `/setup` aunque cambies toda la portada. Las dos páginas se sirven desde la Pico y comparten el puerto que elijas al construir `PicoWConnect`.

La implementación de ejemplo está en [Home.h](../examples/Portal/Home.h). Muestra el nivel de señal del router cada cuatro segundos. El navegador conserva dos minutos de muestras en memoria y empieza un historial nuevo al recargar la página. El gráfico queda vacío mientras la Pico funciona como AP.

## HTML fijo con datos en vivo

Guarda el HTML en un archivo `Home.h` junto a tu sketch. Incluye los estilos y el JavaScript en la propia página para que funcione sin Internet. Mantén un enlace a `/setup` accesible desde la aplicación.

```cpp
#pragma once
constexpr char home[] = R"PAGE(<!doctype html>
<html lang="es">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Estación del salón</title>
<h1>Estación del salón</h1>
<p id="reading">Leyendo la placa…</p>
<a href="/setup">Configuración</a>
<script>
async function refresh() {
  const reading = document.getElementById('reading');
  try {
    const response = await fetch('/stats', {cache: 'no-store'});
    if (!response.ok) throw Error();
    const device = await response.json();
    reading.textContent = device.name + ' · ' + device.uptime + ' s de actividad';
  } catch {
    reading.textContent = 'Sin conexión con la placa';
  }
  setTimeout(refresh, 10000);
}
refresh();
</script>
</html>)PAGE";
```

Registra la página antes de iniciar la red. Este sketch mínimo presupone que LittleFS ya está inicializado. Para preparar una Pico nueva consulta el [primer arranque](../README.md#primer-arranque).

```cpp
#include <PicoWConnect.h>
#include "Home.h"

PicoWConnect red;

void setup() {
  red.setHomePage(home);
  red.begin("pico-salon");
}

void loop() {
  red.poll();
  delay(1);
}
```

`setHomePage(const char*)` guarda una referencia al documento. Usa una constante global o una variable estática que exista durante toda la ejecución. Evita pasar el resultado de `c_str()` de una variable temporal.

## Generar la página en C++

Si prefieres incluir valores propios en el HTML, sustituye la llamada a `red.setHomePage(home)` por `red.onHome(renderHome)`. Declara esta función antes de `setup()`.

```cpp
String renderHome() {
  String html = "<!doctype html><meta charset='utf-8'><title>Mi placa</title>";
  html += "<h1>Tiempo de actividad</h1><p>";
  html += String(millis() / 1000);
  html += " segundos</p><a href='/setup'>Configuración</a>";
  return html;
}
```

El servidor llama a la función en cada petición a Home. El HTML devuelto ocupa memoria dinámica. Usa lecturas ya disponibles, evita esperas largas y escapa cualquier texto externo antes de insertarlo en HTML. La última llamada a `setHomePage` o `onHome` prevalece. Si omites ambas, la biblioteca muestra una portada mínima con enlace a Setup.

El sketch [Portal.ino](../examples/Portal/Portal.ino) también anuncia la dirección `.local` con SimpleMDNS. Conserva ese código si necesitas acceder por nombre. Los ejemplos mínimos funcionan por IP.

## Datos disponibles en GET /stats

El servidor devuelve JSON sin credenciales. Los valores dependen del modo de conexión.

| Campo | Contenido |
| --- | --- |
| `name`, `version`, `ip` | Nombre activo, versión de PicoWConnect y dirección IPv4 |
| `mode`, `autoMode` | `STA` o `AP` y si se ha seleccionado el modo automático |
| `ssid`, `rssi` | Red del router y señal en dBm. En modo AP se devuelven una cadena vacía y `null` |
| `uptime`, `cpuMHz` | Segundos desde el arranque y frecuencia de CPU en MHz |
| `heapFree`, `heapTotal` | Bytes libres y totales de memoria dinámica |
| `fsUsed`, `fsTotal` | Bytes ocupados y totales de LittleFS, incluidos los archivos temporales de OTA |
| `otaProtected` | Indica si las actualizaciones requieren contraseña |
| `info` | Diagnóstico de conexión en español |

La biblioteca sirve una petición a la vez. Evita el sondeo continuo y espera a que termine cada consulta antes de iniciar la siguiente. Usa `textContent` para mostrar el nombre o el SSID. La API de Home personaliza el documento de inicio. Las rutas de administración siguen reservadas al firmware.
