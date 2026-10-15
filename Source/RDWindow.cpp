#include "RDWindow.h"

RDWindow::RDWindow(SyncBuffer& buf)
	: DocumentWindow("Non so come chiamare sto plugin", Colours::aliceblue, TitleBarButtons::allButtons)
	, rdComponent(buf)
{
	sharedContext.setRenderer(&rdComponent);
	sharedContext.attachTo(rdComponent);
	setContentOwned(&rdComponent, false);
	setSize(1000, 500);
	setVisible(true);
}

RDWindow::~RDWindow()
{
	//rdComponent.openGLContextClosing();
	sharedContext.detach();
}

void RDWindow::closeButtonPressed()
{
	rdComponent.openGLContextClosing();
	delete this;
}

void RDWindow::maximiseButtonPressed()
{
	addKeyListener(this);
	Desktop::getInstance().setKioskModeComponent(this);
}

bool RDWindow::keyPressed(const KeyPress& key, Component* originatingComponent)
{
	if (key.isCurrentlyDown() && key.getKeyCode() == KeyPress::escapeKey)
	{
		Desktop::getInstance().setKioskModeComponent(nullptr);
	}
	return true;
}
