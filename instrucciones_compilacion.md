# Instrucciones de Compilación y Ejecución — TriageMe (TriageProject)

**Proyecto:** Sistema de Triaje Automático y Derivación Distribuida — Red Asistencial de Mérida  
**Equipo:** Triforce Programmers (Arianna Olivares, Gabriel Pulido, Luisana Rivas)  
**Repositorio:** [https://github.com/ariannaoc/TriageProject](https://github.com/ariannaoc/TriageProject)  
**Tecnologías:** C++17 · Qt 6.2+ (`Widgets`, `Sql`, `Network`, opcional `Positioning`/`Multimedia`) · DeSiGNAR (`4.0.0`) · CMake (`≥ 3.20` escritorio / `3.30.5` Android) · SQLite3 · OpenSSL · CMake `Threads`  
**Plataformas soportadas:** GNU/Linux · macOS · Windows · Android (`arm64-v8a`)

---

## Tabla de Contenido

1. [Arquitectura de Ejecución (2 Terminales) y Ejecutables](#1-arquitectura-de-ejecución-2-terminales-y-ejecutables)
2. [Clonar el Repositorio e Instalar DeSiGNAR](#2-clonar-el-repositorio-e-instalar-designar)
3. [Compilación y Ejecución en GNU/Linux](#3-compilación-y-ejecución-en-gnulinux)
4. [Compilación y Ejecución en macOS](#4-compilación-y-ejecución-en-macos)
5. [Compilación y Ejecución en Windows](#5-compilación-y-ejecución-en-windows)
6. [Compilación Alternativa desde Qt Creator (Linux / macOS / Windows)](#6-compilación-alternativa-desde-qt-creator-linux--macos--windows)
7. [Compilación e Instalación de la APK para Android (TriageMe)](#7-compilación-e-instalación-de-la-apk-para-android-triageme)
8. [Verificación, Credenciales, Datos y Variables de Entorno](#8-verificación-credenciales-datos-y-variables-de-entorno)
9. [Solución de Problemas Frecuentes](#9-solución-de-problemas-frecuentes)

---

## 1. Arquitectura de Ejecución (2 Terminales) y Ejecutables

Al compilar **TriageProject** en escritorio, CMake genera **tres ejecutables** dentro de la carpeta `build/`:

| Ejecutable | Propósito |
| :--- | :--- |
| `build/triage_api` | **Servidor Backend REST** (`cpp-httplib`, puerto `8081` con CORS). Administra SQLite3 (`data/triage.db`) y la cola temporal (`data/temp_patients.json`, con expiración a las 72 horas y detección de duplicados `409`). |
| `build/TriageProject` | **Aplicación Cliente Qt 6** (Linux/Windows). En macOS se genera como bundle: `build/TriageProject.app`. Interfaz de Paciente (mapa OpenStreetMap + triaje) y Dashboard del Centro de Salud. |
| `build/test_motores` | **Suite de pruebas unitarias** (14 verificaciones independientes de Qt para `MotorTriaje` y `MotorEnrutamiento`). |

```text
[ Cliente Qt6 (GNU/Linux / macOS / Windows / Android) ]
                    │
                    ▼  (HTTP / REST - JSON :8081)
          [ Servidor triage_api ]
                    │
        ┌───────────┴───────────┐
        ▼                       ▼
[ Motor de Triaje ]   [ SQLite3 + Centros (Mérida) ]
```

> **Regla importante:** Para usar el sistema completo en escritorio necesitas **2 terminales abiertas al mismo tiempo**:
> - **Terminal 1:** Ejecuta el servidor `./build/triage_api` y se deja abierta escuchando en `http://0.0.0.0:8081`.
> - **Terminal 2:** Configura `TRIAGE_API_URL` (si aplica) y ejecuta la interfaz gráfica (`./build/TriageProject` en Linux/Windows, `./build/TriageProject.app` en macOS).

---

## 2. Clonar el Repositorio e Instalar DeSiGNAR

### 2.1. Clonar TriageProject

Abre una terminal y ejecuta literalmente:

```bash
git clone https://github.com/ariannaoc/TriageProject.git
cd TriageProject
```

### 2.2. Instalar la biblioteca DeSiGNAR (`DeSiGNAR-4.0.0`)

**DeSiGNAR** (*Data Structures General Library*) es requisito obligatorio del proyecto (`find_package(Designar REQUIRED)`):
- Documentación oficial: [https://r3mmurd.github.io/DeSiGNAR/index.html](https://r3mmurd.github.io/DeSiGNAR/index.html)
- Repositorio oficial: [https://github.com/r3mmurd/DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)

**En GNU/Linux y WSL (Ubuntu):**

```bash
git clone https://github.com/r3mmurd/DeSiGNAR.git
cd DeSiGNAR
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
ctest --output-on-failure
sudo cmake --install .
```

Esto instala los encabezados en `/usr/local/include` y `DesignarConfig.cmake` en `/usr/local/lib/cmake/Designar/`.  
*(Si prefieres instalarlo sin `sudo` en tu usuario, pasa `-DCMAKE_INSTALL_PREFIX=$HOME/local/designar` en `cmake ..`, ejecuta `cmake --install .` y luego añade `-DDesignar_DIR=$HOME/local/designar/lib/cmake/Designar` al compilar TriageProject).*

**En macOS (Homebrew):**

```bash
git clone https://github.com/r3mmurd/DeSiGNAR.git
cd DeSiGNAR
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$HOME/local/designar"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build
```

Esto deja `DesignarConfig.cmake` en `$HOME/local/designar/lib/cmake/Designar/`.  
No uses `sudo` ni mezcles Homebrew Intel (`/usr/local`) con Homebrew Apple Silicon (`/opt/homebrew`): compila DeSiGNAR con la misma arquitectura y el mismo `brew` que usarás para Qt.

---

## 3. Compilación y Ejecución en GNU/Linux

Instrucciones verificadas en **Ubuntu 22.04 / 24.04 LTS** (y equivalentes para Fedora / Arch).

### Paso 1: Instalar dependencias del sistema

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config qt6-base-dev qt6-positioning-dev qt6-multimedia-dev libzbar-dev libsqlite3-dev libssl-dev
```

`qt6-multimedia-dev` y `libzbar-dev` son necesarios para el escaneo/generación de QR, que está habilitado por defecto (`TRIAGE_ENABLE_QR=ON`). Si no deseas instalar ZBar/Multimedia, configura con `-DTRIAGE_ENABLE_QR=OFF`.

*(Si tienes **Qt 6.12.0** instalado en `$HOME/Qt/6.12.0/gcc_64` mediante el instalador oficial de Qt en lugar de los paquetes de `apt`, pasa `-DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64` al ejecutar `cmake -S . -B build`).*

**Fedora / RHEL:**
```bash
sudo dnf install -y gcc-c++ cmake git pkgconf-pkg-config qt6-qtbase-devel qt6-qtpositioning-devel qt6-qtmultimedia-devel zbar-devel sqlite-devel openssl-devel
```

**Arch Linux / Manjaro:**
```bash
sudo pacman -S --needed base-devel cmake git pkgconf qt6-base qt6-positioning qt6-multimedia zbar sqlite openssl
```

*(Asegúrate de haber instalado **DeSiGNAR** según la [Sección 2.2](#22-instalar-la-biblioteca-designar-designar-400)).*

### Paso 2: Compilar el proyecto

Desde la **raíz del proyecto** (donde se encuentra `CMakeLists.txt`; nunca dentro de `build/`), escribe literalmente:

```bash
cd /ruta/a/TriageProject
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

*(Si deseas compilar únicamente el servidor primero, puedes usar `cmake --build build --target triage_api -j2`).*

**Salida esperada al finalizar la compilación:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

### Paso 3: Ejecutar usando 2 Terminales

#### Terminal 1 — Correr el servidor API (`triage_api`)

En la primera terminal, dentro de la raíz del proyecto, escribe:

```bash
cd /ruta/a/TriageProject
./build/triage_api
```

*(Para observar cada petición HTTP en consola sin exponer contraseñas ni cédulas, ejecútalo con `./build/triage_api --debug`).*

**Mensaje exacto que debe aparecer en la Terminal 1:**
```text
Base de datos Triage: /ruta/a/TriageProject/data/triage.db
Pacientes temporales: /ruta/a/TriageProject/data/temp_patients.json
Servidor Triage API escuchando en http://0.0.0.0:8081
```
*(En el primer arranque también imprimirá que aplicó `scripts/database_setup.sql` y `scripts/seed.sql`).*  
**Deja esta Terminal 1 abierta** (para detener el servidor más adelante presiona `Ctrl + C`).

#### Terminal 2 — Correr la aplicación gráfica (`TriageProject`)

Abre una **segunda terminal**, entra a la raíz del proyecto y escribe:

```bash
cd /ruta/a/TriageProject
export TRIAGE_API_URL="http://127.0.0.1:8081"
./build/TriageProject
```

*(Si el servidor está en otra PC de tu red Wi-Fi/LAN, reemplaza `127.0.0.1` por la IP de esa máquina obtenida con `hostname -I`, por ejemplo `export TRIAGE_API_URL="http://192.168.1.129:8081"`).*

### Paso 4 (Opcional): Ejecutar las pruebas unitarias

En la Terminal 2 (desde la raíz del proyecto):

```bash
./build/test_motores
```

**Salida esperada:**
```text
=== RESUMEN ===
Total: 14 checks, 0 fallos
TODOS LOS TESTS PASARON
```

---

## 4. Compilación y Ejecución en macOS

Instrucciones para macOS 12 o superior (si `brew info qt` exige una versión más reciente, usa la que indique Homebrew), tanto Apple Silicon como Intel. Usa el mismo Homebrew y la misma arquitectura para Qt, ZBar, OpenSSL y DeSiGNAR; no mezcles `/opt/homebrew` (Apple Silicon) con `/usr/local` (Intel).

### Paso 1: Instalar Xcode Command Line Tools y Homebrew

```bash
xcode-select --install
```

Si Homebrew no está instalado, sigue las instrucciones de [https://brew.sh](https://brew.sh). Después instala las dependencias:

```bash
brew update
brew install cmake ninja pkg-config qt zbar openssl@3
```

`brew install qt` instala Qt 6 con `Widgets`, `Sql`, `Network`, `Multimedia` y `Positioning`. Si tu fórmula no incluye Multimedia/Positioning, instala el kit de escritorio completo desde el instalador oficial de Qt y usa `$HOME/Qt/6.x/macos` como `CMAKE_PREFIX_PATH`.

macOS ya incluye SQLite3 y sus encabezados. Si `find_package(SQLite3)` falla, instala `brew install sqlite` y añade `$(brew --prefix sqlite)` a `CMAKE_PREFIX_PATH`.

Comprueba las rutas que usarás:

```bash
brew --prefix qt
brew --prefix openssl@3
brew --prefix zbar
```

### Paso 2: Instalar DeSiGNAR

Sigue el bloque **En macOS (Homebrew)** de la [Sección 2.2](#22-instalar-la-biblioteca-designar-designar-400). Al terminar debe existir:

```text
$HOME/local/designar/lib/cmake/Designar/DesignarConfig.cmake
```

### Paso 3: Configurar y compilar

Desde la raíz del proyecto:

```bash
cd /ruta/a/TriageProject

export PKG_CONFIG_PATH="$(brew --prefix zbar)/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"

cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt);$(brew --prefix openssl@3)" \
  -DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)" \
  -DDesignar_DIR="$HOME/local/designar/lib/cmake/Designar"

cmake --build build --parallel
```

Si usas el instalador oficial de Qt, reemplaza el valor de `CMAKE_PREFIX_PATH` en el comando anterior:

```bash
-DCMAKE_PREFIX_PATH="$HOME/Qt/6.x/macos;$(brew --prefix openssl@3)"
```

**Salida esperada:**

```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

En macOS el cliente gráfico queda dentro del bundle:

```text
build/TriageProject.app
build/TriageProject.app/Contents/MacOS/TriageProject
```

`build/triage_api` y `build/test_motores` siguen siendo ejecutables normales.

### Paso 4: Ejecutar en 2 terminales

**Terminal 1 — Servidor API:**

```bash
cd /ruta/a/TriageProject
./build/triage_api
```

La primera vez macOS puede preguntar si permites conexiones entrantes para `triage_api`; acepta para poder usar la app y la APK en la red local.

**Terminal 2 — Aplicación gráfica:**

Para el servidor local por defecto:

```bash
cd /ruta/a/TriageProject
open build/TriageProject.app
```

Si el servidor está en otra IP o necesitas pasar `TRIAGE_API_URL`, ejecuta el binario interno para heredar la variable:

```bash
cd /ruta/a/TriageProject
TRIAGE_API_URL="http://127.0.0.1:8081" \
  ./build/TriageProject.app/Contents/MacOS/TriageProject
```

*(`open` no siempre hereda las variables del shell; por eso se usa el ejecutable interno cuando se configura `TRIAGE_API_URL`).*

### Paso 5: Ejecutar las pruebas

```bash
./build/test_motores
```

**Salida esperada:**

```text
=== RESUMEN ===
Total: 14 checks, 0 fallos
TODOS LOS TESTS PASARON
```

### Paso 6: Permisos de cámara, ubicación y red local

El bundle incluye `Info.plist` con:

- `NSCameraUsageDescription`: escaneo de QR con la cámara.
- `NSLocationWhenInUseUsageDescription`: detección de ubicación para asignar el centro.
- `NSLocalNetworkUsageDescription`: conexión con `triage_api` en la red local.

La primera vez que abras el escáner QR o pulses “Detectar ubicación”, macOS mostrará un permiso. Si lo deniegas, la app sigue funcionando con “Cargar desde foto” y con la ubicación por IP, pero puedes volver a habilitarlo en **Ajustes del Sistema → Privacidad y seguridad → Cámara / Localización**.

Para reiniciar los permisos durante pruebas:

```bash
tccutil reset Camera org.triageme.TriageProject
tccutil reset Location org.triageme.TriageProject
```

Si macOS bloquea la app por cuarentena o por no estar firmada:

```bash
xattr -dr com.apple.quarantine build/TriageProject.app
codesign --force --deep --sign - build/TriageProject.app
```

### Paso 7 (Opcional): Empaquetar una app autónoma

Para copiar los frameworks y plugins de Qt dentro del bundle:

```bash
"$(brew --prefix qt)/bin/macdeployqt" build/TriageProject.app -always-overwrite
codesign --force --deep --sign - build/TriageProject.app
```

Esto es opcional para ejecutar desde el repositorio; es útil si vas a mover el `.app` a otro Mac.

### Paso 8: Compilar sin QR

Si no tienes ZBar o Qt Multimedia, o quieres reducir dependencias:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt);$(brew --prefix openssl@3)" \
  -DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)" \
  -DDesignar_DIR="$HOME/local/designar/lib/cmake/Designar" \
  -DTRIAGE_ENABLE_QR=OFF

cmake --build build --parallel
```

---

## 5. Compilación y Ejecución en Windows

Dado que `triage_api` y `DeSiGNAR` utilizan llamadas POSIX (`localtime_r`), existen dos formas de compilar y ejecutar en Windows 10/11. La **Opción A (WSL 2 Ubuntu + WSLg)** es la recomendada.

---

### Opción A (Recomendada): Windows con WSL 2 (Ubuntu + WSLg)

Windows 10 (compilación ≥ 19044) y Windows 11 incluyen **WSLg**, que permite abrir la ventana gráfica de Qt 6 directamente sobre el escritorio de Windows.

#### Paso 1: Instalar WSL 2, dependencias y DeSiGNAR (solo la primera vez)

1. Abre **PowerShell como Administrador** en Windows y ejecuta:
   ```powershell
   wsl --install -d Ubuntu
   ```
   *(Reinicia si Windows lo solicita y crea tu usuario/contraseña de Ubuntu).*

2. En la terminal de **Ubuntu (WSL)**, instala las dependencias:
   ```bash
   sudo apt update
   sudo apt install -y build-essential cmake git pkg-config qt6-base-dev qt6-positioning-dev qt6-multimedia-dev libzbar-dev libsqlite3-dev libssl-dev
   ```

3. En la misma terminal de **Ubuntu (WSL)**, clona e instala **DeSiGNAR**:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   cmake --build . --parallel
   sudo cmake --install .
   ```

4. Clona **TriageProject** dentro de tu carpeta de usuario en Ubuntu (`~/TriageProject`) para compilar rápido:
   ```bash
   cd ~
   git clone https://github.com/ariannaoc/TriageProject.git
   ```

#### Paso 2: Compilar todo el proyecto en Ubuntu (WSL)

Desde `~/TriageProject` (siempre en la raíz, **nunca** dentro de `build/`), escribe literalmente:

```bash
cd ~/TriageProject
cmake -S . -B build
cmake --build build -j2
```

**Salida esperada al compilar:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

#### Paso 3: Ejecutar en 2 Terminales en WSL

1. **Terminal 1 (Ubuntu WSL) — Correr la API (`triage_api`):**

   Abre una terminal de **Ubuntu (WSL)** y escribe literalmente:
   ```bash
   cd ~/TriageProject
   ./build/triage_api
   ```

   **Mensaje exacto que debe aparecer en la Terminal 1:**
   ```text
   Base de datos Triage: /home/tu_usuario/TriageProject/data/triage.db
   Pacientes temporales: /home/tu_usuario/TriageProject/data/temp_patients.json
   Servidor Triage API escuchando en http://0.0.0.0:8081
   ```
   **No cierres esta Terminal 1**; déjala corriendo.

2. **Terminal 2 (Ubuntu WSL) — Correr la aplicación (`TriageProject`):**

   Abre una **segunda terminal de Ubuntu (WSL)** y escribe literalmente:
   ```bash
   cd ~/TriageProject
   export TRIAGE_API_URL="http://127.0.0.1:8081"
   ./build/TriageProject
   ```

   - **Si deseas usar la IP de tu Windows en red local:** ejecuta `ipconfig` en CMD/PowerShell de Windows para ver tu `Dirección IPv4` (por ejemplo `192.168.1.129`). Si conectas dispositivos externos (como la APK Android) al servidor dentro de WSL 2, configura `networkingMode=mirrored` en `C:\Users\<TuUsuario>\.wslconfig` (o reenvío de puertos hacia `8081`) y permite el puerto TCP `8081` en el Firewall de Windows. Para pruebas locales en la misma PC, `http://127.0.0.1:8081` funciona directamente.
   - **Advertencias normales de WSLg:** Al ejecutar `./build/TriageProject` pueden mostrarse líneas como `QStandardPaths: wrong permissions...`, `libEGL warning: failed to get driver name for fd -1` o `MESA: error: ZINK: failed to choose pdev`. No son errores de compilación; la aplicación abre normalmente. Si en algún equipo la ventana no se dibuja, ejecútala con:
     ```bash
     LIBGL_ALWAYS_SOFTWARE=1 ./build/TriageProject
     ```

3. **Pruebas unitarias (opcional, en Terminal 2):**
   ```bash
   ./build/test_motores
   ```

---

### Opción B: Compilación nativa en Windows con MSYS2 (UCRT64 / MinGW-w64)

Si deseas compilar ejecutables `.exe` nativos sin WSL:

1. Instala **MSYS2** ([https://www.msys2.org/](https://www.msys2.org/)) y abre la terminal **MSYS2 UCRT64**.
2. Instala las dependencias:
   ```bash
   pacman -Syu
   pacman -S --needed \
     mingw-w64-ucrt-x86_64-toolchain \
     mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja \
     mingw-w64-ucrt-x86_64-qt6-base \
     mingw-w64-ucrt-x86_64-qt6-positioning \
     mingw-w64-ucrt-x86_64-qt6-multimedia \
     mingw-w64-ucrt-x86_64-zbar \
     mingw-w64-ucrt-x86_64-sqlite3 \
     mingw-w64-ucrt-x86_64-openssl \
     git
   ```
   *(Si tu repositorio MSYS2 no ofrece `zbar`, configura TriageProject con `-DTRIAGE_ENABLE_QR=OFF` para compilar sin QR en escritorio).*
3. Compila e instala **DeSiGNAR** en MSYS2 UCRT64:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake -G Ninja .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/ucrt64
   cmake --build . --parallel
   cmake --install .
   ```
4. Configura y compila **TriageProject**:
   ```bash
   cd /c/ruta/a/TriageProject
   cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```
   > **Nota técnica MinGW:** `api_server/server.cpp` utiliza `localtime_r` (POSIX) y `cpp-httplib` en Windows nativo requiere enlazar Winsock (`ws2_32`). Si tu versión de MinGW falla al enlazar `triage_api`, utiliza la **Opción A (WSL 2)** o enlaza `-lws2_32` con `-D_POSIX_THREAD_SAFE_FUNCTIONS`.

5. Ejecuta en **2 terminales MSYS2 UCRT64**:
   - **Terminal 1:** `./build/triage_api.exe`
   - **Terminal 2:** `export TRIAGE_API_URL="http://127.0.0.1:8081"` y `./build/TriageProject.exe`

---

## 6. Compilación Alternativa desde Qt Creator (Linux / macOS / Windows)

Si prefieres abrir y ejecutar el cliente gráfico desde **Qt Creator**:

1. Asegúrate de tener **Terminal 1** abierta con el servidor corriendo (`./build/triage_api`).
2. Abre **Qt Creator** → **Archivo → Abrir archivo o proyecto...** y selecciona `CMakeLists.txt` en la raíz de `TriageProject`.
3. Selecciona el kit de escritorio **Desktop Qt 6.x** (por ejemplo `Desktop Qt 6.12.0 GCC 64bit`, `MinGW` o `Desktop Qt 6.x clang 64bit` en macOS).
4. En **Proyectos → Run → Environment**, si el servidor no está en `127.0.0.1:8081`, agrega la variable `TRIAGE_API_URL=http://<IP_SERVIDOR>:8081`.
5. Compila y ejecuta con **`Ctrl + R`**.
6. En macOS, Qt Creator ejecuta `build/TriageProject.app`; si necesitas abrirlo desde Terminal usa `open build/TriageProject.app` o el binario interno del bundle.

---

## 7. Compilación e Instalación de la APK para Android (TriageMe)

El cliente móvil Android (`arm64-v8a`) se compila en **Linux / WSL Ubuntu** y se conecta por red Wi-Fi al servidor `triage_api` de escritorio.

### 7.1. Requisitos para Android
- **Qt 6.12.0 para Android** (`$HOME/Qt/6.12.0/android_arm64_v8a`) y Qt host (`$HOME/Qt/6.12.0/gcc_64`).
- **CMake incluido con Qt** (`$HOME/Qt/Tools/CMake/bin/cmake`, versión `3.30.5`; el `cmake` de Ubuntu 22.04 es 3.22 y no cumple el mínimo 3.25 de Qt Android).
- **Android SDK** (`$HOME/Android/Sdk`), **NDK `android-ndk-r27c`**, **JDK 17** y **`adb`** (`$HOME/Android/Sdk/platform-tools/adb`).
- **DeSiGNAR (`DeSiGNAR-4.0.0`)** compilado para Android (`arm64-v8a`).

### 7.2. Configurar y generar la APK

La URL del servidor se inyecta mediante `-DTRIAGE_API_URL` (no se edita `AndroidManifest.xml` ni se hardcodea en el código fuente). Sustituye `<IP_DE_TU_PC>` por la IP LAN obtenida con `hostname -I` en Linux o `ipconfig` en Windows (o `10.0.2.2` para el emulador de Android):

```bash
cd /ruta/a/TriageProject
rm -rf build_android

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

*(Nota: dentro de argumentos `-D...=$HOME/...` usa `$HOME` y no `~`, ya que Bash no siempre expande `~` después de `=`.)*

**Salida esperada:**
```text
Android package built successfully
-- File: .../build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

### 7.3. Verificar e instalar la APK en el teléfono

1. Verifica que la IP quedó embebida en la APK:
   ```bash
   strings build_android/android-build/build/outputs/apk/debug/android-build-debug.apk | grep "<IP_DE_TU_PC>"
   ```

2. Conecta el teléfono por USB con **Depuración USB** activada e instala:
   ```bash
   $HOME/Android/Sdk/platform-tools/adb devices
   $HOME/Android/Sdk/platform-tools/adb install -r build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
   ```
   *(Si falla por firma distinta, desinstala primero con `$HOME/Android/Sdk/platform-tools/adb uninstall org.qtproject.example.TriageProject` y vuelve a instalar).*

3. En la PC, asegúrate de tener corriendo `./build/triage_api` en la **Terminal 1**, permite el puerto `8081` en el firewall (`sudo ufw allow 8081/tcp` en Linux) y verifica desde el navegador del teléfono abriendo `http://<IP_DE_TU_PC>:8081/api/health`.

*(Para más detalles consulta `docs/references/COMPILAR_APK.md` y `docs/references/CORRER_SERVIDOR.md`).*

---

## 8. Verificación, Credenciales, Datos y Variables de Entorno

### 8.1. Comprobar salud y centros desde terminal

Con `./build/triage_api` ejecutándose en la Terminal 1:

```bash
curl http://127.0.0.1:8081/api/health
```
Respuesta esperada: `{"status":"online","service":"TriageProject API"}`

```bash
curl http://127.0.0.1:8081/api/centers
```

### 8.2. Credenciales precargadas y reinicio de base de datos

En el primer arranque, `triage_api` crea automáticamente `data/triage.db` (si no existe), aplica `scripts/database_setup.sql` para crear las tablas y luego ejecuta `scripts/seed.sql` cuando la tabla `centers` está vacía. El seed deja datos de prueba en **todas las tablas**: 10 centros, 10 usuarios, 11 pacientes y 11 registros de triaje (con fechas relativas a `datetime('now')` para que las tendencias de 7 días sigan funcionando, y con las camas disponibles ya descontadas por los pacientes admitidos).

Usuarios institucionales precargados:

| Centro de Salud | Usuario | Contraseña |
| :--- | :--- | :--- |
| 1. IAHULA (Hospital Tipo IV) | `iahula_admin` | `admin123` |
| 2. Hospital Sor Juana Inés de la Cruz (Tipo III) | `sorjuana_admin` | `123456` |
| 3. Ambulatorio Urbano Tipo III El Llano | `elllano_admin` | `123456` |
| 4. Ambulatorio Urbano Tipo I San Jacinto | `sanjacinto_admin` | `123456` |
| 5. Ambulatorio Urbano Tipo I Arquidiócesano | `arquidiocesano_adm` | `123456` |
| 6. Ambulatorio Urbano Tipo I La Carabobo | `lacarabobo_admin` | `123456` |
| 7. IVSS Hospital Dr. Tulio Carnevalli Salvatierra | `ivss_admin` | `123456` |
| 8. Hospital San Juan de Dios | `sanjuandedios_adm` | `123456` |
| 9. CAMIULA (Centro de Atención Médica Integral ULA) | `camiula_admin` | `123456` |
| 10. Ambulatorio Urbano Tipo III Los Curos | `loscuros_admin` | `123456` |

Notas importantes:
- El seed **solo se ejecuta si `centers` está vacía**. Si ya existe una base con datos viejos, hay que borrar el `.db` para que se regenere.
- `data/triage.db` no se versiona (está en `.gitignore`); cada evaluador lo crea automáticamente al arrancar.
- `data/temp_patients.json` contiene pacientes pendientes que expiran a las 72 h; al arrancar se purgan los vencidos y el dashboard inicia sin pendientes (los nuevos se crean desde el formulario o con `POST /api/temp-patients`).

Para reiniciar la base de datos y los temporales:
```bash
rm -f data/triage.db
git checkout -- data/temp_patients.json
./build/triage_api
```

### 8.3. Variables de entorno soportadas

| Variable | Proceso | Propósito | Ejemplo |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | `TriageProject` | URL del servidor API en tiempo de ejecución (por defecto `http://127.0.0.1:8081`). | `export TRIAGE_API_URL="http://192.168.1.129:8081"` |
| `TRIAGE_DATA_DIR` | `triage_api` | Carpeta alternativa para `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage ./build/triage_api` |
| `TRIAGE_DB_PATH` | `triage_api` | Ruta exacta del archivo SQLite `.db`. | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

---

## 9. Solución de Problemas Frecuentes

| Error / Síntoma | Causa probable | Solución |
| :--- | :--- | :--- |
| `The source directory ".../build" does not appear to contain CMakeLists.txt` | Ejecutaste `cmake -S . -B build` estando parado dentro de `build/`. | Sube a la raíz con `cd ..` y ejecuta el comando desde allí. |
| `Could NOT find Designar` | Falta instalar DeSiGNAR o CMake no halla `DesignarConfig.cmake`. | Instala DeSiGNAR (Sección 2.2) o pasa `-DDesignar_DIR=/ruta/a/lib/cmake/Designar`. |
| `Could NOT find Qt6` | Qt 6 está instalado en `$HOME/Qt/...` y no en `/usr`. | Añade `-DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.0/gcc_64` (Linux) o `$(brew --prefix qt)` (macOS). |
| `Could NOT find OpenSSL` en macOS | Homebrew instala `openssl@3` fuera del prefijo del sistema. | Añade `-DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"` y `$(brew --prefix openssl@3)` a `CMAKE_PREFIX_PATH`. |
| `zbar` no encontrado en macOS | `pkg-config` no ve el archivo `zbar.pc` de Homebrew. | Exporta `PKG_CONFIG_PATH="$(brew --prefix zbar)/lib/pkgconfig"` o compila con `-DTRIAGE_ENABLE_QR=OFF`. |
| `xcrun: error: invalid active developer path` | Faltan las Xcode Command Line Tools. | Ejecuta `xcode-select --install` y vuelve a compilar. |
| `No such file or directory: ./build/TriageProject` en macOS | En macOS el cliente se genera como bundle. | Ejecuta `open build/TriageProject.app` o `./build/TriageProject.app/Contents/MacOS/TriageProject`. |
| macOS cierra la app al abrir cámara o ubicación | Falta el permiso o el `Info.plist` no está en el bundle. | Verifica `plutil -p build/TriageProject.app/Contents/Info.plist`, habilita Cámara/Localización en Ajustes del Sistema y ejecuta `tccutil reset Camera org.triageme.TriageProject`. |
| macOS bloquea la app descargada | Cuarentena de Gatekeeper. | Ejecuta `xattr -dr com.apple.quarantine build/TriageProject.app` y `codesign --force --deep --sign - build/TriageProject.app`. |
| `dyld: Library not loaded` en macOS | Mezcla de arquitecturas o Qt/Homebrew no encontrado. | Usa el mismo Homebrew para todo, revisa `otool -L build/TriageProject.app/Contents/MacOS/TriageProject` y opcionalmente ejecuta `macdeployqt`. |
| `triage_api` imprime que escuchó pero termina de inmediato | El puerto `8081` ya está ocupado por otro proceso. | Revisa con `ss -ltnp \| grep 8081`, `lsof -i :8081` o `lsof -nP -iTCP:8081` en macOS y detén ese proceso. |
| El cliente muestra `API no disponible` | La Terminal 1 (`./build/triage_api`) no está corriendo o la IP en `TRIAGE_API_URL` no coincide. | Inicia `./build/triage_api` en la Terminal 1 y prueba `curl http://127.0.0.1:8081/api/health`. |
| La APK no conecta desde el teléfono | Firewall bloqueando `8081`, distinta red Wi-Fi o IP incorrecta en `build_android`. | Abre TCP `8081`, verifica que ambos estén en el mismo Wi-Fi y reconfigura `-DTRIAGE_API_URL`. |
