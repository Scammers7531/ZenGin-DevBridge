// ZenGin DevBridge — przenośna analiza obserwacji wizualnych VOb-a (v0.7.0).
//
// Czysta logika bez nagłówków silnika. Adapter (src/Diagnostics.ipp) zbiera fakty z żywego
// świata, a ta warstwa tylko je ocenia. Wynik to obserwacje diagnostyczne, nie werdykt:
// DevBridge niczego nie naprawia i nie ocenia wyglądu.

#pragma once

#include <string>
#include <vector>

namespace devbridge::visual {

struct VisualFacts {
    bool hasVisual = false;
    std::string visualName;          // np. "ITMW_001.3DS" lub "ORC_WARRIOR.MDL"
    std::string visualClass;         // nazwa klasy silnika, np. "zCModel"
    bool showVisual = true;
    bool alphaEnabled = false;
    float alpha = 1.0f;
    float bboxSize[3] = {0, 0, 0};
    bool isModel = false;
    int activeAnimations = 0;
    int meshLibraries = 0;
    int modelPrototypes = 0;
    bool collisionStatic = false;
    bool collisionDynamic = false;
    // v1.0.0-completion: efekty szczególne (światło, dźwięk, cząsteczki). kind: "none", "light", "sound", "particle".
    std::string effectKind = "none";
    bool lightOn = true;
    float lightRange = 0.0f;
    float effectVolume = 1.0f;       // dźwięk
    float effectRadius = 0.0f;       // dźwięk
    std::string effectName;          // nazwa dźwięku lub systemu cząsteczek
    // Materiały siatki progresywnej (zCProgMeshProto); -1 = brak danych (inny rodzaj wizualizacji).
    int materialCount = -1;
    int materialsWithoutTexture = 0;
    // Odległość do kamery; wartość ujemna oznacza brak danych.
    float cameraDistance = -1.0f;
};

enum class Severity { Info, Warning };

struct Finding {
    std::string code;
    Severity severity = Severity::Info;
    std::string message;
};

// Rozszerzenie pliku wizualizacji pisane wielkimi literami (bez kropki); pusty, jeśli brak.
std::string visualExtension(const std::string& visualName);
// Rodzaj zasobu na podstawie rozszerzenia: mesh, model, progmesh, particle, decal, other, none.
std::string visualKind(const std::string& visualName);
// Kolejność wyników jest stała, żeby raporty dały się porównywać między buildami.
std::vector<Finding> analyzeVisual(const VisualFacts& facts);
const char* toString(Severity severity);

}  // namespace devbridge::visual
