# RevierHub Copilot Instructions

## Build and validation

The application is built from `RevierHub/` with CMake and requires Qt 6.7.3, including Quick, Positioning, Location, Network, and SQL, plus the prebuilt QMapLibre package. The current CMake file expects the QMapLibre package and Android OpenSSL libraries at absolute paths in the local development setup, so configure with the existing Qt kit and adjust those paths when working on another machine.

Build the existing desktop configuration:

```bash
cmake --build RevierHub/build/Desktop_Qt_6_7_3_Debug
```

Build the existing Android arm64-v8a configuration:

```bash
cmake --build RevierHub/build/Qt_6_7_3_for_Android_arm64_v8a_Debug
```

For a fresh configuration, use CMake with `-S RevierHub` and a build directory for the selected Qt kit, then run `cmake --build <build-dir>`. Android deployment is configured through the Qt Android kit and the files under `RevierHub/android/`; the setup guide is `revierhub_setup_guide.html`.

There is currently no repository test suite, single-test command, or dedicated lint target. A successful CMake build is the available validation for C++ and QML changes.

## Architecture

- `RevierHub/main.cpp` is the application entry point. It requests location permission, initializes the database, installs the generated map-style variants, creates the C++ managers, exposes them as QML context properties, and loads the `RevierHub/Main` QML module.
- `RevierHub/Main.qml` is the main UI and map orchestration layer. It owns persistent view settings, map controls and overlays, settings navigation, hunting-area editing, trail display, and bindings to the C++ context properties.
- C++ managers expose focused services to QML:
  - `GetLiveLocation` provides the current coordinate, heading, GPS-lock state, recentering, and accepted-position signals.
  - `WeatherManager` queries Open-Meteo from the current coordinate and exposes weather, wind, precipitation, sunrise/sunset, and civil twilight data.
  - `TrailManager` periodically reads the active trail from `DatabaseManager` for display.
  - `SessionManager` bridges Android service session state and the older-session decision dialog.
  - `WindowInsets` supplies Android window inset information to QML.
- `DatabaseManager` stores trail sessions, trail points, and hunting areas in SQLite under the platform application data directory. Schema changes are embedded SQL resources in `RevierHub/database/migrations/` and applied in order using `schema_version`.
- Android background tracking is implemented in `RevierHub/android/src/com/revierhub/app/LocationTrackingService.java`. It owns Android location updates, foreground-service state, persistent location/session state, and a parallel SQLite migration path. `OrientationProvider.java` supplies heading data. Qt polls this state from C++ on Android.
- MapLibre is used through Qt Location. `RevierHub/android/assets/styles/hunting.json` is a template; startup creates four local style variants for contour-line and street-name visibility. The QML map selects among those installed style URLs.
- `RevierHub/importedcontent/` is an optional CMake subdirectory for Figma-exported Qt content. It is included only when its `CMakeLists.txt` exists.

## Repository conventions

- Keep application UI behavior in QML and platform/data/network behavior in the corresponding C++ or Android service class. Add new QML-facing state through `Q_PROPERTY`, signals, slots, or `Q_INVOKABLE` methods rather than reaching into implementation details.
- When changing persisted data, add a numbered migration under `RevierHub/database/migrations/`, add it to the migration resource list in `RevierHub/CMakeLists.txt`, and add it to both migration runners: `DatabaseManager::createTables()` and `LocationTrackingService.applyDatabaseMigrations()`.
- Preserve parity between desktop and Android behavior. Desktop uses Qt positioning and `DatabaseManager`; Android uses the foreground service for location/session persistence and Qt polls its shared state.
- Location acceptance is accuracy-gated. GPS lock requires three accurate fixes, and trail points are recorded only after the lock and within the configured accuracy threshold. Do not clear an established lock merely because a later update is temporarily inaccurate.
- Persistent map preferences live in the `Settings { category: "view" }` object in `Main.qml`. Map settings pages should update those properties rather than maintaining a second settings store.
- Map style changes are applied through the generated local style variants. Keep contour and street-name visibility consistent with the style-template placeholders and the corresponding QML settings.
- Use Qt signal/property wiring for updates between C++ and QML. The trail view refreshes on a timer, weather refreshes on location change and then at its configured interval, and Android session state is polled from the service.
- Android-specific C++ calls and Java integration must remain guarded with `Q_OS_ANDROID`; desktop startup separately creates and resumes local trail sessions.
- Keep resource paths aligned with the QML module URI (`:/qt/qml/RevierHub/...`) and update `qt_add_qml_module()` when adding QML, C++, Java-copy, migration, or style resources.
