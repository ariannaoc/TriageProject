# Instrucciones de Compilación y Ejecución — TriageProject (TriageMe)

**Proyecto:** Sistema de Triaje Automático y Derivación Distribuida — Red Asistencial de Mérida  
**Equipo:** Triforce Programmers (Arianna Olivares, Gabriel Pulido, Luisana Rivas)  
**Estándar y tecnologías:** C++17 · CMake ≥ 3.20 · Qt 6 (`Widgets`, `Sql`, `Network`, opcional `Positioning`) · DeSiGNAR · SQLite3 · OpenSSL · `pthread`

---

## Tabla de Contenido

1. [Estructura de Ejecución (2 Terminales) y Archivos Generados](#1-estructura-de-ejecución-2-terminales-y-archivos-generados)
2. [Requisitos del Sistema e Instalación de DeSiGNAR](#2-requisitos-del-sistema-e-instalación-de-designar)
3. [Cómo Obtener la IP Local de tu Máquina](#3-cómo-obtener-la-ip-local-de-tu-máquina)
4. [GNU/Linux (Ubuntu / Debian / Fedora / Arch)](#4-gnulinux-ubuntu--debian--fedora--arch)
5. [Windows (Opción A: WSL 2 Ubuntu · Opción B: Nativo con MSYS2)](#5-windows-opción-a-wsl-2-ubuntu--opción-b-nativo-con-msys2)
6. [macOS (Apple Silicon e Intel con Homebrew)](#6-macos-apple-silicon-e-intel-con-homebrew)
7. [Servidor `triage_api`: Modo Debug, Base de Datos, Credenciales y Endpoints](#7-servidor-triage_api-modo-debug-base-de-datos-credenciales-y-endpoints)
8. [Compilación e Instalación de la APK para Android (TriageMe — Modo Debug)](#8-compilación-e-instalación-de-la-apk-para-android-triageme--modo-debug)
9. [Solución de Problemas Frecuentes](#9-solución-de-problemas-frecuentes)
10. [Notas de Seguridad](#10-notas-de-seguridad)

---

## 1. Estructura de Ejecución (2 Terminales) y Archivos Generados

Al compilar el proyecto desde su carpeta raíz (donde está `CMakeLists.txt`), CMake genera **tres ejecutables** dentro de `build/`:

| Ejecutable | Función |
| :--- | :--- |
| `build/triage_api` | **Servidor Backend REST** (puerto `8081`). Es una aplicación de escritorio (`if(NOT ANDROID)` en `CMakeLists.txt`). Administra la base de datos SQLite3 (`data/triage.db`) y la cola temporal (`data/temp_patients.json`). |
| `build/TriageProject` | **Aplicación Gráfica (Cliente Qt 6)**. Interfaz de Paciente (mapa + triaje) y Dashboard del Centro de Salud. |
| `build/test_motores` | **Suite de pruebas unitarias** (13 verificaciones automáticas para `MotorTriaje` y `MotorEnrutamiento`). |

> **Regla importante:** Para usar el sistema completo en escritorio necesitas **2 terminales abiertas al mismo tiempo**:
> - **Terminal 1:** Inicia el servidor `./build/triage_api` y déjala abierta escuchando peticiones en `0.0.0.0:8081`.
> - **Terminal 2:** Ejecuta la aplicación gráfica `./build/TriageProject` conectada al servidor.

---

## 2. Requisitos del Sistema e Instalación de DeSiGNAR

> **Importante:** CMake **no instala** las dependencias del sistema por sí solo; únicamente verifica que ya estén instaladas y genera los archivos de compilación. Por ello, debes instalar primero los paquetes indicados en tu sistema operativo y compilar **DeSiGNAR**.

### Dependencias obligatorias (Escritorio)
- **Compilador C++17:** GCC ≥ 9, Clang ≥ 14 o MinGW-w64 (GCC ≥ 9).
- **CMake:** ≥ 3.20 (≥ 3.25 si se va a compilar la APK de Android).
- **Qt 6:** módulos `Widgets`, `Sql` y `Network` (`Positioning` es opcional para GPS).
- **SQLite3** y **OpenSSL** (`libcrypto`, para hash SHA-256).
- **`pthread`** (en sistemas tipo Unix/POSIX).
- **DeSiGNAR** (*Data Structures General Library*):
  - Documentación oficial: [https://r3mmurd.github.io/DeSiGNAR/index.html](https://r3mmurd.github.io/DeSiGNAR/index.html)
  - Repositorio oficial: [https://github.com/r3mmurd/DeSiGNAR](https://github.com/r3mmurd/DeSiGNAR)

### Cómo compilar e instalar DeSiGNAR (en GNU/Linux, WSL y macOS)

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

### macOS

En la Terminal, si estás conectado por Wi-Fi:

```bash
ipconfig getifaddr en0
```

Si estás conectado por cable Ethernet (o `en0` no devuelve nada):

```bash
ipconfig getifaddr en1
```

También puedes verla en **Configuración del Sistema > Red**, seleccionando tu conexión activa.

> **Nota sobre Firewall:** Si otro equipo o teléfono va a conectarse al servidor, asegúrate de permitir el puerto **`8081/tcp`** en el firewall de la PC (por ejemplo, en Linux con UFW: `sudo ufw allow 8081/tcp`).

---

## 4. GNU/Linux (Ubuntu / Debian / Fedora / Arch)

### Paso 1: Instalar las dependencias del sistema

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
Total: 13 checks, 0 fallos
TODOS LOS TESTS PASARON
```

---

## 5. Windows (Opción A: WSL 2 Ubuntu · Opción B: Nativo con MSYS2)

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

### Opción B: Compilación nativa en Windows con MSYS2 (UCRT64 / MinGW-w64)

1. Instala **MSYS2** desde [https://www.msys2.org/](https://www.msys2.org/) y abre la terminal **MSYS2 UCRT64**.
2. Instala las dependencias:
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
4. Compila **TriageProject**:
   ```bash
   cd /c/ruta/a/TriageProject
   cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```

> **Nota técnica para MinGW-w64 nativo:** `api_server/server.cpp` usa `localtime_r` (POSIX) y `cpp-httplib` en Windows nativo requiere enlazar Winsock (`ws2_32`). Si tu versión de MinGW falla al enlazar `triage_api`, utiliza la **Opción A (WSL 2)** o agrega `-lws2_32` y `-D_POSIX_THREAD_SAFE_FUNCTIONS` al compilar `triage_api`.

5. Ejecuta en 2 Terminales (MSYS2 UCRT64):
   * **Terminal 1:** `cd /c/ruta/a/TriageProject && ./build/triage_api.exe`
   * **Terminal 2:** `cd /c/ruta/a/TriageProject && export TRIAGE_API_URL="http://127.0.0.1:8081" && ./build/TriageProject.exe`

---

## 6. macOS (Apple Silicon e Intel con Homebrew)

### Paso 1: Instalar herramientas y dependencias

```bash
xcode-select --install
brew update
brew install cmake ninja qt@6 sqlite openssl@3 git
```

Luego compila e instala **DeSiGNAR**:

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

### Paso 3: Ejecutar en 2 Terminales en macOS

* **Terminal 1 (Servidor API):**
  ```bash
  cd /ruta/a/TriageProject
  ./build/triage_api
  ```
* **Terminal 2 (Aplicación gráfica):**
  ```bash
  cd /ruta/a/TriageProject
  export TRIAGE_API_URL="http://127.0.0.1:8081"
  ./build/TriageProject
  ```
  *(Si CMake generó un paquete `.app`, ejecútalo con `TRIAGE_API_URL="http://127.0.0.1:8081" ./build/TriageProject.app/Contents/MacOS/TriageProject` o `open ./build/TriageProject.app`).*

* **Pruebas unitarias (opcional):** `./build/test_motores`

---

## 7. Servidor `triage_api`: Modo Debug, Base de Datos, Credenciales y Endpoints

### 7.1. Modo debug
Para observar cada petición HTTP y su respuesta en tiempo real:

```bash
./build/triage_api --debug
```

*(También acepta `--debbug` y `-d`. `--help` muestra el uso del comando).* No se registra el body de las peticiones para no exponer contraseñas ni cédulas.

### 7.2. Verificar que el servidor responde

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

### 7.3. Credenciales de prueba (`scripts/seed.sql`)

| Centro de Salud | Usuario | Contraseña |
| :--- | :--- | :--- |
| IAHULA (Hospital Tipo IV) | `iahula_admin` | `admin123` |
| Hospital Sor Juana Inés de la Cruz (Tipo III) | `sorjuana_admin` | `123456` |

### 7.4. Base de datos, datos iniciales y reinicio

El servidor busca una carpeta `data/` desde la ubicación del ejecutable hacia arriba (puede usar `data/triage.db` o `build/data/triage.db`; usa siempre la ruta que imprime al arrancar). Al iniciar:
1. Crea el directorio de datos si no existe.
2. Crea la base de datos si no existe.
3. Si faltan tablas, aplica `scripts/database_setup.sql`.
4. Si la tabla `centers` está vacía, aplica `scripts/seed.sql`.

Los scripts se buscan en `<datos>/database_setup.sql`, `<datos>/../scripts/database_setup.sql`, `<raíz>/scripts/database_setup.sql` y `<raíz>/data/database_setup.sql` (igual para `seed.sql`).

* **Reiniciar la base de datos:** Detén el servidor con `Ctrl + C`, elimina la base usando la ruta que mostró al arrancar (`rm "<ruta-de-la-base-de-datos>"`) y vuelve a ejecutar `./build/triage_api`.
* **Restaurar `temp_patients.json`:** Si usas `data/temp_patients.json` en la raíz del proyecto, puedes restaurarlo con `git checkout -- data/temp_patients.json`. Si usas `build/data/temp_patients.json`, el servidor lo recrea automáticamente.
* **Reglas de pacientes temporales:** Los pendientes con `created_at` mayor a 72 horas (o fecha inválida) se eliminan automáticamente al arrancar y en cada consulta/registro (se guardan en UTC). Un `POST` con el mismo nombre/apellido normalizado (ambos no vacíos) y los mismos síntomas que un pendiente existente responde `409`. Nombre, apellido y edad son opcionales para pacientes desconocidos (`""` y `age: 0`); si una base existente tiene `CHECK(age > 0)` en `patients`, el servidor la migra automáticamente a `CHECK(age >= 0)`.

### 7.5. Variables de entorno

| Variable | Dónde se usa | Función | Ejemplo |
| :--- | :--- | :--- | :--- |
| `TRIAGE_API_URL` | Terminal 2 (`TriageProject`) | Dirección del servidor API (por defecto `http://127.0.0.1:8081`). | `export TRIAGE_API_URL="http://192.168.1.129:8081"` |
| `TRIAGE_DATA_DIR` | Terminal 1 (`triage_api`) | Cambia la carpeta donde se guardan `triage.db` y `temp_patients.json`. | `TRIAGE_DATA_DIR=/tmp/triage-data ./build/triage_api` |
| `TRIAGE_DB_PATH` | Terminal 1 (`triage_api`) | Fija la ruta exacta del archivo `.db` (`temp_patients.json` se guarda en la misma carpeta). | `TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api` |

### 7.6. Endpoints principales (CORS habilitado)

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

## 8. Compilación e Instalación de la APK para Android (TriageMe — Modo Debug)

La APK se genera en modo **`debug`** para que pueda firmarse automáticamente e instalarse de forma directa mediante `adb` sin requerir un *keystore* de producción.

La URL del servidor se configura como variable de CMake (`TRIAGE_API_URL`) y se inyecta en el binario como `TRIAGE_API_URL_DEFAULT`. No se edita `android/AndroidManifest.xml` ni se escribe la IP fija en el código.

*(Dentro de argumentos `-D...=$HOME/...` conviene usar `$HOME` en lugar de `~`, porque Bash no siempre expande `~` después de `=`).*

### 8.1. Requisitos para Android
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

### 8.2. Configurar, verificar y generar la APK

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

Verificar el archivo y que la IP quedó incluida:
```bash
ls -lh build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
strings build_android/android-build/build/outputs/apk/debug/android-build-debug.apk | grep TU_IP
```

### 8.3. Instalar en el teléfono y probar conexión

Con el teléfono conectado y depuración USB habilitada:

```bash
$HOME/Android/Sdk/platform-tools/adb devices
$HOME/Android/Sdk/platform-tools/adb install -r \
  build_android/android-build/build/outputs/apk/debug/android-build-debug.apk
```

Si falla por firma distinta, desinstala primero y vuelve a instalar:
```bash
$HOME/Android/Sdk/platform-tools/adb uninstall org.qtproject.example.TriageProject
```

Con `./build/triage_api` corriendo en la PC (y el puerto `8081` permitido en el firewall), abre en el navegador del teléfono (misma red Wi-Fi):
```text
http://TU_IP:8081/api/health
```

### 8.4. Cambiar la IP del servidor en la APK

No hace falta editar código; reconfigura y recompila:
```bash
$HOME/Qt/Tools/CMake/bin/cmake -S . -B build_android -DTRIAGE_API_URL=http://NUEVA_IP:8081
$HOME/Qt/Tools/CMake/bin/cmake --build build_android --target apk -j2
```

*(Nota: `build_android/` es una carpeta generada y está en `.gitignore`. No edites `build_android/android-build/AndroidManifest.xml`).*

---

## 9. Solución de Problemas Frecuentes

| Error / Síntoma | Causa | Cómo solucionarlo |
| :--- | :--- | :--- |
| `The source directory ".../build" does not appear to contain CMakeLists.txt` | Ejecutaste `cmake -S . -B build` estando dentro de `build/`. | Sube a la raíz con `cd ..` y repite el comando. |
| `Could NOT find Designar` | Falta instalar DeSiGNAR o CMake no lo encuentra. | Instala DeSiGNAR (Sección 2) o añade `-DDesignar_DIR=/ruta/a/lib/cmake/Designar`. |
| `Could NOT find Qt6` | Qt 6 no está en la ruta estándar (frecuente en macOS). | Pasa `-DCMAKE_PREFIX_PATH=...` (en macOS `$(brew --prefix qt@6)`). |
| El puerto `8081` está ocupado o `triage_api` termina tras imprimir "escuchando" | Otro proceso usa el puerto `8081`. | Verifica con `ss -ltnp \| grep 8081` o `lsof -i :8081` y detén ese proceso. (El puerto está fijo en `api_server/server.cpp`). |
| Error al crear `data/` | Faltan permisos de escritura. | Comprueba con `ls -ld data`. |
| No se encuentra `database_setup.sql` | Falta la carpeta `scripts/`. | Verifica con `ls scripts/database_setup.sql scripts/seed.sql`. |
| `data/triage.db` está en 0 bytes | Comportamiento normal antes del primer arranque. | Ejecuta `./build/triage_api` para que cree el esquema y datos iniciales. |
| La app muestra `API no disponible` o la APK no conecta | Servidor apagado, IP incorrecta, red distinta o firewall bloqueando. | 1) Verifica `./build/triage_api` corriendo. 2) Revisa la IP en `TRIAGE_API_URL` o `build_android/CMakeCache.txt`. 3) Misma red Wi-Fi. 4) Permite el puerto `8081` en el firewall (`sudo ufw allow 8081/tcp`). 5) Prueba `http://IP:8081/api/health` en el navegador y usa `--debug` en el servidor para ver si llegan peticiones. |

---

## 10. Notas de Seguridad

- El servidor usa **HTTP sin TLS** y no cuenta con autenticación de API por token.
- Está pensado exclusivamente para una **red local de desarrollo o demostración**.
- No debe exponerse directamente a Internet.