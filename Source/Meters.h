#pragma once
#include <JuceHeader.h>

#define FPS         60
#define RT          0.25f
#define DB_FLOOR    -48.0f

class Meter : public Component, public Timer 
{
public:
    Meter()
    {
        startTimerHz(FPS);
    }

    ~Meter()
    {
        stopTimer();
    }

    void paint(Graphics& g) override = 0;

    void resized() override 
    {
    }

private:

    void timerCallback() override
    {
        repaint();
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Meter)
};

class StereoMeter : public Meter
{
public:
    StereoMeter()
        : alpha(exp(-1.0f / (FPS * RT)))
    {
    }

    ~StereoMeter()
    {
    }

    void paint(Graphics& g) override
    {
        auto W = getWidth();
        auto H = getHeight();

        g.fillAll(Colours::black);

        g.setColour(Colours::grey);
        g.drawRect(0, 0, W, H, 1);

        for (int ch = 0; ch < 2; ch++)
        {

            if (observedEnvelope[ch] != nullptr)
            {
                auto envelopeSnapshot = observedEnvelope[ch]->get();
                observedEnvelope[ch]->set(envelopeSnapshot * alpha);

                auto peak = Decibels::gainToDecibels(envelopeSnapshot);

                auto barHeight = jmap(peak, DB_FLOOR, 0.0f, 0.0f, H - 2.0f);
                barHeight = jlimit(0.0f, H - 2.0f, barHeight);

                auto topColour = peak >= 0.0f ? Colours::red : Colours::yellow;
                ColourGradient filler = ColourGradient(
                    Colours::blue, 0, H,
                    topColour, 0, 0,
                    false);

                filler.addColour(0.81, Colours::green);

                g.setGradientFill(filler);
                float barWidth = W / 2.0f - 1.0f;
                g.fillRect(1.0f + ch * (barWidth), H - 1.0f - barHeight, barWidth, barHeight);

            }

        }

    }

    void connectTo(Atomic<float>& targetLeft, Atomic<float>& targetRight)
    {
        observedEnvelope[0] = &targetLeft;
        observedEnvelope[1] = &targetRight;
    }

private:

    Atomic<float>* observedEnvelope[2] = {nullptr, nullptr};

    float alpha;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StereoMeter)
};
