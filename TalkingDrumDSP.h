// In TalkingDrumDSP.h
bool isLooping = false; // Add this member variable

// In processBlock()
if (phase >= sampleLengths[currentSampleIndex] - 1)
{
    if (isLooping)
        phase = 0; // For sustained tones
    else
        env = 0; // One-shot behavior
}