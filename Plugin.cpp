#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "BinaryData.h"
#include "Presets.h"
using APVTS = juce::AudioProcessorValueTreeState;

// page, id, name, min, max, default, choices
struct Def { int page; const char* id; const char* name; float lo, hi, def; const char* choices; };
static const Def defs[] = {
 {2,"wave","Wave",0,3,0,"Saw,Square,Triangle,Sine"}, {2,"oct","Octave",-2,2,0}, {2,"det","Detune ct",0,50,9}, {2,"sub","Sub",0,1,0.3f}, {2,"noise","Noise",0,1,0},
 {3,"ftype","Filter type",0,2,0,"Lowpass,Highpass,Bandpass"}, {3,"cut","Cutoff Hz",40,16000,2400}, {3,"res","Resonance",0.5f,12,1}, {3,"fenv","Env octaves",0,5,2},
 {4,"a","Attack s",0.002f,3,0.01f}, {4,"d","Decay s",0.01f,3,0.4f}, {4,"s","Sustain",0,1,0.7f}, {4,"r","Release s",0.01f,5,0.4f},
 {5,"rate","LFO Hz",0.05f,20,5}, {5,"lcut","LFO to cutoff (oct)",0,4,0},
 {6,"tune","Tune semis",-12,12,0}, {6,"vib","Vibrato ct",0,100,4},
 {11,"uni","Unison",1,7,3}, {11,"spread","Spread",0,1,0.6f},
 {12,"vsens","Velocity amount",0,1,0.6f},
 {14,"cho","Chorus",0,1,0.2f}, {14,"dtime","Delay s",0.05f,1,0.33f}, {14,"dfb","Feedback",0,0.85f,0.35f}, {14,"dmix","Delay mix",0,1,0.18f}, {14,"rmix","Reverb mix",0,1,0.25f}, {14,"rsize","Reverb size",0,1,0.6f},
 {16,"thr","Threshold dB",-48,0,-14}, {16,"ratio","Ratio",1,20,4},
 {2,"fm","FM amount",0,1,0}, {2,"fmr","FM ratio",0.5f,14,2}, {6,"penv","Pitch env semis",-48,48,0}, {6,"pdec","Pitch env time",0.01f,3,0.1f},
 {10,"pluck","Pluck string",0,1,0},
 {12,"arp","Arpeggiator",0,3,0,"Off,Up,Down,Random"}, {12,"gate","Trance gate",0,3,0,"Off,Gate 1,Gate 2,Offbeat"}, {12,"drum","Drum loop",0,4,0,"Off,House,Trap,Breaks,Rock"},
 {13,"l2","Layer 2 level",0,1,0}, {13,"l2semi","Layer 2 semis",-24,24,0}, {13,"wave2","Layer 2 wave",0,3,3,"Saw,Square,Triangle,Sine"}, {13,"split","Split note (0 off)",0,96,0},
 {19,"fx","FX amount",0,1,1},
 {19,"vol","Master volume",0,1,0.6f}
};

static APVTS::ParameterLayout layout()
{
    APVTS::ParameterLayout l;
    for (auto& d : defs)
    {
        juce::ParameterID pid { d.id, 1 };
        if (d.choices != nullptr)
            l.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, juce::StringArray::fromTokens (d.choices, ",", ""), (int) d.def));
        else
        {
            const bool whole = juce::String (d.id) == "oct" || juce::String (d.id) == "uni" || juce::String (d.id) == "split" || juce::String (d.id) == "l2semi";
            juce::NormalisableRange<float> range (d.lo, d.hi, whole ? 1.0f : 0.0f);
            if (juce::String (d.id) == "cut") range.setSkewForCentre (1000.0f);
            l.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, range, d.def));
        }
    }
    return l;
}

struct Sound : juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

struct Voice : juce::SynthesiserVoice
{
    explicit Voice (APVTS& s) : state (s) {}
    float v (const char* id) const { return state.getRawParameterValue (id)->load(); }
    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<Sound*> (s) != nullptr; }

    void startNote (int n, float vel, juce::SynthesiserSound*, int wheel) override
    {
        note = n; velocity = vel; lfo = 0.0; pe = 1.0; modPhase = 0.0; p2 = 0.0;
        period = juce::jlimit (2, 8191, juce::roundToInt (getSampleRate() / juce::MidiMessage::getMidiNoteInHertz (juce::jlimit (0, 127, n + 12 * juce::roundToInt (v ("oct"))))));
        for (int i = 0; i < period; ++i) ks[(size_t) i] = random.nextFloat() * 2.0f - 1.0f;
        ksPos = 0;
        pitchWheelMoved (wheel);
        for (auto& p : phase) p = random.nextDouble();
        subPhase = 0.0;
        juce::dsp::ProcessSpec spec { getSampleRate(), 512, 2 };
        filter.prepare (spec);
        filter.reset();
        env.setSampleRate (getSampleRate());
        env.reset();
        env.setParameters ({ v ("a"), v ("d"), v ("s"), v ("r") });
        env.noteOn();
    }
    void stopNote (float, bool tail) override
    {
        if (tail) env.noteOff();
        else { env.reset(); clearCurrentNote(); }
    }
    void pitchWheelMoved (int w) override { bend = (float) (w - 8192) / 4096.0f; }
    void controllerMoved (int, int) override {}

    static double blep (double t, double dt)
    {
        if (t < dt)       { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }
    static float osc (int type, double t, double dt)
    {
        if (type == 0) return (float) (2.0 * t - 1.0 - blep (t, dt));
        if (type == 1) return (float) ((t < 0.5 ? 1.0 : -1.0) + blep (t, dt) - blep (std::fmod (t + 0.5, 1.0), dt));
        if (type == 2) return (float) (1.0 - 4.0 * std::abs (t - 0.5));
        return (float) std::sin (t * juce::MathConstants<double>::twoPi);
    }

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isVoiceActive()) return;
        const double sr = getSampleRate();
        const int wave = (int) v ("wave"), uni = juce::roundToInt (v ("uni"));
        const float det = v ("det"), spread = v ("spread"), sub = v ("sub"), noise = v ("noise");
        const float cut = v ("cut"), fenv = v ("fenv"), lcut = v ("lcut"), vib = v ("vib");
        const float amp = 0.25f * (1.0f - v ("vsens") + v ("vsens") * velocity);
        const double semis = note + v ("tune") + bend + 12.0 * juce::roundToInt (v ("oct"));
        const double lfoStep = v ("rate") / sr;
        const float fm = v ("fm"), pluck = v ("pluck"), penv = v ("penv"), l2 = v ("l2");
        const double fmr = v ("fmr"), peMul = std::exp (-1.0 / (v ("pdec") * sr));
        const int w2 = (int) v ("wave2"), split = juce::roundToInt (v ("split"));
        const double l2Ratio = std::pow (2.0, v ("l2semi") / 12.0);
        const bool lower = split > 0 && note < split, upper = split > 0 && note >= split;
        using Type = juce::dsp::StateVariableTPTFilterType;
        const int ft = (int) v ("ftype");
        filter.setType (ft == 0 ? Type::lowpass : ft == 1 ? Type::highpass : Type::bandpass);
        filter.setResonance (v ("res"));

        for (int i = start; i < start + num; ++i)
        {
            const float e = env.getNextSample();
            const float wob = (float) std::sin (lfo * juce::MathConstants<double>::twoPi);
            lfo = std::fmod (lfo + lfoStep, 1.0);
            const double base = 440.0 * std::pow (2.0, (semis + penv * pe + wob * vib / 100.0 - 69.0) / 12.0);
            pe *= peMul;
            float left = 0.0f, right = 0.0f;
            for (int u = 0; u < uni; ++u)
            {
                const float off = uni > 1 ? 2.0f * (float) u / (float) (uni - 1) - 1.0f : 0.0f;
                const double dt = base * std::pow (2.0, off * det / 1200.0) / sr;
                const double fmWave = std::sin (juce::MathConstants<double>::twoPi * (phase[u] + fm * (0.3 + 0.7 * e) * std::sin (juce::MathConstants<double>::twoPi * modPhase)));
                const float s = (fm > 0.0f ? (float) fmWave : osc (wave, phase[u], dt)) / std::sqrt ((float) uni);
                phase[u] = std::fmod (phase[u] + dt, 1.0);
                left  += s * (1.0f - juce::jmax (0.0f, off * spread));
                right += s * (1.0f + juce::jmin (0.0f, off * spread));
            }
            modPhase = std::fmod (modPhase + base * fmr / sr, 1.0);
            float extra = sub * osc (3, subPhase, 0.0) + noise * 0.5f * (random.nextFloat() * 2.0f - 1.0f);
            if (pluck > 0.0f)
            {
                const float y = ks[(size_t) ksPos];
                ks[(size_t) ksPos] = 0.498f * (y + ks[(size_t) ((ksPos + 1) % period)]);
                ksPos = (ksPos + 1) % period;
                left = left * (1.0f - pluck) + y * pluck;
                right = right * (1.0f - pluck) + y * pluck;
            }
            const float layer = l2 * osc (w2, p2, base * l2Ratio / sr);
            p2 = std::fmod (p2 + base * l2Ratio / sr, 1.0);
            if (lower) { left = right = 0.0f; }
            if (! upper) extra += layer;
            subPhase = std::fmod (subPhase + base * 0.5 / sr, 1.0);
            const float hz = cut * std::pow (2.0f, fenv * e + lcut * wob);
            filter.setCutoffFrequency (juce::jlimit (20.0f, (float) (sr * 0.45), hz));
            out.addSample (0, i, filter.processSample (0, left + extra) * e * amp);
            out.addSample (1, i, filter.processSample (1, right + extra) * e * amp);
            if (! env.isActive()) { clearCurrentNote(); break; }
        }
    }

    APVTS& state;
    juce::Random random;
    juce::ADSR env;
    juce::dsp::StateVariableTPTFilter<float> filter;
    double phase[7] {}, subPhase = 0.0, lfo = 0.0;
    int note = 60;
    float velocity = 0.8f, bend = 0.0f;
    double pe = 0.0, modPhase = 0.0, p2 = 0.0;
    std::array<float, 8192> ks {};
    int period = 100, ksPos = 0;
};

class Processor : public juce::AudioProcessor
{
public:
    Processor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
                  state (*this, nullptr, "SPACEJAM", layout())
    {
        synth.addSound (new Sound());
        for (int i = 0; i < 16; ++i) synth.addVoice (new Voice (state));
    }
    APVTS state;
    juce::MidiKeyboardState keys;

    float v (const char* id) const { return state.getRawParameterValue (id)->load(); }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void prepareToPlay (double sr, int block) override
    {
        rate = sr;
        synth.setCurrentPlaybackSampleRate (sr);
        juce::dsp::ProcessSpec spec { sr, (juce::uint32) block, 2 };
        chorus.prepare (spec);
        comp.prepare (spec);
        delay.setMaximumDelayInSamples ((int) (sr * 1.1));
        delay.prepare (spec);
        reverb.setSampleRate (sr);
        reverb.reset();
        dry.setSize (2, block);
    }
    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        const int n = b.getNumSamples();
        b.clear();
        keys.processNextMidiBuffer (midi, 0, n, true);
        runClock (b, midi);
        dry.makeCopyOf (b, true);

        juce::dsp::AudioBlock<float> block (b);
        juce::dsp::ProcessContextReplacing<float> ctx (block);
        chorus.setRate (0.8f); chorus.setDepth (0.3f); chorus.setCentreDelay (12.0f); chorus.setFeedback (0.0f);
        chorus.setMix (v ("cho") * 0.5f);
        chorus.process (ctx);

        const float time = v ("dtime") * (float) rate, fb = v ("dfb"), mix = v ("dmix");
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* x = b.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
            {
                const float d = delay.popSample (ch, time);
                delay.pushSample (ch, x[i] + d * fb);
                x[i] += d * mix;
            }
        }
        juce::Reverb::Parameters rp;
        rp.roomSize = v ("rsize");
        rp.wetLevel = v ("rmix") * 0.5f;
        rp.dryLevel = 0.7f;
        reverb.setParameters (rp);
        reverb.processStereo (b.getWritePointer (0), b.getWritePointer (1), n);

        // FX Amount blends only chorus, delay and reverb over the untouched synth sound
        const float amount = v ("fx");
        b.applyGain (amount);
        for (int ch = 0; ch < 2; ++ch) b.addFrom (ch, 0, dry, ch, 0, n, 1.0f - amount);

        comp.setThreshold (v ("thr")); comp.setRatio (v ("ratio"));
        comp.setAttack (5.0f); comp.setRelease (200.0f);
        comp.process (ctx);
        b.applyGain (v ("vol"));
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                  { return true; }
    const juce::String getName() const override      { return "SPACE JAM"; }
    bool acceptsMidi() const override                { return true; }
    bool producesMidi() const override               { return false; }
    double getTailLengthSeconds() const override     { return 6.0; }
    int getNumPrograms() override                    { return 1; }
    int getCurrentProgram() override                 { return 0; }
    void setCurrentProgram (int) override            {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& m) override
    {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, m);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
                state.replaceState (juce::ValueTree::fromXml (*xml));
    }

    void loadPreset (const juce::String& category, const juce::String& name)
    {
        for (auto& line : juce::StringArray::fromLines (presetBank))
        {
            auto f = juce::StringArray::fromTokens (line, "|", "");
            if (f.size() < 3 || f[0] != category) continue;
            for (int i = 2; i < f.size(); ++i)
            {
                if (f[i].upToFirstOccurrenceOf ("~", false, false) != name) continue;
                for (auto& d : defs)
                    if (juce::String (d.id) != "fx")
                        if (auto* p = state.getParameter (d.id)) p->setValueNotifyingHost (p->getDefaultValue());
                auto set = f[1] + " " + f[i].fromFirstOccurrenceOf ("~", false, false);
                for (auto& kv : juce::StringArray::fromTokens (set, " ", ""))
                    if (auto* p = state.getParameter (kv.upToFirstOccurrenceOf ("=", false, false)))
                        p->setValueNotifyingHost (p->convertTo0to1 (kv.fromFirstOccurrenceOf ("=", false, false).getFloatValue()));
                state.state.setProperty ("preset", name, nullptr);
                return;
            }
        }
    }

private:
    // Tempo-synced 16th clock drives the arpeggiator, drum loops and trance gate
    void runClock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
    {
        double bpm = 120.0;
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition())
                if (auto t = pos->getBpm()) bpm = *t;
        const double stepLen = rate * 15.0 / juce::jmax (20.0, bpm);
        const int arp = (int) v ("arp"), drum = (int) v ("drum"), gate = (int) v ("gate");
        const int mode = drum > 0 ? 2 : arp > 0 ? 1 : 0;
        juce::MidiBuffer out;
        if (mode != lastMode) { synth.allNotesOff (0, true); lastMode = mode; playing = -1; }
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn())
            {
                if (held.isEmpty()) { clock = 0.0; step = -1; }
                held.add (m.getNoteNumber());
            }
            else if (m.isNoteOff()) held.removeValue (m.getNoteNumber());
            else if (m.isAllNotesOff() || m.isAllSoundOff()) held.clear();
            if (mode == 0 || ! (m.isNoteOn() || m.isNoteOff())) out.addEvent (m, meta.samplePosition);
        }
        static const int kick[]  = { 0x1111, 0x0481, 0x0c05, 0x0501 };
        static const int snare[] = { 0x1010, 0x0100, 0x9290, 0x1010 };
        static const int hats[]  = { 0x4444, 0xffff, 0x5555, 0x5555 };
        static const int gates[] = { 0x7777, 0xdbdb, 0xcccc };
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            if (clock <= 0.0)
            {
                clock += stepLen;
                step = (step + 1) % 16;
                if (playing >= 0) { out.addEvent (juce::MidiMessage::noteOff (1, playing), i); playing = -1; }
                if (mode == 1 && ! held.isEmpty())
                {
                    ++count;
                    const int size = held.size();
                    const int index = arp == 1 ? count % size : arp == 2 ? size - 1 - count % size : rng.nextInt (size);
                    playing = held[index];
                    out.addEvent (juce::MidiMessage::noteOn (1, playing, 0.85f), i);
                }
                if (mode == 2 && ! held.isEmpty())
                {
                    if ((kick[drum - 1] >> step) & 1)  { kickEnv = 1.0f; kickPhase = 0.0; }
                    if ((snare[drum - 1] >> step) & 1) snareEnv = 1.0f;
                    if ((hats[drum - 1] >> step) & 1)  hatEnv = 1.0f;
                }
            }
            clock -= 1.0;
            kickPhase += (45.0 + 110.0 * kickEnv * kickEnv * kickEnv) / rate;
            const float white = rng.nextFloat() * 2.0f - 1.0f;
            const float hit = 0.7f * kickEnv * (float) std::sin (kickPhase * juce::MathConstants<double>::twoPi)
                            + 0.3f * snareEnv * white + 0.15f * hatEnv * (white - lastWhite);
            lastWhite = white;
            kickEnv  *= (float) std::exp (-1.0 / (0.12 * rate));
            snareEnv *= (float) std::exp (-1.0 / (0.07 * rate));
            hatEnv   *= (float) std::exp (-1.0 / (0.02 * rate));
            b.addSample (0, i, hit);
            b.addSample (1, i, hit);
        }
        synth.renderNextBlock (b, out, 0, b.getNumSamples());
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const int gs = (int) std::floor (step + 1.0 - (clock + b.getNumSamples() - i) / stepLen + 16.0) % 16;
            const float target = gate > 0 && ! ((gates[gate - 1] >> gs) & 1) ? 0.05f : 1.0f;
            gateGain += (target - gateGain) * 0.01f;
            b.applyGain (i, 1, gateGain);
        }
    }

    juce::AudioBuffer<float> dry;
    juce::SortedSet<int> held;
    juce::Random rng;
    double clock = 0.0, kickPhase = 0.0;
    int step = -1, playing = -1, count = 0, lastMode = 0;
    float kickEnv = 0.0f, snareEnv = 0.0f, hatEnv = 0.0f, lastWhite = 0.0f, gateGain = 1.0f;
    double rate = 44100.0;
    juce::Synthesiser synth;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float> delay { 192000 };
    juce::Reverb reverb;
    juce::dsp::Compressor<float> comp;
};

static const char* pageNames[] = { "Preset Browser","Oscillator","Filter","Envelope","LFO","Pitch","Modulation","Analog Character","Resonance","Acoustic",
                                   "Voice","Articulation","Layer","Effects","Equalizer","Dynamics","Stereo","Signal Routing","Master" };

struct Look : juce::LookAndFeel_V4
{
    bool areScrollbarButtonsVisible() override { return true; }
};

struct StringList : juce::ListBoxModel
{
    juce::StringArray items;
    std::function<void (int)> picked;
    int getNumRows() override { return items.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (selected) g.fillAll (juce::Colour (0xff1765d8));
        g.setColour (juce::Colours::white);
        g.setFont (13.0f);
        g.drawText (items[row], 4, 0, w - 6, h, juce::Justification::centredLeft);
    }
    void selectedRowsChanged (int row) override { if (row >= 0 && picked) picked (row); }
};

class Editor : public juce::AudioProcessorEditor
{
    struct Row
    {
        juce::Label label;
        juce::Slider slider;
        juce::ComboBox box;
        std::unique_ptr<APVTS::SliderAttachment> sa;
        std::unique_ptr<APVTS::ComboBoxAttachment> ca;
    };
public:
    explicit Editor (Processor& p)
        : AudioProcessorEditor (p), proc (p), keyboard (p.keys, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&look);
        for (auto& line : juce::StringArray::fromLines (presetBank))
            if (line.containsChar ('|')) cats.items.add (line.upToFirstOccurrenceOf ("|", false, false));
        cats.picked = [this] (int row) { category = cats.items[row]; filterPresets(); };
        names.picked = [this] (int row)
        {
            const auto item = names.items[row];
            proc.loadPreset (item.fromFirstOccurrenceOf ("  [", false, false).upToLastOccurrenceOf ("]", false, false), item.upToFirstOccurrenceOf ("  [", false, false));
        };
        search.setTextToShowWhenEmpty ("Search all presets", juce::Colours::grey);
        search.onTextChange = [this] { filterPresets(); };
        for (auto* list : { &catList, &nameList })
        {
            list->setRowHeight (17);
            list->setColour (juce::ListBox::backgroundColourId, juce::Colour (0xf2060b22));
            addChildComponent (list);
        }
        addChildComponent (search);
        catList.updateContent();
        catList.selectRow (0);
        fxSlider.setSliderStyle (juce::Slider::LinearVertical);
        fxSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        fxSlider.setPopupDisplayEnabled (true, true, this);
        addChildComponent (fxSlider);
        fxAttach = std::make_unique<APVTS::SliderAttachment> (p.state, "fx", fxSlider);
        for (int i = 0; i < 19; ++i) pages.addItem (pageNames[i], i + 1);
        pages.onChange = [this] { show (pages.getSelectedId()); };
        prev.onClick = [this] { pages.setSelectedId ((pages.getSelectedId() + 17) % 19 + 1); };
        next.onClick = [this] { pages.setSelectedId (pages.getSelectedId() % 19 + 1); };
        mod.onClick  = [this] { pages.setSelectedId (pages.getSelectedId() == 1 ? 2 : 1); };
        for (auto* c : std::initializer_list<juce::Component*> { &pages, &prev, &next, &mod, &keyboard }) addAndMakeVisible (c);
        setSize (1040, 700);
        pages.setSelectedId (1);
    }
    ~Editor() override { setLookAndFeel (nullptr); }
    void filterPresets()
    {
        names.items.clear();
        const auto text = search.getText();
        for (auto& line : juce::StringArray::fromLines (presetBank))
        {
            auto f = juce::StringArray::fromTokens (line, "|", "");
            if (f.size() < 3 || (text.isEmpty() && f[0] != category)) continue;
            for (int i = 2; i < f.size(); ++i)
            {
                const auto name = f[i].upToFirstOccurrenceOf ("~", false, false);
                if (name.containsIgnoreCase (text)) names.items.add (name + "  [" + f[0] + "]");
            }
        }
        nameList.deselectAllRows();
        nameList.updateContent();
        nameList.repaint();
    }
    void show (int page)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &catList, &nameList, &search }) c->setVisible (page == 1);
        fxSlider.setVisible (page == 1);
        rows.clear();
        int size = 0;
        const auto name = "p" + juce::String (page).paddedLeft ('0', 2) + "_jpg";
        const char* data = BinaryData::getNamedResource (name.toRawUTF8(), size);
        art = juce::ImageCache::getFromMemory (data, size);
        for (auto& d : defs)
        {
            if (d.page != page) continue;
            auto* r = rows.add (new Row());
            r->label.setText (d.name, juce::dontSendNotification);
            addAndMakeVisible (r->label);
            if (d.choices != nullptr)
            {
                r->box.addItemList (juce::StringArray::fromTokens (d.choices, ",", ""), 1);
                addAndMakeVisible (r->box);
                r->ca = std::make_unique<APVTS::ComboBoxAttachment> (proc.state, d.id, r->box);
            }
            else
            {
                r->slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 20);
                addAndMakeVisible (r->slider);
                r->sa = std::make_unique<APVTS::SliderAttachment> (proc.state, d.id, r->slider);
            }
        }
        resized();
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff050a24));
        g.drawImageWithin (art, 0, 0, 600, 600, juce::RectanglePlacement::centred);
        if (pages.getSelectedId() == 1)
        {
            g.setColour (juce::Colours::white);
            g.drawText ("FX", 539, 386, 30, 14, juce::Justification::centred);
        }
        if (rows.isEmpty() && pages.getSelectedId() != 1)
        {
            g.setColour (juce::Colours::white);
            g.drawText ("No controls on this screen yet", 610, 60, 420, 30, juce::Justification::centred);
        }
    }
    void resized() override
    {
        prev.setBounds (610, 10, 40, 30);
        pages.setBounds (655, 10, 265, 30);
        next.setBounds (925, 10, 40, 30);
        mod.setBounds (970, 10, 60, 30);
        int y = 55;
        for (auto* r : rows)
        {
            r->label.setBounds (610, y, 140, 30);
            r->slider.setBounds (750, y, 280, 30);
            r->box.setBounds (750, y + 3, 280, 24);
            r->box.setVisible (r->ca != nullptr);
            y += 38;
        }
        keyboard.setBounds (0, 600, 1040, 100);
        fxSlider.setBounds (539, 400, 30, 52);
        search.setBounds (610, 55, 420, 28);
        catList.setBounds (610, 90, 180, 500);
        nameList.setBounds (795, 90, 235, 500);
    }
private:
    Look look;
    StringList cats, names;
    juce::ListBox catList { "category", &cats }, nameList { "preset", &names };
    juce::TextEditor search;
    juce::String category;
    Processor& proc;
    juce::Image art;
    juce::ComboBox pages;
    juce::TextButton prev { "<" }, next { ">" }, mod { "MOD" };
    juce::MidiKeyboardComponent keyboard;
    juce::OwnedArray<Row> rows;
    juce::Slider fxSlider;
    std::unique_ptr<APVTS::SliderAttachment> fxAttach;
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
