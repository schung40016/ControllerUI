#pragma once

#include "pch.h"
#include "Component.h"
#include "Source/Enum/EnumData.h"

class GameObject;
class Text;

/// <summary>
/// Reusable component that keeps a GameObject anchored to a fixed position
/// relative to the live window/viewport, regardless of how the user resizes
/// the application window. Supports all 9 standard screen anchor points
/// (4 corners, 4 edge midpoints, and the center).
///
/// The object's origin is the bottom-left of its local content footprint.
/// Static text children can instead be supplied with SetTextContent to anchor
/// their current rendered bounds, including scale and centered text origins.
/// </summary>
class ScreenAnchor : public Component
{
private:
	std::shared_ptr<GameObject> parentObj = nullptr;

	EnumData::ScreenAnchorPoint anchor = EnumData::ScreenAnchorPoint::TopLeft;
	DirectX::SimpleMath::Vector2 margin = { 0.f, 0.f };
	DirectX::SimpleMath::Vector2 contentSize = { 0.f, 0.f };
	std::vector<Text*> textContent;
	DirectX::SimpleMath::Vector2 textBoundsMin = { 0.f, 0.f };
	DirectX::SimpleMath::Vector2 textBoundsMax = { 0.f, 0.f };
	bool hasTextBounds = false;

	/// <summary>
	/// Computes the target screen-space position (top-left origin, Y-down)
	/// for the object's local origin, then converts it into this engine's
	/// world/local position space via GameObject::SetPosition.
	/// </summary>
	void ApplyAnchor();

public:
	ScreenAnchor();

	ScreenAnchor(GameObject& inp_parentObj, EnumData::ScreenAnchorPoint inp_anchor, DirectX::SimpleMath::Vector2 inp_margin = { 0.f, 0.f }, DirectX::SimpleMath::Vector2 inp_contentSize = { 0.f, 0.f });

	void Awake() override;

	void Update(float deltaTime) override;

	EnumData::ScreenAnchorPoint GetAnchor() const;

	DirectX::SimpleMath::Vector2 GetMargin() const;

	DirectX::SimpleMath::Vector2 GetContentSize() const;

	void SetAnchor(EnumData::ScreenAnchorPoint inp_anchor);

	void SetMargin(DirectX::SimpleMath::Vector2 inp_margin);

	void SetContentSize(DirectX::SimpleMath::Vector2 inp_contentSize);

	void SetTextContent(std::vector<Text*> inp_textContent);

	void RefreshTextBounds(const std::unique_ptr<DirectX::SpriteFont>& font);
};
