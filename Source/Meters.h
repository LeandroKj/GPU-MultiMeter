#pragma once
#include <JuceHeader.h>
#include <vector>
#include <cstdarg>
#include "Followers.h"

#define DB_FLOOR    -48.0f

template <typename T>
class Meter : public Component
{

public:
    Meter() = default;

    ~Meter()
    {}

    virtual void paint(Graphics& g) override = 0;

    void setFps(float fps)
    {
        jassert(fps > 0);
        for (auto smplr : samplers)
        {
            smplr.setFps(fps);
        }
    }

    void connectChannel(int ch, Atomic<T>& target)
    {
        jassert(ch < samplers.size());
        samplers[ch]->connectTo(target);
        samplers[ch]->addListener(this);
    }

protected:

    T getAndUpdateValue(unsigned int ch)
    {
        jassert(ch < samplers.size());
        return samplers[ch]->getAndUpdateValue();
    }

    std::vector<std::unique_ptr<ValueSampler<T>>> samplers;
};

class PeakTypeMeter : public Meter<float>
{

public:
    PeakTypeMeter() = default;

    ~PeakTypeMeter()
    {
    }

    virtual void paint(Graphics& g) override = 0;

    void setReleaseTime(float rt)
    {
        for (int i = 0; i < samplers.size(); i++)
        {
            setChannelReleaseTime(i, rt);
        }
    }

protected:
    void setChannelReleaseTime(unsigned int ch, float rt)
    {
        jassert(ch < samplers.size());
        static_cast<PeakTypeValueSampler*>(samplers[ch].get())->setReleaseTime(rt); //Questa è una delle cose più brutte che abbia mai scritto
    }

    void addPeakSampler(float fps, float rt)
    {
        samplers.push_back(std::make_unique<PeakTypeValueSampler>(fps, rt));
    }

private:
    using Meter::samplers;
    
};


class ThreshMeter : public PeakTypeMeter
{
public:
    ThreshMeter(float fps, float rt, float thresh)
        : threshold(thresh)
    {
        addPeakSampler(fps, rt);
    }

    ~ThreshMeter()
    {}

    void paint(Graphics& g) override
    {

        W = getWidth();
        H = getHeight();

        g.fillAll(Colours::black);

        g.setColour(Colours::grey);
        g.drawRect(0, 0, W, H, 1);

        float value = getAndUpdateValue(0);

        auto intensity = jmap(value, threshold, 1.0f, 0.0f, 1.0f);
        intensity = jlimit(0.0f, 1.0f, intensity);

        auto colour = Colours::red.withAlpha(intensity);

        g.setColour(colour);

        g.fillRect(margin, margin, W/2.0f - margin, H / 2.0f - margin);

    }

private:

    int W, H;
    float margin = 1.0f;
    float threshold = 0.7;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ThreshMeter)
};

class MultiChannelPeakMeter : public PeakTypeMeter
{

public:
    MultiChannelPeakMeter(unsigned int numCh, float fps, float rt)
        : numChannels(numCh)
    {
        for (int ch = 0; ch < numCh; ch++)
        {
            addPeakSampler(fps, rt);
        }
    }

    ~MultiChannelPeakMeter()
    {}


    void paint(Graphics& g) override
    {

        W = getWidth();
        H = getHeight();

        barWidth = (W - (2.0f * margin)) / numChannels;

        g.fillAll(Colours::black);

        g.setColour(Colours::grey);
        g.drawRect(0, 0, W, H, 1);

        for (int ch = 0; ch < numChannels; ch++)
        {
            paintChannel(ch, g);
        }

    }

    void connectToVector(std::vector<Atomic<float>>& targets)
    {
        for (int ch = 0; ch < numChannels && ch < targets.size(); ch++)
        {
            connectChannel(ch, targets[ch]);
            //Questa cosa è bruttissima non ha senso va sistemata
            //Non vedo perchè io non possa passare targets[ch] da solo
        }
    }

private:

    void paintChannel(const int ch, Graphics& g)
    {

        if (ch >= numChannels) { return; }

        float value = getAndUpdateValue(ch);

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

        g.fillRect(margin + ch * (barWidth), H - margin - barHeight, barWidth, barHeight);

    }

    unsigned int W, H;
    float margin = 2.0f;
    float barWidth = 1.0f;
    unsigned int numChannels = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultiChannelPeakMeter)
};
