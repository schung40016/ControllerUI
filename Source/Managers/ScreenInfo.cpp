#include "pch.h"
#include "ScreenInfo.h"

ScreenInfo* ScreenInfo::instance = nullptr;

ScreenInfo::ScreenInfo()
{
}

ScreenInfo* ScreenInfo::GetInstance()
{
	if (instance == nullptr)
	{
		instance = new ScreenInfo();
	}

	return instance;
}

void ScreenInfo::SetSize(float inp_width, float inp_height)
{
	fWidth = inp_width;
	fHeight = inp_height;
}

float ScreenInfo::GetWidth() const
{
	return fWidth;
}

float ScreenInfo::GetHeight() const
{
	return fHeight;
}

DirectX::SimpleMath::Vector2 ScreenInfo::GetSize() const
{
	return { fWidth, fHeight };
}

ScreenInfo::~ScreenInfo()
{
	instance = nullptr;
}
