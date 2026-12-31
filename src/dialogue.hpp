#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string_view>

// The playhead follows visible dialogue glyphs. No queue of missed letters
// accumulates on slow frames, when a line is filled, or on return from pause.
namespace dialogue {
struct Caption {
    const char* text = nullptr;
    size_t count = 0;
    float elapsed = 0;
    bool sova = false;
};
struct Pulse {
    int clip = 0; // 0 holds the current tail, -1 releases it, 1/2 start a vowel.
    int cents = 0;
    float gain = 0;
};
struct Reader {
    const char* line = nullptr;
    size_t visible = 0;
    float last = -1;
    Pulse read(Caption page) {
        Pulse out{};
        if (page.text != line || page.count < visible) {
            line = page.text;
            visible = 0;
            last = -1;
            out.clip = -1;
        }
        if (!line || visible == page.count) return out;
        const size_t start = visible;
        visible = page.count;
        if (page.elapsed-last < (page.sova ? .099f : .078f)) return out;
        for (size_t j=page.count; j>start; --j) {
            const size_t i=j-1;
            char c=line[i];
            if (c>='a' && c<='z') c-=32;
            if (c<'A' || c>'Z') continue;
            const bool attack=!i || line[i-1]==' ';
            const bool question=line[i+1]=='?';
            const bool end=line[i+1]=='.'||line[i+1]=='!'||!line[i+1];
            // Use stable consonant/vowel inflections. No effect on run RNG.
            const int tilt=(int((i*37+c*3)%11)-5)*(page.sova?11:16);
            last=page.elapsed;
            return {page.sova?2:1,tilt+(question?134:end?-116:attack?39:0),
                    (attack?.48f:.37f)*(page.sova?1.06f:1.f)};
        }
        return out;
    }
};
}
