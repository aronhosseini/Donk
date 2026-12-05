#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
constexpr int editorWidth  = 780;
constexpr int editorHeight = 400;

std::optional<juce::WebBrowserComponent::Resource>
makeResource (const char* data, int size, const char* mimeType)
{
    if (data == nullptr || size <= 0)
        return std::nullopt;

    const auto* begin = reinterpret_cast<const std::byte*> (data);
    std::vector<std::byte> bytes (begin, begin + size);

    return juce::WebBrowserComponent::Resource { std::move (bytes), juce::String (mimeType) };
}
} // namespace

//==============================================================================
NRGdonkAudioProcessorEditor::NRGdonkAudioProcessorEditor (NRGdonkAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p)
{
    setSize (editorWidth, editorHeight);
    setResizable (false, false);

    static const char* const sliderNames[]
    {
        "pitch", "decay", "tone", "fm", "fdecay", "layer",
        "noise", "sub", "sat", "smash", "sides", "volume"
    };

    static const char* const toggleNames[]
    {
        "swoop", "drive", "glide"
    };

    static const char* const comboBoxNames[]
    {
        "engine", "layertype", "noisetype"
    };

    for (const auto* name : sliderNames)
        sliderRelays.push_back (std::make_unique<juce::WebSliderRelay> (name));

    for (const auto* name : toggleNames)
        toggleRelays.push_back (std::make_unique<juce::WebToggleButtonRelay> (name));

    for (const auto* name : comboBoxNames)
        comboRelays.push_back (std::make_unique<juce::WebComboBoxRelay> (name));

    webComponent = std::make_unique<juce::WebBrowserComponent> (createWebOptions());

    addAndMakeVisible (*webComponent);
    webComponent->setBounds (getLocalBounds());
    webComponent->goToURL (juce::WebBrowserComponent::getResourceProviderRoot());

    auto& state = processorRef.getValueTreeState();

    for (size_t i = 0; i < sliderRelays.size(); ++i)
    {
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (sliderNames[i])))
            sliderAttachments.push_back (std::make_unique<juce::WebSliderParameterAttachment> (
                *parameter, *sliderRelays[i], nullptr));
    }

    for (size_t i = 0; i < toggleRelays.size(); ++i)
    {
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (toggleNames[i])))
            toggleAttachments.push_back (std::make_unique<juce::WebToggleButtonParameterAttachment> (
                *parameter, *toggleRelays[i], nullptr));
    }

    for (size_t i = 0; i < comboRelays.size(); ++i)
    {
        if (auto* parameter = dynamic_cast<juce::RangedAudioParameter*> (state.getParameter (comboBoxNames[i])))
            comboAttachments.push_back (std::make_unique<juce::WebComboBoxParameterAttachment> (
                *parameter, *comboRelays[i], nullptr));
    }

    lastPresetCounter = processorRef.getPresetChangeCounter();
    lastNoteCounter = processorRef.getNoteOnCounter();

    startTimerHz (30);
}

NRGdonkAudioProcessorEditor::~NRGdonkAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
juce::WebBrowserComponent::Options NRGdonkAudioProcessorEditor::createWebOptions()
{
    auto options = juce::WebBrowserComponent::Options {};

#if JUCE_WINDOWS
    options = options.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
                     .withWinWebView2Options (
                         juce::WebBrowserComponent::Options::WinWebView2 {}.withUserDataFolder (
                             juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                 .getChildFile ("NRGdonk")
                                 .getChildFile ("WebView2")));
#endif

    options = options
        .withKeepPageLoadedWhenBrowserIsHidden()
        .withNativeFunction ("getPresets",
            [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                juce::Array<juce::var> names;

                for (int i = 0; i < processorRef.getPresetCount(); ++i)
                    names.add (processorRef.getPresetName (i));

                complete (juce::var (names));
            })
        .withNativeFunction ("setPreset",
            [this] (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                const int count = processorRef.getPresetCount();
                int index = args.size() > 0 ? (int) args[0] : 0;

                if (count > 0)
                    index = ((index % count) + count) % count;

                processorRef.setCurrentProgram (index);
                lastPresetCounter = processorRef.getPresetChangeCounter();
                sendPresetEvent();
                complete (juce::var());
            })
        .withNativeFunction ("audition",
            [this] (const juce::Array<juce::var>& args, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                const int note = args.size() > 0 ? (int) args[0] : 36;
                processorRef.auditionNote (note);
                complete (juce::var());
            })
        .withNativeFunction ("uiReady",
            [this] (const juce::Array<juce::var>&, juce::WebBrowserComponent::NativeFunctionCompletion complete)
            {
                sendPresetEvent();
                complete (juce::var());
            })
        .withResourceProvider ([this] (const juce::String& path)
            {
                return getResource (path);
            });

    for (auto& relay : sliderRelays)
        options = options.withOptionsFrom (*relay);

    for (auto& relay : toggleRelays)
        options = options.withOptionsFrom (*relay);

    for (auto& relay : comboRelays)
        options = options.withOptionsFrom (*relay);

    return options;
}

std::optional<NRGdonkAudioProcessorEditor::Resource>
NRGdonkAudioProcessorEditor::getResource (const juce::String& path)
{
    juce::String request (path);

    if (const auto query = request.indexOfChar ('?'); query >= 0)
        request = request.substring (0, query);

    if (request.isEmpty() || request == "/" || request == "/index.html")
        return makeResource (BinaryData::index_html, BinaryData::index_htmlSize, "text/html");

    if (request == "/style.css")
        return makeResource (BinaryData::style_css, BinaryData::style_cssSize, "text/css");

    if (request == "/app.js")
        return makeResource (BinaryData::app_js, BinaryData::app_jsSize, "text/javascript");

    if (request == "/js/juce/index.js")
        return makeResource (BinaryData::index_js, BinaryData::index_jsSize, "text/javascript");

    if (request == "/js/juce/check_native_interop.js")
        return makeResource (BinaryData::check_native_interop_js,
                             BinaryData::check_native_interop_jsSize,
                             "text/javascript");

    return std::nullopt;
}

//==============================================================================
void NRGdonkAudioProcessorEditor::sendPresetEvent()
{
    if (webComponent == nullptr)
        return;

    const auto index = processorRef.getCurrentPresetIndex();

    juce::DynamicObject::Ptr object (new juce::DynamicObject());
    object->setProperty ("index", index);
    object->setProperty ("count", processorRef.getPresetCount());
    object->setProperty ("name", processorRef.getPresetName (index));

    webComponent->emitEventIfBrowserIsVisible ("preset", juce::var (object.get()));
}

void NRGdonkAudioProcessorEditor::timerCallback()
{
    if (webComponent == nullptr)
        return;

    const auto noteCounter = processorRef.getNoteOnCounter();

    if (noteCounter != lastNoteCounter)
    {
        lastNoteCounter = noteCounter;
        webComponent->emitEventIfBrowserIsVisible ("noteOn", processorRef.getLastNoteOn());
    }

    const auto presetCounter = processorRef.getPresetChangeCounter();

    if (presetCounter != lastPresetCounter)
    {
        lastPresetCounter = presetCounter;
        sendPresetEvent();
    }
}

//==============================================================================
void NRGdonkAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1d0d0b));
}

void NRGdonkAudioProcessorEditor::resized()
{
    if (webComponent != nullptr)
        webComponent->setBounds (getLocalBounds());
}
