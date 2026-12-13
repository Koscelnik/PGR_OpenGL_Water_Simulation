# OpenGL Water Surface & Infinite Ocean Simulation

Interaktívna simulácia a vykreslenie vlnenia vodnej hladiny v modernom **OpenGL 4.1 Core** (**C++17**). Projekt spája lokálnu fyzikálnu 2D simuláciu s nekonečným teselovaným oceánom do troch režimov prepínateľných za behu: **Local Pool**, **Infinite Ocean** a **Hybrid Ocean**.

---

## Hlavné funkcie

- **Hybridná simulácia vody (`Local Pool` / `Infinite Ocean` / `Hybrid Ocean`)**:
  - **Globálny oceán**: 16-zložkové Gerstnerovo spektrum na GPU (`shaders/ocean.tese`) s disperziou $\omega = \sqrt{gk}$ a ochranou proti pretínaniu vĺn ($\sum k_i Q_i A_i \le \text{steepness}$).
  - **Lokálna 2D PDE (`WaveEquationMethod`)**: Rieši 2D vlnovú rovnicu s CFL sub-steppingom ($\Delta t \le 0.40 \cdot \Delta x / c$), double-bufferingom, Neumannovými odrazmi, Rickerovým impulzom a 8-bunkovou absorpčnou špongiou.
  - **Obojsmerná väzba (`Hybrid Ocean`)**: Lokálna 128×128 mriežka sa dynamicky posúva za loďou (`shiftGrid`) a nahráva sa do `GL_R32F` textúry pre TES shader; CPU spätne číta výšku Gerstnerových vĺn 3-iteračnou inverziou (`OceanParams::evaluateWaveSurface`).
- **Hardvérová GPU teselácia & LOD (`OceanMesh`, `ocean.tesc`)**:
  - 7 sústredných clipmap prstencov (1 408 patchov pokrývajúcich $\pm 4\,096\text{ m}$) s 8 m camera snappingom.
  - Bezšvový 2:1 prechod medzi prstencami bez T-junction trhlín (`computeSeamSafeEdgeTess`) a 8-rohový TCS Frustum Culling.
- **Procedurálne GLSL shadery bez textúr**:
  - Schlickov Fresnel ($F_0 = 0.02$), Subsurface Scattering (SSS), dual-lobe specular, Jakobián + 2-vrstvová Worley/Voronoi pena, kapilárne mikro-vlnky, procedurálna obloha (`sky.frag`), 4 lokálne fragment shadery (`water*.frag`) a 5 debug režimov.
- **Interaktívna loď a 3D OBB prekážky**:
  - **Loď (`BoatController`)**: 4-bodový pružinový vztlak (Pitch/Roll), 3-sondové OBB kolízie a duálna brázda (2D PDE vlny + 48 GPU kapsúl peny).
  - **3D OBB bloky (`ObstacleManager`)**: Umiestňovanie, presun, rotácia (Pitch/Yaw/Roll), škálovanie, presety (*Angled Jetty*, *Harbor*, *Island*) a rasterizácia do 2D masky.
- **UI, Profiler & Dokumentácia**:
  - 8 modulárnych Dear ImGui panelov (`IPanel`), živý CPU/RAM profiler (`Profiler`) a interaktívna offline dokumentácia v [docs/index.html](file:///C:/projects/PGR/project/docs/index.html) (strom spúšťania, 6 diagramov, 8 živých simulátorov).

---

## Ovládanie

| Vstup | Akcia |
|-------|-------|
| **LMB + ťahanie / klik** | Tvorba vĺn (*Disturb Water*), umiestnenie lode (*Place Boat*) alebo úprava 3D blokov |
| **RMB + ťahanie** | Otáčanie orbitálnej alebo 3rd-person kamery |
| **MMB + ťahanie** | Horizontálny posun (pan) po oceáne |
| **Koliesko myši** | Zoom kamery |
| **WASD / Šípky + Shift** | Riadenie lode (v 3rd-person) alebo pohyb kamery po oceáne (`Shift` = zrýchlenie) |
| **C** | Prepnutie 3rd-person kamery lode |
| **Q / E / Delete** | Otočenie vybraného OBB bloku ($\pm 15^\circ$) / zmazanie |
| **ESC** | Ukončenie aplikácie |

---

## Build a Spustenie

### Windows (PowerShell)
```powershell
.\build.ps1                  # Zostavenie (Debug)
.\build.ps1 -Config Release  # Zostavenie (Release)
.\run.ps1                    # Zostavenie a spustenie
.\debug.ps1                  # Spustenie v debuggeri
```

### Ubuntu Linux (Bash)
```bash
sudo apt update
sudo apt install -y build-essential cmake git python3 \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
./build.sh                   # alebo ./build.sh Release
./run.sh
```

### Visual Studio Code
- **Ctrl + Shift + B**: Build projektu (`CMake: Build`)
- **F5**: Spustenie s debuggerom (MSVC / GDB)

---

## Štruktúra a rozšírenie

- `src/` — jadro (`Application`, `Window`, `Timer`), `ocean/`, `simulation/` (`IWaterMethod`, `WaveEquationMethod`, `BoatController`, `ObstacleManager`), `renderer/`, `ui/`, `debug/`
- `shaders/` — GLSL 4.10 shadery (`ocean.*`, `water*.frag`, `sky.*`, `obstacle.*`, `cursor.*`)
- `docs/` — offline HTML dokumentácia a vizuálne laboratórium ([docs/index.html](file:///C:/projects/PGR/project/docs/index.html))
- **Pridanie novej simulačnej metódy**: dedenie z `IWaterMethod` a registrácia v `Application::init()` cez `simulation.registerMethod<TvojaMetoda>()` (podrobne v [WATER_SIMULATION_GUIDE.md](file:///C:/projects/PGR/project/WATER_SIMULATION_GUIDE.md)).
