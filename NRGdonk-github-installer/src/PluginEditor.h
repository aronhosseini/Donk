#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

class NRGdonkAudioProcessorEditor : public juce::AudioProcessorEditor,
                                    private juce::Timer
{
public:
    explicit NRGdonkAudioProcessorEditor (NRGdonkAudioProcessor&);
    ~NRGdonkAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using Resource = juce::WebBrowserComponent::Resource;

    juce::WebBrowserComponent::Options createWebOptions();
    std::optional<Resource> getResource (const juce::String& path);

    void sendPresetEvent();
    void timerCallback() override;

    //==============================================================================
    NRGdonkAudioProcessor& processorRef;

    // Declared before the browser so that they outlive it.
    std::vector<std::unique_ptr<juce::WebSliderRelay>>      sliderRelays;
    std::vector<std::unique_ptr<juce::WebToggleButtonRelay>> toggleRelays;
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>>    comboRelays;

    std::unique_ptr<juce::WebBrowserComponent> webComponent;

    // Declared after the browser so that they are destroyed before it.
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>>      sliderAttachments;
    std::vector<std::unique_ptr<juce::WebToggleButtonParameterAttachment>> toggleAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>>    comboAttachments;

    std::uint32_t lastPresetCounter = 0;
    std::uint32_t lastNoteCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NRGdonkAudioProcessorEditor)
};
