/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The player's own kits: one small file each, in Documents/swtdr34mz/BADUMTSSS/Presets (they stay through every update). VOLUME, PROMILLE and the outputs are not part of a kit. */
#pragma once
#include "PluginProcessor.h"
#include "SwtdFolder.h"

namespace userpresets {
inline juce::File folder() { return swtd::folder::of("BADUMTSSS").getChildFile("Presets"); }
inline juce::File file(const juce::String &name) { return folder().getChildFile(name + ".badumtsss"); }
inline juce::StringArray names() { juce::StringArray n; for (auto &f : folder().findChildFiles(juce::File::findFiles, false, "*.badumtsss")) n.add(f.getFileNameWithoutExtension()); n.sortNatural(); return n; }
/* returns the name it was kept under, empty if it could not be written; over = this one may be replaced */
inline juce::String save(BadumtsssProcessor &p, juce::String name, const juce::String &over)
{
    name = juce::File::createLegalFileName(name.trim()).trim().substring(0, 20).trimCharactersAtEnd(". ").toUpperCase(); if (name.isEmpty()) return {}; for (auto &k : bd::KITS) if (name == k.name) name << " 2";
    juce::String n = name; for (int i = 2; n != over && file(n).exists(); i++) n = name + " " + juce::String(i);
    juce::XmlElement x("BADUMTSSS"); x.setAttribute("format", 1); for (int i = 0; i < bdp::NPARAM; i++) if (bdp::ofTheSound(i)) x.setAttribute(bdp::def(i).id, (double)p.value(i));
    if (!folder().createDirectory() || !x.writeTo(file(n))) return {}; p.setUserName(n); return n;
}
inline bool load(BadumtsssProcessor &p, const juce::String &name)
{
    const auto x = juce::parseXML(file(name)); if (x == nullptr || !x->hasTagName("BADUMTSSS")) return false;
    for (int i = 0; i < bdp::NPARAM; i++) if (bdp::ofTheSound(i)) { const auto d = bdp::def(i); double v = x->getDoubleAttribute(d.id, d.def); if (!std::isfinite(v)) v = d.def; p.put(i, juce::jlimit(d.lo, d.hi, (float)v)); }
    p.setUserName(name); return true;
}
}
