#include "RDWindow.h"

RDWindow::RDWindow(SyncBuffer& buf)
	: DocumentWindow("Non so come chiamare sto plugin", Colours::aliceblue, TitleBarButtons::allButtons)
	, rdComponent(buf)
{
	setContentOwned(&rdComponent, false);
	setSize(1000, 500);
	setVisible(true);
}

void RDWindow::closeButtonPressed()
{
	rdComponent.shutdown();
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
