#pragma once

#include "Source/Enum/EnumData.h"

// A helper method for calculating the origin of a screen-space anchor based on the anchor point, screen size, margin, and content bounds.

namespace ScreenAnchorLayout
{
	struct Point
	{
		float x;
		float y;
	};

	struct Bounds
	{
		Point min;
		Point max;
	};

	inline Point CalculateOrigin(EnumData::ScreenAnchorPoint anchor, Point screen, Point margin, Bounds bounds)
	{
		const float width = bounds.max.x - bounds.min.x;
		const float height = bounds.max.y - bounds.min.y;
		float left = margin.x;
		float top = margin.y;

		switch (anchor)
		{
		case EnumData::TopCenter:
		case EnumData::Center:
		case EnumData::BottomCenter:
			left = (screen.x - width) * 0.5f;
			break;
		case EnumData::TopRight:
		case EnumData::MiddleRight:
		case EnumData::BottomRight:
			left = screen.x - margin.x - width;
			break;
		default:
			break;
		}

		switch (anchor)
		{
		case EnumData::MiddleLeft:
		case EnumData::Center:
		case EnumData::MiddleRight:
			top = (screen.y - height) * 0.5f;
			break;
		case EnumData::BottomLeft:
		case EnumData::BottomCenter:
		case EnumData::BottomRight:
			top = screen.y - margin.y - height;
			break;
		default:
			break;
		}

		return { left - bounds.min.x, top - bounds.min.y };
	}
}
