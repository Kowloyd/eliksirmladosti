// Originalni fabricki kitovi i paterni (nisu kopirani sa hardvera).
#pragma once
#include <functional>
#include <string>
#include <vector>
#include <sstream>
#include <cstdlib>

namespace lxr
{
struct Pattern;
struct FactoryKit { const char *name, *cat; const char* voice[6]; const char* global; };
struct FactoryPattern { const char *name, *cat; const char* trk[7]; };
extern const std::vector<FactoryKit> factoryKits;
extern const std::vector<FactoryPattern> factoryPatterns;
const char* initRecipe (int voice);
// Ne zavisi od locale-a (neki hostovi ukljuce decimalni zarez, pa bi atof procitao 0.6 kao 0)
inline float parseNum (const char* s)
{
    bool neg = *s == '-'; if (neg) ++s; double v = 0, f = .1;
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    if (*s == '.') for (++s; *s >= '0' && *s <= '9'; f *= .1) v += (*s++ - '0') * f;
    return (float) (neg ? -v : v);
}
template <class F> void parseRecipe (const char* txt, F&& f)
{
    std::istringstream is (txt); std::string tok;
    while (is >> tok) { auto e = tok.find ('='); if (e != std::string::npos) f (tok.substr (0, e), parseNum (tok.c_str() + e + 1)); }
}
void kitToNorm (const FactoryKit&, float* norm);     // popunjava sve kit parametre
void loadFactoryPattern (const FactoryPattern&, Pattern&);
}
