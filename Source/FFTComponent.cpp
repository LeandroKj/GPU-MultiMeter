#include "FFTComponent.h"

#include "Utilities.h"
#include "ShaderPreprocessor.h"

using namespace juce::gl;


FFTGroup::FFTGroup()
	: simplefftButton("FFT")
	, spectrogramButton("Spectrogram")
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

FFTComponent::FFTComponent()
	: SharedContextOpenGLComponent("FFTDisplayer.frag")
{}

void FFTComponent::setFFTView(bool shouldShowSpectrogram)
{
	if (shouldShowSpectrogram)
	{
		setShader(spectrogamShader.get());
	}
	else {
		setDefaultShader();
	}
}

bool FFTComponent::initialise(OpenGLShaderProgram&)
{
	texture.loadImage(Image(Image::PixelFormat::ARGB, GPU_BUFFER_SIZE, MAX_FFT_HISTORY_STORED_BUFFERS, true));
	glMemoryBarrier(GL_ALL_BARRIER_BITS);

	glBindImageTexture(1, texture.getTextureID(), 0, GL_TRUE, 0, GL_READ_WRITE, GL_RGBA32F);
	glBindTextureUnit(1, texture.getTextureID());

	bool ok = true;
	spectrogamShader.reset(new OpenGLShaderProgram(*OpenGLContext::getCurrentContext()));
	ok = ok && spectrogamShader->addVertexShader(ShaderPreprocessor::getVertexSource());
	ok = ok && spectrogamShader->addFragmentShader(ShaderPreprocessor::readAndParseShader("Spectrogram.frag"));
	ok = ok && spectrogamShader->link();

	spectrogamShader->setUniform("spectrodata", 1);

	return ok;
}

void FFTComponent::render()
{
	drawNewFrame();
}

void FFTComponent::shutdown()
{
	texture.release();
	spectrogamShader.reset();
}
