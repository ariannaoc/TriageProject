# Compilar la APK de TriageProject

Esta guía explica cómo configurar y generar la APK Android apuntando a la IP
del servidor `triage_api`.

La URL del servidor se configura como variable de CMake (`TRIAGE_API_URL`) y
se inyecta en el binario como `TRIAGE_API_URL_DEFAULT`. No se edita
`android/AndroidManifest.xml` ni se hardcodea la IP en el código.

Las rutas usan `$HOME` para que la guía funcione con cualquier usuario.
Dentro de argumentos `-D...=$HOME/...` conviene usar `$HOME` en lugar de `~`,
porque Bash no siempre expande `~` después de `=`.

## 1. Requisitos

- Qt 6.12.0 para Android (`$HOME/Qt/6.12.0/android_arm64_v8a`).
- CMake incluido con Qt (`$HOME/Qt/Tools/CMake/bin/cmake`, 3.30.5).
- Android SDK (`$HOME/Android/Sdk`).
- Android NDK `android-ndk-r27c`.
- JDK 17.
- Designar para Android
  (`$HOME/Documentos/DeSiGNAR-4.0.0/build_android/install/lib/cmake/Designar`).
- `adb` en `$HOME/Android/Sdk/platform-tools/adb`.

Verificación rápida:

```bash
$HOME/Qt/Tools/CMake/bin/cmake --version
ls $HOME/Qt/6.12.0/android_arm64_v8a
ls $HOME/Android/Sdk/ndk/android-ndk-r27c
java -version
```

## 2. Obtener la IP local del servidor

Antes de configurar el proyecto, consulta la IP LAN actual del equipo donde
correrá `triage_api` (por ejemplo, `192.168.1.129`).

### Linux

```bash
hostname -I
```

O alternativamente:

```bash
ip addr show
```

Toma la dirección IPv4 de tu interfaz de red activa (por ejemplo `wlan0`,
`wlp...`, `eth0` o `enp...`). Ignora `127.0.0.1`.

### Windows

En Símbolo del sistema (CMD) o PowerShell:

```cmd
ipconfig
```

Busca la sección **Adaptador de LAN inalámbrica Wi-Fi** o **Adaptador de
Ethernet** y copia el valor de **Dirección IPv4**.

### macOS

En la Terminal, si estás conectado por Wi-Fi:

```bash
ipconfig getifaddr en0
```

Si estás conectado por cable Ethernet (o `en0` no devuelve nada):

```bash
ipconfig getifaddr en1
```

También puedes verla en **Configuración del Sistema > Red**, seleccionando
tu conexión activa.

## 3. Configurar el proyecto Android

Ejecutar siempre desde la raíz del proyecto:

```bash
cd "$HOME/Escritorio/TriageProject"
```

Para una compilación desde cero, borrar la carpeta generada:

```bash
rm -rf build_android
```

Configurar CMake indicando la IP del servidor (reemplaza `TU_IP` por la que
obtuviste en el paso 2, por ejemplo `192.168.1.129`):

```bash
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/Qt/6.12.0/android_arm64_v8a/lib/cmake/Qt6/qt.toolchain.cmake \
  -DQT_HOST_PATH=$HOME/Qt/6.12.0/gcc_64 \
  -DANDROID_SDK_ROOT=$HOME/Android/Sdk \
  -DANDROID_NDK_ROOT=$HOME/Android/Sdk/ndk/android-ndk-r27c \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28 \
  -DDesignar_DIR=$HOME/Documentos/DeSiGNAR-4.0.0/build_android/install/lib/cmake/Designar \
  -DTRIAGE_API_URL=http://TU_IP:8081
```

Salida esperada:

```text
-- Configuring done
-- Generating done
-- Build files have been written to: .../build_android
```

El warning `QTP0002` de Qt es benigno y no impide la compilación.

## 4. Verificar la IP configurada

```bash
grep -E '^TRIAGE_API_URL:' build_android/CMakeCache.txt
```

Debe mostrar (con tu IP):

```text
TRIAGE_API_URL:STRING=http://TU_IP:8081
```

Si la IP cambió, volver a configurar con el nuevo valor de
`-DTRIAGE_API_URL` o borrar `build_android` y repetir el paso 3.

## 5. Generar la APK

```bash
$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

Salida esperada:

```text
Android package built successfully
-- File: .../build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Ruta del APK:

```text
build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

## 6. Verificar el APK generado

Reemplaza `TU_IP` por la IP configurada:

```bash
ls -lh build_android/android-build/build/outputs/apk/debug/android-build-debug.apk

strings build_android/android-build/build/outputs/apk/debug/android-build-debug.apk \
  | grep TU_IP
```

Si aparece `http://TU_IP:8081`, la IP quedó incluida en el APK.

## 7. Instalar en el teléfono

Conectar el teléfono con depuración USB habilitada y comprobar la conexión:

```bash
$HOME/Android/Sdk/platform-tools/adb devices
```

Instalar:

```bash
$HOME/Android/Sdk/platform-tools/adb install -r \
  build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Si falla por firma distinta, desinstalar primero:

```bash
$HOME/Android/Sdk/platform-tools/adb uninstall org.qtproject.example.TriageProject
```

Y volver a instalar.

## 8. Probar la conexión

En la PC, iniciar el servidor:

```bash
./build/triage_api
```

El servidor escucha en `0.0.0.0:8081`.

Desde el navegador del teléfono abrir:

```text
http://TU_IP:8081/api/health
```

Requisitos:

- Teléfono y PC en la misma red Wi-Fi.
- Firewall de la PC permitiendo el puerto `8081`.
- El servidor debe estar corriendo antes de abrir la app.

## 9. Cambiar la IP del servidor

No hace falta editar código. Reconfigurar con la nueva IP:

```bash
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android \
  -DTRIAGE_API_URL=http://NUEVA_IP:8081
```

Y recompilar:

```bash
$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

## 10. Notas y solución de problemas

- `build_android/` es una carpeta generada y está en `.gitignore`; se puede
  borrar sin afectar el código fuente.
- No editar `build_android/android-build/AndroidManifest.xml`; es generado.
- La APK se compila para `arm64-v8a`. Para un emulador x86 usar
  `-DANDROID_ABI=x86_64`.
- Si el APK no conecta, verificar:
  - IP correcta en `build_android/CMakeCache.txt`.
  - Servidor `triage_api` en ejecución.
  - Teléfono y PC en la misma red.
  - Puerto `8081` permitido en el firewall.
  - Prueba de `/api/health` desde el navegador del teléfono.
- La variable de entorno `TRIAGE_API_URL` sigue funcionando como override en
  tiempo de ejecución, pero en Android normalmente no está definida, por lo
  que se usa el valor compilado `TRIAGE_API_URL_DEFAULT`.
- Para una compilación limpia: `rm -rf build_android` y repetir los pasos 3, 4
  y 5.