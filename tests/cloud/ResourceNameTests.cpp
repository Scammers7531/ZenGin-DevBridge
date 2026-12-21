#include "visual/ResourceName.hpp"
#include <cassert>

int main() {
    using devbridge::visual::validResourceName;
    for (const char* name : {"HUMANS.MDS", "HUMANS.mdl", "VOICE_01.WAV", "STONE-C.TEX", "THEME.SGT"})
        assert(validResourceName(name));
    for (const char* name : {"", ".WAV", "../X.WAV", "C:\\X.WAV", "/X.WAV", "X/Y.WAV",
                             "X.EXE", "X.WAV:stream", "X*.WAV", "NUL.WAV", "com1.wav", "A.B.WAV", "X"})
        assert(!validResourceName(name));
    assert(!validResourceName(std::string(97, 'A') + ".WAV"));
}
