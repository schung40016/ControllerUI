#include "pch.h"
#include "Source/Components/ScreenAnchor.h"
#include "Source/Game/GameObject.h"
#include "Source/Managers/GameObjectManager.h"
#include "Source/Managers/ScreenInfo.h"
#include "Source/UI_Objects/Text.h"
#include <cassert>

int main()
{
	using Microsoft::WRL::ComPtr;
	ComPtr<IDXGIFactory4> factory;
	ComPtr<IDXGIAdapter> adapter;
	ComPtr<ID3D12Device> device;
	DX::ThrowIfFailed(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
	DX::ThrowIfFailed(factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)));
	DX::ThrowIfFailed(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)));

	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	ComPtr<ID3D12CommandQueue> queue;
	DX::ThrowIfFailed(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue)));
	DirectX::DescriptorHeap descriptors(device.Get(), 1);
	DirectX::ResourceUploadBatch upload(device.Get());
	upload.Begin();
	auto font = std::make_unique<DirectX::SpriteFont>(
		device.Get(), upload, L"myfile.spritefont", descriptors.GetCpuHandle(0), descriptors.GetGpuHandle(0));
	upload.End(queue.Get()).get();

	auto* manager = GameObjectManager::GetInstance();
	GameObject parentObject("anchor_test_parent", { 100.f, 200.f }, 2925.f);
	GameObject& parent = manager->Get<GameObject>("anchor_test_parent");
	Text firstText("anchor_test_first", DirectX::Colors::Black, "Velocity:", parent, 0.f, 400.f, true);
	Text secondText("anchor_test_second", DirectX::Colors::Black, "Frame #1", parent, 300.f, 0.f, true);
	Text& first = manager->Get<Text>("anchor_test_first");
	Text& second = manager->Get<Text>("anchor_test_second");
	first.SetDisplay(true);
	second.SetDisplay(true);

	{
		ScreenAnchor anchor(parent, EnumData::TopRight, { 20.f, 30.f });
		anchor.SetTextContent({ &first, &second });
		manager->Add<ScreenAnchor>("anchor_test", anchor);
	}
	ScreenAnchor& anchor = manager->Get<ScreenAnchor>("anchor_test");

	// Force bank rehashes after the component has captured its text references.
	for (int i = 0; i < 500; ++i)
	{
		manager->Add<Text>("anchor_test_extra_" + std::to_string(i), Text());
	}

	const EnumData::ScreenAnchorPoint anchors[] = {
		EnumData::TopLeft, EnumData::TopCenter, EnumData::TopRight,
		EnumData::MiddleLeft, EnumData::Center, EnumData::MiddleRight,
		EnumData::BottomLeft, EnumData::BottomCenter, EnumData::BottomRight
	};
	const DirectX::SimpleMath::Vector2 screens[] = { { 1300.f, 975.f }, { 2560.f, 1440.f }, { 640.f, 480.f } };
	for (int layout = 0; layout < 3; ++layout)
	{
		if (layout == 1)
		{
			second.SetText("Frame #1000: longer dynamic debugger text");
			parent.SetScale(0.5f);
		}
		else if (layout == 2)
		{
			GameObject rootObject("anchor_test_root", { 170.f, 80.f }, 1950.f);
			parent.SetParent(manager->Get<GameObject>("anchor_test_root"));
		}

		for (const auto& screen : screens)
		{
			ScreenInfo::GetInstance()->SetSize(screen.x, screen.y);
			for (int i = 0; i < 9; ++i)
			{
				anchor.SetAnchor(anchors[i]);
				anchor.Update(0.f);
				anchor.RefreshTextBounds(font);
				const auto a = first.GetDrawBounds(font);
				const auto b = second.GetDrawBounds(font);
				const float left = std::min(a.x, b.x);
				const float top = std::min(a.y, b.y);
				const float right = std::max(a.z, b.z);
				const float bottom = std::max(a.w, b.w);
				const float expectedLeft = i % 3 == 0 ? 20.f
					: i % 3 == 1 ? (screen.x - (right - left)) / 2.f : screen.x - 20.f - (right - left);
				const float expectedTop = i / 3 == 0 ? 30.f
					: i / 3 == 1 ? (screen.y - (bottom - top)) / 2.f : screen.y - 30.f - (bottom - top);
				assert(std::fabs(left - expectedLeft) < 0.01f);
				assert(std::fabs(top - expectedTop) < 0.01f);
			}
		}
	}
}
