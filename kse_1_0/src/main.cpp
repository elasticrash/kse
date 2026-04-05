#include "ComputerCard.h"

// Karplus-Strong like resonator
// Input1    : Excitation source, it needs to be noise-like 
// Main knob : pitch
// X knob    : decay / damping
// Y knob    : wet/dry mix 
// Switch    : tone (Middle=neutral, Up=mellow)

static constexpr int MAX_DELAY_SAMPLES = 2400;
static constexpr int MIN_DELAY_SAMPLES = 12;
static constexpr int BASE_DECAY = 3481;
static constexpr int MAX_KNOB_RANGE = 4095;
static constexpr int MIN_AUDIO_OUTPUT = -2048;
static constexpr int MAX_AUDIO_OUTPUT = 2047;

class KarplusStrong : public ComputerCard
{
    int16_t delay_buf[MAX_DELAY_SAMPLES] = {};
    int write_pos = 0;

public:
    void __not_in_flash_func(ProcessSample)() override
    {
        // Main knob: pitch 
        int32_t delay_len = MIN_DELAY_SAMPLES
            + ((int64_t)KnobVal(Knob::Main) * (MAX_DELAY_SAMPLES - MIN_DELAY_SAMPLES)) / MAX_KNOB_RANGE;

        // X knob: decay 
		int32_t decay = BASE_DECAY + ((int64_t)KnobVal(Knob::X) * 610) / MAX_KNOB_RANGE;

        // Y knob: wet/dry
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

        int16_t input    = AudioIn1();
        int16_t cur      = delay_buf[read_pos];
        int16_t neighbour = delay_buf[next_pos];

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
