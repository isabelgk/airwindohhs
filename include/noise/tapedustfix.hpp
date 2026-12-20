#pragma once
#include "effect.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace airwindohhs::tapedustfix {

constexpr std::string_view k_name{ "TapeDustFix" };
constexpr std::string_view k_short_description{
    "TapeDustFix fixes a special treble-erode noise, a ‘slew noise’ plugin."
};
constexpr std::string_view k_long_description{
    "TapeDustFix is a slew noise plugin. What that means is, the noise ONLY hits high frequencies or anywhere the signal’s moving rapidly (there’s a teeny bit of other noise added at high settings, but it’s mostly that). Note the ‘or anywhere the signal’s moving rapidly’. This isn’t a crossover. If you put in a sine wave that’s low and loud, you’ll get very obvious noise only as it crosses through zero, and that’ll sound odd. In general, cranking this up is weird. It’ll depend hugely on what kind of signal you’ve got… but that’s the beauty of it if you can master where to use this plugin. Formerly, the plugin TapeDust was out there for a long time not working as intended. Enough still worked that it could've found use in places, so there's no changing that one, but the bug was found (either a human, or some stray openclaw) and brought to my attention, with a direct fix. Of course it's been a while since I wrote TapeDust, so it seemed better to rewrite it the way I would write it, rather than just taking a correction verbatim. So, the bugged part now uses one fewer variable and stopped being bugged, the whole thing uses simple math rather than defining unnecessary variables, and best of all, TapeDustFix uses my own 'fpd' randomness source rather than the system call 'rand()'. Some OSes can get away with using this in the audio thread, but Linux uses a more secure rand() and it can take so long to be really sure it's random that it can interrupt audio proceessing. So, that was arguably just as serious a problem but now it's fixed too :) TapeDustFix can convert ugly sharp treble attacks on pointy percussive atonal sounds to pretty much any degree of dense, noisy, natural-sounding crunch. It’s a type of noise, so it also gives analog-style variance to repeated samples that might sound over-digital. And the less tonal, or the less ‘pure clear note’ the signal is, the more TapeDust you can get away with. Since it’s a slew noise, it hits the treble of your signal HARD, but since it’s a noise, it’s not filtering or softening the sound as much as it’s just eroding it, weathering it, making it more natural. Anywhere you’ve got bright highs on a nonpure sound, you can grind them off with TapeDust. I hope you enjoy TapeDustFix, if TapeDust was your kind of thing :)"
};
constexpr std::string_view k_tags{
    "noise"
};

template <typename T>
class TapeDustFix final : public Effect<T>
{
    static constexpr int kNumPrograms = 0;
    static constexpr int kNumInputs = 2;
    static constexpr int kNumOutputs = 2;
    static constexpr unsigned long kUniqueId = 'tduf';
    float A;
    float B;
    double bL[11];
    double fL[11];
    double bR[11];
    double fR[11];
    bool fpFlip;
    uint32_t fpdL;
    uint32_t fpdR;
    // default stuff

  public:
    TapeDustFix()
    {
        A = 0.0;
        B = 1.0;
        for (int count = 0; count < 11; count++) {
            bL[count] = 0.0;
            fL[count] = 0.0;
            bR[count] = 0.0;
            fR[count] = 0.0;
        }
        fpFlip = false;
        fpdL = 1.0;
        while (fpdL < 16386) {
            fpdL = rand() * UINT32_MAX;
        }
        fpdR = 1.0;
        while (fpdR < 16386) {
            fpdR = rand() * UINT32_MAX;
        }
        // this is reset: values being initialized only once. Startup values, whatever they are.
    }

    enum params
    {
        kParamA = 0,
        kParamB = 1,
        kNumParameters = 2
    };

    void set_parameter_value(int index, float value)
    {
        switch (index) {
            case kParamA: A = value; break;
            case kParamB: B = value; break;
            default: break; // unknown parameter, shouldn't happen!
        }
    }

    float get_parameter_value(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return A; break;
            case kParamB: return B; break;

            default: break;
        }
        return 0.0;
    }

    T get_parameter_default(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return 0.0; break;
            case kParamB: return 1.0; break;

            default: break;
        }
        return 0.0;
    }

    constexpr std::string_view get_parameter_name(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "dust"; break;
            case kParamB: return "drywet"; break;

            default: break;
        }
        return {};
    }

    constexpr std::string_view get_parameter_title(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "Dust"; break;
            case kParamB: return "Dry/Wet"; break;

            default: break;
        }
        return {};
    }

    std::string get_parameter_display(int index) const
    {
        std::string text;
        switch (index) {
            case kParamA: float2string(A, text, kVstMaxParamStrLen); break;
            case kParamB: float2string(B, text, kVstMaxParamStrLen); break;
            default: break; // unknown parameter, shouldn't happen!
        } // this displays the values and handles 'popups' where it's discrete choices

        return text;
    }

    std::string get_parameter_label(int index) const
    {
        std::string text;
        switch (index) {
            case kParamA: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamB: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            default: break; // unknown parameter, shouldn't happen!
        }

        return text;
    }

    void process(T** inputs, T** outputs, long sampleFrames)
    {
        T* in1 = inputs[0];
        T* in2 = inputs[1];
        T* out1 = outputs[0];
        T* out2 = outputs[1];

        double rRange = pow(A, 2) * 5.0; // using double instead of Float64
        // Float64 xfuzz = rRange * 0.002;
        // omitting a variable that only exists to avoid a multiply by 0.002 every sample:
        // modern computers would rather do a thousand multiplies than have extra memory
        // allocated that doesn't need to be. A side-note: for some styles of programming,
        // it's super valuable to allocate variables locally and only as needed, but
        // in audio code there can be a value in setting aside memory and never allocating
        // on the audio thread, lest we end up doing something that requires memory management.
        // Float64 rOffset = (rRange*0.4) + 1.0; //same: sometimes a variable is there
        // to provide a way of thinking about the problem
        double wet = B;
        while (--sampleFrames >= 0) {
            double inputSampleL = *in1;
            double inputSampleR = *in2;
            if (fabs(inputSampleL) < 1.18e-23) {
                inputSampleL = fpdL * 1.18e-17;
            }
            if (fabs(inputSampleR) < 1.18e-23) {
                inputSampleR = fpdR * 1.18e-17;
            }
            double drySampleL = inputSampleL;
            double drySampleR = inputSampleR;
            // for(int count = 9; count < 0; count--) {
            //	b[count+1] = b[count];
            // } //this is the code found to be wrong: it didn't evaluate ever, so a lot of the
            // intended effect never happened. Thing is, we can do it even more directly,
            // since it's such a tiny loop. Why even have a 'count'?
            bL[10] = bL[9];
            bL[9] = bL[8];
            bL[8] = bL[7];
            bL[7] = bL[6];
            bL[6] = bL[5];
            bL[5] = bL[4];
            bL[4] = bL[3];
            bL[3] = bL[2];
            bL[2] = bL[1];
            bL[1] = bL[0];
            bL[0] = inputSampleL;
            bR[10] = bR[9];
            bR[9] = bR[8];
            bR[8] = bR[7];
            bR[7] = bR[6];
            bR[6] = bR[5];
            bR[5] = bR[4];
            bR[4] = bR[3];
            bR[3] = bR[2];
            bR[2] = bR[1];
            bR[1] = bR[0];
            bR[0] = inputSampleR;
            // inputSample = rand() / (double)RAND_MAX; //this wasn't spotted: we don't use rand()
            // because on Linux it's so powerful a rand() that it can stall the audio thread.
            inputSampleL = (fpdL / (double)UINT32_MAX); // this won't stall the audio thread.
            inputSampleR = (fpdR / (double)UINT32_MAX); // this won't stall the audio thread.
            double rDepthL = (inputSampleL * rRange) + (rRange * 0.4) + 1.0;
            double rDepthR = (inputSampleR * rRange) + (rRange * 0.4) + 1.0;
            // the randomly fluctuating value: remember it's rand() now. I wouldn't do that
            // today. It's basically replaced the audio with only noise…
            inputSampleL *= (1.0 - fabs(bL[0] - bL[1])) * rRange * 0.002;
            inputSampleR *= (1.0 - fabs(bR[0] - bR[1])) * rRange * 0.002;
            // and then it's using audio slew to scale this, so the noise is QUIETER
            // if high frequency information in the AUDIO is real strong…
            if (fpFlip) {
                inputSampleL = -inputSampleL;
                inputSampleR = -inputSampleR;
            }
            fpFlip = !fpFlip;
            // and then we're oscillating the noise. Sign bit is just oscillating.
            // In this early plugin, that is not scaled to sample rate, either!
            // It is a factor of the actual digital processing and Nyquist frequency!
            double gainL = rDepthL;
            double gainR = rDepthR;
            for (int count = 0; count < 9; count++) {
                if (gainL > 1.0) {
                    fL[count] = 1.0;
                    gainL -= 1.0;
                }
                else {
                    fL[count] = gainL;
                    gainL = 0.0;
                }
                fL[count] /= rDepthL;
                if (gainR > 1.0) {
                    fR[count] = 1.0;
                    gainR -= 1.0;
                }
                else {
                    fR[count] = gainR;
                    gainR = 0.0;
                }
                fR[count] /= rDepthR;
                // this is used later to produce things like filters where it would be integer
                // numbers of poles, but the remainder is used as a sort of dry/wet factor
                // to smooth the transition between number of stages.
                inputSampleL += (bL[count] * fL[count]);
                inputSampleR += (bR[count] * fR[count]);
                // so to finish it off we are taking the oscillating noise,
                // and we're adding a scaled amount of the CHAIN of recent samples,
                // but the depth of this averaging is tied to the same random value
                // that is currently in inputSample. So we started with audio in inputSample,
                // put it into b[] in a chain of recent samples, put noise in inputSample,
                // and then overlaid that with a flickering averaging of the original audio,
                // such that if the random values are low, you get more of the raw audio.
                // if the random values are high, the noise is louder/brighter (oscillating)
                // and the raw audio is more averagefiltered, suppressing its highs.
                // You could probably accomplish this in a more straightforward way :)
            }
            if (wet < 1.0) {
                inputSampleL = (inputSampleL * wet) + (drySampleL * (1.0 - wet));
                inputSampleR = (inputSampleR * wet) + (drySampleR * (1.0 - wet));
            }
            // begin 64 bit stereo floating point dither
            // int expon; frexp((double)inputSampleL, &expon);
            fpdL ^= fpdL << 13;
            fpdL ^= fpdL >> 17;
            fpdL ^= fpdL << 5;
            // inputSampleL += ((double(fpdL)-uint32_t(0x7fffffff)) * 3.553e-44l * pow(2,expon+62));
            // frexp((double)inputSampleR, &expon);
            fpdR ^= fpdR << 13;
            fpdR ^= fpdR >> 17;
            fpdR ^= fpdR << 5;
            if (fpdL - fpdR < 1073741824 || fpdR - fpdL < 1073741824) {
                fpdR ^= fpdR << 13;
                fpdR ^= fpdR >> 17;
                fpdR ^= fpdR << 5;
            }
            // inputSampleR += ((double(fpdR)-uint32_t(0x7fffffff)) * 3.553e-44l  * pow(2,expon+62));
            // end 64 bit stereo floating point dither
            *out1 = inputSampleL;
            *out2 = inputSampleR;
            in1++;
            in2++;
            out1++;
            out2++;
        }
    }
};
} // namespace airwindohhs::tapedustfix
