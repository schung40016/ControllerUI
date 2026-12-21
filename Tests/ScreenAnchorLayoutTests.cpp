#include "Source/Components/ScreenAnchorLayout.h"
#include <cassert>
#include <cmath>

int main()
{
	using namespace ScreenAnchorLayout;
	const EnumData::ScreenAnchorPoint anchors[] = {
		EnumData::TopLeft, EnumData::TopCenter, EnumData::TopRight,
		EnumData::MiddleLeft, EnumData::Center, EnumData::MiddleRight,
		EnumData::BottomLeft, EnumData::BottomCenter, EnumData::BottomRight
	};
	const Point screens[] = { { 1300.f, 975.f }, { 2560.f, 1440.f }, { 640.f, 480.f } };
	const Bounds content[] = {
		{ { -25.f, -145.f }, { 350.f, 20.f } },
		{ { 0.f, -100.f }, { 200.f, 0.f } },
		{ { 0.f, 0.f }, { 0.f, 0.f } }
	};
	const Point margin = { 20.f, 30.f };

	for (const auto& screen : screens)
	{
		for (const auto& bounds : content)
		{
			const float width = bounds.max.x - bounds.min.x;
			const float height = bounds.max.y - bounds.min.y;
			for (int i = 0; i < 9; ++i)
			{
				const auto origin = CalculateOrigin(anchors[i], screen, margin, bounds);
				const float expectedLeft = i % 3 == 0 ? margin.x
					: i % 3 == 1 ? (screen.x - width) / 2.f : screen.x - margin.x - width;
				const float expectedTop = i / 3 == 0 ? margin.y
					: i / 3 == 1 ? (screen.y - height) / 2.f : screen.y - margin.y - height;
				assert(std::fabs(origin.x + bounds.min.x - expectedLeft) < 0.001f);
				assert(std::fabs(origin.y + bounds.min.y - expectedTop) < 0.001f);
			}
		}
	}
}
