#include "PluginProcessor.h"
#include "ui/PluginEditor.h"
using namespace tw;

static juce::String textFor (int p, float v)
{
    const auto& d = paramDefs[p]; const juce::String u (d.unit);
    if (d.kind == Kind::Bool) return v > 0.5f ? "On" : "Off";
    if (d.kind == Kind::Choice) return juce::StringArray::fromTokens (d.choices, "|", "")[(int) v];
    if (p == aTable || p == bTable) return factory::tableName ((int) v);
    if (u == "%") return juce::String (juce::roundToInt (v * 100)) + " %";
    if (u == "pan") { const int c = juce::roundToInt (v * 100); return c == 0 ? "C" : c < 0 ? juce::String (-c) + " L" : juce::String (c) + " R"; }
    if (u == "s") return v < 1 ? juce::String (v * 1000, v < 0.1f ? 1 : 0) + " ms" : juce::String (v, 2) + " s";
    if (u == "Hz") return v >= 1000 ? juce::String (v / 1000, 2) + " kHz" : juce::String (v, v < 10 ? 2 : 0) + " Hz";
    if (d.kind == Kind::Int) return juce::String ((int) v) + (u.isEmpty() ? "" : " " + u);
    return juce::String (v, 1) + (u.isEmpty() ? "" : " " + u);
}
static float parseFor (int p, const juce::String& t)
{
    const auto& d = paramDefs[p]; const juce::String u (d.unit), s = t.trim().toLowerCase();
    if (d.kind == Kind::Bool) return s == "on" || s.getIntValue() > 0 ? 1.0f : 0.0f;
    if (d.kind == Kind::Choice) { const int i = juce::StringArray::fromTokens (d.choices, "|", "").indexOf (t.trim(), true); return i >= 0 ? (float) i : d.def; }
    if (p == aTable || p == bTable) { for (int i = 0; i < factory::numTables(); ++i) if (t.trim().equalsIgnoreCase (factory::tableName (i))) return (float) i; }
    float v = s.getFloatValue();
    if (u == "%") v *= 0.01f;
    if (u == "pan") v *= s.contains ("l") ? -0.01f : 0.01f;
    if (u == "s" && s.contains ("ms")) v *= 0.001f;
    if (u == "Hz" && s.contains ("k")) v *= 1000.0f;
    return v;
}

juce::AudioProcessorValueTreeState::ParameterLayout TidewireProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NumParams; ++p)
    {
        const auto& d = paramDefs[p];
        juce::NormalisableRange<float> range (d.min, d.max,
            [p] (float, float, float n) { return fromNorm (p, n); },
            [p] (float, float, float v) { return toNorm (p, v); },
            [p] (float a, float b, float v) { v = juce::jlimit (a, b, v); return paramDefs[p].kind == Kind::Float ? v : std::round (v); });
        l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID (d.id, 1), d.name, range, d.def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([p] (float v, int) { return textFor (p, v); })
                .withValueFromStringFunction ([p] (const juce::String& t) { return parseFor (p, t); })));
    }
    return l;
}

TidewireProcessor::TidewireProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", layout())
{
    for (int p = 0; p < NumParams; ++p) { raw[(size_t) p] = params.getRawParameterValue (paramDefs[p].id); handles[(size_t) p] = params.getParameter (paramDefs[p].id); }
    refreshTables();
    startTimerHz (20);
}

void TidewireProcessor::prepareToPlay (double sr, int) { refreshTables(); engine.prepare (sr); }

void TidewireProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = b.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, n, true);
    {
        const auto r = uiMidi.read (uiMidi.getNumReady());
        r.forEach ([&] (int i) { midi.addEvent (uiMidiData[(size_t) i].data(), 3, 0); });
    }
    HostInfo h;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        h.bpm = juce::jlimit (20.0, 999.0, pos->getBpm().orFallback (120.0));
        h.ppq = pos->getPpqPosition().orFallback (0.0);
        h.playing = pos->getIsPlaying();
    }
    float v[NumParams];
    for (int p = 0; p < NumParams; ++p) v[p] = raw[(size_t) p]->load (std::memory_order_relaxed);
    engine.process (v, h, midi, b.getWritePointer (0), b.getWritePointer (1), n);
    midi.clear();
}

void TidewireProcessor::postMidi (const juce::MidiMessage& m)
{
    if (m.getRawDataSize() != 3) return; // wheels, controllers and notes are all three bytes
    const auto w = uiMidi.write (1);     // full only when no audio is running: the message is dropped
    w.forEach ([&] (int i) { std::copy_n (m.getRawData(), 3, uiMidiData[(size_t) i].begin()); });
}

void TidewireProcessor::setValue (int p, float v)
{
    auto* h = param (p);
    h->beginChangeGesture(); h->setValueNotifyingHost (toNorm (p, v)); h->endChangeGesture();
}

void TidewireProcessor::refreshTables()
{
    for (int o = 0; o < numOscs; ++o)
    {
        const int want = juce::jlimit (0, factory::numTables() - 1, (int) value (oscParam (o, aTable)));
        if (want == loadedTable[(size_t) o]) continue;
        const bool first = loadedTable[(size_t) o] < 0;
        loadedTable[(size_t) o] = want;
        if (! first) user[(size_t) o] = {}; // moving the table control leaves the user's own table
        engine.setTable (o, factory::table (want));
        patchChanged.sendChangeMessage();
    }
}
juce::String TidewireProcessor::tableName (int o) const { auto t = table (o); return t != nullptr ? juce::String (t->name) : juce::String(); }

void TidewireProcessor::pickFactoryTable (int o, int index)
{
    user[(size_t) o] = {};
    setValue (oscParam (o, aTable), (float) index);
    loadedTable[(size_t) o] = -1;
    refreshTables();
}

bool TidewireProcessor::loadUserTable (int o, const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples < 16) return false;
    const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, Wavetable::frameSize * Wavetable::maxFrames);
    juce::AudioBuffer<float> b ((int) r->numChannels, n);
    r->read (&b, 0, n, 0, true, true);
    UserTable u { f.getFileNameWithoutExtension(), std::vector<float> (b.getReadPointer (0), b.getReadPointer (0) + n), 0 };
    engine.setTable (o, Wavetable::fromAudio (u.name.toStdString(), u.audio.data(), n, 0));
    user[(size_t) o] = std::move (u);
    patchChanged.sendChangeMessage();
    return true;
}

void TidewireProcessor::setUserFrames (int o, const juce::String& name, const std::vector<std::vector<float>>& frames)
{
    UserTable u { name, {}, Wavetable::frameSize };
    for (size_t f = 0; f < frames.size() && f < (size_t) Wavetable::maxFrames; ++f)
        for (size_t i = 0; i < (size_t) Wavetable::frameSize; ++i) u.audio.push_back (i < frames[f].size() ? juce::jlimit (-1.0f, 1.0f, frames[f][i]) : 0.0f);
    if (u.audio.empty()) return;
    engine.setTable (o, Wavetable::fromAudio (name.toStdString(), u.audio.data(), (int) u.audio.size(), u.frameLen));
    user[(size_t) o] = std::move (u);
    patchChanged.sendChangeMessage();
}

std::unique_ptr<juce::XmlElement> TidewireProcessor::toXml()
{
    auto x = std::make_unique<juce::XmlElement> ("TIDEWIRE");
    x->setAttribute ("version", 1); x->setAttribute ("preset", presetName); x->setAttribute ("presetIndex", presetIndex);
    for (int i = 0; i < 4; ++i) x->setAttribute ("macroName" + juce::String (i + 1), macroNames[i]);
    juce::StringArray order; for (int f : patch.fxOrder.get()) order.add (juce::String (f));
    x->setAttribute ("fxOrder", order.joinIntoString (" "));
    auto* ps = x->createNewChildElement ("PARAMS");
    for (int p = 0; p < NumParams; ++p) ps->setAttribute (paramDefs[p].id, (double) value (p));
    for (auto& m : patch.mods) if (m.used())
    {
        auto* e = x->createNewChildElement ("MOD");
        e->setAttribute ("src", m.src.load()); e->setAttribute ("dst", paramDefs[m.dst.load()].id);
        e->setAttribute ("amount", (double) m.amount.load()); e->setAttribute ("bipolar", m.bipolar.load() ? 1 : 0); e->setAttribute ("aux", m.aux.load());
    }
    for (int l = 0; l < numLfos; ++l)
    {
        juce::StringArray t; for (auto& pt : patch.lfos[(size_t) l].points()) { t.add (juce::String (pt.x, 5)); t.add (juce::String (pt.y, 5)); t.add (juce::String (pt.curve, 5)); }
        auto* e = x->createNewChildElement ("LFO"); e->setAttribute ("index", l); e->setAttribute ("points", t.joinIntoString (" "));
    }
    for (int o = 0; o < numOscs; ++o) if (hasUserTable (o))
    {
        // The audio travels inside the project, 16-bit, so it opens on a machine without the original file.
        const auto& u = user[(size_t) o];
        juce::MemoryBlock mb (u.audio.size() * 2);
        auto* d = static_cast<juce::int16*> (mb.getData());
        for (size_t i = 0; i < u.audio.size(); ++i) d[i] = (juce::int16) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, u.audio[i]) * 32767.0f);
        auto* e = x->createNewChildElement ("TABLE"); e->setAttribute ("osc", o); e->setAttribute ("name", u.name); e->setAttribute ("frameLen", u.frameLen); e->addTextElement (mb.toBase64Encoding());
    }
    return x;
}

bool TidewireProcessor::fromXml (const juce::XmlElement& x)
{
    if (! x.hasTagName ("TIDEWIRE")) return false;
    auto* ps = x.getChildByName ("PARAMS");
    for (int p = 0; p < NumParams; ++p)
        param (p)->setValueNotifyingHost (toNorm (p, ps != nullptr ? (float) ps->getDoubleAttribute (paramDefs[p].id, paramDefs[p].def) : paramDefs[p].def));
    patch.reset();
    for (auto* e : x.getChildWithTagNameIterator ("MOD"))
        for (int p = 0; p < NumParams; ++p)
            if (e->getStringAttribute ("dst") == paramDefs[p].id)
                if (const int i = patch.connect (e->getIntAttribute ("src"), p, juce::jlimit (-1.0f, 1.0f, (float) e->getDoubleAttribute ("amount")), e->getIntAttribute ("bipolar") != 0); i >= 0)
                    patch.mods[(size_t) i].aux = juce::jlimit (0, (int) NumModSrcs - 1, e->getIntAttribute ("aux"));
    if (const auto t = juce::StringArray::fromTokens (x.getStringAttribute ("fxOrder"), " ", ""); t.size() == NumFx)
    { FxOrder::Order o; for (int i = 0; i < NumFx; ++i) o[(size_t) i] = t[i].getIntValue(); patch.fxOrder.set (o); }
    for (auto* e : x.getChildWithTagNameIterator ("LFO"))
    {
        const auto t = juce::StringArray::fromTokens (e->getStringAttribute ("points"), " ", "");
        std::vector<LfoPoint> pts;
        for (int i = 0; i + 2 < t.size(); i += 3) pts.push_back ({ juce::jlimit (0.0f, 1.0f, t[i].getFloatValue()), juce::jlimit (0.0f, 1.0f, t[i + 1].getFloatValue()), juce::jlimit (-1.0f, 1.0f, t[i + 2].getFloatValue()) });
        const int l = e->getIntAttribute ("index", -1);
        if (l >= 0 && l < numLfos) patch.lfos[(size_t) l].setPoints (std::move (pts));
    }
    user = {}; loadedTable = { -1, -1 };
    refreshTables();
    for (auto* e : x.getChildWithTagNameIterator ("TABLE"))
    {
        const int o = e->getIntAttribute ("osc", -1); juce::MemoryBlock mb;
        if (o < 0 || o >= numOscs || ! mb.fromBase64Encoding (e->getAllSubText()) || mb.getSize() < 32) continue;
        UserTable u; u.name = e->getStringAttribute ("name"); u.frameLen = juce::jlimit (0, 1 << 16, e->getIntAttribute ("frameLen")); u.audio.resize (juce::jmin (mb.getSize() / 2, (size_t) (Wavetable::frameSize * Wavetable::maxFrames)));
        auto* d = static_cast<const juce::int16*> (mb.getData());
        for (size_t i = 0; i < u.audio.size(); ++i) u.audio[i] = (float) d[i] / 32767.0f;
        engine.setTable (o, Wavetable::fromAudio (u.name.toStdString(), u.audio.data(), (int) u.audio.size(), u.frameLen));
        user[(size_t) o] = std::move (u);
    }
    presetName = x.getStringAttribute ("preset", "Init"); presetIndex = x.getIntAttribute ("presetIndex", -1);
    for (int i = 0; i < 4; ++i) macroNames.set (i, x.getStringAttribute ("macroName" + juce::String (i + 1), "Macro " + juce::String (i + 1)));
    patchChanged.sendChangeMessage();
    return true;
}

void TidewireProcessor::getStateInformation (juce::MemoryBlock& mb) { copyXmlToBinary (*toXml(), mb); }
void TidewireProcessor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) fromXml (*x); }

void TidewireProcessor::loadPreset (int index)
{
    const auto& all = factoryPresets();
    index = juce::jlimit (0, (int) all.size() - 1, index);
    const auto& pr = all[(size_t) index];
    std::array<float, NumParams> v; for (int p = 0; p < NumParams; ++p) v[(size_t) p] = paramDefs[p].def;
    for (auto& [p, x] : pr.values) v[(size_t) p] = x;
    for (int p = 0; p < NumParams; ++p) param (p)->setValueNotifyingHost (toNorm (p, v[(size_t) p]));
    patch.reset();
    for (auto& m : pr.mods) if (const int i = patch.connect (m.src, m.dst, m.amount, m.bipolar); i >= 0) patch.mods[(size_t) i].aux = m.aux;
    if (pr.fxOrder.size() == NumFx) { FxOrder::Order o; std::copy (pr.fxOrder.begin(), pr.fxOrder.end(), o.begin()); patch.fxOrder.set (o); }
    for (auto& l : pr.lfos) patch.lfos[(size_t) l.lfo].setPoints (l.points);
    user = {}; loadedTable = { -1, -1 };
    refreshTables();
    presetName = pr.name; presetIndex = index;
    for (int i = 0; i < 4; ++i) macroNames.set (i, i < (int) pr.macroNames.size() ? juce::String (pr.macroNames[(size_t) i]) : "Macro " + juce::String (i + 1));
    patchChanged.sendChangeMessage();
}
juce::File TidewireProcessor::userPresetFolder() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Tidewire/Presets"); }
bool TidewireProcessor::savePresetFile (const juce::File& f)
{
    presetName = f.getFileNameWithoutExtension(); presetIndex = -1;
    f.getParentDirectory().createDirectory();
    const bool ok = toXml()->writeTo (f);
    patchChanged.sendChangeMessage();
    return ok;
}
bool TidewireProcessor::loadPresetFile (const juce::File& f)
{
    auto x = juce::parseXML (f);
    if (x == nullptr || ! fromXml (*x)) return false;
    presetName = f.getFileNameWithoutExtension(); presetIndex = -1;
    patchChanged.sendChangeMessage();
    return true;
}

juce::AudioProcessorEditor* TidewireProcessor::createEditor() { return new TidewireEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TidewireProcessor(); }
