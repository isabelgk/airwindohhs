#pragma once
#include "effect.hpp"
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace airwindohhs::purestconsole4 {

constexpr std::string_view k_name{ "PurestConsole4" };
constexpr std::string_view k_short_description{
    "PurestConsole4 is the essence of Airwindows Console."
};
constexpr std::string_view k_long_description{
    "How do you improve the simplest possible form of Console, a simple sin()/asin() pair that predistorts, then undistorts, each channel so the sounds come out unaltered (not even aliasing!) but the way they combine is Console-ized? PurestConsole4 is the answer to that. It starts by using Longhand (or the asin() version of it) for all the processing, running at long double resolution. On top of that, the same derivative distortion-product processing I've used in Weave and the unreleased new version of TapeHack is in place on both the saturation and anti-saturation stages, even though the saturation is so very soft that there's hardly anything for it to work with. Doesn't matter, doing it anyway, there's no limit to how far to push this one. Finally, rather than use ordinary forms of zipper-noise reduction, it's got the Smooth control… which means it's Bezier splines doing the transitions between settings. The default setting of 0.5 is fast enough to respond to everything but slow enough to catch any zippering, but you can keep turning up Smooth until every control motion is slowed to imperceptibilty: the way the splines work, you don't abruptly switch over to a control motion, you fade in and out of any control-shift no matter how small. When an Airwindows plugin says 'smooth' on a control, it really really means it. Except there's one final detail: when you see Channel | Buss (or Cha|Bus on a retro VST2) on an Airwindows Console plugin, it means the one plugin can do either thing, set it to what you need. But ALSO you can set it to the exact middle for a bypass where only the tone shaping (or here, the smoothed fader and pan) are in play. And then also also, it gives you an alternate way to fade. To pull back the level, you can turn the fader down, and that's normal. Or, if you sneakily lower the Channel control to be closer to 0.5, what you're doing is a subtle dry/wet between what Channel is supposed to do, and bypassing it. And when Channel is distorting… you're manipulating Console itself to have a subtly different transfer function that leans in the direction of the buss processing, meaning it's anti-distorting… and that drops things back in the stereo picture. So you have the fader option for make thing quieter… and the extra option of quieter and a bit farther back in the image. The same works on the buss, but it reduces the amount of glue and Console effect when you use that to bring stuff forward. But for a very subtle effect on the whole texture of the track? It's there for you if that's what works in your situation. There's several people eagerly awaiting PurestConsole4. You're welcome to join them, except the wait is over, here you are :)"
};
constexpr std::string_view k_tags{
    "consoles"
};

template <typename T>
class PurestConsole4 final : public Effect<T>
{
    static constexpr int kNumPrograms = 0;
    static constexpr int kNumInputs = 2;
    static constexpr int kNumOutputs = 2;
    static constexpr unsigned long kUniqueId = 'pc4a';
    float MDE;
    float SMO;
    float PAN;
    float FAD;
    enum
    {
        bezierGainL_A,
        bezierGainL_B,
        bezierGainL_C,
        bezierGainL_Out,
        bezierGainR_A,
        bezierGainR_B,
        bezierGainR_C,
        bezierGainR_Out,
        bezier_cycle,
        bezier_total
    }; // control smoothing as basic use of bezier curves
    double bezier[bezier_total];
    enum
    {
        bip_dvLA,
        bip_dvLB,
        bip_dvLC,
        bip_dvLD,
        bip_pvLA,
        bip_pvLB,
        bip_pvLC,
        bip_pvLD,
        bip_dvRA,
        bip_dvRB,
        bip_dvRC,
        bip_dvRD,
        bip_pvRA,
        bip_pvRB,
        bip_pvRC,
        bip_pvRD,
        bip_total // each distortion section can have one of these, it stacks well
    }; // not remotely elliptic BLEP antialiasing, instead it is derivative BIP :D
    double bip[bip_total];
    uint32_t fpdL;
    uint32_t fpdR;
    // default stuff

  public:
    PurestConsole4()
    {
        MDE = 0.0;
        SMO = 0.5;
        PAN = 0.5;
        FAD = 1.0;
        for (int x = 0; x < bezier_total; x++) {
            bezier[x] = 0.0;
        }
        for (int x = 0; x < bip_total; x++) {
            bip[x] = 0.0;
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
        kNumParameters = 4
    };

    void set_parameter_value(int index, float value)
    {
        switch (index) {
            case kParamA: MDE = value; break;
            case kParamB: SMO = value; break;
            case kParamC: PAN = value; break;
            case kParamD: FAD = value; break;
            default: break; // unknown parameter, shouldn't happen!
        }
    }

    float get_parameter_value(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return MDE; break;
            case kParamB: return SMO; break;
            case kParamC: return PAN; break;
            case kParamD: return FAD; break;

            default: break;
        }
        return 0.0;
    }

    T get_parameter_default(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return 0.0; break;
            case kParamB: return 0.5; break;
            case kParamC: return 0.5; break;
            case kParamD: return 1.0; break;

            default: break;
        }
        return 0.0;
    }

    constexpr std::string_view get_parameter_name(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "chabus"; break;
            case kParamB: return "smooth"; break;
            case kParamC: return "pan"; break;
            case kParamD: return "fader"; break;

            default: break;
        }
        return {};
    }

    constexpr std::string_view get_parameter_title(int index)
    {
        switch (static_cast<params>(index)) {
            case kParamA: return "Cha/Bus"; break;
            case kParamB: return "Smooth"; break;
            case kParamC: return "Pan"; break;
            case kParamD: return "Fader"; break;

            default: break;
        }
        return {};
    }

    std::string get_parameter_display(int index) const
    {
        std::string text;
        switch (index) {
            case kParamA: float2string(MDE, text, kVstMaxParamStrLen); break;
            case kParamB: float2string(SMO, text, kVstMaxParamStrLen); break;
            case kParamC: float2string(PAN, text, kVstMaxParamStrLen); break;
            case kParamD: float2string(FAD, text, kVstMaxParamStrLen); break;
            default: break; // unknown parameter, shouldn't happen!
        } // this displays the values and handles 'popups' where it's discrete choices

        return text;
    }

    std::string get_parameter_label(int index) const
    {
        std::string text;
        switch (index) {
            case kParamA: vst_strncpy(text, "mode", kVstMaxParamStrLen); break;
            case kParamB: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamC: vst_strncpy(text, "", kVstMaxParamStrLen); break;
            case kParamD: vst_strncpy(text, "", kVstMaxParamStrLen); break;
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
        double bezierRez = fmax(pow((1.0 - SMO) * 0.25, 3.0) / overallscale, 0.00001);
        int stepped = 999999;
        if (bezierRez > 0.000001) {
            stepped = (int)(1.0 / bezierRez);
        }
        bezierRez = 0.99999999 / stepped;
        double bezierTrim = 1.0 - (bezierRez * ((double)stepped / (stepped + 1.0)));
        // manages the overall Bezier control smoothing system plugin-wide and feed all controls
        // into bezier[] as just 0-1 values, unprocessed. do it IN the control smoothing engine
        double pluginMode = MDE;
        while (--sampleFrames >= 0) {
            double inputSampleL = *in1;
            double inputSampleR = *in2;
            if (fabs(inputSampleL) < 1.18e-23) {
                inputSampleL = fpdL * 1.18e-17;
            }
            if (fabs(inputSampleR) < 1.18e-23) {
                inputSampleR = fpdR * 1.18e-17;
            }
            if (pluginMode > 0.5) {
                double dryL = inputSampleL;
                inputSampleL = fmax(fmin(inputSampleL, 1.1), -1.1); // buss
                long double X = inputSampleL;
                X *= X; // long double for even
                long double temp = inputSampleL * X; // the initial multiplies
                inputSampleL += temp * 0.16666666666666666666666666666666666;
                temp *= X;
                inputSampleL += temp * 0.075;
                temp *= X;
                inputSampleL += temp * 0.04464285714285714285714285714285714;
                temp *= X;
                inputSampleL += temp * 0.03038194444444444444444444444444444;
                temp *= X;
                inputSampleL += temp * 0.02237215909090909090909090909090909;
                temp *= X;
                inputSampleL += temp * 0.01735276442307692307692307692307692;
                temp *= X;
                inputSampleL += temp * 0.01396484375;
                temp *= X;
                inputSampleL += temp * 0.01155180089613970588235294117647058;
                temp *= X;
                inputSampleL += temp * 0.00976160952919407894736842105263157;
                temp *= X;
                inputSampleL += temp * 0.00839033580961681547619047619047619;
                bip[bip_dvLA] = dryL - inputSampleL; // these are derivatives: raw clip is position
                bip[bip_dvLB] = bip[bip_pvLA] - bip[bip_dvLA];
                bip[bip_pvLA] = bip[bip_dvLA]; // velocity
                bip[bip_dvLC] = bip[bip_pvLB] - bip[bip_dvLB];
                bip[bip_pvLB] = bip[bip_dvLB]; // acceleration
                bip[bip_dvLD] = bip[bip_pvLC] - bip[bip_dvLC];
                bip[bip_pvLC] = bip[bip_dvLC]; // jerk
                double bip_dvE = bip[bip_pvLD] - bip[bip_dvLD];
                bip[bip_pvLD] = bip[bip_dvLD]; // snap
                inputSampleL *= (1.0 + (fabs(bip[bip_dvLC]) * 0.0618) + (fabs(bip[bip_dvLD]) * -0.05982) + (fabs(bip_dvE) * 0.0206));
                double dryR = inputSampleR;
                inputSampleR = fmax(fmin(inputSampleR, 1.1), -1.1);
                X = inputSampleR;
                X *= X; // long double for even
                temp = inputSampleR * X; // the initial multiplies
                inputSampleR += temp * 0.16666666666666666666666666666666666;
                temp *= X;
                inputSampleR += temp * 0.075;
                temp *= X;
                inputSampleR += temp * 0.04464285714285714285714285714285714;
                temp *= X;
                inputSampleR += temp * 0.03038194444444444444444444444444444;
                temp *= X;
                inputSampleR += temp * 0.02237215909090909090909090909090909;
                temp *= X;
                inputSampleR += temp * 0.01735276442307692307692307692307692;
                temp *= X;
                inputSampleR += temp * 0.01396484375;
                temp *= X;
                inputSampleR += temp * 0.01155180089613970588235294117647058;
                temp *= X;
                inputSampleR += temp * 0.00976160952919407894736842105263157;
                temp *= X;
                inputSampleR += temp * 0.00839033580961681547619047619047619;
                // retain mantissa of a long double increasing power function
                // long double probably doesn't handle more than 36 digits or so
                bip[bip_dvRA] = dryR - inputSampleR; // these are derivatives: raw clip is position
                bip[bip_dvRB] = bip[bip_pvRA] - bip[bip_dvRA];
                bip[bip_pvRA] = bip[bip_dvRA]; // velocity
                bip[bip_dvRC] = bip[bip_pvRB] - bip[bip_dvRB];
                bip[bip_pvRB] = bip[bip_dvRB]; // acceleration
                bip[bip_dvRD] = bip[bip_pvRC] - bip[bip_dvRC];
                bip[bip_pvRC] = bip[bip_dvRC]; // jerk
                bip_dvE = bip[bip_pvRD] - bip[bip_dvRD];
                bip[bip_pvRD] = bip[bip_dvRD]; // snap
                inputSampleR *= (1.0 + (fabs(bip[bip_dvRC]) * 0.0618) + (fabs(bip[bip_dvRD]) * -0.05982) + (fabs(bip_dvE) * 0.0206));
                if (pluginMode < 1.0f) {
                    inputSampleL = (dryL * (1.0 - ((pluginMode - 0.5) * 2.0))) + (inputSampleL * ((pluginMode - 0.5) * 2.0));
                    inputSampleR = (dryR * (1.0 - ((pluginMode - 0.5) * 2.0))) + (inputSampleR * ((pluginMode - 0.5) * 2.0));
                }
            } // engage pluginMode, buss
            // begin Bezier control smoothing engine
            bezier[bezier_cycle] += bezierRez;
            if (bezier[bezier_cycle] > bezierTrim) {
                bezier[bezier_cycle] = 0.0;
                bezier[bezierGainL_C] = bezier[bezierGainL_B];
                bezier[bezierGainL_B] = bezier[bezierGainL_A];
                bezier[bezierGainR_C] = bezier[bezierGainR_B];
                bezier[bezierGainR_B] = bezier[bezierGainR_A];
                // one of these bucket brigade lines for every smoothed control
                // begin expensive control calculations
                double gain = FAD * 1.414213562373094; // Pan will pad this
                bezier[bezierGainL_A] = gain * sin(M_PI_2 - (PAN * M_PI_2));
                bezier[bezierGainR_A] = gain * sin(PAN * M_PI_2);
                // end expensive control calculations
            }
            double lerp = bezier[bezier_cycle];
            if (bezier[bezierGainL_Out] != bezier[bezierGainL_A]) {
                bezier[bezierGainL_Out] = (bezier[bezierGainL_B] + (bezier[bezierGainL_C] * (1.0 - lerp) * (1.0 - lerp)) + (bezier[bezierGainL_B] * 2.0 * (1.0 - lerp) * lerp) + (bezier[bezierGainL_A] * lerp * lerp)) * 0.5;
            }
            if (bezier[bezierGainR_Out] != bezier[bezierGainR_A]) {
                bezier[bezierGainR_Out] = (bezier[bezierGainR_B] + (bezier[bezierGainR_C] * (1.0 - lerp) * (1.0 - lerp)) + (bezier[bezierGainR_B] * 2.0 * (1.0 - lerp) * lerp) + (bezier[bezierGainR_A] * lerp * lerp)) * 0.5;
            }
            // end Bezier control smoothing engine
            inputSampleL *= bezier[bezierGainL_Out];
            inputSampleR *= bezier[bezierGainR_Out];
            if (pluginMode <= 0.5) {
                double dryL = inputSampleL;
                inputSampleL = fmax(fmin(inputSampleL, M_PI_2), -M_PI_2); // channel
                long double X = inputSampleL;
                X *= X; // long double for even
                long double temp = inputSampleL * X; // the initial multiplies
                inputSampleL -= temp * 0.16666666666666666666666666666666666;
                temp *= X;
                inputSampleL += temp * 0.00833333333333333333333333333333333;
                temp *= X;
                inputSampleL -= temp * 0.00019841269841269841269841269841269;
                temp *= X;
                inputSampleL += temp * 0.00000275573192239858906525573192239;
                temp *= X;
                inputSampleL -= temp * 0.00000002505210838544171877521083854;
                temp *= X;
                inputSampleL += temp * 0.00000000016059043836821614599392377;
                temp *= X;
                inputSampleL -= temp * 0.00000000000076471637318198164759011;
                temp *= X;
                inputSampleL += temp * 0.00000000000000281145725434552076319;
                temp *= X;
                inputSampleL -= temp * 0.00000000000000000822063524662432971;
                temp *= X;
                inputSampleL += temp * 0.00000000000000000001957294106339126;
                bip[bip_dvLA] = dryL - inputSampleL; // these are derivatives: raw clip is position
                bip[bip_dvLB] = bip[bip_pvLA] - bip[bip_dvLA];
                bip[bip_pvLA] = bip[bip_dvLA]; // velocity
                bip[bip_dvLC] = bip[bip_pvLB] - bip[bip_dvLB];
                bip[bip_pvLB] = bip[bip_dvLB]; // acceleration
                bip[bip_dvLD] = bip[bip_pvLC] - bip[bip_dvLC];
                bip[bip_pvLC] = bip[bip_dvLC]; // jerk
                double bip_dvE = bip[bip_pvLD] - bip[bip_dvLD];
                bip[bip_pvLD] = bip[bip_dvLD]; // snap
                inputSampleL *= (1.0 + (fabs(bip[bip_dvLC]) * 0.0618) + (fabs(bip[bip_dvLD]) * -0.05982) + (fabs(bip_dvE) * 0.0206));
                double dryR = inputSampleR;
                inputSampleR = fmax(fmin(inputSampleR, M_PI_2), -M_PI_2);
                X = inputSampleR;
                X *= X; // long double for even
                temp = inputSampleR * X; // the initial multiplies
                inputSampleR -= temp * 0.16666666666666666666666666666666666;
                temp *= X;
                inputSampleR += temp * 0.00833333333333333333333333333333333;
                temp *= X;
                inputSampleR -= temp * 0.00019841269841269841269841269841269;
                temp *= X;
                inputSampleR += temp * 0.00000275573192239858906525573192239;
                temp *= X;
                inputSampleR -= temp * 0.00000002505210838544171877521083854;
                temp *= X;
                inputSampleR += temp * 0.00000000016059043836821614599392377;
                temp *= X;
                inputSampleR -= temp * 0.00000000000076471637318198164759011;
                temp *= X;
                inputSampleR += temp * 0.00000000000000281145725434552076319;
                temp *= X;
                inputSampleR -= temp * 0.00000000000000000822063524662432971;
                temp *= X;
                inputSampleR += temp * 0.00000000000000000001957294106339126;
                // retain mantissa of a long double increasing power function
                // long double probably doesn't handle more than 36 digits or so
                bip[bip_dvRA] = dryR - inputSampleR; // these are derivatives: raw clip is position
                bip[bip_dvRB] = bip[bip_pvRA] - bip[bip_dvRA];
                bip[bip_pvRA] = bip[bip_dvRA]; // velocity
                bip[bip_dvRC] = bip[bip_pvRB] - bip[bip_dvRB];
                bip[bip_pvRB] = bip[bip_dvRB]; // acceleration
                bip[bip_dvRD] = bip[bip_pvRC] - bip[bip_dvRC];
                bip[bip_pvRC] = bip[bip_dvRC]; // jerk
                bip_dvE = bip[bip_pvRD] - bip[bip_dvRD];
                bip[bip_pvRD] = bip[bip_dvRD]; // snap
                inputSampleR *= (1.0 + (fabs(bip[bip_dvRC]) * 0.0618) + (fabs(bip[bip_dvRD]) * -0.05982) + (fabs(bip_dvE) * 0.0206));
                if (pluginMode > 0.0f) {
                    inputSampleL = (inputSampleL * (1.0 - (pluginMode * 2.0))) + (dryL * (pluginMode * 2.0));
                    inputSampleR = (inputSampleR * (1.0 - (pluginMode * 2.0))) + (dryR * (pluginMode * 2.0));
                }
            } // engage pluginMode, channel version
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
} // namespace airwindohhs::purestconsole4
