# OpenGL Water Surface Simulation Base Framework

Interaktívna vývojová základňa (Base Framework) pre simuláciu a vykreslenie vodnej hladiny v modernom OpenGL 4.1 Core v C++17 s interakciou myšou a 3D prekážkami (vlnolamami).

> [!NOTE]
> Kompletný tutoriál ako používať základňu a ako pridávať nové simulačné metódy nájdeš v súbore [WATER_SIMULATION_GUIDE.md](file:///C:/projects/PGR/project/WATER_SIMULATION_GUIDE.md).

---

## Hlavné funkcie (Features)

- **Plne transformovateľné 3D prekážky (Obstacle Blocks)**:
  - Umiestňovanie pevných 3D blokov / vlnolamov priamo do vody (tlačidlom alebo klikom na hladinu).
  - **Menenie veľkosti vo všetkých dimenziách**: Nezávislé škálovanie šírky ($X$), výšky ($Y$) a dĺžky ($Z$).
  - **Otáčanie vo všetkých dimenziách**: Plná 3D rotácia okolo osí $X$ (Pitch), $Y$ (Yaw) a $Z$ (Roll).
  - Automatická **Oriented Bounding Box (OBB) kolízia**: Základňa prepočíta kolízie otočeného bloku so simulačnou mriežkou a vlny sa o bloky prirodzene odrážajú (Neumann boundary conditions).
  - Výber blokov, duplikácia, mazanie a pripravené presety (*Angled Jetty*, *Harbor*, *Island*).
- **Vylepšená interakcia a kurzor (Polished Cursor & Wake)**:
  - Hladký antialiased prstenec vykreslený na hladine vody (nezávislý od obmedzení `glLineWidth`).
  - Vizuálna odozva (pulzovanie a rozsvietenie) pri aktívnom kliknutí / ťahaní.
  - Spojitá interpolácia stopy pri ťahaní myšou (žiadne trhané bodky pri rýchlych pohyboch).
  - Hladký Gaussovský impulz bez numerického explodovania hladiny.
- **Modulárna architektúra simulačných metód**:
  - `IWaterMethod`: Čisté rozhranie pre implementáciu ľubovoľnej metódy simulácie (napr. Shallow Water, Wave Equation, SPH, FFT/Tessendorf, GPU Compute).
  - Jednoduchá registrácia metód jedným riadkom v `Application.cpp`: `simulation.registerMethod<T>()`.
- **Streamlined Build, Run & Debug**:
  - Pripravené skripty pre **PowerShell** (Windows) a **Bash** (Ubuntu Linux).
  - Konfigurácie pre Visual Studio Code (F5 ladenie s MSVC aj GDB).
- **Dear ImGui Panel & CPU/RAM Profiler**:
  - Zmena fyzikálnych a vizuálnych parametrov v reálnom čase.
  - Zmena rozlíšenia vodnej mriežky za behu (napr. 64x64 až 256x256).
  - Meranie CPU času simulácie, renderingu a spotreby pamäte (Windows aj Linux).

---

## Ovládanie (Controls)

| Vstup | Akcia |
|-------|-------|
| **LMB + ťahanie** (*Disturb Water*) | Tvorba plynulých vĺn a kvapiek na hladine vody |
| **LMB klik** (*Place 3D Block*) | Umiestnenie nového 3D bloku na kliknutú pozíciu |
| **RMB + ťahanie** | Otáčanie orbitálnej kamery |
| **Koliesko myši** | Zoom kamery (priblíženie / oddialenie) |
| **ESC** | Ukončenie aplikácie |

---

## Rýchly štart a Build

### 1. Windows (PowerShell)

```powershell
# Zostavenie projektu (Debug):
.\build.ps1

# Zostavenie Release:
.\build.ps1 -Config Release

# Zostavenie a okamžité spustenie:
.\run.ps1

# Spustenie ladenia:
.\debug.ps1
```

### 2. Ubuntu Linux (Bash)

Nainštaluj potrebné balíčky:
```bash
sudo apt update
sudo apt install -y build-essential cmake git python3 \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
```

Spusti skripty:
```bash
# Zostavenie:
./build.sh

# Zostavenie Release:
./build.sh Release

# Spustenie:
./run.sh

# Ladenie (GDB):
./debug.sh
```

### 3. Vo Visual Studio Code

- **Ctrl + Shift + B**: Zostavenie projektu (`CMake: Build`).
- **F5**: Spustenie ladenia s debuggerom (`Debug WaterSim (Windows MSVC)` alebo `Debug WaterSim (Linux GDB)`).

---

## Návod na pridanie novej simulačnej metódy

Podrobný kód a návod krok za krokom nájdeš v [WATER_SIMULATION_GUIDE.md](file:///C:/projects/PGR/project/WATER_SIMULATION_GUIDE.md).
Zjednodušený postup:
1. Vytvor triedu dediacu z `IWaterMethod` (pozri napr. [WaveEquationMethod.h](file:///C:/projects/PGR/project/src/simulation/methods/WaveEquationMethod.h)).
2. Implementuj metódy `init`, `update`, `getHeightMap`, `renderUI`, `reset`, `addDisturbance` a `setObstacleMask`.
3. V [Application.cpp](file:///C:/projects/PGR/project/src/core/Application.cpp) zavolaj `simulation.registerMethod<TvojaMetoda>();`.
