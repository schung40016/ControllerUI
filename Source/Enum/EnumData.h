#pragma once
#include "pch.h"

class EnumData {
public:
    enum Descriptors
    {
        MyFont,
        Controller,
        LeftTrigger,
        RightTrigger,
        PlayerImage,
        Count
    };

    enum ColliderLayers
    {
        Player,
        Ground
    };

    // The 9 reusable screen-space anchor positions supported by ScreenAnchor.
    enum ScreenAnchorPoint
    {
        TopLeft,
        TopCenter,
        TopRight,
        MiddleLeft,
        Center,
        MiddleRight,
        BottomLeft,
        BottomCenter,
        BottomRight
    };
};
