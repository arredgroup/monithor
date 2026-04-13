#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace AppIcons
{
    // ── SVG source strings (16×16 viewBox, fill="black") ──────────────────────
    constexpr const char* kPlay = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><polygon fill="black" points="3,2 13,8 3,14"/></svg>)";

    constexpr const char* kStop = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><rect fill="black" x="3" y="3" width="10" height="10" rx="1.5"/></svg>)";

    constexpr const char* kScan = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><path fill="black" d="M6.5 1a5.5 5.5 0 0 1 4.3 8.9l3.3 3.3-1.1 1.1-3.3-3.3A5.5 5.5 0 1 1 6.5 1zm0 1.5a4 4 0 1 0 0 8 4 4 0 0 0 0-8z"/></svg>)";

    constexpr const char* kSave = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><path fill="black" d="M7 1h2v6.5h2L8 11.5 5 7.5h2zm-4 12h10v1.5H3z"/></svg>)";

    constexpr const char* kLoad = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><path fill="black" d="M7 10.5H5L8 6.5l3 4H9V14H7v-3.5zm-4-9.5h10v1.5H3z"/></svg>)";

    constexpr const char* kSpeakerOn = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><path fill="black" d="M2 5.5h3l3-2.5v9l-3-2.5H2z"/><path fill="black" d="M11 5c1.3.9 2 2 2 3s-.7 2.1-2 3l-.9-1.2c.9-.6 1.4-1.2 1.4-1.8s-.5-1.2-1.4-1.8z"/></svg>)";

    constexpr const char* kSpeakerOff = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><path fill="black" d="M2 5.5h3l3-2.5v9l-3-2.5H2z"/><path fill="black" d="M10.3 6.3l1.1 1.1-1 1 1 1-1.1 1.1-1-1-1 1L8.2 9.4l1-1-1-1 1.1-1.1 1 1z"/></svg>)";

    constexpr const char* kStar = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><polygon fill="black" points="8,1 10.1,6.2 16,6.4 11.6,10.1 13,16 8,12.9 3,16 4.4,10.1 0,6.4 5.9,6.2"/></svg>)";

    constexpr const char* kPlus = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><rect fill="black" x="7" y="2" width="2" height="12"/><rect fill="black" x="2" y="7" width="12" height="2"/></svg>)";

    constexpr const char* kClose = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16"><line fill="none" stroke="black" stroke-width="2.5" stroke-linecap="round" x1="3" y1="3" x2="13" y2="13"/><line fill="none" stroke="black" stroke-width="2.5" stroke-linecap="round" x1="13" y1="3" x2="3" y2="13"/></svg>)";

    // ── Factory helper ─────────────────────────────────────────────────────────
    // Parses svgStr, replaces all black fills with `colour`, returns Drawable.
    // Returns nullptr if svgStr is invalid.
    inline std::unique_ptr<juce::Drawable> makeIcon(const char* svgStr, juce::Colour colour)
    {
        if (auto xml = juce::parseXML(svgStr))
            if (auto d = juce::Drawable::createFromSVG(*xml))
            {
                d->replaceColour(juce::Colours::black, colour);
                return d;
            }
        return nullptr;
    }
}
