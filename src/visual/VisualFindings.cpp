#include "visual/VisualFindings.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace devbridge::visual {

std::string visualExtension(const std::string& visualName) {
    const std::size_t dot = visualName.rfind('.');
    if (dot == std::string::npos || dot + 1 >= visualName.size()) return {};
    std::string extension = visualName.substr(dot + 1);
    for (char& c : extension) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return extension;
}

std::string visualKind(const std::string& visualName) {
    if (visualName.empty()) return "none";
    const std::string ext = visualExtension(visualName);
    if (ext == "3DS" || ext == "MRM" || ext == "MSH") return ext == "3DS" ? "mesh" : "progmesh";
    if (ext == "MDL" || ext == "MDM" || ext == "MDH" || ext == "ASC") return "model";
    if (ext == "PFX") return "particle";
    if (ext == "TGA" || ext == "TEX") return "decal";
    return "other";
}

std::vector<Finding> analyzeVisual(const VisualFacts& f) {
    std::vector<Finding> out;
    if (!f.hasVisual) {
        out.push_back({"no_visual", Severity::Info, "VOb has no visual attached (invisible helper or visual not loaded)"});
        return out;
    }
    if (f.visualName.empty())
        out.push_back({"visual_name_empty", Severity::Warning, "visual is attached but reports an empty name"});
    if (!f.showVisual)
        out.push_back({"visual_hidden", Severity::Info, "showVisual flag is off, the visual is not rendered"});
    if (f.alphaEnabled && f.alpha <= 0.0f)
        out.push_back({"alpha_zero", Severity::Warning, "alpha blending is enabled with alpha <= 0, the VOb is fully transparent"});
    bool finite = true, flat = true;
    for (float s : f.bboxSize) {
        if (!std::isfinite(s)) finite = false;
        if (std::isfinite(s) && s > 0.001f) flat = false;
    }
    if (!finite)
        out.push_back({"bbox_not_finite", Severity::Warning, "bounding box contains NaN or infinity"});
    else if (flat)
        out.push_back({"bbox_empty", Severity::Warning, "bounding box has zero size in every axis"});
    if (f.isModel) {
        if (f.meshLibraries == 0 && f.modelPrototypes == 0)
            out.push_back({"model_without_resources", Severity::Warning, "model has no mesh library and no prototype loaded"});
        else if (f.meshLibraries == 0)
            out.push_back({"model_without_mesh", Severity::Warning, "model has prototypes but no mesh library, it may render nothing"});
        if (f.activeAnimations == 0)
            out.push_back({"model_no_active_animation", Severity::Info, "model has no active animation"});
    }
    if (!f.collisionStatic && !f.collisionDynamic)
        out.push_back({"no_collision_detection", Severity::Info, "static and dynamic collision detection are both off"});
    return out;
}

const char* toString(Severity severity) { return severity == Severity::Warning ? "warning" : "info"; }

}  // namespace devbridge::visual
