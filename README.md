<div align="center">
  <img src="resources/logo.png" alt="Logo de TriageMe" width="180">

  <h1>TriageMe</h1>

  <p><strong>Sistema de Triaje Distribuido para la ciudad de Mérida</strong></p>

  <p>C++17 &middot; Qt6 &middot; API REST &middot; SQLite3 &middot; Windows &middot; macOS &middot; Linux &middot; Android</p>

  <p>
    <a href="https://docs.google.com/document/d/1Nl5UUs62w-ipdWaBV45ndDVfPUu4FhhkEYKTcXSimkQ/edit?tab=t.0#heading=h.d6f6s1u2oyk5"><strong>Documentación del proyecto</strong></a>
    &middot;
    <a href="./docs/manual_usuario.pdf"><strong>Manual de usuario</strong></a>
    &middot;
     <a href="./docs/dossier.pdf"><strong>Dossier</strong></a>
    &middot;
    <a href="instrucciones_compilacion.md"><strong>Guía de compilación</strong></a>
  </p>

  <p><em>Proyecto académico desarrollado para la asignatura Programación 3</em></p>
</div>

## Autores

* Olivares Arianna
* Pulido Gabriel
* Rivas Luisana

## Sobre el proyecto

**TriageMe** es una aplicación diseñada para brindar asistencia rápida a usuarios que presentan una emergencia médica o sintomatología en la ciudad de **Mérida, Venezuela**.

A través de un formulario intuitivo, el usuario ingresa sus datos (o los de la persona afectada) junto con su ubicación. Con esta información, el **motor de triaje** calcula automáticamente el nivel de urgencia y le asigna el **centro de salud más cercano** con capacidad para atender su caso.

## Características principales

* **Evaluación inteligente:** Cálculo automatizado del nivel de emergencia según los síntomas y datos del paciente.
* **Asignación geográfica:** Búsqueda y asignación del centro de salud más cercano en la ciudad de Mérida según la urgencia.
* **Arquitectura distribuida:** Comunicación desacoplada entre el frontend y el backend (`triage_api`) mediante una API REST con soporte CORS para escritorio y Android.
* **Gestión de pacientes:** Registro de pacientes temporales (con expiración automática a las 72 horas y detección de duplicados), admisión, altas y consulta de tendencias por centro.
* **Multiplataforma:** Diseñado en Qt6 para compilar en Windows, macOS, Linux y Android.

---

> **Aviso:** Este proyecto tiene fines estrictamente académicos y educativos. No sustituye el diagnóstico, la evaluación ni la atención de personal médico profesional. El servidor usa HTTP sin TLS y está pensado únicamente para desarrollo o demostración en red local. Ante una emergencia real, comuníquese con los servicios de emergencia locales.

## Arquitectura del sistema

```text
[ Cliente Qt6 (Windows / macOS / Linux / Android) ]
                    │
                    ▼  (HTTP / REST - JSON :8081)
          [ Servidor triage_api ]
                    │
        ┌───────────┴───────────┐
        ▼                       ▼
[ Motor de Triaje ]   [ SQLite3 + Centros (Mérida) ]
```

## Tecnologías empleadas

| Componente | Tecnología |
| :--- | :--- |
| Lenguaje | C++17 |
| Interfaz y multiplataforma | Qt 6.2+ (`Widgets`, `Sql`, `Network`, `Multimedia`) |
| Librería de diseño | Designar (`DeSiGNAR-4.0.0`) |
| Sistema de compilación | CMake (`≥ 3.20`; `3.30.5` para Android) |
| Base de datos | SQLite3 + `temp_patients.json` |
| Red y seguridad | HTTP / REST, OpenSSL, CMake `Threads` |
| Android | SDK, NDK `android-ndk-r27c`, JDK 17, `adb` |
| Plataformas soportadas | Windows, macOS, Linux y Android (`arm64-v8a`) |

## Requisitos previos

### Servidor (Linux / macOS / Windows)
* CMake y compilador compatible con C++17.
* Qt6 con los componentes `Widgets`, `Sql`, `Network` y `Multimedia` (este último necesario para QR, activado por defecto).
* Designar (`DesignarConfig.cmake`), SQLite3, OpenSSL, CMake `Threads`, `pkg-config` y ZBar (`libzbar-dev` en Ubuntu/Debian; `brew install zbar` en macOS).
* Si no se instala ZBar/Multimedia, se puede compilar con `-DTRIAGE_ENABLE_QR=OFF`.
* En macOS, las instrucciones completas con Homebrew, `Info.plist`, permisos de cámara/ubicación y bundle `.app` están en [instrucciones_compilacion.md](instrucciones_compilacion.md#4-compilación-y-ejecución-en-macos).

### Cliente Android (APK)
* Qt 6.12.0 para Android (`$HOME/Qt/6.12.0/android_arm64_v8a`) y ruta host (`$HOME/Qt/6.12.0/gcc_64`).
* CMake incluido con Qt (`$HOME/Qt/Tools/CMake/bin/cmake`).
* Android SDK (`$HOME/Android/Sdk`), NDK `android-ndk-r27c` y JDK 17.
* Designar compilado para Android (`DeSiGNAR-4.0.0`).
* `adb` (`$HOME/Android/Sdk/platform-tools/adb`).

## Instalación y compilación

### 1. Clonar el repositorio

```bash
git clone <URL_DEL_REPOSITORIO>
cd TriageProject
```

### 2. Compilar y ejecutar el servidor (`triage_api`)

El servidor es una aplicación de escritorio (no se compila para Android) y escucha en `http://0.0.0.0:8081`.

```bash
cmake -S . -B build
cmake --build build --target triage_api -j2
./build/triage_api
```

Para ver cada petición HTTP durante el desarrollo (sin exponer contraseñas ni cédulas):

```bash
./build/triage_api --debug
```

Puedes verificar que responde con:

```bash
curl http://127.0.0.1:8081/api/health
```

> Para detalles sobre variables de entorno (`TRIAGE_DATA_DIR`, `TRIAGE_DB_PATH`), reinicio de base de datos o solución de problemas, consulta [CORRER_SERVIDOR.md](docs/references/CORRER_SERVIDOR.md).

### 3. Compilar la APK (Android)

La URL del servidor se configura mediante la variable de CMake `TRIAGE_API_URL` (no se edita `AndroidManifest.xml` ni se fija la IP en el código). Sustituye `<IP_DE_TU_PC>` por la IP LAN obtenida con `hostname -I` (o `10.0.2.2` si usas el emulador Android):

```bash
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/Qt/6.12.0/android_arm64_v8a/lib/cmake/Qt6/qt.toolchain.cmake \
  -DQT_HOST_PATH=$HOME/Qt/6.12.0/gcc_64 \
  -DANDROID_SDK_ROOT=$HOME/Android/Sdk \
  -DANDROID_NDK_ROOT=$HOME/Android/Sdk/ndk/android-ndk-r27c \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28 \
  -DDesignar_DIR=$HOME/Documentos/DeSiGNAR-4.0.0/build_android/install/lib/cmake/Designar \
  -DTRIAGE_API_URL=http://<IP_DE_TU_PC>:8081

$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

Instalar en un teléfono conectado por USB con depuración habilitada:

```bash
$HOME/Android/Sdk/platform-tools/adb install -r \
  build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Asegúrate de que el teléfono y la PC estén en la misma red Wi-Fi y de permitir el puerto `8081` en el firewall (`sudo ufw allow 8081/tcp`).

> Para cambiar la IP, verificar el APK o resolver errores de instalación, consulta [COMPILAR_APK.md](docs/references/COMPILAR_APK.md).

### 4. Compilar el cliente de escritorio (Windows / macOS / Linux)

1. Abre el archivo `CMakeLists.txt` en **Qt Creator**.
2. Selecciona el kit de escritorio **Desktop Qt 6.x**.
3. Compila y ejecuta (`Ctrl + R`).

En macOS, CMake genera `build/TriageProject.app`. Para ejecutarlo desde Terminal:

```bash
open build/TriageProject.app
```

Si necesitas configurar otra IP del servidor, usa el ejecutable interno para heredar `TRIAGE_API_URL`:

```bash
TRIAGE_API_URL="http://127.0.0.1:8081" \
  ./build/TriageProject.app/Contents/MacOS/TriageProject
```

La compilación completa en macOS, incluyendo Homebrew, DeSiGNAR, ZBar, OpenSSL y permisos, está en [instrucciones_compilacion.md](instrucciones_compilacion.md#4-compilación-y-ejecución-en-macos).

## Endpoints de la API

| Método | Ruta | Descripción |
| :--- | :--- | :--- |
| `GET` | `/api/health` | Estado del servidor |
| `POST` | `/api/login` | Login de administrador de centro |
| `GET` | `/api/centers` | Lista de centros |
| `GET` | `/api/centers/:id/pending` | Pacientes pendientes del centro |
| `GET` | `/api/centers/:id/admitted` | Pacientes admitidos del centro |
| `GET` | `/api/centers/:id/trends?days=N` | Tendencias del centro |
| `POST` | `/api/temp-patients` | Registrar paciente temporal (`409` si está duplicado) |
| `POST` | `/api/centers/:id/admit/:tempId` | Admitir paciente temporal |
| `POST` | `/api/centers/:id/discharge/:cedula` | Dar de alta por cédula |
| `POST` | `/api/centers/:id/discharge-id/:patientId` | Dar de alta por ID |

## Datos de prueba

Al arrancar por primera vez, el servidor crea automáticamente la base de datos (`data/triage.db`) y carga los datos iniciales desde `scripts/database_setup.sql` y `scripts/seed.sql`. El seed llena todas las tablas (`centers`, `users`, `patients` y `triage_records`) con datos de ejemplo y fechas recientes para las tendencias.

Credenciales de prueba (todos los centros tienen usuario `ADMIN`):

* `iahula_admin` / `admin123`
* `sorjuana_admin` / `123456`
* `elllano_admin`, `sanjacinto_admin`, `arquidiocesano_adm`, `lacarabobo_admin`, `ivss_admin`, `sanjuandedios_adm`, `camiula_admin`, `loscuros_admin` / `123456`

El seed solo se aplica si la tabla `centers` está vacía; para regenerar la base borra `data/triage.db` y vuelve a ejecutar `./build/triage_api`.
