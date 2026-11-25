#include "FFTComponent.h"

#include "PluginParameters.h"
#include "ShaderPreprocessor.h"
#include "ComputeShadersSource.h"

using namespace juce::gl;


FFTGroup::FFTGroup()
	: simplefftButton("FFT")
	, spectrogramButton("Spectrogram")
	, fftDisplayer(1u << Parameters::LOG2_GPU_BUFFER_SIZE)
{
	simplefftButton.setRadioGroupId(1);
	simplefftButton.setClickingTogglesState(true);
	simplefftButton.setToggleState(true, false);

	spectrogramButton.setComponentID("spectrogram");
	spectrogramButton.setRadioGroupId(1);
	spectrogramButton.setClickingTogglesState(true);
	spectrogramButton.addListener(this);

	addAndMakeVisible(fftDisplayer);
	addAndMakeVisible(simplefftButton);
	addAndMakeVisible(spectrogramButton);
}

FFTGroup::~FFTGroup()
{
	spectrogramButton.removeListener(this);
}

void FFTGroup::resized()
{
	fftDisplayer.setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);
	fftDisplayer.setBounds(getLocalBounds().reduced(2).withTrimmedTop(45));
	simplefftButton.setTopLeftPosition(10, 10);
	simplefftButton.setSize(120, 30);
	spectrogramButton.setTopLeftPosition(130, 10);
	spectrogramButton.setSize(120, 30);
}

void FFTGroup::buttonStateChanged(Button* butt)
{
	if (butt->getComponentID() == "spectrogram")
	{
		fftDisplayer.setFFTView(butt->getToggleState());
	}
}

FFTComponent::FFTComponent(unsigned int fftSize)
	: SharedContextOpenGLComponent("FFTDisplayer.frag")
	, fftBlockSize(fftSize)
{
	numSpectrogramWorkGroups = (fftBlockSize / ShaderPreprocessor::GPU_WARP) / 2;
}

void FFTComponent::setFFTView(bool shouldShowSpectrogram)
{
	if (shouldShowSpectrogram)
	{
		setShader(spectrogramShader.get());
	}
	else {
		setDefaultShader();
	}

	spectrogramShown.set(shouldShowSpectrogram);
}

bool FFTComponent::initialise(OpenGLShaderProgram&)
{
	glCreateTextures(GL_TEXTURE_2D, 1, &spectro);
	glTextureStorage2D(spectro, 1, GL_RGBA32F, fftBlockSize / 2, MAX_FFT_HISTORY_STORED_BUFFERS);
	glTextureParameteri(spectro, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureParameteri(spectro, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(spectro, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(spectro, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBindImageTexture(1, spectro, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
	glBindTextureUnit(1, spectro);

	ShaderPreprocessor::getInstance()->addDirective("ffthistory", ShaderPreprocessor::DirectiveType::define, "MAX_FFT_HISTORY_STORED_BUFFERS", int(MAX_FFT_HISTORY_STORED_BUFFERS));

	bool ok = true;
	spectrogramShader.reset(new OpenGLShaderProgram(*OpenGLContext::getCurrentContext()));
	ok = ok && spectrogramShader->addVertexShader(ShaderPreprocessor::getVertexSource());
	ok = ok && spectrogramShader->addFragmentShader(ShaderPreprocessor::getInstance()->readAndParseShader("Spectrogram.frag"));
	ok = ok && spectrogramShader->link();

	spectrogramShader->use();
	spectrogramShader->setUniform("spectrodata", 1);

	try
	{
		spectrogramUpdater = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::getInstance()->parseShader(ComputeSource::SpectrogramTextureUpdater));
		spectrogramUpdater->bind();
		spectrogramUpdater->setUniform1ui("u_MagnitudesBufferIndex", 4);
		spectrogramUpdater->setUniform1ui("u_CorrAndSigmaBufferIndex", 2);
	}
	catch (...)
	{
		ok = false;
	}

	return ok;
}

void FFTComponent::render()
{
	if (spectrogramShown.get())
	{
		spectrogramShader->use();
		spectrogramShader->setUniform("u_NormalizedWriteHead", (float)writeHead * INV_MAX_FFT_HISTORY_STORED_BUFFERS);

		spectrogramUpdater->bind();
		spectrogramUpdater->setUniform1ui("u_WriteHead", writeHead);
		spectrogramUpdater->dispatchComputation(numSpectrogramWorkGroups, 1, 1);

		writeHead = (writeHead + 1) % MAX_FFT_HISTORY_STORED_BUFFERS;

	}

	drawNewFrame();
}

void FFTComponent::shutdown()
{
	glDeleteTextures(1, &spectro);
	spectrogramShader.reset();
	spectrogramUpdater.reset();
}
