# Instrucciones de Compilacion y Ejecucion — TriageProject (TriageMe)

**Proyecto:** Sistema de Triaje Automático y Derivación Distribuida — Red Asistencial de Mérida  
**Equipo:** Triforce Programmers (Arianna Olivares, Gabriel Pulido, Luisana Rivas)  
**Estándar y tecnologías:** C++17 · CMake ≥ 3.20 · Qt 6 (`Widgets`, `Sql`, `Network`, opcional `Positioning`) · DeSiGNAR · SQLite3 · OpenSSL

---

## Tabla de Contenido

1. [Estructura de Ejecución (2 Terminales) y Archivos Generados](#1-estructura-de-ejecución-2-terminales-y-archivos-generados)
2. [Requisitos Previos e Instalación de DeSiGNAR](#2-requisitos-previos-e-instalación-de-designar)
3. [GNU/Linux (Ubuntu / Debian / Fedora / Arch)](#3-gnulinux-ubuntu--debian--fedora--arch)
4. [Windows (Opción A: WSL 2 Ubuntu · Opción B: Nativo con MSYS2)](#4-windows-opción-a-wsl-2-ubuntu--opción-b-nativo-con-msys2)
5. [macOS (Apple Silicon e Intel con Homebrew)](#5-macos-apple-silicon-e-intel-con-homebrew)
6. [Verificación Rápida, Credenciales y Variables de Entorno](#6-verificación-rápida-credenciales-y-variables-de-entorno)
7. [Anexo: Compilación de la APK para Android (TriageMe)](#7-anexo-compilación-de-la-apk-para-android-triageme)
8. [Solución de Problemas Frecuentes](#8-solución-de-problemas-frecuentes)

---

## 1. Estructura de Ejecución (2 Terminales) y Archivos Generados

Al compilar el proyecto desde su carpeta raíz (donde está `CMakeLists.txt`), CMake genera **tres ejecutables** dentro de `build/`:

| Ejecutable | Función |
| :--- | :--- |
| `build/triage_api` | **Servidor Backend REST** (puerto `8081`). Administra la base de datos SQLite3 (`data/triage.db`) y la cola temporal (`data/temp_patients.json`). |
| `build/TriageProject` | **Aplicación Gráfica (Cliente Qt 6)**. Interfaz de Paciente (mapa + triaje) y Dashboard del Centro de Salud. |
| `build/test_motores` | **Suite de pruebas unitarias** (13 verificaciones automáticas para `MotorTriaje` y `MotorEnrutamiento`). |

> **Regla importante:** Para usar el sistema completo en escritorio necesitas **2 terminales abiertas al mismo tiempo**:
> - **Terminal 1:** Compila/inicia el servidor `./build/triage_api` y se deja abierta escuchando peticiones.
> - **Terminal 2:** Ejecuta la aplicación gráfica `./build/TriageProject` conectada al servidor.

---

## 2. Requisitos Previos e Instalación de DeSiGNAR

### Dependencias obligatorias
- **Compilador C++17:** GCC ≥ 9, Clang ≥ 14 o MinGW-w64 (GCC ≥ 9).
- **CMake:** ≥ 3.20 (≥ 3.25 si se va a compilar la APK de Android).
- **Qt 6:** módulos `Widgets`, `Sql` y `Network` (`Positioning` es opcional para GPS).
- **SQLite3** y **OpenSSL** (`libcrypto`, para hash SHA-256).
- **DeSiGNAR** (*Data Structures General Library*):  
  - Documentación oficial: [https://r3mmurd.github.io/DeSiGNAR/index.html](https://r3mmurd.github.io/DeSiGNAR/index.html)  
  - Repositorio oficial: [https://github.com/r3mmurd/DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)

### Cómo compilar e instalar DeSiGNAR (en GNU/Linux, WSL y macOS)

Ejecuta estos comandos exactamente en tu terminal antes de compilar TriageProject:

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

---

## 3. GNU/Linux (Ubuntu / Debian / Fedora / Arch)

### Paso 1: Instalar las dependencias del sistema

Abre una terminal y ejecuta el comando según tu distribución:

**Ubuntu / Debian:**
```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config qt6-base-dev qt6-positioning-dev libsqlite3-dev libssl-dev
```

**Fedora / RHEL:**
```bash
sudo dnf install -y gcc-c++ cmake git pkgconf-pkg-config qt6-qtbase-devel qt6-qtpositioning-devel sqlite-devel openssl-devel
```

**Arch Linux / Manjaro:**
```bash
sudo pacman -S --needed base-devel cmake git pkgconf qt6-base qt6-positioning sqlite openssl
```

*(Si aún no instalaste **DeSiGNAR**, ejecuta primero los pasos de la [Sección 2](#cómo-compilar-e-instalar-designar-en-gnulinux-wsl-y-macos)).*

### Paso 2: Compilar todo el proyecto

Ubícate en la **raíz del proyecto** (donde se encuentra `CMakeLists.txt`; nunca dentro de `build/`) y escribe literalmente:

```bash
cd /ruta/a/TriageProject
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

**Salida esperada al terminar la compilación:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

### Paso 3: Ejecutar en 2 Terminales

#### Terminal 1 — Iniciar el servidor API (`triage_api`)

En la primera terminal, dentro de la raíz del proyecto, escribe:

```bash
cd /ruta/a/TriageProject
./build/triage_api
```

*(Si quieres ver en tiempo real cada petición HTTP que llega al servidor, ejecútalo con `./build/triage_api --debug`).*

**Mensaje exacto que debe aparecer en la Terminal 1:**
```text
Base de datos Triage: /ruta/a/TriageProject/data/triage.db
Pacientes temporales: /ruta/a/TriageProject/data/temp_patients.json
Servidor Triage API escuchando en http://0.0.0.0:8081
```
*(La primera vez que arranca, antes de `Pacientes temporales`, también imprimirá que inicializó `scripts/database_setup.sql` y cargó `scripts/seed.sql`).*  
**Deja esta Terminal 1 abierta** (el cursor quedará esperando conexiones; para detener el servidor más adelante se usa `Ctrl + C`).

#### Terminal 2 — Ejecutar la aplicación gráfica (`TriageProject`)

Abre una **segunda terminal**, entra a la raíz del proyecto y ejecuta:

```bash
cd /ruta/a/TriageProject
export TRIAGE_API_URL="http://127.0.0.1:8081"
./build/TriageProject
```

*(Si el servidor corre en otra máquina de tu red local, reemplaza `127.0.0.1` por la IP de esa máquina, por ejemplo `export TRIAGE_API_URL="http://192.168.1.129:8081"`).*

Con esto se abrirá la ventana gráfica de **TriageMe** conectada al servidor.

### Paso 4 (Opcional): Ejecutar las pruebas unitarias

En cualquier terminal dentro de la raíz del proyecto:

```bash
./build/test_motores
```

**Salida esperada:**
```text
=== RESUMEN ===
Total: 13 checks, 0 fallos
TODOS LOS TESTS PASARON
```

---

## 4. Windows (Opción A: WSL 2 Ubuntu · Opción B: Nativo con MSYS2)

El servidor `triage_api` y `DeSiGNAR` utilizan llamadas POSIX (`pthread`, `localtime_r`), por lo que la forma recomendada y directa en Windows 10/11 es **WSL 2 con Ubuntu + WSLg**.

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
   sudo apt install -y build-essential cmake git pkg-config qt6-base-dev qt6-positioning-dev libsqlite3-dev libssl-dev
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

Abre tu terminal de **Ubuntu (WSL)**, entra a la carpeta del proyecto (se recomienda tenerlo en tu directorio Linux `~/TriageProject`, donde compilas directo sin lentitud de disco) y ejecuta:

```bash
cd ~/TriageProject
cmake -S . -B build
cmake --build build -j2
```

*(Si el proyecto está en tu carpeta de Windows, puedes entrar por `/mnt/c/Users/.../TriageProject1`, aunque compilar dentro de `~/TriageProject` es mucho más rápido. Recuerda **no** ejecutar `cmake -S . -B build` estando dentro de `build/`, siempre desde la raíz `~/TriageProject`).*

**Salida esperada al compilar:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

#### Paso 3: Ejecutar el proyecto usando 2 Terminales en WSL

1. **Terminal 1 (Ubuntu WSL) — Correr el servidor API:**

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
   **No cierres esta terminal**; déjala corriendo en segundo plano.

2. **Terminal 2 (Ubuntu WSL) — Correr la aplicación gráfica:**

   Abre una **segunda terminal de Ubuntu (WSL)** y escribe literalmente:
   ```bash
   cd ~/TriageProject
   export TRIAGE_API_URL="http://127.0.0.1:8081"
   ./build/TriageProject
   ```

   * **¿Qué pasa si quieres usar la IP de tu Windows?**  
     En PowerShell o CMD de Windows ejecuta `ipconfig` y busca `Dirección IPv4` de tu Wi-Fi (por ejemplo `192.168.1.129`). Si vas a conectar desde otra PC o desde un teléfono Android a ese servidor en WSL 2, habilita `networkingMode=mirrored` en `C:\Users\<TuUsuario>\.wslconfig` (y abre el puerto `8081` en el Firewall de Windows); entonces podrás usar:
     ```bash
     export TRIAGE_API_URL="http://192.168.1.129:8081"
     ./build/TriageProject
     ```
     Si estás probando **en la misma PC**, `http://127.0.0.1:8081` conecta directo entre ambas terminales de WSL sin configuración adicional.

   * **Nota normal de WSLg al abrir `./build/TriageProject`:**  
     Es normal que en la Terminal 2 aparezcan advertencias como:
     ```text
     QStandardPaths: wrong permissions on runtime directory /run/user/1000/
     libEGL warning: failed to get driver name for fd -1
     MESA: error: ZINK: failed to choose pdev
     ```
     No son errores de compilación; la ventana gráfica abrirá normalmente en Windows. Si en tu equipo la ventana no se dibuja correctamente, ejecútala con renderizado por software:
     ```bash
     LIBGL_ALWAYS_SOFTWARE=1 ./build/TriageProject
     ```

3. **Pruebas unitarias (opcional, en Terminal 2):**
   ```bash
   ./build/test_motores
   ```

---

### Opción B: Compilación nativa en Windows con MSYS2 (UCRT64 / MinGW-w64)

Si deseas compilar ejecutables `.exe` nativos sin usar WSL:

#### Paso 1: Instalar herramientas y DeSiGNAR en MSYS2 UCRT64

1. Instala **MSYS2** desde [https://www.msys2.org/](https://www.msys2.org/) y abre la terminal **MSYS2 UCRT64**.
2. Instala compilador, CMake, Qt 6, SQLite3 y OpenSSL:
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
3. Compila e instala **DeSiGNAR**:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake -G Ninja .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/ucrt64
   cmake --build . --parallel
   cmake --install .
   ```

#### Paso 2: Compilar TriageProject

```bash
cd /c/ruta/a/TriageProject
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

> **Nota técnica para MinGW-w64 nativo:** `api_server/server.cpp` usa `localtime_r` (POSIX) y `cpp-httplib` en Windows nativo requiere enlazar Winsock (`ws2_32`). Si tu versión de MinGW falla al enlazar `triage_api`, utiliza la **Opción A (WSL 2)** o agrega `-lws2_32` y `-D_POSIX_THREAD_SAFE_FUNCTIONS` al compilar `triage_api`.

#### Paso 3: Ejecutar en 2 Terminales (MSYS2 UCRT64)

* **Terminal 1 (Servidor):**
  ```bash
  cd /c/ruta/a/TriageProject
  ./build/triage_api.exe
  ```
  Debe imprimir:
  ```text
  Base de datos Triage: C:\ruta\a\TriageProject\data\triage.db
  Pacientes temporales: C:\ruta\a\TriageProject\data\temp_patients.json
  Servidor Triage API escuchando en http://0.0.0.0:8081
  ```

* **Terminal 2 (Cliente Qt 6):**
  ```bash
  cd /c/ruta/a/TriageProject
  export TRIAGE_API_URL="http://127.0.0.1:8081"
  ./build/TriageProject.exe
  ```

---

## 5. macOS (Apple Silicon e Intel con Homebrew)

### Paso 1: Instalar herramientas y dependencias

1. Abre **Terminal** en macOS e instala las herramientas de compilación de Apple:
   ```bash
   xcode-select --install
   ```

2. Instala **CMake**, **Qt 6**, **SQLite3**, **OpenSSL** y **Git** con **Homebrew**:
   ```bash
   brew update
   brew install cmake ninja qt@6 sqlite openssl@3 git
   ```

3. Compila e instala **DeSiGNAR**:
   ```bash
   git clone https://github.com/r3mmurd/DeSiGNAR.git
   cd DeSiGNAR
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   cmake --build . -j$(sysctl -n hw.ncpu)
   sudo cmake --install .
   ```

### Paso 2: Compilar todo el proyecto

En macOS debes pasar `CMAKE_PREFIX_PATH` para que CMake encuentre las fórmulas *keg-only* de Homebrew (`qt@6`, `openssl@3` y `sqlite`):

```bash
cd /ruta/a/TriageProject

cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt@6);$(brew --prefix openssl@3);$(brew --prefix sqlite)"

cmake --build build -j$(sysctl -n hw.ncpu)
```

**Salida esperada:**
```text
[100%] Built target TriageProject
[100%] Built target triage_api
[100%] Built target test_motores
```

### Paso 3: Ejecutar en 2 Terminales en macOS

* **Terminal 1 — Iniciar servidor API:**
  ```bash
  cd /ruta/a/TriageProject
  ./build/triage_api
  ```
  **Mensaje esperado en consola:**
  ```text
  Base de datos Triage: /ruta/a/TriageProject/data/triage.db
  Pacientes temporales: /ruta/a/TriageProject/data/temp_patients.json
  Servidor Triage API escuchando en http://0.0.0.0:8081
  ```

* **Terminal 2 — Iniciar aplicación gráfica:**
  ```bash
  cd /ruta/a/TriageProject
  export TRIAGE_API_URL="http://127.0.0.1:8081"
  ./build/TriageProject
  ```
  *(Si en tu Mac CMake generó un paquete `.app`, ejecútalo con `TRIAGE_API_URL="http://127.0.0.1:8081" ./build/TriageProject.app/Contents/MacOS/TriageProject` o `open ./build/TriageProject.app`).*

* **Pruebas unitarias (opcional):**
  ```bash
  ./build/test_motores
  ```

---

## 6. Verificación Rápida, Credenciales y Variables de Entorno

### 6.1. Verificar que el servidor API está respondiendo

Con la Terminal 1 (`./build/triage_api`) abierta, puedes comprobar en la Terminal 2:

```bash
curl http://127.0.0.1:8081/api/health
```

Respuesta esperada:
```json
{"status":"online","service":"TriageProject API"}
```

### 6.2. Credenciales de prueba para el Dashboard de Centro de Salud

En el primer arranque, `triage_api` crea automáticamente `data/triage.db` a partir de `scripts/database_setup.sql` y `scripts/seed.sql` con dos usuarios institucionales precargados:

| Centro de Salud | Usuario | Contraseña |
| :--- | :--- | :--- |
| IAHULA (Hospital Tipo IV) | `iahula_admin` | `admin123` |
| Hospital Sor Juana Inés de la Cruz (Tipo III) | `sorjuana_admin` | `123456` |

### 6.3. Variables de entorno útiles

| Variable | Donde se usa | Función | Ejemplo literal |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | Terminal 2 (`TriageProject`) | Indica la dirección del servidor API (por defecto `http://127.0.0.1:8081`). | `export TRIAGE_API_URL="http://192.168.1.129:8081"` |
| `TRIAGE_DATA_DIR` | Terminal 1 (`triage_api`) | Cambia la carpeta donde se guardan `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage ./build/triage_api` |
| `TRIAGE_DB_PATH` | Terminal 1 (`triage_api`) | Fija la ruta exacta del archivo SQLite `.db`. | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

---

## 7. Anexo: Compilación de la APK para Android (TriageMe)

Si además se desea compilar el cliente móvil Android (`arm64-v8a`), se requiere **Qt 6.12.0 para Android**, el **CMake incluido con Qt (≥ 3.25)**, **Android SDK**, **NDK `android-ndk-r27c`**, **JDK 17** y **DeSiGNAR compilado para Android**.

En este caso, la IP de tu servidor (obtenida con `ipconfig` en Windows o `hostname -I` en Linux) se pasa al configurar CMake mediante `-DTRIAGE_API_URL`, de modo que quede guardada dentro del APK:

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

La APK queda generada en:
```text
build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Para instalarla en el teléfono vía USB (`adb install -r ...`) y probar en red local, consulta `COMPILAR_APK.md` y `CORRER_SERVIDOR.md`.

---

## 8. Solución de Problemas Frecuentes

| Error en terminal | Causa | Cómo solucionarlo |
| :--- | :--- | :--- |
| `The source directory ".../build" does not appear to contain CMakeLists.txt` | Ejecutaste `cmake -S . -B build` estando parado dentro de `build/`. | Sube a la raíz con `cd ..` y vuelve a ejecutar `cmake -S . -B build && cmake --build build -j2`. |
| `Could NOT find Designar` | Falta instalar DeSiGNAR o CMake no lo encuentra. | Instala DeSiGNAR (Sección 2) o añade `-DDesignar_DIR=/ruta/a/lib/cmake/Designar`. |
| `Could NOT find Qt6` | Qt 6 no está en la ruta estándar (frecuente en macOS). | Pasa `-DCMAKE_PREFIX_PATH=...` (en macOS `$(brew --prefix qt@6)`). |
| `./build/triage_api` dice que escuchó o falla al abrir el puerto `8081` | Otro proceso ya está usando el puerto `8081`. | Verifica con `ss -ltnp \| grep 8081` (Linux/WSL) o `lsof -i :8081` (macOS) y cierra el proceso previo. |
| La app muestra `API no disponible` | No abriste la Terminal 1 con `./build/triage_api` o la IP en `TRIAGE_API_URL` no coincide. | Inicia `./build/triage_api` en la Terminal 1 y verifica con `curl http://127.0.0.1:8081/api/health`. |
