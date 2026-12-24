#include "Source/Game/EditorLayout.h"
#include <cassert>
#include <cmath>

int main()
{
    const EditorGeometry::Point sizes[] = { {1300, 975}, {640, 480}, {320, 200}, {2560, 1080} };
    for (const auto size : sizes)
    {
        const auto scene = EditorGeometry::Scene(size.x, size.y);
        assert(scene.width < size.x && scene.height < size.y);
        assert(scene.x >= 0 && scene.y >= 0);
        assert(scene.x + scene.width <= size.x);
        assert(scene.y + scene.height <= size.y * .60f);
        assert(std::fabs(scene.width / scene.height - size.x / size.y) < .001f);
        const auto center = EditorGeometry::ToGame(
            {scene.x + scene.width * .5f, scene.y + scene.height * .5f}, scene, size.x, size.y);
        assert(std::fabs(center.x - size.x * .5f) < .001f);
        assert(std::fabs(center.y - size.y * .5f) < .001f);
        assert(scene.Contains({scene.x, scene.y}));
        assert(!scene.Contains({scene.x + scene.width, scene.y}));
        assert(!scene.Contains({scene.x, size.y * .60f}));
    }
}
