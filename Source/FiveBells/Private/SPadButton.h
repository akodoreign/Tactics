#pragma once

#include "Widgets/Input/SButton.h"

/** A button that a gamepad can press without taking the keyboard focus from the game. */
class SPadButton : public SButton
{
public:
	void Press() { ExecuteOnClick(); }
};
