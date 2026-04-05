#include "ComputerCard.h"

// Karplus-Strong like resonator
// Input1    : Excitation source, it needs to be noise-like 
// Main knob : pitch
// X knob    : decay / damping
// Y knob    : wet/dry mix 
// Switch    : tone (Middle=neutral, Up=mellow)
// CvIn1     : pitch CV 
// CvIn2     : resonance CV
// PulseOut1 : transient trigger
// PulseOut2 : resonator gate

static constexpr int MAX_DELAY_SAMPLES = 2400;
static constexpr int MIN_DELAY_SAMPLES = 12;
static constexpr int MAX_KNOB_RANGE = 4095;
static constexpr int MIN_AUDIO_OUTPUT = -2048;
static constexpr int MAX_AUDIO_OUTPUT = 2047;
static constexpr int HPF_MIN_THRESHOLD = -512;
static constexpr int HPF_MAX_THRESHOLD = 512;
static constexpr int ENV_DECAY = MAX_KNOB_RANGE - 1;
static constexpr int DURATION_IN_SAMPLES = 480;
static constexpr int BASE_DECAY = 3481;
static constexpr int DECAY_SCALE = 610;
static constexpr int HPF_SCALE_FACTOR = 3941;

class KarplusStrong : public ComputerCard
{
    int16_t delay_buf[MAX_DELAY_SAMPLES] = {};
    int write_pos = 0;

    int32_t hpf_prev_in = 0;
    int32_t hpf_state = 0;

    int trigger_hold = 0;
    int32_t resonator_env = 0;

public:
    void __not_in_flash_func(ProcessSample)() override
    {
		// Main knob: pitch
        int32_t pitch_val = KnobVal(Knob::Main) + CVIn1();
        if (pitch_val < 0)    pitch_val = 0;
        if (pitch_val > MAX_KNOB_RANGE) pitch_val = MAX_KNOB_RANGE;
        int32_t delay_len = MIN_DELAY_SAMPLES
            + (pitch_val * (MAX_DELAY_SAMPLES - MIN_DELAY_SAMPLES)) / MAX_KNOB_RANGE;

		// X knob: decay/damping 
		int32_t decay_val = KnobVal(Knob::X) + (CVIn2() * DECAY_SCALE) / 2048;
        if (decay_val < 0)    decay_val = 0;
        if (decay_val > MAX_KNOB_RANGE) decay_val = MAX_KNOB_RANGE;
        int32_t decay = BASE_DECAY + (decay_val * 610) / MAX_KNOB_RANGE;

        // Y knob: wet/dry mix
        int32_t wet = KnobVal(Knob::Y);
        int32_t dry = MAX_KNOB_RANGE - wet;

        int32_t blend_num;
        switch (SwitchVal()) {
            case Switch::Up:   blend_num = 4; break; 
            default:           blend_num = 2; break;
        }

        int read_pos = write_pos - (int)delay_len;
        if (read_pos < 0) read_pos += MAX_DELAY_SAMPLES;

        int next_pos = read_pos + 1;
        if (next_pos >= MAX_DELAY_SAMPLES) next_pos = 0;

        int16_t input     = AudioIn1();
        int16_t cur       = delay_buf[read_pos];
        int16_t neighbour = delay_buf[next_pos];

        // High-pass filter
        int32_t hpf = (HPF_SCALE_FACTOR * 
			(hpf_state + (int32_t)input - hpf_prev_in)
		) >> MIN_DELAY_SAMPLES;
        
		hpf_state   = hpf;
        hpf_prev_in = input;

        // Low-pass filter
		int32_t lpf = ((int32_t)cur * (4 - blend_num) + (int32_t)neighbour * blend_num) / 4;
        int32_t new_val = ((int32_t)lpf * decay) / 4096 + (int32_t)input;

        if (new_val > MAX_AUDIO_OUTPUT) new_val = MAX_AUDIO_OUTPUT;
        if (new_val < MIN_AUDIO_OUTPUT) new_val = MIN_AUDIO_OUTPUT;

        delay_buf[write_pos] = (int16_t)new_val;

		int32_t out = (((int32_t)input * dry) >> MIN_DELAY_SAMPLES) 
			+ (((int32_t)cur * wet) >> MIN_DELAY_SAMPLES);

        if (out > MAX_AUDIO_OUTPUT) out = MAX_AUDIO_OUTPUT;
        if (out < MIN_AUDIO_OUTPUT) out = MIN_AUDIO_OUTPUT;

        AudioOut1((int16_t)out);
        AudioOut2((int16_t)out);

        // PulseOut1: transient trigger.
    	if (trigger_hold > 0) {
            trigger_hold--;
        } else if (hpf > HPF_MAX_THRESHOLD || hpf < HPF_MIN_THRESHOLD) {
            trigger_hold = DURATION_IN_SAMPLES;
        }
        PulseOut1(trigger_hold > 432);

        // PulseOut2: resonator gate.
        int32_t abs_cur = cur < 0 ? -(int32_t)cur : (int32_t)cur;
        if (abs_cur > resonator_env) {
            resonator_env = abs_cur;
        } else {
            resonator_env = (resonator_env * ENV_DECAY) >> MIN_DELAY_SAMPLES;
        }
        PulseOut2(resonator_env > 100);

        // LED 4 
		LedBrightness(4, (uint16_t)((trigger_hold * MAX_KNOB_RANGE) / DURATION_IN_SAMPLES));

        // LED 5 
		LedBrightness(5, (uint16_t)(resonator_env * 2));

        write_pos++;
        if (write_pos >= MAX_DELAY_SAMPLES) write_pos = 0;
    }
};

int main()
{
    KarplusStrong ks;
    ks.EnableNormalisationProbe();
    ks.Run();
}
