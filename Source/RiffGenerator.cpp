#include "RiffGenerator.h"
#include <algorithm>
#include <cmath>

RiffGenerator::RiffGenerator()
{
    rng.setSeed(juce::Time::currentTimeMillis());
}

// ─────────────────────────────────────────────────────────────────────────────
// Scale building
// ─────────────────────────────────────────────────────────────────────────────

std::vector<int> RiffGenerator::buildScale(int rootMidi, Scale scale,
                                            const std::vector<int>& available) const
{
    // Intervals in semitones for each scale mode
    static const std::vector<int> kIntervals[] =
    {
        { 0, 2, 3, 5, 7, 8, 10 },  // NaturalMinor
        { 0, 3, 5, 7, 10 },         // MinorPentatonic
        { 0, 1, 3, 5, 7, 8, 10 },  // Phrygian
        { 0, 1, 3, 5, 6, 8, 10 },  // Locrian
        { 0, 1, 4, 5, 7, 8, 10 }   // PhrygianDominant
    };

    const auto& intervals = kIntervals[static_cast<int>(scale)];

    std::vector<int> result;
    result.reserve(available.size());

    for (int note : available)
    {
        int semitone = ((note - rootMidi) % 12 + 12) % 12;
        for (int iv : intervals)
            if (semitone == iv) { result.push_back(note); break; }
    }

    std::sort(result.begin(), result.end());
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::addNote(double beat, double duration, int pitch, int velocity)
{
    pitch    = juce::jlimit(0, 127, pitch);
    velocity = juce::jlimit(1, 127, velocity);
    events.push_back({ pitch, velocity, beat, duration });
}

int RiffGenerator::pickLow(const std::vector<int>& notes, int maxIdx)
{
    if (notes.empty()) return 40;
    if (maxIdx < 0 || maxIdx >= (int)notes.size())
        maxIdx = juce::jmax(1, (int)notes.size() / 2);
    return notes[rng.nextInt(maxIdx)];
}

// ─────────────────────────────────────────────────────────────────────────────
// Main entry point
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generate(const RiffParameters& params)
{
    events.clear();
    totalBeats = params.measures * 4.0;

    rng.setSeed(juce::Time::currentTimeMillis());

    auto   available  = TuningManager::getRiffNotes(params.tuning);
    int    rootMidi   = TuningManager::getRootNote(params.tuning);
    auto   scaleNotes = buildScale(rootMidi, params.scale, available);

    if (scaleNotes.empty()) scaleNotes = available;
    if (scaleNotes.empty()) return;

    switch (params.subgenre)
    {
        case Subgenre::ThrashMetal:   generateThrash      (params, scaleNotes); break;
        case Subgenre::Metalcore:     generateMetalcore   (params, scaleNotes); break;
        case Subgenre::Djent:         generateDjent       (params, scaleNotes); break;
        case Subgenre::ClassicMetal:  generateClassicMetal(params, scaleNotes); break;
        case Subgenre::DeathMetal:    generateDeathMetal  (params, scaleNotes); break;
        case Subgenre::BlackMetal:    generateBlackMetal  (params, scaleNotes); break;
        case Subgenre::DoomMetal:     generateDoomMetal   (params, scaleNotes); break;
    }

    std::sort(events.begin(), events.end(), [](const MidiEvent& a, const MidiEvent& b)
    {
        return a.startBeat < b.startBeat;
    });
}

// ─────────────────────────────────────────────────────────────────────────────
// THRASH METAL
// Dense 16th notes, palm-mute simulation, accented downbeats
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateThrash(const RiffParameters& p, const std::vector<int>& sn)
{
    const double sub     = 0.25; // 16th note
    const int    slots   = (int)(totalBeats / sub);
    const float  fill    = 0.30f + (p.density  - 1) * 0.060f;
    const float  syncop  = 0.05f + (p.syncopation  ) * 0.040f;

    int root = sn[0];
    // Build thrash motif: root, b3, b5 (tritone), 4th
    std::vector<int> motif;
    motif.push_back(root);
    for (int n : sn) if (((n - root + 12) % 12) == 3)  { motif.push_back(n); break; }
    for (int n : sn) if (((n - root + 12) % 12) == 5)  { motif.push_back(n); break; }
    for (int n : sn) if (((n - root + 12) % 12) == 6)  { motif.push_back(n); break; }
    if (motif.size() < 2) motif.push_back(sn[juce::jmin(1, (int)sn.size() - 1)]);

    for (int sl = 0; sl < slots; ++sl)
    {
        double beat      = sl * sub;
        bool downbeat    = (sl % 16 == 0) || (sl % 16 == 8);
        bool onBeat      = (sl % 4 == 0);
        bool offbeat8th  = (sl % 4 == 2);
        bool offbeat16th = (sl % 2 == 1);

        float prob = downbeat   ? 0.95f :
                     onBeat     ? fill        :
                     offbeat8th ? fill * 0.7f + syncop :
                                  fill * 0.4f + syncop * 0.5f;

        if (rng.nextFloat() > prob) continue;

        bool palmMute = !downbeat && rng.nextFloat() < 0.40f;

        int vel;
        if (downbeat)     vel = 85 + rng.nextInt(30);
        else if (palmMute)vel = 40 + rng.nextInt(20);
        else              vel = 55 + rng.nextInt(35);

        int pitch = motif[rng.nextInt((int)motif.size())];
        if (rng.nextFloat() < 0.15f)
            pitch = sn[rng.nextInt((int)sn.size())];

        double dur = palmMute ? 0.12 + rng.nextFloat() * 0.06
                              : 0.18 + rng.nextFloat() * 0.10;
        addNote(beat, dur, pitch, vel);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// METALCORE
// Breakdown measures alternate with fast syncopated measures
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateMetalcore(const RiffParameters& p, const std::vector<int>& sn)
{
    int root    = sn[0];
    int tritone = -1;
    for (int n : sn) if (((n - root + 12) % 12) == 6) { tritone = n; break; }
    if (tritone < 0) tritone = root + 6;

    for (int m = 0; m < p.measures; ++m)
    {
        double ms = m * 4.0;
        bool breakdown = (m % 2 == 0);

        if (breakdown)
        {
            int cnt = 2 + rng.nextInt(2);
            double spacing = 4.0 / cnt;
            for (int n = 0; n < cnt; ++n)
            {
                double beat = ms + n * spacing;
                if (p.syncopation > 2 && n > 0)
                    beat += (rng.nextFloat() - 0.5f) * p.syncopation * 0.06;
                int pitch = (n == 0) ? root : (rng.nextFloat() < 0.5f ? root : tritone);
                addNote(beat, spacing * 0.80, pitch, 100 + rng.nextInt(28));
            }
        }
        else
        {
            // Fast syncopated 16th notes
            const double sub = 0.25;
            float fillProb = 0.35f + p.density * 0.05f;
            float sp = p.syncopation * 0.06f;

            for (int sl = 0; sl < 16; ++sl)
            {
                bool on = (sl == 0); // always hit beat 1
                if (!on)
                {
                    bool inBeat = (sl % 4 == 0);
                    on = rng.nextFloat() < (inBeat ? fillProb * 0.7f : fillProb * 0.4f + sp);
                }
                if (!on) continue;

                double beat = ms + sl * sub;
                int pitch = sn[rng.nextInt((int)sn.size())];
                addNote(beat, 0.18, pitch, 70 + rng.nextInt(40));
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// DJENT
// Polyrhythmic groups, extreme velocity contrast, mostly root note
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateDjent(const RiffParameters& p, const std::vector<int>& sn)
{
    int root = sn[0];
    const double sub = 0.25;

    for (int m = 0; m < p.measures; ++m)
    {
        double ms = m * 4.0;

        // Generate asymmetric rhythm groups summing to 16 slots
        std::vector<int> groups;
        int remaining = 16;
        while (remaining > 0)
        {
            int g = 2 + rng.nextInt(3);
            g = juce::jmin(g, remaining);
            groups.push_back(g);
            remaining -= g;
        }

        int currentSlot = 0;
        for (int g : groups)
        {
            double beat = ms + currentSlot * sub;
            bool strong = rng.nextFloat() < 0.55f;
            int  vel    = strong ? 100 + rng.nextInt(28) : 28 + rng.nextInt(22);
            int  pitch  = root;
            if (rng.nextFloat() < 0.12f && (int)sn.size() > 1)
                pitch = sn[rng.nextInt(juce::jmin((int)sn.size(), 3))];

            addNote(beat, 0.08 + rng.nextFloat() * 0.08, pitch, vel);

            // Optional interior hit at higher complexity
            if (p.complexity > 5 && g >= 3 && rng.nextFloat() < (p.complexity - 5) * 0.08f)
            {
                int offset = 1 + rng.nextInt(g - 1);
                addNote(ms + (currentSlot + offset) * sub,
                        0.06, pitch, vel / 2);
            }

            currentSlot += g;
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// CLASSIC METAL
// Melodic 8th-note riffs with stepwise scale movement
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateClassicMetal(const RiffParameters& p, const std::vector<int>& sn)
{
    const double sub   = 0.5; // 8th note
    const int    slots = (int)(totalBeats / sub);
    const float  fill  = 0.55f + p.density * 0.04f;

    // Build a melodic motif through stepwise motion
    int motifLen = 4 + p.complexity / 2;
    std::vector<int> motif;
    int idx = 0;
    motif.push_back(sn[0]);
    for (int i = 1; i < motifLen; ++i)
    {
        int step = (rng.nextFloat() < 0.6f) ? (rng.nextFloat() < 0.5f ? 1 : -1)
                                             : (rng.nextFloat() < 0.5f ? 2 : -2);
        idx = juce::jlimit(0, (int)sn.size() - 1, idx + step);
        motif.push_back(sn[idx]);
    }

    for (int sl = 0; sl < slots; ++sl)
    {
        if (rng.nextFloat() > fill) continue;

        double beat = sl * sub;
        int pitch = motif[sl % motif.size()];

        // Occasional chromatic passing note at higher complexity
        if (p.complexity > 6 && rng.nextFloat() < (p.complexity - 6) * 0.08f)
            pitch += rng.nextFloat() < 0.5f ? 1 : -1;

        pitch = juce::jlimit(24, 84, pitch);

        bool onBeat = (sl % 2 == 0);
        int vel = onBeat ? 68 + rng.nextInt(35) : 52 + rng.nextInt(28);
        addNote(beat, 0.35 + rng.nextFloat() * 0.15, pitch, vel);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// DEATH METAL
// 32nd-note bursts, dissonant intervals, very high velocity
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateDeathMetal(const RiffParameters& p, const std::vector<int>& sn)
{
    int root = sn[0];
    const double sub   = 0.125; // 32nd note
    const int    slots = (int)(totalBeats / sub);

    // Filter for dissonant intervals: b2, b5, b7
    std::vector<int> deathNotes;
    for (int n : sn)
    {
        int iv = ((n - root + 12) % 12);
        if (iv == 0 || iv == 1 || iv == 6 || iv == 10)
            deathNotes.push_back(n);
    }
    if (deathNotes.empty()) deathNotes = sn;

    int sl = 0;
    while (sl < slots)
    {
        // Burst of 32nd notes
        int burstLen = 4 + rng.nextInt(juce::jmax(1, 4 * p.complexity / 5));
        burstLen = juce::jmin(burstLen, slots - sl);

        for (int b = 0; b < burstLen; ++b)
        {
            double beat = (sl + b) * sub;
            int vel = (b == 0) ? 115 + rng.nextInt(13) : 88 + rng.nextInt(28);
            int pitch = deathNotes[rng.nextInt((int)deathNotes.size())];
            addNote(beat, sub * 0.75, pitch, vel);
        }
        sl += burstLen;

        // Silent gap
        sl += 2 + rng.nextInt(4);
    }

    // Anchor beat 1 of every measure with maximum velocity
    for (int m = 0; m < p.measures; ++m)
    {
        double b1 = m * 4.0;
        bool has = false;
        for (auto& e : events)
            if (std::abs(e.startBeat - b1) < 0.05) { e.velocity = 127; has = true; break; }
        if (!has) addNote(b1, 0.10, root, 127);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// BLACK METAL
// Tremolo picking: rapid uniform 16th-note repetitions, cold intervals
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateBlackMetal(const RiffParameters& p, const std::vector<int>& sn)
{
    int root = sn[0];
    const double sub   = 0.25; // 16th note
    const int    slots = (int)(totalBeats / sub);

    // Filter for "cold" intervals: b2, b6, minor 3rd
    std::vector<int> coldNotes;
    for (int n : sn)
    {
        int iv = ((n - root + 12) % 12);
        if (iv == 0 || iv == 1 || iv == 3 || iv == 8)
            coldNotes.push_back(n);
    }
    if (coldNotes.empty()) coldNotes = sn;

    // Note changes every 4-8 beats (16-32 slots)
    int changeEvery  = (16 + rng.nextInt(17));
    int currentNote  = coldNotes[0];

    for (int sl = 0; sl < slots; ++sl)
    {
        if (sl > 0 && sl % changeEvery == 0)
        {
            changeEvery = 16 + rng.nextInt(17);
            currentNote = coldNotes[rng.nextInt((int)coldNotes.size())];
        }

        double beat = sl * sub;
        int    vel  = 88 + rng.nextInt(22);  // uniform-ish, high
        addNote(beat, sub * 0.88, currentNote, vel);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// DOOM METAL
// Very few, very long notes; power-chord doubles
// ─────────────────────────────────────────────────────────────────────────────

void RiffGenerator::generateDoomMetal(const RiffParameters& p, const std::vector<int>& sn)
{
    int root = sn[0];

    // Find perfect 5th
    int fifth = -1;
    for (int n : sn) if (((n - root + 12) % 12) == 7) { fifth = n; break; }

    float notesPerMeasure = 1.0f + (p.density - 1) * 0.34f;
    notesPerMeasure = juce::jlimit(1.0f, 4.0f, notesPerMeasure);

    for (int m = 0; m < p.measures; ++m)
    {
        double ms = m * 4.0;
        int n = juce::jmax(1, (int)(notesPerMeasure + rng.nextFloat() * 0.5f));
        double spacing = 4.0 / n;

        for (int i = 0; i < n; ++i)
        {
            double beat = ms + i * spacing;
            if (p.syncopation > 3 && i > 0)
                beat += (rng.nextFloat() - 0.5f) * p.syncopation * 0.08;

            int pitch;
            if (i == 0)
                pitch = root;
            else
                pitch = sn[rng.nextInt(juce::jmin((int)sn.size(), 5))];

            int vel = 100 + rng.nextInt(28);
            double dur = spacing * 0.88;

            addNote(beat, dur, pitch, vel);

            // Power chord fifth
            if (fifth >= 0 && rng.nextFloat() < 0.70f)
                addNote(beat, dur, fifth, vel - 8);
        }
    }
}
