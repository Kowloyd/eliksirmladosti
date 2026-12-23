// Biblioteka na disku: Dokumenti/LXR-X/{Kits,Patterns,Projects}  (citljiv XML)
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct Library
{
    enum Kind { Kits, Patterns, Projects };
    struct Item { juce::String name, category; int factory = -1; juce::File file; };
    static juce::String ext (Kind k) { return k == Kits ? ".lxrkit" : k == Patterns ? ".lxrpat" : ".lxrproj"; }
    static juce::File dir (Kind);
    std::vector<Item> list (Kind) const;                      // fabricki + korisnicki
    juce::File save (Kind, const juce::String& name, const juce::String& category, juce::XmlElement&) const;   // {} ako ne uspije
    static std::unique_ptr<juce::XmlElement> load (const juce::File& f) { return juce::parseXML (f); }
    static juce::File fileFor (Kind k, const juce::String& name) { return dir (k).getChildFile (juce::File::createLegalFileName (name) + ext (k)); }
};
