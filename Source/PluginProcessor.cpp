#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MultiMeterAudioProcessor::MultiMeterAudioProcessor()
    : parameters(*this, nullptr, "MultiMeter", Parameters::createrParameterLayout())
    , peakDetectionThreshold(0.7)
    , bandPass(getMainBusNumOutputChannels()
        , dsp::StateVariableFilter::Parameters<float>::Type::bandPass
        , Parameters::defaultResonance)
    , multiBandDetector(16)
{
    Parameters::addListenerToAllParameters(parameters, this);

    envelope[0].set(0.0f); envelope[1].set(0.0f);
    RMS[0].set(0.0f); RMS[1].set(0.0f);
    threshPeak.set(0.0f);
}

MultiMeterAudioProcessor::~MultiMeterAudioProcessor()
{
}

//==============================================================================
const juce::String MultiMeterAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MultiMeterAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool MultiMeterAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool MultiMeterAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double MultiMeterAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MultiMeterAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int MultiMeterAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MultiMeterAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String MultiMeterAudioProcessor::getProgramName (int index)
{
    return {};
}

void MultiMeterAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void MultiMeterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    auxRMSBuffer.setSize(2, samplesPerBlock);
    monoCopyBuffer.setSize(1, samplesPerBlock);
    bandPass.prepareToPlay(sampleRate, samplesPerBlock, 1000.0f);
    multiBandDetector.prepareToPlay(sampleRate, samplesPerBlock);

    openWindow();
    
}

void MultiMeterAudioProcessor::releaseResources()
{
    auxRMSBuffer.setSize(0, 0);
    monoCopyBuffer.setSize(0, 0);
    multiBandDetector.releaseResources();
}

void MultiMeterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto numCh = buffer.getNumChannels();
    auto numSamples = buffer.getNumSamples();

    auto bufferData = buffer.getArrayOfReadPointers();

    //Metering

    if (buffer.getMagnitude(0, numSamples) > peakDetectionThreshold) { threshPeak.set(1.0f); }

    auxRMSBuffer.clear();
    monoCopyBuffer.clear();

    for (int ch = 0; ch < numCh; ch++)
    {
        monoCopyBuffer.addFrom(0, 0, bufferData[ch], numSamples);

        envelope[ch].set(jmax(buffer.getMagnitude(ch, 0, numSamples), envelope[ch].get()));

        auxRMSBuffer.copyFrom(ch, 0, buffer, ch, 0,numSamples);
        rmsFollower.calculate(auxRMSBuffer, ch, numSamples);
        RMS[ch].set(jmax(rmsFollower.getCalculatedValues(ch), RMS[ch].get()));
    }

    monoCopyBuffer.applyGain(1.0f / numCh);
    multiBandDetector.processMonoBlock(monoCopyBuffer);


    //Processing
    //bandPass.processBlock(buffer);

}

//==============================================================================
bool MultiMeterAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* MultiMeterAudioProcessor::createEditor()
{
    return new MultiMeterAudioProcessorEditor (*this, parameters);
}

//==============================================================================
void MultiMeterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MultiMeterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xmlState));
}

void MultiMeterAudioProcessor::parameterChanged(const String& paramID, float newValue)
{
    if (paramID == "THRESH")
    {
        peakDetectionThreshold = Decibels::decibelsToGain(newValue);
    }

    if (paramID == "RES")
    {
        bandPass.setResonance(newValue);
    }

    if (paramID == "CUTOFF")
    {
        bandPass.setFrequencyHz(newValue);
    }

}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultiMeterAudioProcessor();
}

#define W 2000
#define H 1000
#define GRID_W 400
#define GRID_H 200

int openWindow(void)
{
    GLFWwindow* window;

    /* Initialize the library */
    if (!glfwInit())
        return -1;


    /* Create a windowed mode window and its OpenGL context */
    const char* windowName = "Hello World";
    window = glfwCreateWindow(W, H, windowName, NULL, NULL);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    glfwSwapInterval(0);

    if (glewInit() != GLEW_OK)
    {
        //std::cout << "Errore con Glew!!!";
    }

    std::cout << glGetString(GL_VERSION) << std::endl;
    float positions[] = {
        -1.0f,  -1.0f,
        1.0f,   -1.0f,
        1.0f,   1.0f,
        -1.0f,  1.0f,
    };

    unsigned int indices[] = {

        0,  1,  2,
        0,  2,  3
    };

    GLCall(glEnable(GL_BLEND));
    GLCall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
    GLCall(glBlendEquation(GL_MAX));

    VertexArray va;
    VertexBuffer vb(positions, sizeof(positions));
    VertexBufferLayout layout;
    layout.push<float>(2);
    va.addBuffer(vb, layout);

    IndexBuffer ib(indices, sizeof(indices) / sizeof(*indices));

    float ratio = float(W) / float(H);

    ScreenShader screenShader("res/shaders/Vertex.vert", "res/shaders/Fragment.frag");
    ComputeShader initShader("res/shaders/initComp.comp");
    ComputeShader updateGridShader("res/shaders/updateGrid.comp");
    ComputeShader calculateGridShader("res/shaders/calculateGrid.comp");

    //Forse sarebbe meglio se la griglia fosse semplicemente una stringa di bit
    SSBO<unsigned int> GOLGrid(GRID_H * GRID_W * 4);
    GOLGrid.bind(0);

    SSBO<unsigned int> GOLGridInfo(3);
    GOLGridInfo.bind(1);

    initShader.setUniform3ui("u_GridInfo", GRID_W, GRID_H, GRID_W * GRID_H);
    initShader.setUniform1i("u_Time", clock());
    initShader.compute(GRID_W, GRID_H, 1);


    Texture texture("res/textures/Fototessera.jpg");

    //Questi due numeri devono coincidere perchè indicano lo slot a cui è legata la texture
    /*texture.bind(0);
    screenShader.setUniform1i("u_Texture", 0);*/

    Renderer renderer;

    ImGui::CreateContext();
    ImGui_ImplGlfwGL3_Init(window, true);
    ImGui::StyleColorsDark();

    /* Loop until the user closes the window */
    bool ok = screenShader.ok() && initShader.ok();
    clock_t start = clock();
    clock_t next_time = start + CLOCKS_PER_SEC;
    if (ok) {
        while (!glfwWindowShouldClose(window))
        {
            /* Render here */
            renderer.clear();

            ImGui_ImplGlfwGL3_NewFrame();

            float secs = float(clock() - start) / CLOCKS_PER_SEC;

            if (clock() > next_time) {
                calculateGridShader.compute(GRID_W, GRID_H, 1);
                updateGridShader.compute(GRID_W, GRID_H, 1);
                next_time += 0.0005 * CLOCKS_PER_SEC;
                //std::cout << "Update!\n";
            }

            screenShader.setUniform1f("u_Time", secs);
            screenShader.setUniform2f("u_ScreenSize", W, H);
            screenShader.setUniform2f("u_TextSize", texture.getWidth(), texture.getHeight());
            renderer.draw(va, ib, screenShader);

            /* Swap front and back buffers */
            glfwSwapBuffers(window);

            /* Poll for and process events */
            glfwPollEvents();
        }
    }
    else {
        std::cout << "Qualcosa è andato storto nella compilazione delle shader";
    }

    glfwTerminate();
    return 0;
}
