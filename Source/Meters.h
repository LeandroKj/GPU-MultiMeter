#pragma once
#include <JuceHeader.h>
#include <vector>

#define DB_FLOOR    -48.0f

template <typename T>
class ValueSampler : public Timer 
{
public:
    ValueSampler(float fps)
    {
        FPS = fps;
        startTimerHz(FPS);
    }

    ~ValueSampler()
    {
        stopTimer();
    }

    virtual void updateValue() = 0;

    void connectTo(Atomic<T>& target)
    {
        observedValue = &target;
    }

    T getValue() {
        if (observedValue == nullptr) return 0.0f;
        auto snap = observedValue->get();
        updateValue();
        return snap;
    }

    void addListener(Component* c)
    {
        if (c != nullptr)
        {
            listeners.push_back(c);
        }
    }

protected:
    
    Atomic<T>* observedValue;
    float FPS = 60;

private:

    std::vector<Component*> listeners;

    void timerCallback() override
    {
        //updateValue();
        for (Component* c : listeners)
        {
            c->repaint();
        }
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ValueSampler)
};

class ExpValueSampler : public ValueSampler<float>
{
public:
    ExpValueSampler(float fps, float rt)
        : ValueSampler<float>(fps)
    {
        setReleaseTime(rt);
    }

    ~ExpValueSampler()
    {}

    void updateValue() override
    {
        auto snapshot = observedValue->get();
        observedValue->set(snapshot * alpha);
    }

    void setReleaseTime(float rt)
    { 
        if (rt > 0.0f) { alpha = exp(-1.0f / (FPS * rt)); }
    }

private:
    float alpha = 0.9;
};

class StereoVUMeter : public Component
{
public:
    StereoVUMeter(float fps, float rt)
        : LSampler(fps, rt)
        , RSampler(fps, rt)
    {
        LSampler.addListener(this);
        RSampler.addListener(this);
    }

    ~StereoVUMeter()
    {
    }

    void paintChannel(const int ch, Graphics& g)
    {

        if (ch >= 2) { return; }

        float value = ch ? LSampler.getValue() : RSampler.getValue();

        auto peak = Decibels::gainToDecibels(value);

        auto barHeight = jmap(peak, DB_FLOOR, 0.0f, 0.0f, H - 2.0f);
        barHeight = jlimit(0.0f, H - 2.0f, barHeight);

        auto topColour = peak >= 0.0f ? Colours::red : Colours::yellow;
        ColourGradient filler = ColourGradient(
            Colours::blue, 0, H,
            topColour, 0, 0,
            false);

        filler.addColour(0.81, Colours::green);

        g.setGradientFill(filler);
        
        g.fillRect(1.0f + ch * (barWidth), H - 1.0f - barHeight, barWidth, barHeight);

    }

    void paint(Graphics& g) override
    {

        W = getWidth();
        H = getHeight();

        barWidth = W / 2.0f - 1.0f;

        g.fillAll(Colours::black);

        g.setColour(Colours::grey);
        g.drawRect(0, 0, W, H, 1);



        paintChannel(0, g);
        paintChannel(1, g);

    }

    void connectTo(Atomic<float>& Ltarget, Atomic<float>& Rtarget)
    {
        LSampler.connectTo(Ltarget);
        RSampler.connectTo(Rtarget);
    }

    void setReleaseTime(float rt)
    {
        LSampler.setReleaseTime(rt);
        RSampler.setReleaseTime(rt);
    }

private:

    ExpValueSampler LSampler;
    ExpValueSampler RSampler;

    int W, H;
    float barWidth = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StereoVUMeter)
};

class PeakMeter : public Component
{
public:
    PeakMeter(float fps, float rt, float thresh)
        : sampler(fps, rt)
        , threshold(thresh)
    {
        sampler.addListener(this);
    }

    ~PeakMeter()
    {}

    void paint(Graphics& g) override
    {

        W = getWidth();
        H = getHeight();

        g.fillAll(Colours::black);

        g.setColour(Colours::grey);
        g.drawRect(0, 0, W, H, 1);

        float value = sampler.getValue();

        auto intensity = jmap(value, threshold, 1.0f, 0.0f, 1.0f);
        intensity = jlimit(0.0f, 1.0f, intensity);

        auto colour = Colours::red.withAlpha(intensity);

        g.setColour(colour);

        g.fillRect(margin, margin, W/2.0f - margin, H / 2.0f - margin);

    }

    void connectTo(Atomic<float>& target)
    {
        sampler.connectTo(target);
    }

    void setReleaseTime(float rt)
    {
        sampler.setReleaseTime(rt);
    }

private:

    ExpValueSampler sampler;

    int W, H;
    float margin = 1.0f;
    float threshold = 0.7;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PeakMeter)
};
