# Guía para trabajar en PicoWConnect

Ejecuta los comandos desde la raíz del repositorio. Antes de editar, revisa `git status --short`. Identifica el sketch que usa el usuario y el destino de la actualización. El ejemplo predeterminado es `examples/Portal/Portal.ino`. La IP y el nombre del README pueden pertenecer a otra placa.

## Dónde hacer cada cambio

| Tarea | Archivos y reglas |
| --- | --- |
| Crear una aplicación | Usa un sketch propio con el mismo nombre que su carpeta. Parte de [Portal.ino](examples/Portal/Portal.ino) si necesitas mDNS, LED y diagnóstico USB. |
| Cambiar Home | Edita [Home.h](examples/Portal/Home.h) o el equivalente del sketch. Registra `setHomePage()` u `onHome()` antes de `begin()`. Conserva un enlace a `/setup`. Lee [Home.md](docs/Home.md) para el ciclo de vida y los campos de `/stats`. |
| Cambiar Setup | Edita `src/Setup.h`. La portada predeterminada de la biblioteca está en `src/Portal.h`. |
| Añadir una ruta | Revisa `src/Request.h`, `src/PicoWConnect.cpp`, `src/PicoWConnect.h` y `tests/request.cpp`. Documenta los campos y prueba solicitudes válidas e inválidas. |
| Modificar la versión de la biblioteca | Sincroniza `library.properties` y `src/PicoWConnect.h`. Para distinguir compilaciones de la aplicación usa un identificador propio visible en Home. |

Llama a `poll()` frecuentemente en el núcleo 0. Evita bloquear el bucle y conserva el servicio OTA. Mantén la distribución de flash de 1 MiB para el sketch y 1 MiB para LittleFS. Respeta los archivos reservados del [README](README.md#integración-en-otro-proyecto). El ejemplo permite formatear LittleFS si falla el montaje. En proyectos con datos que deban conservarse, usa `formatOnFail=false`.

## Compilar y probar

1. Ejecuta las pruebas del analizador HTTP. Solo requieren un compilador C++17.

   ```sh
   c++ -std=c++17 -Wall -Wextra -Werror tests/request.cpp -o /tmp/pwc-test && /tmp/pwc-test
   ```

2. Revisa los [requisitos de compilación](README.md#primer-arranque). Identifica las claves con [Firma-OTA.md](docs/Firma-OTA.md). En una Pico existente conserva el par original. Si falta, recupera la copia de seguridad. Para una prueba aislada puedes ejecutar `init` en una copia limpia temporal como hace [CI](.github/workflows/build.yml). Esas imágenes sirven solo para pruebas locales.
3. Compila el sketch elegido y verifica su firma. Para un proyecto externo cambia únicamente la primera línea por la ruta del sketch, por ejemplo `SKETCH=../MiSensor`.

   ```sh
   SKETCH=examples/Portal
   NAME=$(basename "$SKETCH")
   IMAGE="dist/$NAME/$NAME.bin.signed"
   python3 tools/device.py build --sketch "$SKETCH" &&
   python3 tools/device.py verify --sketch "$SKETCH" --image "$IMAGE"
   ```

4. Si falla algún paso, detén el despliegue. Una compilación fallida puede dejar un archivo antiguo en `dist/`. Comprueba `git diff --check` y revisa los archivos preparados para Git. Excluye claves, binarios, credenciales y registros con datos de la red.

## Desplegar cuando lo haya pedido el usuario

- Confirma el destino leyendo `/name`, `/status` y `/version` en la placa prevista. Consulta `/stats` para conocer el espacio libre y `otaProtected`. Si mDNS falla usa la IP indicada por USB a 115200 baudios o por el router. En modo AP usa `http://192.168.4.1/setup`.
- Desde **Setup → Actualización OTA** carga el archivo `.bin.signed` verificado. El UF2 se reserva para USB con BOOTSEL. Mantén la alimentación. Si hay una contraseña OTA activa, introdúcela en el panel sin registrarla. La firma siempre es obligatoria.
- Para automatizar una carga sin contraseña en una red de confianza, define `BASE` con la URL comprobada, sin barra final. Usa la variable `IMAGE` de la compilación correcta. Esta petición instala el firmware y reinicia la placa.

  ```sh
  curl --fail --show-error --http1.1 -H 'Content-Type: application/octet-stream' \
    -H 'Expect:' --data-binary "@${IMAGE:?Falta la imagen verificada}" "${BASE:?Falta la URL de la Pico}/update"
  ```

- Espera a que vuelva a responder. Comprueba Home, `/setup`, el modo de red y el cambio concreto que identifica esta compilación. Un HTTP 200 confirma la aceptación de la carga. El arranque se verifica después. Si se corta la conexión, comprueba el estado antes de reintentar.
- Para pruebas rutinarias conserva la red, el nombre y la contraseña existentes. Cambiar de red desconecta la Pico y abre un AP. Informa de qué se probó en la placa, qué se simuló y qué queda pendiente.
