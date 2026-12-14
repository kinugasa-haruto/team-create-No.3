#include "System/Input.h"

// ‰Šú‰»
void Input::Initialize(HWND hWnd)
{
	gamePad = std::make_unique<GamePad>();
	mouse = std::make_unique<Mouse>(hWnd);
}

// XVˆ—
void Input::NewFrame() {
	gamePad->Update();
	mouse->NewFrame();
}
void Input::EndFrame() {
	mouse->EndFrame();
}
