#include "pch.h"
#include "Text.h"  
#include "Source/Managers/GameObjectManager.h"

Text::Text()
{
	resourceManager = GameObjectManager::GetInstance();
}

Text::Text(std::string id, DirectX::XMVECTOR inp_color, std::string inp_text)
	: text(inp_text)
{
	SetName(id);
	SetColor(inp_color);
	resourceManager->Add<Text>(id, *this);
}

Text::Text(std::string id, DirectX::XMVECTOR inp_color, std::string inp_text, GameObject& inp_parentObj, float inp_x, float inp_y, bool inp_isStatic, float inp_z)
	: text(inp_text)
{
	SetName(id);
	SetColor(inp_color);
	SetParent(inp_parentObj);
	SetPosition(DirectX::SimpleMath::Vector3(inp_x, inp_y, inp_z));
	SetIsStatic(inp_isStatic);
	resourceManager->Add<Text>(id, *this);
}

void Text::Draw(const std::unique_ptr<DirectX::SpriteFont>& m_font, const std::unique_ptr<DirectX::SpriteBatch>& m_spriteBatch, const DirectX::SimpleMath::Vector2& camOffset)
{
	SetDimensions(m_font->MeasureString(GetWStringText().c_str()));

	if (GetDisplay() == false)
	{
		return;
	}

	DirectX::SimpleMath::Vector2 pos = GetRenderPosition();

	if (!GetIsStatic())
	{
		pos += camOffset;		// Apply camera off set.
	}

	m_font->DrawString(m_spriteBatch.get(), GetWStringText().c_str(), pos, GetColor(), 0.f, m_origin, GetScale());
}

// Getters & Setters
std::wstring Text::GetWStringText()
{
	return std::wstring(text.begin(), text.end());
}

DirectX::SimpleMath::Vector2 Text::GetDimensions() const
{
	return dimensions;
}

DirectX::SimpleMath::Vector4 Text::GetDrawBounds(const std::unique_ptr<DirectX::SpriteFont>& m_font)
{
	const auto value = GetWStringText();
	const auto measured = m_font->MeasureDrawBounds(value.c_str(), DirectX::XMFLOAT2(0.f, 0.f));
	const DirectX::SimpleMath::Vector2 origin = DirectX::SimpleMath::Vector2(m_font->MeasureString(value.c_str())) / 2.f;
	const auto position = GetRenderPosition();
	const float scale = GetScale();
	return {
		position.x + (measured.left - origin.x) * scale,
		position.y + (measured.top - origin.y) * scale,
		position.x + (measured.right - origin.x) * scale,
		position.y + (measured.bottom - origin.y) * scale
	};
}

void Text::SetDimensions(DirectX::SimpleMath::Vector2 dimensionsInput)
{
	dimensions = { dimensionsInput.x * GetScale(), dimensionsInput.y * GetScale() };
}

void Text::SetOrigin(const std::unique_ptr<DirectX::SpriteFont>& m_font)
{
	m_origin = m_font->MeasureString(GetWStringText().c_str());
	m_origin /= 2.f;
}

void Text::SetText(std::string inp_string)
{
	text = inp_string;
}

// Destructor
Text::~Text()
{
}

