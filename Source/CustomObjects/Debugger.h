#pragma once

#include "pch.h"
#include "Source/UI_Objects/Text.h"
#include "Source/UI_Objects/Line.h"
#include "Source/Components/ScreenAnchor.h"
#include "Source/Enum/EnumData.h"
#include "../Constants/DefaultValues.h"

class Debugger
{
private:
    class GameObjectManager* resourceManager = nullptr;
    std::string sDebuggerName = "";
    std::string sObjectFocusName = "";
    float fSizeMultiplier = DefaultValues::DEFAULT_SIZE;

    ScreenAnchor saScreenAnchor;

    Text tVelocity;
    Text tAcceleration;
    Text tPosition;
    Text tDisplacement;
    Text tVelocityNum;
    Text tAccelerationNum;
    Text tPositionNum;
    Text tDisplacementNum;

    class Line lnVelocity;

    // Frame by frame debugger.
    Text tFrameDesc1;
    Text tFrameDesc2;
    Text tFrameDesc3;
    Text tFrameDesc4;
    Text tFrameDesc5;

public:
    Debugger();

    Debugger(float inp_size, std::string inp_controllerName, std::string inp_objectFocusName, DirectX::SimpleMath::Vector2 inp_position, EnumData::ScreenAnchorPoint inp_anchor = EnumData::ScreenAnchorPoint::TopRight, DirectX::SimpleMath::Vector2 inp_margin = { 20.f, 20.f });
};