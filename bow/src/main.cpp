#include "ComputerCard.h"

// Bow  
// 
// AudioIn1   : voice
// AudioOut1/2: output
// Main knob  : pitch 
// X knob     : pressure 
// Y knob     : depth
// Switch     : tone 
// CvIn1      : pitch
// CvIn2      : pressure
// PulseOut2  : Resonator gate

static constexpr int MAX_DELAY_SAMPLES  = 2400;
static constexpr int MIN_DELAY_SAMPLES  = 12;
static constexpr int MAX_KNOB_RANGE     = 4095;
static constexpr int MIN_AUDIO_OUTPUT   = -2048;
static constexpr int MAX_AUDIO_OUTPUT   = 2047;
static constexpr int ENV_DECAY          = MAX_KNOB_RANGE - 1;
static constexpr int VIBRATO_PERIOD     = 9600;
static constexpr int MAX_VIBRATO_DEPTH  = 8;
static constexpr int FEEDBACK_BASE      = 3950;
static constexpr int FEEDBACK_RANGE     = 160;

static inline int32_t soft_clip(int32_t x, int32_t threshold)
{
    if (x >  threshold) return  threshold + (x - threshold) / 4;
    if (x < -threshold) return -threshold + (x + threshold) / 4;
    return x;
}

class Bow : public ComputerCard
{
    int16_t delay_buf[MAX_DELAY_SAMPLES] = {};
    int     write_pos = 0;

    int32_t lfo_counter   = 0;
    int32_t resonator_env = 0;

public:
    void __not_in_flash_func(ProcessSample)() override
    {
        int32_t pitch_val = KnobVal(Knob::Main) + CVIn1();
        if (pitch_val < 0)              pitch_val = 0;
        if (pitch_val > MAX_KNOB_RANGE) pitch_val = MAX_KNOB_RANGE;
        int32_t delay_len = MIN_DELAY_SAMPLES
            + (pitch_val * (MAX_DELAY_SAMPLES - MIN_DELAY_SAMPLES)) / MAX_KNOB_RANGE;

        int32_t pressure_val = KnobVal(Knob::X) + CVIn2();
        if (pressure_val < 0)              pressure_val = 0;
        if (pressure_val > MAX_KNOB_RANGE) pressure_val = MAX_KNOB_RANGE;

        int32_t feedback      = FEEDBACK_BASE + (pressure_val * FEEDBACK_RANGE) / MAX_KNOB_RANGE;
        int32_t sat_threshold = 1800 - (pressure_val * 1500) / MAX_KNOB_RANGE; // 1800 → 300

        int32_t vibrato_depth = (KnobVal(Knob::Y) * MAX_VIBRATO_DEPTH) / MAX_KNOB_RANGE;

        int32_t blend_num;
        switch (SwitchVal()) {
            case Switch::Up:   blend_num = 4; break; 
			default:           blend_num = 2; break; 
        }

        if (++lfo_counter >= VIBRATO_PERIOD) lfo_counter = 0;
        int32_t half_period   = VIBRATO_PERIOD / 2;
        int32_t lfo_tri       = (lfo_counter < half_period)
                                ? lfo_counter
                                : VIBRATO_PERIOD - lfo_counter;
        int32_t vib_offset    = ((lfo_tri - half_period / 2) * vibrato_depth) / (half_period / 2);
        delay_len += vib_offset;
        if (delay_len < MIN_DELAY_SAMPLES)  delay_len = MIN_DELAY_SAMPLES;
        if (delay_len >= MAX_DELAY_SAMPLES) delay_len = MAX_DELAY_SAMPLES - 1;

        int read_pos = write_pos - (int)delay_len;
        if (read_pos < 0) read_pos += MAX_DELAY_SAMPLES;

        int next_pos = read_pos + 1;
        if (next_pos >= MAX_DELAY_SAMPLES) next_pos = 0;

        int16_t input     = AudioIn1();
        int16_t cur       = delay_buf[read_pos];
        int16_t neighbour = delay_buf[next_pos];

        // Low-pass filter
        int32_t lpf = ((int32_t)cur * (4 - blend_num) + (int32_t)neighbour * blend_num) / 4;

        int32_t fed = ((int32_t)lpf * feedback) / 4096;

        int32_t saturated = soft_clip(fed, sat_threshold);
        int32_t new_val = saturated + ((int32_t)input >> 3);

        if (new_val > MAX_AUDIO_OUTPUT) new_val = MAX_AUDIO_OUTPUT;
        if (new_val < MIN_AUDIO_OUTPUT) new_val = MIN_AUDIO_OUTPUT;

        delay_buf[write_pos] = (int16_t)new_val;

        AudioOut1((int16_t)new_val);
        AudioOut2((int16_t)new_val);

        // resonator gate
        int32_t abs_cur = cur < 0 ? -(int32_t)cur : (int32_t)cur;
        if (abs_cur > resonator_env) {
            resonator_env = abs_cur;
        } else {
            resonator_env = (resonator_env * ENV_DECAY) >> MIN_DELAY_SAMPLES;
        }
        PulseOut2(resonator_env > 100);

        LedBrightness(4, (uint16_t)pressure_val);
        LedBrightness(5, (uint16_t)(resonator_env * 2));

        if (++write_pos >= MAX_DELAY_SAMPLES) write_pos = 0;
    }
};

int main()
{
    Bow bow;
    bow.EnableNormalisationProbe();
    bow.Run();
}
