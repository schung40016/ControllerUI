#include "pch.h"
#include "Source/Game/MapEditor.h"
#include "Source/Managers/DirectXUtility.h"
#include "Source/Managers/GameObjectManager.h"
#include "Source/Managers/InputController.h"
#include "Source/Managers/InputManager.h"
#include "Source/Managers/ScreenInfo.h"
#include <cassert>
#include <d3d12sdklayers.h>
#include <wincodec.h>

int wmain(int argc, wchar_t** argv)
{
    assert(argc == 2);
    Microsoft::WRL::Wrappers::RoInitializeWrapper initialize(RO_INIT_MULTITHREADED);
    DX::ThrowIfFailed(initialize);
    // A hidden test window owns its own swap chain; no running game is touched.
    HWND window = CreateWindowExW(0, L"STATIC", L"Editor render test", WS_OVERLAPPEDWINDOW,
        0, 0, 1300, 975, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(window);
    auto device = std::make_unique<DX::DeviceResources>();
    device->SetWindow(window, 1300, 975);
    device->CreateDeviceResources();
    device->CreateWindowSizeDependentResources();
    ScreenInfo::GetInstance()->SetSize(1300, 975);
    auto* input = InputManager::GetInstance();
    input->SetWindow(window);
    InputController::Initialize();
    MapEditor editor;
    editor.Initialize();
    auto* manager = GameObjectManager::GetInstance();
    DirectXUtility renderer;
    renderer.AwakeGameObjects();
    renderer.PrepareDeviceDependentResources(device, device->GetD3DDevice(),
        manager->GetBank<Image>(), manager->GetBank<Camera>());
    renderer.PrepareWindowDependentResources(device->GetOutputSize(), device->GetScreenViewport(),
        manager->GetBank<Camera>());

    auto render = [&](const wchar_t* name)
    {
        device->Prepare();
        renderer.CleanScreen(device);
        Microsoft::WRL::ComPtr<ID3D12Resource> rendered = device->GetRenderTarget();
        renderer.RenderAllGameObjects(device, device->GetCommandList(),
            manager->GetBank<Text>(), manager->GetBank<Image>(), manager->GetBank<Triangle>(),
            manager->GetBank<Line>(), manager->GetBank<Quad>(), manager->GetBank<Camera>(), editor.GetLayout());
        device->WaitForGpu();
        const auto path = std::filesystem::path(argv[1]) / name;
        DX::ThrowIfFailed(DirectX::SaveWICTextureToFile(device->GetCommandQueue(), rendered.Get(),
            GUID_ContainerFormatPng, path.c_str(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_PRESENT));
    };

    assert(!editor.GetLayout().IsActive());
    editor.Update();
    render(L"editor-play.png");
    input->m_currKB.F1 = true;
    input->m_prevKB.F1 = false;
    editor.Update();
    assert(editor.GetLayout().IsActive());
    input->m_prevKB.F1 = true;
    editor.Update();
    assert(editor.GetLayout().IsActive()); // Held F1 must not toggle again.
    input->m_currKB.F1 = false;
    editor.Update();
    render(L"editor-edit.png");

    // Clicking a panel must not instantiate a box; a held Scene click places exactly one.
    const size_t before = manager->GetBank<GameObject>().size();
    auto click = [&](int x, int y, bool down)
    {
        DirectX::Mouse::ProcessMessage(down ? WM_LBUTTONDOWN : WM_LBUTTONUP,
            down ? MK_LBUTTON : 0, MAKELPARAM(x, y));
        editor.Update();
    };
    click(1000, 750, true);
    assert(manager->GetBank<GameObject>().size() == before);
    click(1000, 750, false);
    const auto scene = editor.GetLayout().GetScene();
    const int x = static_cast<int>(scene.x + scene.width * .5f);
    const int y = static_cast<int>(scene.y + scene.height * .5f);
    click(x, y, true);
    click(x, y, true);
    assert(manager->GetBank<GameObject>().size() == before + 1);
    click(x, y, false);
    const auto placed = manager->Get<GameObject>("editorBox_0").GetRenderPosition()
        + renderer.GetFocusedCamera()->GetOffset();
    assert(std::fabs(scene.x + placed.x * scene.width / 1300.f - x) < .01f);
    assert(std::fabs(scene.y + placed.y * scene.height / 975.f - y) < .01f);
    const auto& hierarchy = editor.GetLayout().GetPanels()[1]->rows;
    assert(hierarchy.size() == before + 1);
    assert(std::find(hierarchy.begin(), hierarchy.end(), L"editorBox_0") != hierarchy.end());
    GameObject temporary("hierarchy_temporary", {0.f, 0.f}, 975.f);
    editor.Update();
    assert(hierarchy.size() == before + 2);
    manager->GetBank<GameObject>().erase("hierarchy_temporary");
    editor.Update();
    assert(hierarchy.size() == before + 1);

    const auto& directories = editor.GetLayout().GetPanels()[0];
    auto source = std::find(directories->rows.begin(), directories->rows.end(), L"[+] Source");
    assert(source != directories->rows.end());
    directories->Activate(static_cast<size_t>(source - directories->rows.begin()));
    assert(directories->rows[0] == L"Folder: Source");
    assert(std::find(directories->rows.begin(), directories->rows.end(), L"[+] Game") != directories->rows.end());
    directories->Activate(1);
    assert(std::find(directories->rows.begin(), directories->rows.end(), L"[+] Source") != directories->rows.end());
    directories->Scroll(10000);
    assert(directories->firstRow + directories->VisibleRows() >= directories->rows.size());
    directories->Scroll(-10000);
    assert(directories->firstRow == 0);

    // Verify render resource/layout resizing, then restore the full-window game.
    device->WindowSizeChanged(640, 480);
    ScreenInfo::GetInstance()->SetSize(640, 480);
    renderer.PrepareWindowDependentResources(device->GetOutputSize(), device->GetScreenViewport(),
        manager->GetBank<Camera>());
    editor.Update();
    assert(editor.GetLayout().GetScene().width < 640);
    for (const auto& panel : editor.GetLayout().GetPanels())
        assert(panel->bounds.y + panel->bounds.height <= 480);
    render(L"editor-small.png");
    input->m_currKB.F1 = true;
    input->m_prevKB.F1 = false;
    editor.Update();
    assert(!editor.GetLayout().IsActive());
    render(L"editor-restored.png");

    Microsoft::WRL::ComPtr<ID3D12InfoQueue> info;
    if (SUCCEEDED(device->GetD3DDevice()->QueryInterface(IID_PPV_ARGS(&info))))
    {
        for (UINT64 i = 0; i < info->GetNumStoredMessages(); ++i)
        {
            SIZE_T length = 0;
            DX::ThrowIfFailed(info->GetMessage(i, nullptr, &length));
            std::vector<uint8_t> storage(length);
            auto* message = reinterpret_cast<D3D12_MESSAGE*>(storage.data());
            DX::ThrowIfFailed(info->GetMessage(i, message, &length));
            assert(message->Severity != D3D12_MESSAGE_SEVERITY_ERROR);
            assert(message->Severity != D3D12_MESSAGE_SEVERITY_CORRUPTION);
        }
    }
    device->WaitForGpu();
    device.reset();
    DestroyWindow(window);
}
