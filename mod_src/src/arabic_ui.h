#pragma once
#include "mod_state.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ArabicUI {

struct GlyphForms {
    uint16_t isolated;
    uint16_t finalForm;
    uint16_t initialForm;
    uint16_t medialForm;
    bool connectsNext;
    bool connectsPrev;
};

inline bool LookupArabicForms(uint32_t cp, GlyphForms& out) {
    // Unicode Arabic block U+0621..U+064A -> Presentation Forms-B (U+FE80..U+FEFC)
    switch (cp) {
    case 0x0621: out = { 0xFE80, 0xFE80, 0xFE80, 0xFE80, false, false }; return true; // Hamza
    case 0x0622: out = { 0xFE81, 0xFE82, 0xFE81, 0xFE82, false, true  }; return true; // Alef Madda
    case 0x0623: out = { 0xFE83, 0xFE84, 0xFE83, 0xFE84, false, true  }; return true; // Alef Hamza Above
    case 0x0624: out = { 0xFE85, 0xFE86, 0xFE85, 0xFE86, false, true  }; return true; // Waw Hamza
    case 0x0625: out = { 0xFE87, 0xFE88, 0xFE87, 0xFE88, false, true  }; return true; // Alef Hamza Below
    case 0x0626: out = { 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C, true,  true  }; return true; // Yeh Hamza
    case 0x0627: out = { 0xFE8D, 0xFE8E, 0xFE8D, 0xFE8E, false, true  }; return true; // Alef
    case 0x0628: out = { 0xFE8F, 0xFE90, 0xFE91, 0xFE92, true,  true  }; return true; // Beh
    case 0x0629: out = { 0xFE93, 0xFE94, 0xFE93, 0xFE94, false, true  }; return true; // Teh Marbuta
    case 0x062A: out = { 0xFE95, 0xFE96, 0xFE97, 0xFE98, true,  true  }; return true; // Teh
    case 0x062B: out = { 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C, true,  true  }; return true; // Theh
    case 0x062C: out = { 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0, true,  true  }; return true; // Jeem
    case 0x062D: out = { 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4, true,  true  }; return true; // Hah
    case 0x062E: out = { 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8, true,  true  }; return true; // Khah
    case 0x062F: out = { 0xFEA9, 0xFEAA, 0xFEA9, 0xFEAA, false, true  }; return true; // Dal
    case 0x0630: out = { 0xFEAB, 0xFEAC, 0xFEAB, 0xFEAC, false, true  }; return true; // Thal
    case 0x0631: out = { 0xFEAD, 0xFEAE, 0xFEAD, 0xFEAE, false, true  }; return true; // Reh
    case 0x0632: out = { 0xFEAF, 0xFEB0, 0xFEAF, 0xFEB0, false, true  }; return true; // Zain
    case 0x0633: out = { 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4, true,  true  }; return true; // Seen
    case 0x0634: out = { 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8, true,  true  }; return true; // Sheen
    case 0x0635: out = { 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC, true,  true  }; return true; // Sad
    case 0x0636: out = { 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0, true,  true  }; return true; // Dad
    case 0x0637: out = { 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4, true,  true  }; return true; // Tah
    case 0x0638: out = { 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8, true,  true  }; return true; // Zah
    case 0x0639: out = { 0xFEC9, 0xFECA, 0xFECB, 0xFECC, true,  true  }; return true; // Ain
    case 0x063A: out = { 0xFECD, 0xFECE, 0xFECF, 0xFED0, true,  true  }; return true; // Ghain
    case 0x0640: out = { 0x0640, 0x0640, 0x0640, 0x0640, true,  true  }; return true; // Tatweel
    case 0x0641: out = { 0xFED1, 0xFED2, 0xFED3, 0xFED4, true,  true  }; return true; // Feh
    case 0x0642: out = { 0xFED5, 0xFED6, 0xFED7, 0xFED8, true,  true  }; return true; // Qaf
    case 0x0643: out = { 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC, true,  true  }; return true; // Kaf
    case 0x0644: out = { 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0, true,  true  }; return true; // Lam
    case 0x0645: out = { 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4, true,  true  }; return true; // Meem
    case 0x0646: out = { 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8, true,  true  }; return true; // Noon
    case 0x0647: out = { 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC, true,  true  }; return true; // Heh
    case 0x0648: out = { 0xFEED, 0xFEEE, 0xFEED, 0xFEEE, false, true  }; return true; // Waw
    case 0x0649: out = { 0xFEEF, 0xFEF0, 0xFEEF, 0xFEF0, false, true  }; return true; // Alef Maksura
    case 0x064A: out = { 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4, true,  true  }; return true; // Yeh
    default: return false;
    }
}

inline bool IsArabicChar(uint32_t cp) {
    return (cp >= 0x0600 && cp <= 0x06FF) || (cp >= 0xFE70 && cp <= 0xFEFF);
}

inline std::vector<uint32_t> DecodeUtf8(const char* s) {
    std::vector<uint32_t> out;
    if (!s) return out;
    const auto* p = reinterpret_cast<const uint8_t*>(s);
    while (*p) {
        uint32_t cp = 0;
        if (*p < 0x80) {
            cp = *p++;
        } else if ((*p & 0xE0) == 0xC0 && p[1]) {
            cp = ((*p & 0x1F) << 6) | (p[1] & 0x3F);
            p += 2;
        } else if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
            cp = ((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
            p += 3;
        } else if ((*p & 0xF8) == 0xF0 && p[1] && p[2] && p[3]) {
            cp = ((*p & 0x07) << 18) | ((p[1] & 0x3F) << 12) | ((p[2] & 0x3F) << 6) | (p[3] & 0x3F);
            p += 4;
        } else {
            ++p;
            continue;
        }
        out.push_back(cp);
    }
    return out;
}

inline void EncodeUtf8(uint32_t cp, std::string& out) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

// Shapes Arabic letters into connected Presentation Forms-B and reverses Arabic runs
// so ImGui renders connected RTL Arabic cleanly.
inline std::string ShapeAndReorderArabic(const char* utf8) {
    std::vector<uint32_t> cps = DecodeUtf8(utf8);
    if (cps.empty()) return "";

    std::vector<uint32_t> shaped;
    shaped.reserve(cps.size());

    for (size_t i = 0; i < cps.size(); ++i) {
        uint32_t cur = cps[i];

        // Handle Lam-Alef ligatures
        if (cur == 0x0644 && i + 1 < cps.size()) {
            uint32_t nxt = cps[i + 1];
            uint16_t iso = 0, fin = 0;
            if (nxt == 0x0622)      { iso = 0xFEF5; fin = 0xFEF6; }
            else if (nxt == 0x0623) { iso = 0xFEF7; fin = 0xFEF8; }
            else if (nxt == 0x0625) { iso = 0xFEF9; fin = 0xFEFA; }
            else if (nxt == 0x0627) { iso = 0xFEFB; fin = 0xFEFC; }
            if (iso != 0) {
                bool prevConn = false;
                if (i > 0) {
                    GlyphForms pf{};
                    if (LookupArabicForms(cps[i - 1], pf) && pf.connectsNext) prevConn = true;
                }
                shaped.push_back(prevConn ? fin : iso);
                ++i;
                continue;
            }
        }

        GlyphForms gf{};
        if (!LookupArabicForms(cur, gf)) {
            shaped.push_back(cur);
            continue;
        }

        bool prevConn = false;
        if (i > 0) {
            GlyphForms pf{};
            if (LookupArabicForms(cps[i - 1], pf) && pf.connectsNext && gf.connectsPrev) {
                prevConn = true;
            }
        }

        bool nextConn = false;
        if (i + 1 < cps.size()) {
            GlyphForms nf{};
            if (LookupArabicForms(cps[i + 1], nf) && gf.connectsNext && nf.connectsPrev) {
                nextConn = true;
            }
        }

        if (prevConn && nextConn)      shaped.push_back(gf.medialForm);
        else if (prevConn)             shaped.push_back(gf.finalForm);
        else if (nextConn)             shaped.push_back(gf.initialForm);
        else                           shaped.push_back(gf.isolated);
    }

    // Visual RTL reordering for runs containing Arabic characters (preserving spaces between Arabic words)
    std::vector<uint32_t> visual;
    visual.reserve(shaped.size());

    size_t n = shaped.size();
    size_t idx = 0;
    bool hasAnyArabic = false;
    for (uint32_t c : shaped) {
        if (IsArabicChar(c)) { hasAnyArabic = true; break; }
    }

    if (!hasAnyArabic) {
        std::string out;
        for (uint32_t c : shaped) EncodeUtf8(c, out);
        return out;
    }

    // Reverse whole Arabic-dominant line while keeping embedded Latin/number tokens LTR
    std::vector<uint32_t> rev(shaped.rbegin(), shaped.rend());
    while (idx < rev.size()) {
        uint32_t c = rev[idx];
        bool isLtrToken = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == ':' || c == '-' || c == '%' || c == '/';
        if (!isLtrToken) {
            if (c == '(') c = ')';
            else if (c == ')') c = '(';
            else if (c == '[') c = ']';
            else if (c == ']') c = '[';
            visual.push_back(c);
            ++idx;
            continue;
        }
        size_t end = idx;
        while (end < rev.size()) {
            uint32_t t = rev[end];
            if ((t >= 'A' && t <= 'Z') || (t >= 'a' && t <= 'z') || (t >= '0' && t <= '9') ||
                t == '.' || t == ':' || t == '-' || t == '%' || t == '/' || t == '_') {
                ++end;
            } else {
                break;
            }
        }
        for (size_t j = end; j > idx; --j) {
            visual.push_back(rev[j - 1]);
        }
        idx = end;
    }

    std::string out;
    out.reserve(visual.size() * 2);
    for (uint32_t c : visual) EncodeUtf8(c, out);
    return out;
}

// Returns localized string (with cached shaping per call site via thread_local ring or direct lookup)
inline const char* Tr(const char* en, const char* arEg) {
    if (ModRuntime::g_config.language != 1) return en;
    static thread_local std::string slots[128];
    static thread_local int slotIdx = 0;
    int idx = slotIdx;
    slotIdx = (slotIdx + 1) & 127;
    slots[idx] = ShapeAndReorderArabic(arEg);
    return slots[idx].c_str();
}

} // namespace ArabicUI
