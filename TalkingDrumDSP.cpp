// TalkingDrumDSP.cpp
#include "TalkingDrumDSP.h"
#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

void TalkingDrumDSP::loadSamples()
{
    juce::File dir = juce::File::getCurrentWorkingDirectory()
                         .getChildFile("resources/samples");
    const juce::String filenames[3] = {"low.wav", "mid.wav", "high.wav"};

    juce::WavAudioFormat wavFormat;
    juce::AudioFormatReader *reader = nullptr;

    for (int i = 0; i < 3; ++i)
    {
        auto file = dir.getChildFile(filenames[i]);
        reader = wavFormat.createReaderFor(file, true);
        if (reader)
        {
            sampleLengths[i] = static_cast<int>(reader->lengthInSamples);
            samples[i].resize(sampleLengths[i]);

            reader->read(samples[i].data(), sampleLengths[i],
                         0, sampleLengths[i], 0, 1);
            delete reader;
        }
        else
        {
            juce::Logger::outputDebugString("Failed to load " + filenames[i]);
        }
    }
}

void TalkingDrumDSP::noteOn(int midiNote, float velocity)
{
    activeNote = midiNote;
    float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);

    // Map frequency to sample index (0=low, 1=mid, 2=high)
    int idx = juce::jlimit(0, 2,
                           static_cast<int>((freq - 400.0f) / 600.0f * 2.0f));
    currentSampleIndex = idx;
    phase = 0.0f;

    envelope.setCurrentBaseGain(velocity);
    envelope.noteOn();
}

void TalkingDrumDSP::noteOff(int midiNote)
{
    if (midiNote == activeNote)
        envelope.noteOff();
}

void TalkingDrumDSP::setPitchBend(float bend) { pitchBend = bend; }
void TalkingDrumDSP::setBendSpeed(float speed) { bendSpeed = speed; }
void TalkingDrumDSP::setResonance(float q)
{
    resonance = q;
    resonator.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
        sampleRate, 200.0f, q, 0.0f);
}
void TalkingDrumDSP::setVolume(float vol) { volume = vol; }

float TalkingDrumDSP::getSample(int channel, float idx)
{
    int sampleIdx = static_cast<int>(idx) % sampleLengths[channel];
    return samples[channel][sampleIdx];
}

void TalkingDrumDSP::processBlock(float *buffer, int numSamples)
{
    for (int i = 0; i < numSamples; ++i)
    {
        float env = envelope.getNextSample();
        if (env <= 0.0001f)
        {
            buffer[i] = 0.0f;
            continue;
        }

        // Pitch‑bend calculation
        float pitch = std::pow(2.0f, (activeNote + pitchBend) / 12.0f);
        float phaseInc = pitch / baseSampleRate;
        phase += phaseInc;
        int idx = static_cast<int>(phase);
        float sample = getSample(currentSampleIndex, idx);
        sample = resonator.processSample(sample);

        buffer[i] = sample * env * volume;
    }
}