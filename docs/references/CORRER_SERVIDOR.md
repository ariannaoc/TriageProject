# Correr el servidor Triage API

Esta guía explica cómo compilar, ejecutar y verificar el servidor `triage_api`
del proyecto TriageProject.

El servidor es una aplicación de escritorio; no se compila para Android. La
APK se conecta a él por la red local usando la IP del equipo donde corre.

## 1. Requisitos

- Linux, macOS o Windows con CMake y compilador C++17.
- Qt6 con los componentes `Widgets`, `Sql`, `Network` y `Multimedia` (para QR, activado por defecto).
- `pkg-config` y ZBar (`libzbar-dev` en Ubuntu/Debian, `brew install zbar` en macOS) si se compila con QR.
- Designar (`DesignarConfig.cmake`).
- SQLite3.
- OpenSSL.
- CMake `Threads` (`Threads::Threads`).

Con `-DTRIAGE_ENABLE_QR=OFF` se omiten `Multimedia`, `pkg-config` y ZBar en escritorio.

En macOS, las dependencias se instalan con Homebrew y OpenSSL requiere `OPENSSL_ROOT_DIR`; consulta la sección macOS de `instrucciones_compilacion.md`.

En este entorno ya están instalados. El servidor `triage_api` solo se genera
en compilaciones de escritorio, porque en `CMakeLists.txt` está dentro del
bloque `if(NOT ANDROID)`.

## 2. Compilar el servidor

Desde la raíz del proyecto:

```bash
cd /ruta/a/TriageProject

cmake -S . -B build
cmake --build build --target triage_api -j2
```

Si `build/` ya está configurado, basta con:

```bash
cmake --build build --target triage_api -j2
```

El binario queda en:

```text
build/triage_api
```

## 3. Ejecutar el servidor

```bash
cd /ruta/a/TriageProject
./build/triage_api
```

Salida esperada:

```text
Base de datos Triage: /ruta/al/proyecto/data/triage.db
Pacientes temporales: /ruta/al/proyecto/data/temp_patients.json
Servidor Triage API escuchando en http://0.0.0.0:8081
```

El servidor queda atendiendo en el puerto `8081`. Para detenerlo usa
`Ctrl+C`.

Se puede ejecutar desde cualquier carpeta porque el binario busca la raíz del
proyecto a partir de su propia ubicación.

## 4. Modo debug

Para observar las peticiones HTTP durante el desarrollo:

```bash
./build/triage_api --debug
```

También se aceptan `--debbug` y `-d`.

Cuando está activo, el servidor imprime cada petición y su respuesta:

```text
[2026-12-11 12:34:56] --> GET /api/health desde 127.0.0.1
[2026-12-11 12:34:56] <-- GET /api/health 200 (49 bytes)
```

No se registra el body de las peticiones para no exponer contraseñas ni
cédulas. Sin `--debug`, el servidor no imprime cada petición.

`--help` muestra el uso del comando.

## 5. Verificar que responde

Con el servidor corriendo, en otra terminal:

```bash
curl http://127.0.0.1:8081/api/health
```

Respuesta esperada:

```json
{"status":"online","service":"TriageProject API"}
```

También puedes comprobar los centros cargados:

```bash
curl http://127.0.0.1:8081/api/centers
```

Y probar el login con un usuario de prueba:

```bash
curl -X POST http://127.0.0.1:8081/api/login \
  -H 'Content-Type: application/json' \
  -d '{"username":"iahula_admin","password":"admin123"}'
```

Usuarios de prueba creados por `scripts/seed.sql` (10 centros):

- `iahula_admin` / `admin123`
- `sorjuana_admin` / `123456`
- `elllano_admin` / `123456`
- `sanjacinto_admin` / `123456`
- `arquidiocesano_adm` / `123456`
- `lacarabobo_admin` / `123456`
- `ivss_admin` / `123456`
- `sanjuandedios_adm` / `123456`
- `camiula_admin` / `123456`
- `loscuros_admin` / `123456`

## 6. Base de datos y datos iniciales

Al arrancar, el servidor imprime la ruta exacta que está usando:

```text
Base de datos Triage: /ruta/al/proyecto/data/triage.db
Pacientes temporales: /ruta/al/proyecto/data/temp_patients.json
```

El servidor identifica la raíz del proyecto subiendo desde la ubicación del
ejecutable hasta encontrar `CMakeLists.txt` y la carpeta `data/`. Por eso, al
ejecutar `build/triage_api`, usa `data/triage.db` en la raíz del proyecto
(además imprime la ruta exacta al arrancar).

Al arrancar, el servidor:

1. Crea el directorio de datos si no existe.
2. Crea la base de datos si no existe.
3. Si faltan las tablas, aplica `scripts/database_setup.sql`.
4. Si la tabla `centers` está vacía, aplica `scripts/seed.sql`.

El seed deja datos de ejemplo en las cuatro tablas: 10 centros, 10 usuarios,
11 pacientes y 11 registros de triaje. Los pacientes y registros usan fechas
relativas a `datetime('now')` para que las tendencias de 7 días sigan
mostrando información en cualquier fecha, y la capacidad de cada centro queda
descontada según los pacientes admitidos.

Los scripts se buscan en estas ubicaciones:

```text
<directorio de datos>/database_setup.sql
<directorio de datos>/../scripts/database_setup.sql
<raíz del proyecto>/scripts/database_setup.sql
<raíz del proyecto>/data/database_setup.sql
```

Lo mismo aplica para `seed.sql`.

### Reiniciar la base de datos

Detén el servidor con `Ctrl+C`, elimina la base `data/triage.db` y vuelve a
arrancar:

```bash
rm -f data/triage.db
./build/triage_api
```

Al volver a arrancar se recrea el esquema y se cargan los datos de prueba.
El seed solo se ejecuta si `centers` está vacía, por lo que borrar el archivo
es la forma de recargar los datos iniciales.

`data/temp_patients.json` está en la misma carpeta que la base de datos. Para
restaurar la copia versionada si se modificó durante las pruebas:

```bash
git checkout -- data/temp_patients.json
```

Los pacientes pendientes con `created_at` de más de 72 horas (o con fecha
inválida) se eliminan automáticamente al arrancar y en cada consulta/registro
de pendientes; el servidor guarda `created_at` en UTC al registrar un paciente.
Un POST con el mismo nombre/apellido normalizado (ambos no vacíos) y los
mismos síntomas que un pendiente existente responde `409` y no agrega otro
registro.

Nombre, apellido y edad son opcionales para pacientes desconocidos: se aceptan
cadenas vacías y `age: 0`, que significa edad no informada. Al arrancar, si una
base existente todavía tiene `CHECK(age > 0)` en `patients`, el servidor la
migra automáticamente a `CHECK(age >= 0)` conservando las admisiones.

## 7. Variables de entorno

`TRIAGE_DATA_DIR` cambia el directorio de datos:

```bash
TRIAGE_DATA_DIR=/tmp/triage-data ./build/triage_api
```

`TRIAGE_DB_PATH` fija el archivo exacto de base de datos:

```bash
TRIAGE_DB_PATH=/tmp/triage.db ./build/triage_api
```

Cuando se usa `TRIAGE_DB_PATH`, el archivo `temp_patients.json` se guarda en
la misma carpeta que la base de datos.

## 8. Acceso desde la APK en la red local

El servidor escucha en `0.0.0.0:8081`, así que acepta conexiones de otros
equipos de la red local.

1. Obtén la IP LAN de la PC:

```bash
hostname -I
```

2. Verifica que el teléfono y la PC estén en la misma red Wi-Fi.

3. Compila la APK con esa IP. Consulta `COMPILAR_APK.md`:

```bash
cmake -S . -B build_android \
  -DTRIAGE_API_URL=http://192.168.1.129:8081
```

4. Permite el puerto `8081` en el firewall de la PC. Por ejemplo, con UFW:

```bash
sudo ufw allow 8081/tcp
```

5. Desde el navegador del teléfono abre:

```text
http://192.168.1.129:8081/api/health
```

Si responde el JSON de estado, la APK también podrá conectarse usando esa
misma URL.

### Emulador Android

El emulador accede al host mediante `10.0.2.2`. Para ese caso, compila la APK
con:

```bash
cmake -S . -B build_android \
  -DTRIAGE_API_URL=http://10.0.2.2:8081
```

## 9. Endpoints principales

| Método | Ruta | Descripción |
|---|---|---|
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

El servidor habilita CORS para clientes de escritorio y Android.

## 10. Solución de problemas

### El puerto 8081 está ocupado

```bash
ss -ltnp | grep 8081
```

También puedes usar:

```bash
lsof -i :8081
```

Detén el proceso que lo esté usando o reinicia el equipo.

El puerto está fijo en `api_server/server.cpp`; para cambiarlo hay que editar
esa línea y recompilar `triage_api`.

### El servidor imprime "escuchando" pero termina

Puede ser que el puerto ya esté ocupado. Verifica con `ss` o `lsof`.

### Error al crear `data/`

Comprueba permisos de escritura sobre la carpeta del proyecto:

```bash
ls -ld data
```

### No se encuentra `database_setup.sql`

Asegúrate de ejecutar el binario desde un proyecto que conserve la carpeta
`scripts/`:

```bash
ls scripts/database_setup.sql scripts/seed.sql
```

Si usas `TRIAGE_DATA_DIR` o `TRIAGE_DB_PATH`, los scripts se siguen buscando
también en `scripts/` de la raíz del proyecto.

### La APK no conecta

Revisa en este orden:

1. El servidor está corriendo.
2. La IP usada al compilar la APK es la IP LAN actual de la PC.
3. Teléfono y PC están en la misma red Wi-Fi.
4. El firewall permite el puerto `8081`.
5. `http://IP:8081/api/health` responde desde el navegador del teléfono.
6. La APK se recompiló después de cambiar la IP.

Para confirmar si las peticiones del teléfono llegan al servidor, ejecútalo
con `--debug` y observa la consola.

### `data/triage.db` está en 0 bytes

Es normal antes del primer arranque. El servidor crea el esquema y los datos
la primera vez que se ejecuta.

## 11. Notas de seguridad

- El servidor usa HTTP sin TLS y no tiene autenticación de API por token.
- Está pensado para una red local de desarrollo o demostración.
- No lo expongas directamente a Internet.
