# OpenGL Water Simulation Base Framework & Extension Tutorial

Vitaj v príručke a tutoriáli k vývojovej základni (**Base Framework**) pre simuláciu a vizualizáciu vodnej hladiny v modernom C++17 a OpenGL 4.1 Core profile.

Tento projekt slúži ako modulárna, čistá a optimalizovaná platforma (napr. pre semestrálne projekty PGR / Počítačová grafika), do ktorej môžeš jednoducho pridávať vlastné simulačné metódy vody, testovať ich s 3D prekážkami a interagovať s nimi v reálnom čase.

---

## 1. Architektúra projektu (Kde čo je)

Projekt je rozdelený do logických modulov s jasnými zodpovednosťami:

```
project/
├── CMakeLists.txt              # Cross-platform CMake (Windows MSVC/MinGW + Ubuntu GCC/Clang)
├── build.ps1 / run.ps1 / debug.ps1   # PowerShell skripty pre Windows
├── build.sh / run.sh / debug.sh      # Bash skripty pre Ubuntu Linux
├── shaders/                    # GLSL shadery (OpenGL 4.1 Core)
│   ├── water.vert / .frag      # Vykreslenie vodnej siete (Blinn-Phong, výškové zafarbenie)
│   ├── obstacle.vert / .frag   # Vykreslenie 3D blokov s plnou rotáciou, rozmermi a Blinn-Phong
│   └── cursor.vert / .frag     # Antialiased kruhový kurzor priamo na hladine vody
└── src/
    ├── main.cpp                # Vstupný bod aplikácie
    ├── core/
    │   ├── Application.h/.cpp  # Hlavný cyklus (game loop), raycasting z myši, spracovanie udalostí
    │   ├── Window.h/.cpp       # Inicializácia GLFW okna s OpenGL 4.1 Core kontextom
    │   └── Timer.h/.cpp        # Stopky s vysokou presnosťou a výpočet delta času (dt)
    ├── simulation/
    │   ├── IWaterMethod.h      # ★ Abstraktné rozhranie pre akúkoľvek simulačnú metódu vody
    │   ├── WaterSimulation.h/.cpp # Manažér registrovaných metód (prepínanie, delegovanie)
    │   ├── WaterMesh.h/.cpp    # OpenGL VAO/VBO/EBO výšková mriežka s prepočtom normál
    │   ├── ObstacleBlock.h     # Dátová štruktúra 3D bloku (pozícia, rotácia X/Y/Z, rozmery X/Y/Z)
    │   ├── ObstacleManager.h/.cpp # Správa blokov, presety a rasterizácia prekážok do simulačnej siete
    │   ├── InteractionSettings.h # Nastavenia nástrojov myši (vlnenie vs. stavanie blokov)
    │   └── methods/
    │       └── WaveEquationMethod.h/.cpp # Referenčná stabilná 2D vlnová rovnica s odrazmi
    ├── renderer/
    │   ├── Renderer.h/.cpp     # Centrálny koordinátor renderingu (voda, bloky, kurzor)
    │   ├── ObstacleRenderer.h/.cpp # 3D renderer pre otočené a škálované bloky
    │   ├── CursorRenderer.h/.cpp   # Hladký quad-based antialiased kurzor s pulzovaním pri kliku
    │   ├── Shader.h/.cpp       # Načítanie, kompilácia a správa uniform premenných
    │   └── Camera.h/.cpp       # Orbitálna kamera a raycasting (castRayToPlane)
    ├── ui/
    │   ├── IPanel.h            # Rozhranie pre ImGui panely
    │   ├── UIManager.h/.cpp    # Integrácia Dear ImGui (GLFW + OpenGL3 backend)
    │   ├── SimulationPanel.h/.cpp  # Ovládanie parametrov, transformácií blokov a siete
    │   └── PerformancePanel.h/.cpp # Zobrazenie FPS, CPU času sekcií a RAM
    └── debug/
        └── Profiler.h/.cpp     # Meranie CPU času v milisekundách a pamäte (cross-platform)
```

---

## 2. Čo základňa poskytuje "out-of-the-box"

1. **OpenGL 4.1 Core Profil**:
   - Žiadne zastarané funkcie (`glBegin`/`glEnd`), čisté shadery, VAO/VBO/EBO.
   - Automatické sťahovanie závislostí cez `FetchContent` (GLFW 3.4, GLM 1.0.1, GLAD2, Dear ImGui).
2. **Orbitálna kamera & Presný Raycasting**:
   - `camera.castRayToPlane(...)` prepočíta pozíciu kurzora myši v pixeloch na presné 3D súradnice $(X, 0, Z)$ na vodnej hladine.
3. **Vylepšený povrchový kurzor (Polished Cursor)**:
   - Antialiased kruhový prstenec s jemnou vnútornou výplňou.
   - Žiadne problémy so šírkou čiary (`glLineWidth`), funguje identicky na všetkých GPU driveroch.
   - Vizuálna odozva (pulzovanie a zosvetlenie) pri aktívnom kliknutí alebo ťahaní.
4. **Pokročilé 3D prekážky (Rotovateľné a škálovateľné vlnolamy)**:
   - Možnosť umiestňovať pevné 3D bloky priamo v scéne.
   - **Meniť veľkosť vo všetkých dimenziách**: Šírka ($X$), Výška ($Y$), Dĺžka ($Z$).
   - **Otáčať blok vo všetkých dimenziách**: Eulerove uhly rotácie okolo osí $X$ (Pitch), $Y$ (Yaw) a $Z$ (Roll).
   - Automatická **rasterizácia Oriented Bounding Box (OBB)**: Základňa prepočíta, ktoré bunky simulačnej mriežky sa nachádzajú vo vnútri otočeného bloku, a odovzdá masku prekážok simulačnej metóde.
5. **Plynulé ťahanie myšou (Smooth Wake Interpolation)**:
   - Pri rýchlom pohybe myšou nevznikajú prerušované bodky, ale spojitá stopa vĺn.

---

## 3. Ovládanie aplikácie

| Vstup | Funkcia |
|-------|---------|
| **LMB + ťahanie** (režim *Disturb Water*) | Tvorba plynulých vĺn a kvapiek na hladine vody |
| **LMB klik** (režim *Place 3D Block*) | Umiestnenie nového 3D bloku na kliknutú pozíciu |
| **RMB + ťahanie** | Otáčanie orbitálnej kamery okolo stredu |
| **Koliesko myši** | Zoom kamery (priblíženie / oddialenie) |
| **ImGui Panel** | Úprava rozmerov, rotácie v 3 osiach, pozície a farby vybraného bloku |
| **ESC** | Ukončenie aplikácie |

---

## 4. Ako pridať NOVÚ metódu simulácie vody (Krok za krokom)

Všetky simulačné metódy implementujú abstraktné rozhranie [IWaterMethod.h](file:///C:/projects/PGR/project/src/simulation/IWaterMethod.h).

### Rozhranie `IWaterMethod`:

```cpp
class IWaterMethod {
public:
    virtual ~IWaterMethod() = default;

    // Názov zobrazený v ImGui výbere metód
    virtual const char* getName() const = 0;

    // Inicializácia/zmena veľkosti mriežky (gridW x gridH, vzdialenosť bodov spacing)
    virtual void init(int gridW, int gridH, float spacing) = 0;

    // Krok simulácie o čas dt sekúnd (totalTime je celkový čas od štartu)
    virtual void update(float dt, float totalTime) = 0;

    // Vráti 1D pole výšok s veľkosťou gridW * gridH (index = z * gridW + x)
    virtual const std::vector<float>& getHeightMap() const = 0;

    // Vykreslenie vlastných ImGui ovládacích prvkov v paneli
    virtual void renderUI() = 0;

    // Reset simulácie do počiatočného stavu
    virtual void reset() = 0;

    // Voliteľné: Odozva na klik/ťahanie myšou po hladine
    virtual void addDisturbance(float worldX, float worldZ, float radius, float strength) {}

    // Voliteľné: Príjem masky prekážok od 3D blokov (0 = voda, 1 = prekážka)
    virtual void setObstacleMask(const std::vector<uint8_t>& obstacleMask) {}
};
```

---

### Krok 1: Vytvorenie hlavičkového súboru (napr. `MyCustomWaterMethod.h`)

Vytvor súbor `src/simulation/methods/MyCustomWaterMethod.h`:

```cpp
#pragma once
#include "simulation/IWaterMethod.h"
#include <vector>

class MyCustomWaterMethod : public IWaterMethod {
public:
    const char* getName() const override { return "Moja Nova Metoda Vody"; }

    void init(int gridW, int gridH, float spacing) override;
    void update(float dt, float totalTime) override;
    const std::vector<float>& getHeightMap() const override { return heights; }
    void renderUI() override;
    void reset() override;

    void addDisturbance(float worldX, float worldZ, float radius, float strength) override;
    void setObstacleMask(const std::vector<uint8_t>& mask) override;

private:
    int gridW = 128;
    int gridH = 128;
    float spacing = 0.5f;

    std::vector<float> heights;
    std::vector<float> newHeights; // Double buffer pre numerickú stabilitu
    std::vector<float> velocities;
    std::vector<uint8_t> obstacles;

    float waveSpeed = 6.0f;
    float damping = 0.5f;
    bool paused = false;

    int toIndex(int x, int z) const { return z * gridW + x; }
};
```

---

### Krok 2: Implementácia zdrojového súboru (`MyCustomWaterMethod.cpp`)

Vytvor súbor `src/simulation/methods/MyCustomWaterMethod.cpp`:

> [!IMPORTANT]
> Pri riešení 2D vlnovej rovnice **vždy použi dvojitý buffer (double buffering)**! Ak by si zapisoval nové výšky priamo do poľa, z ktorého v tom istom cykle čítaš susedov (`heights`), algoritmus by bol asymetrický a okamžite numericky explodoval na maximálne/minimálne medze (`std::clamp`).

```cpp
#include "simulation/methods/MyCustomWaterMethod.h"
#include <imgui.h>
#include <cmath>
#include <algorithm>

void MyCustomWaterMethod::init(int w, int h, float sp) {
    gridW = w;
    gridH = h;
    spacing = sp;
    heights.assign(gridW * gridH, 0.0f);
    newHeights.assign(gridW * gridH, 0.0f);
    velocities.assign(gridW * gridH, 0.0f);
}

void MyCustomWaterMethod::update(float dt, float /*totalTime*/) {
    if (paused) return;
    dt = std::min(dt, 0.04f); // Bezpečnostný clamp proti skokom

    const float invSpacingSq = 1.0f / (spacing * spacing);
    const float cSq = waveSpeed * waveSpeed;
    const float dampFactor = std::exp(-damping * dt);
    const bool hasObs = !obstacles.empty();

    // Výpočet vlnenia s čítaním z nemenného poľa 'heights'
    for (int z = 0; z < gridH; ++z) {
        for (int x = 0; x < gridW; ++x) {
            int idx = toIndex(x, z);

            // Ak je bunka prekážkou (blokom), hladina je nehybná
            if (hasObs && obstacles[idx]) {
                newHeights[idx] = 0.0f;
                velocities[idx] = 0.0f;
                continue;
            }

            float hC = heights[idx];
            // Okrajové podmienky (odraz od okrajov a blokov)
            float hL = (x > 0 && (!hasObs || !obstacles[idx - 1]))         ? heights[idx - 1]     : hC;
            float hR = (x < gridW - 1 && (!hasObs || !obstacles[idx + 1])) ? heights[idx + 1]     : hC;
            float hD = (z > 0 && (!hasObs || !obstacles[idx - gridW]))     ? heights[idx - gridW] : hC;
            float hU = (z < gridH - 1 && (!hasObs || !obstacles[idx + gridW])) ? heights[idx + gridW] : hC;

            float laplacian = (hL + hR + hD + hU - 4.0f * hC) * invSpacingSq;
            float accel = cSq * laplacian;

            // Integrácia rýchlosti a exponenciálneho útlmu
            velocities[idx] = (velocities[idx] + accel * dt) * dampFactor;
            newHeights[idx] = hC + velocities[idx] * dt;
        }
    }

    // Prehodenie bufferov (nové výšky sa stanú aktuálnymi)
    heights.swap(newHeights);
}

void MyCustomWaterMethod::addDisturbance(float worldX, float worldZ, float radius, float strength) {
    float halfW = (gridW - 1) * spacing * 0.5f;
    float halfH = (gridH - 1) * spacing * 0.5f;
    float sigma = radius * 0.45f;
    float invTwoSigmaSq = 1.0f / (2.0f * sigma * sigma);

    int minX = std::max(0, static_cast<int>(std::floor((worldX - radius + halfW) / spacing)));
    int maxX = std::min(gridW - 1, static_cast<int>(std::ceil((worldX + radius + halfW) / spacing)));
    int minZ = std::max(0, static_cast<int>(std::floor((worldZ - radius + halfH) / spacing)));
    int maxZ = std::min(gridH - 1, static_cast<int>(std::ceil((worldZ + radius + halfH) / spacing)));

    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            int idx = toIndex(x, z);
            if (!obstacles.empty() && obstacles[idx]) continue;

            float cellX = x * spacing - halfW;
            float cellZ = z * spacing - halfH;
            float d2 = (cellX - worldX) * (cellX - worldX) + (cellZ - worldZ) * (cellZ - worldZ);

            if (d2 <= radius * radius) {
                float factor = std::exp(-d2 * invTwoSigmaSq);
                velocities[idx] += strength * factor * 1.5f;
                heights[idx] += strength * factor * 0.5f;
            }
        }
    }
}

void MyCustomWaterMethod::setObstacleMask(const std::vector<uint8_t>& mask) {
    obstacles = mask;
}

void MyCustomWaterMethod::reset() {
    std::fill(heights.begin(), heights.end(), 0.0f);
    std::fill(velocities.begin(), velocities.end(), 0.0f);
}

void MyCustomWaterMethod::renderUI() {
    ImGui::Checkbox("Pauza", &paused);
    ImGui::SliderFloat("Rýchlosť šírenia (c)", &waveSpeed, 1.0f, 20.0f, "%.1f m/s");
    ImGui::SliderFloat("Tlmenie", &damping, 0.01f, 2.0f, "%.2f");
}
```

---

### Krok 3: Registrácia metódy v `Application.cpp`

Otvor `src/core/Application.cpp`, naimportuj svoju triedu a pridaj jeden riadok do `Application::init()`:

```cpp
#include "simulation/methods/MyCustomWaterMethod.h"

bool Application::init(int width, int height, const char* title) {
    // ...
    // Registrácia metód:
    simulation.registerMethod<WaveEquationMethod>();
    simulation.registerMethod<MyCustomWaterMethod>(); // ★ Tvoja nová metóda!
    // ...
}
```

**Hotovo!** CMake súbor automaticky deteguje všetky `.cpp` súbory v `src/` cez `file(GLOB_RECURSE SOURCES ...)`. Pri opätovnom zostavení sa nová metóda skompiluje a v aplikácii pribudne radio-button na prepnutie medzi metódami v reálnom čase!

---

## 5. Zostavenie, spustenie a ladenie (Build, Run, Debug)

Základňa obsahuje pripravené skripty pre **Windows (PowerShell)** aj **Ubuntu Linux (Bash)**.

### A) Windows (PowerShell)

V koreňovom priečinku projektu spusti:

```powershell
# 1. Zostavenie (Debug konfigurácia - predvolená)
.\build.ps1

# 2. Zostavenie Release konfigurácie
.\build.ps1 -Config Release

# 3. Čisté prekompilovanie (vymaže cache)
.\build.ps1 -Clean

# 4. Zostavenie a okamžité spustenie aplikácie
.\run.ps1

# 5. Spustenie ladenia (Debug)
.\debug.ps1
```

### B) Ubuntu Linux (Bash)

Na Ubuntu najskôr over inštaláciu potrebných balíčkov:

```bash
sudo apt update
sudo apt install -y build-essential cmake git python3 \
    libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev
```

Následne použi skripty:

```bash
# Nastavenie práv na spustenie (iba raz)
chmod +x build.sh run.sh debug.sh

# 1. Zostavenie
./build.sh

# 2. Zostavenie Release
./build.sh Release

# 3. Spustenie aplikácie
./run.sh

# 4. Spustenie pod GDB debuggerom
./debug.sh
```

### C) Vo Visual Studio Code

1. Otvor priečinok `project` vo VS Code.
2. Stlač **Ctrl+Shift+B** pre zostavenie projektu.
3. Stlač **F5** pre spustenie s debuggerom:
   - Na Windows sa automaticky použije konfigurácia `Debug WaterSim (Windows MSVC)`.
   - Na Linuxe sa použije `Debug WaterSim (Linux GDB)`.

---

## 6. Časté otázky a tipy na rozšírenie (FAQ)

- **Ako funguje prenos výšok do OpenGL siete?**
  Metóda vracia `const std::vector<float>& getHeightMap()`. `WaterMesh` prečíta tieto hodnoty, aktualizuje $Y$ súradnice vrcholov vo VBO cez `glBufferSubData` a prepočíta normálové vektory pre Blinn-Phong osvetlenie.
- **Ako dosiahnuť vyššiu presnosť / jemnosť vody?**
  V ImGui paneli uprav `Grid Width` a `Grid Height` (napr. na 256x256) a stlač `Apply Resolution`.
- **Kde sa nachádzajú shadery?**
  V priečinku `shaders/`. CMake ich po zostavení automaticky kopíruje do výstupného priečinka k binárke, a trieda `Shader` navyše kontroluje relatívne cesty (`shaders/`, `../shaders/`, `../../shaders/`).
