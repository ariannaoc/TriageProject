# Instrucciones de Compilación y Ejecución — TriageProject (TriageMe)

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

## 1. Estructura de Ejecución (2 Terminales) y Archivos Generados

Al compilar el proyecto desde su carpeta raíz (donde está `CMakeLists.txt`), CMake genera **tres ejecutables** dentro de `build/`:

| Ejecutable | Función |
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

## 2. Requisitos del Sistema e Instalación de DeSiGNAR

> **Importante:** CMake **no instala** las dependencias del sistema por sí solo; únicamente verifica que ya estén instaladas y genera los archivos de compilación. Por ello, debes instalar primero los paquetes indicados en tu sistema operativo y compilar **DeSiGNAR**.

### Dependencias obligatorias (Escritorio)
- **Compilador C++17:** GCC ≥ 9, Clang ≥ 14 o MinGW-w64 (GCC ≥ 9).
- **CMake:** ≥ 3.20 (≥ 3.25 si se va a compilar la APK de Android).
- **Qt 6:** módulos `Widgets`, `Sql`, `Network` y `Multimedia` (`Positioning` es opcional para GPS; `Multimedia` se requiere por defecto para las funciones QR).
- **SQLite3**, **OpenSSL** (`libcrypto`, para hash SHA-256) y **ZBar** + **`pkg-config`** (requeridos en escritorio cuando `TRIAGE_ENABLE_QR=ON`; puede desactivarse con `-DTRIAGE_ENABLE_QR=OFF`).
- **`pthread`** (en sistemas tipo Unix/POSIX) / **`ws2_32`** (enlazado automáticamente en Windows nativo).
- **DeSiGNAR** (*Data Structures General Library*):
  - Documentación oficial: [https://r3mmurd.github.io/DeSiGNAR/index.html](https://r3mmurd.github.io/DeSiGNAR/index.html)
  - Repositorio oficial: [https://github.com/r3mmurd/DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)

### Cómo compilar e instalar DeSiGNAR (en GNU/Linux y WSL 2)

Ejecuta estos comandos antes de compilar TriageProject:

```bash
git clone https://github.com/r3mmurd/DeSiGNAR.git
cd DeSiGNAR
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
ctest --output-on-failure
sudo cmake --install .
```

Al finalizar `sudo cmake --install .`, los archivos quedan instalados en `/usr/local/include` y `/usr/local/lib/cmake/Designar/`.

*(Si no tienes permisos `sudo` o prefieres instalarlo en tu carpeta personal, usa `cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=$HOME/local/designar` y luego `cmake --install .`; al compilar TriageProject agrega `-DDesignar_DIR=$HOME/local/designar/lib/cmake/Designar`).*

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

## 3. Cómo Obtener la IP Local de tu Máquina

Si vas a conectar el cliente de escritorio desde otra PC de tu red o compilar la **APK Android** para que apunte al servidor `triage_api`, necesitas la **IP LAN actual** del equipo donde correrá el servidor (por ejemplo, `192.168.1.129`).

### GNU/Linux

```bash
hostname -I
```

O alternativamente:

```bash
ip addr show
```

Toma la dirección IPv4 de tu interfaz de red activa (por ejemplo `wlan0`, `wlp...`, `eth0` o `enp...`). **Ignora `127.0.0.1`.**

### Windows

En Símbolo del sistema (CMD) o PowerShell:

```cmd
ipconfig
```

Busca la sección **Adaptador de LAN inalámbrica Wi-Fi** o **Adaptador de Ethernet** y copia el valor de **Dirección IPv4**.

> **Nota sobre Firewall:** Si otro equipo o teléfono va a conectarse al servidor, asegúrate de permitir el puerto **`8081/tcp`** en el firewall de la PC (por ejemplo, en Linux con UFW: `sudo ufw allow 8081/tcp`).

---

## 4. GNU/Linux (Ubuntu / Debian / Fedora / Arch)

### Paso 1: Instalar las dependencias del sistema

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

*(Si aún no instalaste **DeSiGNAR**, ejecuta primero los pasos de la [Sección 2](#cómo-compilar-e-instalar-designar-en-gnulinux-y-wsl-2)).*

### Paso 2: Compilar todo el proyecto

Ubícate en la **raíz del proyecto** (donde se encuentra `CMakeLists.txt`; nunca dentro de `build/`):

```bash
cd /ruta/a/TriageProject
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

*(Si solo deseas compilar el servidor `triage_api`, usa `cmake --build build --target triage_api -j2`).*

**Salida esperada al terminar la compilación:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

### Paso 3: Ejecutar en 2 Terminales

#### Terminal 1 — Iniciar el servidor API (`triage_api`)

```bash
cd /ruta/a/TriageProject
./build/triage_api
```

*(Para ver cada petición HTTP en tiempo real, usa `./build/triage_api --debug`).*

**Mensaje esperado en la Terminal 1:**
```text
Base de datos Triage: /ruta/a/TriageProject/data/triage.db
Pacientes temporales: /ruta/a/TriageProject/data/temp_patients.json
Servidor Triage API escuchando en http://0.0.0.0:8081
```
El binario busca la raíz del proyecto a partir de su propia ubicación, por lo que puede ejecutarse desde cualquier carpeta. **Deja esta terminal abierta** (para detenerlo usa `Ctrl + C`).

#### Terminal 2 — Ejecutar la aplicación gráfica (`TriageProject`)

```bash
cd /ruta/a/TriageProject
export TRIAGE_API_URL="http://127.0.0.1:8081"
./build/TriageProject
```

*(Si el servidor corre en otra máquina de tu red local, reemplaza `127.0.0.1` por la IP obtenida en la [Sección 3](#3-cómo-obtener-la-ip-local-de-tu-máquina), por ejemplo `export TRIAGE_API_URL="http://192.168.1.129:8081"`).*

### Paso 4 (Opcional): Ejecutar las pruebas unitarias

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

### Opción A (Recomendada): Windows usando WSL 2 (Ubuntu + WSLg)

#### Paso 1: Preparar WSL 2 e instalar dependencias (solo la primera vez)

1. Abre **PowerShell como Administrador** en Windows y ejecuta:
   ```powershell
   wsl --install -d Ubuntu
   ```
   *(Reinicia la PC si lo solicita y crea tu usuario/contraseña de Ubuntu).*

2. Abre la terminal de **Ubuntu (WSL)** e instala las herramientas y dependencias:
   ```bash
   sudo apt update
   sudo apt install -y build-essential cmake git pkg-config qt6-base-dev qt6-positioning-dev qt6-multimedia-dev libzbar-dev libsqlite3-dev libssl-dev
   ```

3. En la misma terminal de **Ubuntu (WSL)**, instala **DeSiGNAR**:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   cmake --build . --parallel
   sudo cmake --install .
   ```

#### Paso 2: Compilar el proyecto en Ubuntu (WSL)

Se recomienda tener el proyecto dentro de tu directorio Linux (`~/TriageProject`) para compilar más rápido:

```bash
cd ~/TriageProject
cmake -S . -B build
cmake --build build -j2
```

*(Si el proyecto está en Windows, puedes entrar por `/mnt/c/Users/.../TriageProject`, pero recuerda ejecutar siempre desde la raíz donde está `CMakeLists.txt`).*

**Salida esperada:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

#### Paso 3: Ejecutar en 2 Terminales en WSL

1. **Terminal 1 (Ubuntu WSL) — Servidor API:**
   ```bash
   cd ~/TriageProject
   ./build/triage_api
   ```
   Debe imprimir:
   ```text
   Base de datos Triage: /home/tu_usuario/TriageProject/data/triage.db
   Pacientes temporales: /home/tu_usuario/TriageProject/data/temp_patients.json
   Servidor Triage API escuchando en http://0.0.0.0:8081
   ```
   **No cierres esta terminal.**

2. **Terminal 2 (Ubuntu WSL) — Aplicación gráfica:**
   ```bash
   cd ~/TriageProject
   export TRIAGE_API_URL="http://127.0.0.1:8081"
   ./build/TriageProject
   ```

   * **Conectar desde otra PC o desde Android a WSL 2:**  
     Obtén tu IPv4 con `ipconfig` en Windows (Sección 3). Habilita `networkingMode=mirrored` en `C:\Users\<TuUsuario>\.wslconfig` y abre el puerto `8081` en el Firewall de Windows. Para pruebas **en la misma PC**, `http://127.0.0.1:8081` funciona directo sin configuración extra.

   * **Advertencias normales de WSLg:**  
     Mensajes como `QStandardPaths: wrong permissions`, `libEGL warning` o `MESA: error: ZINK` no son errores de compilación. Si la ventana no se dibuja correctamente, usa:
     ```bash
     LIBGL_ALWAYS_SOFTWARE=1 ./build/TriageProject
     ```

3. **Pruebas unitarias (opcional, en Terminal 2):**
   ```bash
   ./build/test_motores
   ```

---

### Opción B: Windows nativo con MSYS2 (UCRT64)

El proyecto cuenta con compatibilidad multiplataforma (`#ifdef _WIN32` y enlace automático de `ws2_32`), por lo que tanto la interfaz gráfica (`TriageProject.exe`), el servidor (`triage_api.exe`) como las pruebas unitarias (`test_motores.exe`) compilan y se ejecutan de forma nativa en Windows.

1. **Instalar MSYS2**
   Descarga e instala MSYS2 desde [https://www.msys2.org/](https://www.msys2.org/) en la ruta por defecto (`C:\msys64`). Luego abre la terminal **MSYS2 UCRT64** desde el menú Inicio (no uses `MSYS` ni `MINGW64`).

2. **Actualizar paquetes base**
   ```bash
   pacman -Syu
   ```
   Si solicita cerrar la ventana para completar la actualización, ciérrala, vuelve a abrir **MSYS2 UCRT64** y ejecuta `pacman -Syu` una vez más.

3. **Instalar compilador y dependencias del proyecto**
   ```bash
   pacman -S --needed \
     mingw-w64-ucrt-x86_64-toolchain \
     mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja \
     mingw-w64-ucrt-x86_64-pkgconf \
     mingw-w64-ucrt-x86_64-qt6-base \
     mingw-w64-ucrt-x86_64-qt6-positioning \
     mingw-w64-ucrt-x86_64-qt6-multimedia \
     mingw-w64-ucrt-x86_64-zbar \
     mingw-w64-ucrt-x86_64-sqlite3 \
     mingw-w64-ucrt-x86_64-openssl \
     mingw-w64-ucrt-x86_64-zbar \
     git
   ```
   *(Si tu repositorio MSYS2 no ofrece `zbar`, configura TriageProject con `-DTRIAGE_ENABLE_QR=OFF` para compilar sin QR en escritorio).*
3. Compila e instala **DeSiGNAR** en MSYS2 UCRT64:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake -G Ninja .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/ucrt64 -DDESIGNAR_BUILD_SAMPLES=OFF -DDESIGNAR_BUILD_TESTS=OFF
   cmake --build . --parallel
   cmake --install .
   ```
   *(Si usas CMake 4.x y marca error por versión mínima antigua en DeSiGNAR, añade `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` al comando `cmake -G Ninja ..`).*

5. **Clonar y compilar TriageProject**
   ```bash
   git clone -b development https://github.com/ariannaoc/TriageProject.git
   cd TriageProject
   cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```
   *(Las advertencias de CMake indicando que `SQLite::SQLite3` está deprecado son informativas y no afectan la compilación).*

6. **Ejecutar pruebas, servidor y aplicación**
   * **Pruebas unitarias:**
     ```bash
     ./build/test_motores.exe
     ```
   * **Terminal 1 (MSYS2 UCRT64) — Servidor API:**
     ```bash
     ./build/triage_api.exe
     ```
   * **Terminal 2 (MSYS2 UCRT64) — Aplicación gráfica:**
     ```bash
     export TRIAGE_API_URL="http://127.0.0.1:8081"
     ./build/TriageProject.exe
     ```
   > **Nota:** Ejecuta siempre los `.exe` desde **MSYS2 UCRT64** para que Windows encuentre automáticamente las DLLs de Qt 6, MinGW, SQLite3, OpenSSL y `zbar` ubicadas en `C:\msys64\ucrt64\bin`.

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
./build/triage_api --debug
```

*(También acepta `--debbug` y `-d`. `--help` muestra el uso del comando).* No se registra el body de las peticiones para no exponer contraseñas ni cédulas.

### 6.2. Verificar que el servidor responde

Con la Terminal 1 abierta, ejecuta en otra terminal:

```bash
curl http://127.0.0.1:8081/api/health
```

Respuesta esperada:
```json
{"status":"online","service":"TriageProject API"}
```

También puedes comprobar los centros cargados y probar el login:

```bash
curl http://127.0.0.1:8081/api/centers

curl -X POST http://127.0.0.1:8081/api/login \
  -H 'Content-Type: application/json' \
  -d '{"username":"iahula_admin","password":"admin123"}'
```

### 6.3. Credenciales de prueba (`scripts/seed.sql`)

| Centro de Salud | Usuario | Contraseña |
| :--- | :--- | :--- |
| IAHULA (Hospital Tipo IV) | `iahula_admin` | `admin123` |
| Hospital Sor Juana Inés de la Cruz (Tipo III) | `sorjuana_admin` | `123456` |

### 6.4. Base de datos, datos iniciales y reinicio

El servidor busca una carpeta `data/` desde la ubicación del ejecutable hacia arriba (puede usar `data/triage.db` o `build/data/triage.db`; usa siempre la ruta que imprime al arrancar). Al iniciar:
1. Crea el directorio de datos si no existe.
2. Crea la base de datos si no existe.
3. Si faltan tablas, aplica `scripts/database_setup.sql`.
4. Si la tabla `centers` está vacía, aplica `scripts/seed.sql`.

Los scripts se buscan en `<datos>/database_setup.sql`, `<datos>/../scripts/database_setup.sql`, `<raíz>/scripts/database_setup.sql` y `<raíz>/data/database_setup.sql` (igual para `seed.sql`).

* **Reiniciar la base de datos:** Detén el servidor con `Ctrl + C`, elimina la base usando la ruta que mostró al arrancar (`rm "<ruta-de-la-base-de-datos>"`) y vuelve a ejecutar `./build/triage_api`.
* **Restaurar `temp_patients.json`:** Si usas `data/temp_patients.json` en la raíz del proyecto, puedes restaurarlo con `git checkout -- data/temp_patients.json`. Si usas `build/data/temp_patients.json`, el servidor lo recrea automáticamente.
* **Reglas de pacientes temporales:** Los pendientes con `created_at` mayor a 72 horas (o fecha inválida) se eliminan automáticamente al arrancar y en cada consulta/registro (se guardan en UTC). Un `POST` con el mismo nombre/apellido normalizado (ambos no vacíos) y los mismos síntomas que un pendiente existente responde `409`. Nombre, apellido y edad son opcionales para pacientes desconocidos (`""` y `age: 0`); si una base existente tiene `CHECK(age > 0)` en `patients`, el servidor la migra automáticamente a `CHECK(age >= 0)`.

### 6.5. Variables de entorno

| Variable | Dónde se usa | Función | Ejemplo |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | Terminal 2 (`TriageProject`) | Dirección del servidor API (por defecto `http://127.0.0.1:8081`). | `export TRIAGE_API_URL="http://192.168.1.129:8081"` |
| `TRIAGE_DATA_DIR` | Terminal 1 (`triage_api`) | Cambia la carpeta donde se guardan `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage-data ./build/triage_api` |
| `TRIAGE_DB_PATH` | Terminal 1 (`triage_api`) | Fija la ruta exacta del archivo `.db` (`temp_patients.json` se guarda en la misma carpeta). | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

### 6.6. Endpoints principales (CORS habilitado)

| Método | Ruta | Descripción |
| :--- | :--- | :--- |
| GET | `/api/health` | Estado del servidor |
| POST | `/api/login` | Login de administrador de centro |
| GET | `/api/centers` | Lista de centros |
| GET | `/api/centers/:id/pending` | Pacientes pendientes del centro |
| GET | `/api/centers/:id/admitted` | Pacientes admitidos del centro |
| GET | `/api/centers/:id/trends?days=N` | Tendencias del centro |
| POST | `/api/temp-patients` | Registrar paciente temporal (`409` si está duplicado) |
| POST | `/api/centers/:id/admit/:tempId` | Admitir paciente temporal |
| POST | `/api/centers/:id/discharge/:cedula` | Dar de alta por cédula |
| POST | `/api/centers/:id/discharge-id/:patientId` | Dar de alta por ID |

---

## 7. Compilación e Instalación de la APK para Android (TriageMe — Modo Debug)

La APK se genera en modo **`debug`** para que pueda firmarse automáticamente e instalarse de forma directa mediante `adb` sin requerir un *keystore* de producción.

La URL del servidor se configura como variable de CMake (`TRIAGE_API_URL`) y se inyecta en el binario como `TRIAGE_API_URL_DEFAULT`. No se edita `android/AndroidManifest.xml` ni se escribe la IP fija en el código.

*(Dentro de argumentos `-D...=$HOME/...` conviene usar `$HOME` en lugar de `~`, porque Bash no siempre expande `~` después de `=`).*

### 7.1. Requisitos para Android
- Qt 6.12.0 para Android (`$HOME/Qt/6.12.0/android_arm64_v8a`).
- CMake incluido con Qt (`$HOME/Qt/Tools/CMake/bin/cmake`, 3.30.5).
- Android SDK (`$HOME/Android/Sdk`).
- Android NDK `android-ndk-r27c`.
- JDK 17.
- DeSiGNAR para Android (`$HOME/Documentos/DeSiGNAR-4.0.0/build_android/install/lib/cmake/Designar`).
- `adb` en `$HOME/Android/Sdk/platform-tools/adb`.

Verificación rápida:
```bash
$HOME/Qt/Tools/CMake/bin/cmake --version
ls $HOME/Qt/6.12.0/android_arm64_v8a
ls $HOME/Android/Sdk/ndk/android-ndk-r27c
java -version
```

### 7.2. Configurar, verificar y generar la APK

Ejecuta siempre desde la raíz del proyecto. Reemplaza `TU_IP` por la IP local obtenida en la [Sección 3](#3-cómo-obtener-la-ip-local-de-tu-máquina) (para un **emulador Android**, usa `10.0.2.2`):

```bash
cd "$HOME/Escritorio/TriageProject"

# Opcional para compilación limpia:
rm -rf build_android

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

*(El warning `QTP0002` de Qt es benigno y no impide la compilación. Para un emulador x86, cambia `-DANDROID_ABI=x86_64`).*

Verificar que la IP quedó configurada:
```bash
grep -E '^TRIAGE_API_URL:' build_android/CMakeCache.txt
```

Generar la APK:
```bash
$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

La APK se genera en:
```text
build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

### 7.3. Verificar e instalar la APK en el teléfono

### 7.3. Instalar en el teléfono y probar conexión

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
$HOME/Android/Sdk/platform-tools/adb devices
$HOME/Android/Sdk/platform-tools/adb install -r \
  build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Si falla por firma distinta, desinstala primero y vuelve a instalar:
```bash
$HOME/Android/Sdk/platform-tools/adb uninstall org.qtproject.example.TriageProject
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
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android -DTRIAGE_API_URL=http://NUEVA_IP:8081
$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

### 8.3. Variables de entorno soportadas

| Variable | Proceso | Propósito | Ejemplo |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | `TriageProject` | URL del servidor API en tiempo de ejecución (por defecto `http://127.0.0.1:8081`). | `export TRIAGE_API_URL="http://192.168.1.129:8081"` |
| `TRIAGE_DATA_DIR` | `triage_api` | Carpeta alternativa para `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage ./build/triage_api` |
| `TRIAGE_DB_PATH` | `triage_api` | Ruta exacta del archivo SQLite `.db`. | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

---

## 9. Solución de Problemas Frecuentes

| Error / Síntoma | Causa | Cómo solucionarlo |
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
