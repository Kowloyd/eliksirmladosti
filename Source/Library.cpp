#include "Library.h"
#include "Factory.h"

juce::File Library::dir (Kind k)
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("LXR-X").getChildFile (k == Kits ? "Kits" : k == Patterns ? "Patterns" : "Projects");
}
std::vector<Library::Item> Library::list (Kind k) const
{
    std::vector<Item> r;
    if (k == Kits)     for (size_t i = 0; i < lxr::factoryKits.size(); ++i)     r.push_back ({ lxr::factoryKits[i].name, lxr::factoryKits[i].cat, (int) i, {} });
    if (k == Patterns) for (size_t i = 0; i < lxr::factoryPatterns.size(); ++i) r.push_back ({ lxr::factoryPatterns[i].name, lxr::factoryPatterns[i].cat, (int) i, {} });
    auto files = dir (k).findChildFiles (juce::File::findFiles, false, "*" + ext (k)); files.sort();
    for (auto& f : files) { juce::String cat = "User"; if (auto x = juce::parseXML (f)) cat = x->getStringAttribute ("category", "User"); r.push_back ({ f.getFileNameWithoutExtension(), cat, -1, f }); }
    return r;
}
juce::File Library::save (Kind k, const juce::String& name, const juce::String& cat, juce::XmlElement& x) const
{
    if (! dir (k).createDirectory()) return {};
    auto f = fileFor (k, name); x.setAttribute ("name", name); x.setAttribute ("category", cat);
    return x.writeTo (f) ? f : juce::File();             // writeTo pise preko privremenog fajla
}
