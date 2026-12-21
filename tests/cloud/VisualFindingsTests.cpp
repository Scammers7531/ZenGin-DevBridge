#include "visual/VisualFindings.hpp"

#include <cstdio>
#include <limits>

using namespace devbridge::visual;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
bool has(const std::vector<Finding>& v, const char* code) {
    for (const Finding& f : v) if (f.code == code) return true;
    return false;
}
VisualFacts healthy() {
    VisualFacts f;
    f.hasVisual = true; f.visualName = "ITMW_001.3DS"; f.visualClass = "zCProgMeshProto";
    f.bboxSize[0] = f.bboxSize[1] = f.bboxSize[2] = 10.0f; f.collisionStatic = true;
    return f;
}
}  // namespace

int main() {
    check(visualExtension("orc.mdl") == "MDL", "extension upper-cased");
    check(visualExtension("noext").empty() && visualExtension("trail.").empty(), "no extension");
    check(visualKind("A.3DS") == "mesh" && visualKind("A.MRM") == "progmesh", "mesh kinds");
    check(visualKind("A.MDL") == "model" && visualKind("A.MDS") == "model" && visualKind("A.asc") == "model", "model kinds");
    check(visualKind("A.PFX") == "particle" && visualKind("A.TGA") == "decal", "particle and decal kinds");
    check(visualKind("A.XYZ") == "other" && visualKind("") == "none", "other and none");

    check(analyzeVisual(healthy()).empty(), "healthy visual has no findings");
    VisualFacts none;
    const auto noVisual = analyzeVisual(none);
    check(noVisual.size() == 1 && noVisual[0].code == "no_visual", "no visual is single info finding");

    VisualFacts f = healthy(); f.visualName.clear();
    check(has(analyzeVisual(f), "visual_name_empty"), "empty name");
    f = healthy(); f.showVisual = false;
    check(has(analyzeVisual(f), "visual_hidden"), "hidden");
    f = healthy(); f.alphaEnabled = true; f.alpha = 0.0f;
    check(has(analyzeVisual(f), "alpha_zero"), "alpha zero");
    f = healthy(); f.alphaEnabled = false; f.alpha = 0.0f;
    check(!has(analyzeVisual(f), "alpha_zero"), "alpha ignored when blending disabled");
    f = healthy(); f.bboxSize[0] = f.bboxSize[1] = f.bboxSize[2] = 0.0f;
    check(has(analyzeVisual(f), "bbox_empty"), "empty bbox");
    f = healthy(); f.bboxSize[1] = std::numeric_limits<float>::quiet_NaN();
    const auto nan = analyzeVisual(f);
    check(has(nan, "bbox_not_finite") && !has(nan, "bbox_empty"), "NaN bbox reported once");
    f = healthy(); f.isModel = true; f.activeAnimations = 1;
    check(has(analyzeVisual(f), "model_without_resources"), "model without resources");
    f.modelPrototypes = 1;
    check(has(analyzeVisual(f), "model_without_mesh") && !has(analyzeVisual(f), "model_without_resources"), "model without mesh");
    f.meshLibraries = 1;
    check(analyzeVisual(f).empty(), "complete model is clean");
    f.activeAnimations = 0;
    check(has(analyzeVisual(f), "model_no_active_animation"), "idle model");
    f = healthy(); f.collisionStatic = false;
    check(has(analyzeVisual(f), "no_collision_detection"), "no collision");
    f = healthy(); f.showVisual = false; f.alphaEnabled = true; f.alpha = 0;
    const auto order = analyzeVisual(f);
    check(order.size() == 2 && order[0].code == "visual_hidden" && order[1].code == "alpha_zero", "stable order");
    check(std::string(toString(Severity::Warning)) == "warning" && std::string(toString(Severity::Info)) == "info", "severity names");
    VisualFacts e;
    e.effectKind = "light"; e.lightRange = 500.0f; e.lightOn = true;
    check(analyzeVisual(e).empty(), "healthy light has no findings");
    e.lightRange = 0.0f;
    check(has(analyzeVisual(e), "light_range_invalid"), "zero-range light");
    e.lightRange = 500.0f; e.lightOn = false;
    check(has(analyzeVisual(e), "light_off") && analyzeVisual(e).size() == 1, "light off is info only");
    e = VisualFacts{}; e.effectKind = "sound"; e.effectName = "FIRE.WAV"; e.effectRadius = 800; e.effectVolume = 100;
    check(analyzeVisual(e).empty(), "healthy sound has no findings");
    e.effectName.clear(); e.effectRadius = -1; e.effectVolume = 0;
    const auto snd = analyzeVisual(e);
    check(snd.size() == 3 && snd[0].code == "sound_name_empty" && snd[1].code == "sound_radius_invalid" && snd[2].code == "sound_silent", "sound findings in stable order");
    e = VisualFacts{}; e.effectKind = "particle";
    check(has(analyzeVisual(e), "particle_name_empty") && !has(analyzeVisual(e), "no_visual"), "particle without name, no_visual suppressed");
    e.effectName = "FIRE_BIG"; check(analyzeVisual(e).empty(), "named particle is clean");
    e = VisualFacts{}; e.effectKind = "light"; e.lightRange = std::numeric_limits<float>::infinity();
    check(has(analyzeVisual(e), "light_range_invalid"), "infinite light range");
        {
        VisualFacts f;
        f.hasVisual = true; f.visualName = "TEST.3DS"; f.bboxSize[0] = f.bboxSize[1] = f.bboxSize[2] = 10.0f;
        f.collisionStatic = true; f.materialCount = 3; f.materialsWithoutTexture = 1;
        bool found = false;
        for (const auto& finding : analyzeVisual(f)) if (finding.code == "material_without_texture") found = true;
        check(found, "material_without_texture reported");
        f.materialsWithoutTexture = 0;
        found = false;
        for (const auto& finding : analyzeVisual(f)) if (finding.code == "material_without_texture") found = true;
        check(!found, "no finding when all materials have textures");
        f.materialCount = 0;
        found = false;
        for (const auto& finding : analyzeVisual(f)) if (finding.code == "mesh_without_materials") found = true;
        check(found, "mesh_without_materials reported");
        f.materialCount = -1;
        found = false;
        for (const auto& finding : analyzeVisual(f)) if (finding.code == "mesh_without_materials" || finding.code == "material_without_texture") found = true;
        check(!found, "unknown material count is silent");
    }
std::printf("VisualFindings tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
