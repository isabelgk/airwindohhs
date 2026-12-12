#pragma once
#include "effect.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace airwindohhs::bezeq4 {

constexpr std::string_view k_name{ "BezEQ4" };
constexpr std::string_view k_short_description{
    "BezEQ4 is the EQ out of ConsoleX3 as standalone."
};
constexpr std::string_view k_long_description{
    "Now in standalone form, BezEQ4 is the EQ out of ConsoleX3. the one made to be more natural-sounding than the intense tone-shaping ability of ConsoleX2. It's basically an added layer of sophistication on BezEQ3. The refinements have to do with some tweaks that get the internal crossovers acting just a little bit more like the games with resonance that allow SmoothEQ2 (the one in ConsoleX2) to seem like it's sweeping a midrange peak to taste, when it's actually just tilting an EQ shelf. In BezEQ4, the changes allow it to act just a little more like you're sweeping something with the frequency control, even though you're not. That's because the crossovers in BezEQ4 are actually bezier splines set up to mostly follow the audio waveform. This isn't an audio or frequency process, it's a 'follow the shape' process that doesn't know what a frequency is, just that it doesn't want to make a corner beyond a certain sharpness. The result of that is an interesting interaction with loudness and slope steepness unlike traditional EQs, and BezEQ4 gives you that without the additional features of ConsoleX3, in a purer, more direct form. That makes the Airwindows EQs, in their most current iterations, the following: SmoothEQ2 (in ConsoleX2) for the steepest, most aggressive tone shaping. It should stand up to the most aggressive, modern EQ needs, while being totally intuitive and approachable. Designed for dialing in tones with four joysticks at once to hunt for the boosts, cuts and frequencies needed. SmoothEQ2's EQ is obvious, flashy, and aggressive. Makes maximum use of 'sounds like a sweepable peak, isn't'. SmoothEQ3 (in the broad tone shaping section of ConsoleH) for gentler, broad-based tone shaping that can still exert a strong effect. This one doesn't go as steep as SmoothEQ2, and it's optimized for minimal processing and low CPU. That doesn't mean it skimps on accuracy: it's got its crossovers set up to use values that let it use fewer math operations while still coming up with third-order filters. It runs very very cleanly, taking next to no CPU, and gives you graceful control of bass, treble and midrange. BezEQ4 (in ConsoleX3) steps beyond SmoothEQ3, to apply tone shaping in a way that hangs on to the raw texture of the underlying track. This will depend on the track: stuff with a lot of character will hang on to the character well through alterations in tone, making it seem like no EQ had been applied even if a lot of correction was needed. Stuff that doesn't have any character may take on a slight 'bezier filter' sound, especially if intense EQing is done that won't have an effect (cutting or boosting frequencies that aren't there to be cut or boosted). It's at its best on a full-range signal doing things that aren't meant to be heard as EQ."
};
constexpr std::string_view k_tags{
    "filter"
};

template <typename T>
class BezEQ4 final : public Effect<T>
{
    static constexpr int kNumPrograms = 0;
    static constexpr int kNumInputs = 2;
    static constexpr int kNumOutputs = 2;
    static constexpr unsigned long kUniqueId = 'bzes';
    float A;
    float B;
    float C;
    float D;
    float E;
    float F;
    float G;
    float H;
    enum
    {
        bez_HMAL,
        bez_HMBL,
        bez_HMCL,
        bez_HMDL,
        bez_MAL,
        bez_MBL,
        bez_MCL,
        bez_MDL,
        bez_LMAL,
        bez_LMBL,
        bez_LMCL,
        bez_LMDL,
        bez_HMAR,
        bez_HMBR,
        bez_HMCR,
        bez_HMDR,
        bez_HMcycle,
        bez_MAR,
        bez_MBR,
        bez_MCR,
        bez_MDR,
        bez_Mcycle,
        bez_LMAR,
        bez_LMBR,
        bez_LMCR,
        bez_LMDR,
        bez_LMcycle,
        bez_total
    }; // the new undersampling. bez signifies the bezier curve reconstruction
    double bezEQ[bez_total][3];
    uint32_t fpdL;
    uint32_t fpdR;
    // default stuff

  public:
    BezEQ4()
    {
        A = 0.5;
        B = 0.5;
        C = 0.5;
        D = 0.5;
        E = 0.5;
        F = 0.5;
        G = 0.5;
        H = 0.5;
        for (int x = 0; x < bez_total; x++) {
            for (int y = 0; y < 3; y++) {
                bezEQ[x][y] = 0.0;
            }
        }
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
        kParamC = 2,
        kParamD = 3,
        kParamE = 4,
        kParamF = 5,
        kParamG = 6,
        kParamH = 7,
        kNumParameters = 8
    };

    void set_parameter_value(int index, float value)
    {
        switch (index) {
            case kParamA: A = value; break;
            case kParamB: B = value; break;
            case kParamC: C = value; break;
            case kParamD: D = value; break;
            case kParamE: E = value; break;
            case kParamF: F = value; break;
            case kParamG: G = value; break;
            case kParamH: H = value; break;
            default: break; // unknown parameter, shouldn't happen!
        }
    }

    float get_parameter_value(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return A; break;
            case kParamB: return B; break;
            case kParamC: return C; break;
            case kParamD: return D; break;
            case kParamE: return E; break;
            case kParamF: return F; break;
            case kParamG: return G; break;
            case kParamH: return H; break;

            default: break;
        }
        return 0.0;
    }

    T get_parameter_default(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return 0.5; break;
            case kParamB: return 0.5; break;
            case kParamC: return 0.5; break;
            case kParamD: return 0.5; break;
            case kParamE: return 0.5; break;
            case kParamF: return 0.5; break;
            case kParamG: return 0.5; break;
            case kParamH: return 0.5; break;

            default: break;
        }
        return 0.0;
    }

    constexpr std::string_view get_parameter_name(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "high"; break;
            case kParamB: return "hmid"; break;
            case kParamC: return "lmid"; break;
            case kParamD: return "bass"; break;
            case kParamE: return "highf"; break;
            case kParamF: return "hmidf"; break;
            case kParamG: return "lmidf"; break;
            case kParamH: return "bassf"; break;

            default: break;
        }
        return {};
    }

    constexpr std::string_view get_parameter_title(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "High"; break;
            case kParamB: return "HMid"; break;
            case kParamC: return "LMid"; break;
            case kParamD: return "Bass"; break;
            case kParamE: return "HighF"; break;
            case kParamF: return "HMidF"; break;
            case kParamG: return "LMidF"; break;
            case kParamH: return "BassF"; break;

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
            case kParamC: float2string(C, text, kVstMaxParamStrLen); break;
            case kParamD: float2string(D, text, kVstMaxParamStrLen); break;
            case kParamE: float2string(E, text, kVstMaxParamStrLen); break;
            case kParamF: float2string(F, text, kVstMaxParamStrLen); break;
            case kParamG: float2string(G, text, kVstMaxParamStrLen); break;
            case kParamH: float2string(H, text, kVstMaxParamStrLen); break;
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
            case kParamC: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamD: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamE: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamF: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamG: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamH: vst_strncpy(text, "", kVstMaxParamStrLen); break;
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

        double overallscale = 1.0;
        overallscale /= 44100.0;
        overallscale *= Effect<T>::getSampleRate();
        // begin BezEQ4 control setup
        double highGain = (pow(A + 0.5, 3.0) + 2.0) * 0.3333333;
        double hmidGain = (pow(B + 0.5, 3.0) + 2.0) * 0.3333333;
        double lmidGain = (pow(C + 0.5, 3.0) + 2.0) * 0.3333333;
        double bassGain = (pow(D + 0.5, 3.0) + 2.0) * 0.3333333;
        double trebleRef = E - 0.3;
        double highmidRef = F - 0.5;
        double lowmidRef = G - 0.7;
        double bassRef = H - 0.9;
        double HMderez = 0.75 + (trebleRef * 0.25);
        double LMderez = 0.25 + (bassRef * 0.25);
        double Mderez = ((HMderez + LMderez + highmidRef + lowmidRef) * 0.25);
        HMderez /= overallscale;
        Mderez /= overallscale;
        LMderez /= overallscale;
        if (HMderez > 1.0) {
            HMderez = 1.0;
        }
        int stepped = 999999;
        if (HMderez > 0.000001) {
            stepped = (int)(1.0 / HMderez);
        }
        HMderez = 0.99999999 / stepped;
        double HMtrim = 1.0 - (HMderez * ((double)stepped / (stepped + 1.0)));
        stepped = 999999;
        if (Mderez > 0.000001) {
            stepped = (int)(1.0 / Mderez);
        }
        Mderez = 0.99999999 / stepped;
        double Mtrim = 1.0 - (Mderez * ((double)stepped / (stepped + 1.0)));
        stepped = 999999;
        if (LMderez > 0.000001) {
            stepped = (int)(1.0 / LMderez);
        }
        LMderez = 0.99999999 / stepped;
        double LMtrim = 1.0 - (LMderez * ((double)stepped / (stepped + 1.0)));
        double highQ = 0.84 + ((highmidRef - trebleRef) * 0.1666666);
        double midQ = 0.84 + ((lowmidRef - highmidRef) * 0.1666666);
        double lowQ = 0.84 + ((bassRef - lowmidRef) * 0.1666666);
        // end BezEQ4 control setup
        while (--sampleFrames >= 0) {
            double inputSampleL = *in1;
            double inputSampleR = *in2;
            if (fabs(inputSampleL) < 1.18e-23) {
                inputSampleL = fpdL * 1.18e-17;
            }
            if (fabs(inputSampleR) < 1.18e-23) {
                inputSampleR = fpdR * 1.18e-17;
            }
            // begin BezEQ4
            for (int p = 0; p < 3; p++) {
                double highL = inputSampleL;
                double highR = inputSampleR;
                bezEQ[bez_HMcycle][p] += HMderez;
                bezEQ[bez_HMAL][p] += (highL * HMderez);
                bezEQ[bez_HMAR][p] += (highR * HMderez);
                if (bezEQ[bez_HMcycle][p] > HMtrim) {
                    bezEQ[bez_HMDL][p] = bezEQ[bez_HMCL][p];
                    bezEQ[bez_HMCL][p] = bezEQ[bez_HMBL][p];
                    bezEQ[bez_HMBL][p] = bezEQ[bez_HMAL][p] * (0.5 - (HMderez * 0.082));
                    bezEQ[bez_HMAL][p] = 0.0;
                    bezEQ[bez_HMcycle][p] = 0.0;
                    bezEQ[bez_HMDR][p] = bezEQ[bez_HMCR][p];
                    bezEQ[bez_HMCR][p] = bezEQ[bez_HMBR][p];
                    bezEQ[bez_HMBR][p] = bezEQ[bez_HMAR][p] * (0.5 - (HMderez * 0.082));
                    bezEQ[bez_HMAR][p] = 0.0;
                    bezEQ[bez_HMcycle][p] = 0.0;
                }
                double X = bezEQ[bez_HMcycle][p];
                double hmidL = bezEQ[bez_HMCL][p] + (bezEQ[bez_HMDL][p] * (1.0 - X) * (1.0 - X));
                hmidL += (bezEQ[bez_HMCL][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_HMBL][p] * X * X);
                hmidL *= highQ;
                highL -= hmidL; // final high and hmid
                double hmidR = bezEQ[bez_HMCR][p] + (bezEQ[bez_HMDR][p] * (1.0 - X) * (1.0 - X));
                hmidR += (bezEQ[bez_HMCR][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_HMBR][p] * X * X);
                hmidR *= highQ;
                highR -= hmidR; // final high and hmid
                bezEQ[bez_Mcycle][p] += Mderez;
                bezEQ[bez_MAL][p] += (hmidL * Mderez);
                bezEQ[bez_MAR][p] += (hmidR * Mderez);
                if (bezEQ[bez_Mcycle][p] > Mtrim) {
                    bezEQ[bez_MDL][p] = bezEQ[bez_MCL][p];
                    bezEQ[bez_MCL][p] = bezEQ[bez_MBL][p];
                    bezEQ[bez_MBL][p] = bezEQ[bez_MAL][p] * (0.5 - (Mderez * 0.082));
                    bezEQ[bez_MAL][p] = 0.0;
                    bezEQ[bez_Mcycle][p] = 0.0;
                    bezEQ[bez_MDR][p] = bezEQ[bez_MCR][p];
                    bezEQ[bez_MCR][p] = bezEQ[bez_MBR][p];
                    bezEQ[bez_MBR][p] = bezEQ[bez_MAR][p] * (0.5 - (Mderez * 0.082));
                    bezEQ[bez_MAR][p] = 0.0;
                    bezEQ[bez_Mcycle][p] = 0.0;
                }
                X = bezEQ[bez_Mcycle][p];
                double lmidL = bezEQ[bez_MCL][p] + (bezEQ[bez_MDL][p] * (1.0 - X) * (1.0 - X));
                lmidL += (bezEQ[bez_MCL][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_MBL][p] * X * X);
                lmidL *= midQ;
                hmidL -= lmidL; // final hmid and lmid
                double lmidR = bezEQ[bez_MCR][p] + (bezEQ[bez_MDR][p] * (1.0 - X) * (1.0 - X));
                lmidR += (bezEQ[bez_MCR][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_MBR][p] * X * X);
                lmidR *= midQ;
                hmidR -= lmidR; // final hmid and lmid
                bezEQ[bez_LMcycle][p] += LMderez;
                bezEQ[bez_LMAL][p] += (lmidL * LMderez);
                bezEQ[bez_LMAR][p] += (lmidR * LMderez);
                if (bezEQ[bez_LMcycle][p] > LMtrim) {
                    bezEQ[bez_LMDL][p] = bezEQ[bez_LMCL][p];
                    bezEQ[bez_LMCL][p] = bezEQ[bez_LMBL][p];
                    bezEQ[bez_LMBL][p] = bezEQ[bez_LMAL][p] * (0.5 - (LMderez * 0.082));
                    bezEQ[bez_LMAL][p] = 0.0;
                    bezEQ[bez_LMcycle][p] = 0.0;
                    bezEQ[bez_LMDR][p] = bezEQ[bez_LMCR][p];
                    bezEQ[bez_LMCR][p] = bezEQ[bez_LMBR][p];
                    bezEQ[bez_LMBR][p] = bezEQ[bez_LMAR][p] * (0.5 - (LMderez * 0.082));
                    bezEQ[bez_LMAR][p] = 0.0;
                    bezEQ[bez_LMcycle][p] = 0.0;
                }
                X = bezEQ[bez_LMcycle][p];
                double bassL = bezEQ[bez_LMCL][p] + (bezEQ[bez_LMDL][p] * (1.0 - X) * (1.0 - X));
                bassL += (bezEQ[bez_LMCL][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_LMBL][p] * X * X);
                bassL *= lowQ;
                lmidL -= bassL; // final lmid and bass
                double bassR = bezEQ[bez_LMCR][p] + (bezEQ[bez_LMDR][p] * (1.0 - X) * (1.0 - X));
                bassR += (bezEQ[bez_LMCR][p] * 2.0 * (1.0 - X) * X) + (bezEQ[bez_LMBR][p] * X * X);
                bassR *= lowQ;
                lmidR -= bassR; // final lmid and bass
                inputSampleL = (highL * highGain) + (hmidL * hmidGain) + (lmidL * lmidGain) + (bassL * bassGain);
                inputSampleR = (highR * highGain) + (hmidR * hmidGain) + (lmidR * lmidGain) + (bassR * bassGain);
            }
            // end BezEQ4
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
            // inputSampleR += ((double(fpdR)-uint32_t(0x7fffffff)) * 3.553e-44l * pow(2,expon+62));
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
} // namespace airwindohhs::bezeq4
