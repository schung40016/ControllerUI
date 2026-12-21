#include "pch.h"
#include "ScreenAnchor.h"
#include "Source/Game/GameObject.h"
#include "Source/Managers/ScreenInfo.h"
#include "Source/Constants/DefaultValues.h"
#include "ScreenAnchorLayout.h"
#include "Source/UI_Objects/Text.h"

ScreenAnchor::ScreenAnchor()
{
}

ScreenAnchor::ScreenAnchor(GameObject& inp_parentObj, EnumData::ScreenAnchorPoint inp_anchor, DirectX::SimpleMath::Vector2 inp_margin, DirectX::SimpleMath::Vector2 inp_contentSize)
{
	parentObj = std::shared_ptr<GameObject>(&inp_parentObj, [](GameObject*) {});
	anchor = inp_anchor;
	margin = inp_margin;
	contentSize = inp_contentSize;
}

void ScreenAnchor::Awake()
{
	ApplyAnchor();
}

void ScreenAnchor::Update(float deltaTime)
{
	// Re-applied every frame (not just on resize) so the anchor stays correct
	// even though the engine has no window-resize event callback reaching
	// components; this is cheap (a couple of float ops) compared to the rest
	// of the per-frame update/render work.
	ApplyAnchor();
}

void ScreenAnchor::ApplyAnchor()
{
	if (!parentObj)
	{
		return;
	}

	ScreenInfo* screenInfo = ScreenInfo::GetInstance();
	const float screenWidth = screenInfo->GetWidth();
	const float screenHeight = screenInfo->GetHeight();

	const float scale = parentObj->GetScale();
	const ScreenAnchorLayout::Bounds bounds = hasTextBounds
		? ScreenAnchorLayout::Bounds{ { textBoundsMin.x, textBoundsMin.y }, { textBoundsMax.x, textBoundsMax.y } }
		: ScreenAnchorLayout::Bounds{ { 0.f, -contentSize.y * scale }, { contentSize.x * scale, 0.f } };
	const auto origin = ScreenAnchorLayout::CalculateOrigin(
		anchor, { screenWidth, screenHeight }, { margin.x, margin.y }, bounds);
	DirectX::SimpleMath::Vector2 position(origin.x, DefaultValues::Y_OFFSET - origin.y);

	if (const auto parent = parentObj->GetParentObj())
	{
		position = (position - parent->GetPosition2D()) / parent->GetScale();
	}
	parentObj->SetPosition(position);
}

EnumData::ScreenAnchorPoint ScreenAnchor::GetAnchor() const
{
	return anchor;
}

DirectX::SimpleMath::Vector2 ScreenAnchor::GetMargin() const
{
	return margin;
}

DirectX::SimpleMath::Vector2 ScreenAnchor::GetContentSize() const
{
	return contentSize;
}

void ScreenAnchor::SetAnchor(EnumData::ScreenAnchorPoint inp_anchor)
{
	anchor = inp_anchor;
}

void ScreenAnchor::SetMargin(DirectX::SimpleMath::Vector2 inp_margin)
{
	margin = inp_margin;
}

void ScreenAnchor::SetContentSize(DirectX::SimpleMath::Vector2 inp_contentSize)
{
	contentSize = inp_contentSize;
}

void ScreenAnchor::SetTextContent(std::vector<Text*> inp_textContent)
{
	textContent = std::move(inp_textContent);
	hasTextBounds = false;
}

void ScreenAnchor::RefreshTextBounds(const std::unique_ptr<DirectX::SpriteFont>& font)
{
	hasTextBounds = false;
	if (!parentObj || textContent.empty())
	{
		return;
	}

	const auto parentPosition = parentObj->GetRenderPosition();
	for (Text* text : textContent)
	{
		if (!text || !text->GetDisplay() || text->GetWStringText().empty())
		{
			continue;
		}

		const auto bounds = text->GetDrawBounds(font);
		const DirectX::SimpleMath::Vector2 min(bounds.x - parentPosition.x, bounds.y - parentPosition.y);
		const DirectX::SimpleMath::Vector2 max(bounds.z - parentPosition.x, bounds.w - parentPosition.y);
		if (!hasTextBounds)
		{
			textBoundsMin = min;
			textBoundsMax = max;
			hasTextBounds = true;
		}
		else
		{
			textBoundsMin.x = std::min(textBoundsMin.x, min.x);
			textBoundsMin.y = std::min(textBoundsMin.y, min.y);
			textBoundsMax.x = std::max(textBoundsMax.x, max.x);
			textBoundsMax.y = std::max(textBoundsMax.y, max.y);
		}
	}
	ApplyAnchor();
}
