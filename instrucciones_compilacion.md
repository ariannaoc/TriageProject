# Instrucciones de Compilación y Ejecución — TriageProject (TriageMe)

**Proyecto:** Sistema de Triaje Automático y Derivación Distribuida — Red Asistencial de Mérida  
**Equipo:** Triforce Programmers (Arianna Olivares, Gabriel Pulido, Luisana Rivas)  
**Tecnologías principales:** C++17 · Qt 6 (Widgets, Sql, Network, Positioning) · DeSiGNAR · SQLite3 · OpenSSL · CMake ≥ 3.20

---

## Tabla de Contenido

1. [Resumen de Ejecutables y Arquitectura de Compilación](#1-resumen-de-ejecutables-y-arquitectura-de-compilación)
2. [Requisitos Previos y Dependencias](#2-requisitos-previos-y-dependencias)
3. [Instalación de la Biblioteca DeSiGNAR](#3-instalación-de-la-biblioteca-designar)
4. [Compilación y Ejecución en GNU/Linux](#4-compilación-y-ejecución-en-gnulinux)
5. [Compilación y Ejecución en Windows](#5-compilación-y-ejecución-en-windows)
6. [Compilación y Ejecución en macOS](#6-compilación-y-ejecución-en-macos)
7. [Verificación, Base de Datos y Variables de Entorno](#7-verificación-base-de-datos-y-variables-de-entorno)
8. [Anexo: Compilación Opcional para Android (APK)](#8-anexo-compilación-opcional-para-android-apk)
9. [Solución de Problemas Frecuentes](#9-solución-de-problemas-frecuentes)

---

## 1. Resumen de Ejecutables y Arquitectura de Compilación

Al compilar **TriageProject** en escritorio mediante `CMakeLists.txt` se generan tres ejecutables dentro de la carpeta `build/`:

| Ejecutable | Propósito |
| :--- | :--- |
| `build/TriageProject` | Aplicación cliente con interfaz gráfica Qt 6 Widgets (Módulo Público de Paciente con mapa nativo OpenStreetMap y Módulo Privado de Centro de Salud con Dashboard y KPIs). |
| `build/triage_api` | Servidor HTTP REST local (`cpp-httplib`) que escucha en `0.0.0.0:8081`, gestiona la base de datos SQLite3 (`data/triage.db`) y la cola temporal (`data/temp_patients.json`). |
| `build/test_motores` | Suite de pruebas unitarias independientes de Qt (13 verificaciones sobre `BosqueTriaje`, `MotorTriaje`, `GestorCentros` y `MotorEnrutamiento`). |

> **Nota:** Para que la aplicación cliente (`TriageProject`) pueda autenticar centros de salud, registrar pacientes en cola y actualizar ocupación/KPIs, el servidor `triage_api` debe estar ejecutándose previamente.

---

## 2. Requisitos Previos y Dependencias

| Dependencia | Versión / Módulo | Obligatorio | Función en el proyecto |
| :--- | :--- | :---: | :--- |
| Compilador C++17 | GCC ≥ 9, Clang ≥ 14 o MinGW-w64 (GCC ≥ 9) | Sí | Compilación del estándar C++17 |
| CMake | ≥ 3.20 (≥ 3.25 para Android) | Sí | Configuración y generación del proyecto |
| Qt 6 | `Widgets`, `Sql`, `Network` | Sí | Interfaz gráfica, red HTTP y soporte Qt |
| Qt 6 Positioning | `Positioning` | Opcional | Geolocalización GPS (si no está instalada, usa respaldo por IP y selección manual en mapa) |
| **DeSiGNAR** | Última versión estable (`Designar::Designar`) | Sí | Estructuras de datos (`DynArray`, `QuadTree`, `AVLTree`) |
| SQLite3 | Librería y cabeceras (`SQLite::SQLite3`) | Sí | Base de datos relacional del servidor `triage_api` |
| OpenSSL | `libcrypto` (`OpenSSL::Crypto`) | Sí | Hash SHA-256 de contraseñas institucionales |
| Hilos POSIX | `pthread` | Sí | Concurrencia segura en `triage_api` |
| Git | Cualquier versión reciente | Recomendado | Clonación del código y restauración de datos de prueba |

---

## 3. Instalación de la Biblioteca DeSiGNAR

**DeSiGNAR** (*Data Structures General Library*) es una dependencia obligatoria del proyecto.  
Documentación oficial: **[https://r3mmurd.github.io/DeSiGNAR/index.html](https://r3mmurd.github.io/DeSiGNAR/index.html)**  
Repositorio oficial: **[https://github.com/r3mmurd/DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)**

### 3.1. En GNU/Linux y macOS

```bash
git clone https://github.com/r3mmurd/DeSiGNAR.git
cd DeSiGNAR
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --parallel
ctest --output-on-failure        # Verificación opcional de pruebas de DeSiGNAR
sudo cmake --install .
```

Esto instala los encabezados en `/usr/local/include` y los descriptores CMake en `/usr/local/lib/cmake/Designar/DesignarConfig.cmake`, permitiendo que `find_package(Designar REQUIRED)` lo detecte automáticamente.

> Si prefiere instalar DeSiGNAR en una carpeta local sin `sudo` (por ejemplo `$HOME/local/designar`), añada `-DCMAKE_INSTALL_PREFIX=$HOME/local/designar` en `cmake ..` y luego pase `-DDesignar_DIR=$HOME/local/designar/lib/cmake/Designar` al configurar TriageProject.

### 3.2. En Windows (MSYS2 UCRT64)

```bash
git clone https://github.com/r3mmurd/DeSiGNAR.git
cd DeSiGNAR
mkdir build && cd build
cmake -G Ninja .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/ucrt64
cmake --build . --parallel
cmake --install .
```

---

## 4. Compilación y Ejecución en GNU/Linux

Probado en **Ubuntu 22.04 / 24.04 LTS** y distribuciones derivadas de Debian.

### 4.1. Instalar dependencias del sistema

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install -y \
  build-essential cmake git pkg-config \
  qt6-base-dev qt6-positioning-dev \
  libsqlite3-dev libssl-dev
```

**Fedora / RHEL:**
```bash
sudo dnf install -y \
  gcc-c++ cmake git pkgconf-pkg-config \
  qt6-qtbase-devel qt6-qtpositioning-devel \
  sqlite-devel openssl-devel
```

**Arch Linux / Manjaro:**
```bash
sudo pacman -S --needed \
  base-devel cmake git pkgconf \
  qt6-base qt6-positioning sqlite openssl
```

### 4.2. Instalar DeSiGNAR

Siga el paso **[3.1](#31-en-gnulinux-y-macos)**.

### 4.3. Configurar y compilar TriageProject

Desde la **raíz del proyecto** (donde se encuentra `CMakeLists.txt`):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

Opcionalmente, puede fijar la URL por defecto del servidor al compilar (el valor por defecto es `http://127.0.0.1:8081`):

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DTRIAGE_API_URL=http://<IP_SERVIDOR>:8081
cmake --build build -j$(nproc)
```

### 4.4. Ejecutar en GNU/Linux

1. **Terminal 1 — Iniciar el servidor API REST:**
   ```bash
   ./build/triage_api
   ```
   *(Para ver el tráfico HTTP entrante y saliente en consola, ejecute `./build/triage_api --debug`).*

2. **Terminal 2 — Iniciar la aplicación gráfica:**
   ```bash
   ./build/TriageProject
   ```
   Para conectar a otro servidor en tiempo de ejecución sin recompilar:
   ```bash
   TRIAGE_API_URL="http://<IP_SERVIDOR>:8081" ./build/TriageProject
   ```

3. **Ejecutar pruebas unitarias de los motores (opcional):**
   ```bash
   ./build/test_motores
   ```
   Debe finalizar con código `0` y las **13 verificaciones en `[OK]`**.

---

## 5. Compilación y Ejecución en Windows

En Windows 10/11 existen dos alternativas. Debido a que el servidor `triage_api` emplea llamadas POSIX (`pthread`, `localtime_r`), se recomienda la **Opción A (WSL 2 + Ubuntu con WSLg)**.

### Opción A (Recomendada): Windows con WSL 2 (Ubuntu + WSLg)

Windows 10 (compilación ≥ 19044) y Windows 11 incluyen **WSLg**, que renderiza ventanas nativas de Qt 6 directamente en el escritorio de Windows.

1. **Instalar WSL 2 y Ubuntu** (PowerShell como Administrador):
   ```powershell
   wsl --install -d Ubuntu
   ```
   Reinicie el equipo si Windows lo solicita y cree su cuenta de usuario en Ubuntu.

2. **Instalar dependencias y DeSiGNAR en Ubuntu (WSL):**  
   Dentro de la terminal de Ubuntu, ejecute los pasos **[4.1](#41-instalar-dependencias-del-sistema)** (Ubuntu/Debian) y **[3.1](#31-en-gnulinux-y-macos)**.

3. **Ubicar y compilar el proyecto en el sistema de archivos de WSL** (recomendado trabajar en `~/TriageProject` para evitar lentitud en `/mnt/c`):
   ```bash
   cd ~/TriageProject
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build -j2
   ```

4. **Ejecutar el sistema:**
   - **Terminal 1 (Servidor API):**
     ```bash
     cd ~/TriageProject
     ./build/triage_api
     ```
   - **Terminal 2 (Aplicación Cliente Qt 6):**
     ```bash
     cd ~/TriageProject
     export TRIAGE_API_URL="http://127.0.0.1:8081"
     ./build/TriageProject
     ```
   - **Pruebas unitarias:**
     ```bash
     ./build/test_motores
     ```

   > **Nota sobre gráficos en WSLg:** Las advertencias `libEGL warning` o `MESA: error: ZINK` son normales en WSLg y no indican fallo de compilación. Si la ventana gráfica no se dibuja correctamente en su equipo, ejecute con renderizado por software:
   > ```bash
   > LIBGL_ALWAYS_SOFTWARE=1 ./build/TriageProject
   > ```

5. **Acceso desde otros dispositivos en la misma red Wi-Fi (opcional):**
   - Consulte su IP IPv4 en Windows ejecutando `ipconfig` en PowerShell.
   - Si usa WSL 2 en modo NAT, habilite `networkingMode=mirrored` en `%USERPROFILE%\.wslconfig` (o configure `netsh interface portproxy` hacia el puerto `8081`) y permita el puerto TCP `8081` en el Firewall de Windows Defender.

---

### Opción B: Compilación nativa en Windows con MSYS2 (UCRT64 / MinGW-w64)

Para generar ejecutables `.exe` nativos de Windows sin WSL:

1. Descargue e instale **MSYS2** desde [https://www.msys2.org/](https://www.msys2.org/) y abra la terminal **MSYS2 UCRT64**.
2. Instale el compilador y las dependencias:
   ```bash
   pacman -Syu
   pacman -S --needed \
     mingw-w64-ucrt-x86_64-toolchain \
     mingw-w64-ucrt-x86_64-cmake \
     mingw-w64-ucrt-x86_64-ninja \
     mingw-w64-ucrt-x86_64-qt6-base \
     mingw-w64-ucrt-x86_64-qt6-positioning \
     mingw-w64-ucrt-x86_64-sqlite3 \
     mingw-w64-ucrt-x86_64-openssl \
     git
   ```
3. Instale **DeSiGNAR** siguiendo el paso **[3.2](#32-en-windows-msys2-ucrt64)**.
4. Configure y compile **TriageProject**:
   ```bash
   cd /c/ruta/al/proyecto
   cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```
   > **Nota de portabilidad MinGW-w64:** `api_server/server.cpp` utiliza `localtime_r` (POSIX) y `cpp-httplib` requiere sockets Winsock (`ws2_32`) en Windows nativo. Si su versión de MinGW solicita `ws2_32` o no expone `localtime_r`, utilice la **Opción A (WSL 2)** o enlace `-lws2_32` y asegure `-D_POSIX_THREAD_SAFE_FUNCTIONS`.

5. **Ejecutar desde MSYS2 UCRT64:**
   ```bash
   ./build/triage_api.exe
   # En otra terminal MSYS2 UCRT64:
   ./build/TriageProject.exe
   ```
   *(Para ejecutar `TriageProject.exe` fuera de MSYS2, empaquete las DLL de Qt con `windeployqt6.exe build/TriageProject.exe`).*

---

## 6. Compilación y Ejecución en macOS

Compatible con **Apple Silicon (M1 / M2 / M3 / M4)** y **Mac con Intel (x86_64)** mediante **Homebrew**.

### 6.1. Instalar herramientas y dependencias

1. Instale las herramientas de línea de comandos de Xcode:
   ```bash
   xcode-select --install
   ```

2. Instale las librerías con Homebrew:
   ```bash
   brew update
   brew install cmake ninja qt@6 sqlite openssl@3 git
   ```

### 6.2. Instalar DeSiGNAR

Siga el paso **[3.1](#31-en-gnulinux-y-macos)** (puede usar `-j$(sysctl -n hw.ncpu)` en lugar de `--parallel`).

### 6.3. Configurar y compilar TriageProject

En macOS, `qt@6`, `openssl@3` y `sqlite` son fórmulas *keg-only* de Homebrew; indique sus prefijos con `CMAKE_PREFIX_PATH`:

```bash
cd /ruta/a/TriageProject

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6);$(brew --prefix openssl@3);$(brew --prefix sqlite)"

cmake --build build -j$(sysctl -n hw.ncpu)
```

### 6.4. Ejecutar en macOS

1. **Terminal 1 — Iniciar servidor API:**
   ```bash
   ./build/triage_api
   ```

2. **Terminal 2 — Iniciar cliente gráfico:**
   ```bash
   ./build/TriageProject
   ```
   *(Si CMake genera un paquete `.app`, ejecute `open ./build/TriageProject.app` o `./build/TriageProject.app/Contents/MacOS/TriageProject`).*

3. **Ejecutar pruebas unitarias:**
   ```bash
   ./build/test_motores
   ```

---

## 7. Verificación, Base de Datos y Variables de Entorno

### 7.1. Comprobar salud del servidor REST

Con `triage_api` en ejecución, verifique desde otra terminal:

```bash
curl http://127.0.0.1:8081/api/health
```

Respuesta esperada:
```json
{"status":"online","service":"TriageProject API"}
```

También puede listar los centros cargados:
```bash
curl http://127.0.0.1:8081/api/centers
```

### 7.2. Base de datos SQLite3 y credenciales iniciales

En su primer arranque, `triage_api` crea automáticamente `data/triage.db` ejecutando `scripts/database_setup.sql` y poblando los 6 centros reales de Mérida y usuarios mediante `scripts/seed.sql`.

| Centro de Salud | Usuario | Contraseña | Nivel Máx. MPPS |
| :--- | :--- | :--- | :---: |
| IAHULA — Hospital Universitario de Los Andes | `iahula_admin` | `admin123` | Nivel I (Tipo IV) |
| Hospital Sor Juana Inés de la Cruz | `sorjuana_admin` | `123456` | Nivel II (Tipo III) |

**Para reiniciar la base de datos a su estado limpio:**
```bash
# Detenga triage_api con Ctrl+C y luego:
rm -f data/triage.db
git checkout -- data/temp_patients.json
./build/triage_api
```

### 7.3. Variables de entorno

| Variable | Proceso | Descripción | Ejemplo |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | `TriageProject` | Sobreescribe en tiempo de ejecución la URL del servidor API (por defecto `http://127.0.0.1:8081` o el valor fijado en `-DTRIAGE_API_URL`). | `TRIAGE_API_URL=http://192.168.1.129:8081 ./build/TriageProject` |
| `TRIAGE_DATA_DIR` | `triage_api` | Define una carpeta alternativa para `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage ./build/triage_api` |
| `TRIAGE_DB_PATH` | `triage_api` | Fija la ruta exacta del archivo `.db` de SQLite. | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

---

## 8. Anexo: Compilación Opcional para Android (APK)

El proyecto permite generar una APK Android nativa (**TriageMe**) usando **Qt 6.12.0 para Android (`android_arm64_v8a`)**, **CMake incluido con Qt (≥ 3.25)**, **Android SDK/NDK (`android-ndk-r27c`)**, **JDK 17** y **DeSiGNAR compilado para Android**. La IP del servidor se inyecta en tiempo de compilación mediante `-DTRIAGE_API_URL` (sin editar código fuente ni `AndroidManifest.xml`):

```bash
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/Qt/6.12.0/android_arm64_v8a/lib/cmake/Qt6/qt.toolchain.cmake \
  -DQT_HOST_PATH=$HOME/Qt/6.12.0/gcc_64 \
  -DANDROID_SDK_ROOT=$HOME/Android/Sdk \
  -DANDROID_NDK_ROOT=$HOME/Android/Sdk/ndk/android-ndk-r27c \
  -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-28 \
  -DDesignar_DIR=$HOME/Documentos/DeSiGNAR-4.0.0/build_android/install/lib/cmake/Designar \
  -DTRIAGE_API_URL=http://<TU_IP_LAN>:8081

$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

La APK generada queda en:
`build_android/android-build/build/outputs/apk/debug/android-build-debug.apk`

Para instrucciones detalladas de instalación vía `adb` y pruebas en teléfono/emulador, consulte `COMPILAR_APK.md` y `CORRER_SERVIDOR.md`.

---

## 9. Solución de Problemas Frecuentes

| Problema | Causa probable | Solución |
| :--- | :--- | :--- |
| `Could NOT find Designar` | DeSiGNAR no está instalado o CMake no encuentra `DesignarConfig.cmake`. | Instale DeSiGNAR (Sección 3) o pase `-DDesignar_DIR=/ruta/a/lib/cmake/Designar`. |
| `Could NOT find Qt6` | Qt 6 no está en las rutas estándar (frecuente en macOS o instalaciones manuales). | Añada `-DCMAKE_PREFIX_PATH=/ruta/a/Qt/6.x/...` (en macOS `$(brew --prefix qt@6)`). |
| `source directory ".../build" does not appear to contain CMakeLists.txt` | Se ejecutó `cmake -S . -B build` estando dentro de `build/`. | Suba a la raíz del proyecto (`cd ..`) y ejecute el comando desde allí. |
| `triage_api` cierra de inmediato o no escucha | El puerto `8081` ya está en uso por otro proceso. | Verifique con `ss -ltnp \| grep 8081` (Linux), `lsof -i :8081` (macOS) o `netstat -ano \| findstr 8081` (Windows). |
| El cliente indica `API no disponible` | `triage_api` no está corriendo, la IP cambió o el firewall bloquea el puerto `8081`. | Inicie `./build/triage_api --debug`, verifique `TRIAGE_API_URL` y habilite TCP `8081` en el firewall. |
| El mapa no carga mosaicos (tiles) | Sin conexión a Internet o bloqueo hacia OpenStreetMap. | Verifique conexión a Internet; igualmente puede asignar coordenadas haciendo clic en el mapa o usando el respaldo local. |
