#include "RDWindow.h"

FullScreenableWindow::FullScreenableWindow(const String& name)
	: DocumentWindow(name, Colours::aliceblue, TitleBarButtons::allButtons)
{
	setContentOwned(&content, false);
}

void FullScreenableWindow::closeButtonPressed()
{
	delete this;
}

void FullScreenableWindow::maximiseButtonPressed()
{
	addKeyListener(this);
	Desktop::getInstance().setKioskModeComponent(this);
}

bool FullScreenableWindow::keyPressed(const KeyPress& key, Component* originatingComponent)
{
	if (key.isCurrentlyDown() && key.getKeyCode() == KeyPress::escapeKey)
	{
		Desktop::getInstance().setKioskModeComponent(nullptr);
	}
	return true;
}

RDWindow::RDWindow(GPUContext gpu, AudioProcessorValueTreeState& apvts)
	: FullScreenableWindow("Audio reactive reaction-diffusion simulation")
	, contextOwner(gpu, apvts)
{
	content.addAndMakeVisible(contextOwner);

	setResizable(true, true);
	setBounds(Desktop::getInstance().getDisplays().getMainDisplay().userArea * 0.4f);

	setVisible(true);

}

RDWindow::RDMainComponent::RDMainComponent(GPUContext gpu, AudioProcessorValueTreeState& apvts)
	: SharedOpenGLContextManager(&gpu.ctx, &gpu.mem)
	, rdComponent(apvts)
{
	addAndMakeVisible(rdComponent);

	startOpenGL();
}

RDWindow::RDMainComponent::~RDMainComponent()
{
	shutdownBeforeDeleting();
}

void RDWindow::RDMainComponent::resized()
{
	rdComponent.setBoundsRelative(0.0f, 0.0f, 1.0f, 1.0f);
}
