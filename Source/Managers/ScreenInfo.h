#pragma once
#include "pch.h"
#include "Source/Constants/DefaultValues.h"

/*
	Singleton that tracks the game window's current live output size (in
	pixels), refreshed once per frame from DeviceResources. Anything that
	needs to react to the window being resized (e.g. ScreenAnchor) should
	read from here instead of relying on a fixed/compile-time resolution.
*/
class ScreenInfo {
private:
	static ScreenInfo* instance;

	float fWidth = DefaultValues::DEFAULT_SIZE;
	float fHeight = DefaultValues::Y_OFFSET;

	// Constructor.
	ScreenInfo();

public:
	// Don't implement.
	ScreenInfo(const ScreenInfo& obj) = delete;

	/// <summary>
	/// Returns an instance of the screen info manager.
	/// </summary>
	/// <returns></returns>
	static ScreenInfo* GetInstance();

	/// <summary>
	/// Updates the tracked live window size. Called once per frame (before
	/// any game object/component logic runs) with the current output size.
	/// </summary>
	void SetSize(float inp_width, float inp_height);

	float GetWidth() const;

	float GetHeight() const;

	DirectX::SimpleMath::Vector2 GetSize() const;

	~ScreenInfo();
};
