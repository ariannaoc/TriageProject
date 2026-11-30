# TriageProject

## Build / verification
- CMake C++17 Qt6 app; AUTOMOC/AUTORCC/AUTOUIC on. Required: Qt6 `Widgets Sql Network`, Designar (`/usr/local/lib/cmake/Designar`), SQLite3, OpenSSL. `Positioning` is optional; map is native Widgets/QPainter, no WebEngine. No lint/typecheck/CI target.
- Build: `cmake -S . -B build && cmake --build build -j2`. Targets: `build/TriageProject` (GUI), `build/triage_api`, `build/test_motores`.
- Motor suite: `./build/test_motores` (13 checks, exits non-zero on failure). Plain executable, not registered with CTest. Manual Designar smoke test: `g++ -std=c++17 -I/usr/local/include tests/main_pruebas.cpp -o /tmp/prueba_designar && /tmp/prueba_designar`.
- GUI smoke: `timeout 5 env QT_QPA_PLATFORM=offscreen ./build/TriageProject` should stay alive until timeout; `propagateSizeHints()` warnings from the offscreen plugin are benign.
- `build/`, `build_android/` are generated/gitignored; `build_android/` has absolute `/home/arianna/...` Qt/NDK paths — do not hand-edit.

## Local run / data
- `data/triage.db` is gitignored; `triage_api` creates it from `scripts/database_setup.sql` + `seed.sql` when needed. Seed logins: `iahula_admin/admin123`, `sorjuana_admin/123456`; passwords are unsalted SHA-256 hex.
- DB and `data/temp_patients.json` resolve from the executable location up to the repo root; override with `TRIAGE_DB_PATH` (exact `.db`) or `TRIAGE_DATA_DIR`. POST/admit rewrites tracked `data/temp_patients.json`; restore with `git checkout -- data/temp_patients.json`.
- Server binds `0.0.0.0:8081`; GUI default is `TRIAGE_API_URL=http://127.0.0.1:8081`. Bruno requests under `tests/TriageAPI/` need a running server.

## Architecture / gotchas
- `src/main.cpp` → `MainWindow` (QStackedWidget). `ApiClient` is the only API layer; form emits `pacienteListo` → `MainWindow::enviarPaciente` → `POST /api/temp-patients`. Login is `POST /api/login` against SQLite; "Registrar Centro" and the 3 in-memory AVL centers cannot log in.
- `FormularioPacienteWidget` embeds `MapaSelectorWidget`: native Widgets/QPainter OSM tiles with `QNetworkAccessManager`, tile cache, wheel/button zoom and click/drag pin. Starts at Mérida `(8.5897, -71.1561)` zoom 14 and emits `ubicacionSeleccionada` at startup; tiles and search set the `TriageProject/1.0` User-Agent. Nominatim URL: `https://nominatim.openstreetmap.org/search?format=json&q=...&countrycodes=ve&limit=1`. No `QtWebEngine`, Leaflet, JS bridge or fallback spin boxes.
- Geolocation button: one-shot `QGeoPositionInfoSource::requestUpdate(2000)`; `(0,0)` fixes are treated as invalid. On error/timeout/no source it GETs `http://ip-api.com/json/?fields=status,lat,lon,city`, clamps results outside Mérida back to `(8.5897, -71.1561)`, and lets the user refine the pin. Manual map clicks cancel an in-flight GPS fix.
- Location + symptoms feed `MotorTriaje` → `MotorEnrutamiento::recomendar`; assignment summary updates live and is recomputed on submit. The debug "forzar centro" selector is gone; there is no manual center override. Empty API center lists fall back to `:/resources/data/centros.json` (6 seed Mérida centers); `GestorCentros` uses a 200 km search radius.
- Engine contracts: `MotorTriaje` holds `BosqueTriaje` by reference (keep the bosque alive); `GestorCentros` is non-copyable and needs `cargarCentros(...)` before `recomendar`. Check `ResultadoTriaje.sin_sintomas` before using `nivel_final`.
- Thresholds are hardcoded in `MotorTriaje.cpp` (I≥80, II≥60, III≥40, IV≥20; `RF_PREGNANCY` only `'F'` aged 10–55); editing `triage_levels.json`/`risk_factors.json` alone will not change scoring. `allow_ambulance` is read from `triage_levels.json` (`nivel <= 2` is only fallback).
- `GET /api/centers` extras: `nivel_complejidad`, `capacidad_total`, `capacidad_disponible` (alias of `capacity`), `cola_actual`; `capacity` remains the beds source of truth. Seed `max_level` is inverse to `nivel_complejidad`.
- Temp-patient POST needs int `triage_level`; admit reads `triage_score`, `symptoms`, `center_id`. GUI sends `center_name`, `route_score`, `distancia_estimada_km`, `latitude`/`longitude` plus server-default `latitud`/`longitud`, `winning_category`, `symptom_ids`, `risk_factor_ids`.
- Resources must be listed in `recursos.qrc` to exist under `:/resources/...`; triage JSON catalogs and `resources/data/centros.json` are embedded. UI strings and code comments are in Spanish; match that convention.
- Static UI styling lives in `resources/styles/tema_claro.qss`, loaded by `src/main.cpp` and registered in `recursos.qrc`; avoid inline `setStyleSheet(...)` except for dynamic semantic colors. Responsive wrapping uses `FlowLayout` (`src/FlowLayout.cpp`), and option controls are checkable `QPushButton` chips in `QButtonGroup` with dynamic properties `primario`, `selector` and `secundario` instead of `QComboBox`/`QCheckBox`. Wrap long views in `QScrollArea`, keep 44px touch targets, and reflow in `resizeEvent()`.
