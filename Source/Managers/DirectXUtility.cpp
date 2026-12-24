#include "pch.h"
#include "DirectXUtility.h"
#include "GameObjectManager.h"
#include "Source/Components/ScreenAnchor.h"
#include "Source/Managers/ScreenInfo.h"

DirectXUtility::DirectXUtility()
{   
    resourceManager = GameObjectManager::GetInstance();
}

void DirectXUtility::AwakeGameObjects()
{
    std::unordered_map<std::string, GameObject>& gameObjs = resourceManager->GetBank<GameObject>();

    for (auto& curr : gameObjs)
    {
        curr.second.Awake();
    }
}

void DirectXUtility::UpdateGameObjects(float elapsedTime)
{
    frameCount++;

    std::unordered_map<std::string, GameObject>& gameObjs = resourceManager->GetBank<GameObject>();

    for (auto& curr : gameObjs)
    {
        curr.second.Update(elapsedTime);
    }
}

void DirectXUtility::CleanScreen(const std::unique_ptr<DX::DeviceResources>& m_deviceResources)
{
    auto commandList = m_deviceResources->GetCommandList();
    PIXBeginEvent(commandList, PIX_COLOR_DEFAULT, L"Clear");

    // Clear the views.
    auto const rtvDescriptor = m_deviceResources->GetRenderTargetView();
    auto const dsvDescriptor = m_deviceResources->GetDepthStencilView();

    commandList->OMSetRenderTargets(1, &rtvDescriptor, FALSE, &dsvDescriptor);
    commandList->ClearRenderTargetView(rtvDescriptor, DirectX::Colors::AliceBlue, 0, nullptr);
    commandList->ClearDepthStencilView(dsvDescriptor, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    // Set the viewport and scissor rect.
    auto const viewport = m_deviceResources->GetScreenViewport();
    auto const scissorRect = m_deviceResources->GetScissorRect();
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissorRect);

    PIXEndEvent(commandList);
}

void DirectXUtility::RenderAllGameObjects(const std::unique_ptr<DX::DeviceResources>& m_deviceResources, ID3D12GraphicsCommandList* commandList, std::unordered_map<std::string, Text>& txtObjects,
    std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Triangle>& triObjects, std::unordered_map<std::string, Line>& lnObjects, std::unordered_map<std::string, Quad>& quadObjects, std::unordered_map<std::string, Camera>& camObjects, const EditorLayout& editor)
{
    PIXBeginEvent(commandList, PIX_COLOR_DEFAULT, L"Render");

    auto viewport = m_deviceResources->GetOutputSize();
    width = static_cast<float>(viewport.right - viewport.left);
    height = static_cast<float>(viewport.bottom - viewport.top);
    ScreenInfo::GetInstance()->SetSize(width, height);

    for (auto& [_, anchor] : resourceManager->GetBank<ScreenAnchor>())
    {
        anchor.RefreshTextBounds(m_font);
    }

    focusedCamera = GetFocusedCamera();
    focusedCamera->SetScreenSizeHalved(width, height);

    ID3D12DescriptorHeap* heaps[] =
    {
        m_resourceDescriptors->Heap(),
        focusedCamera->GetPtrStates()->Heap()
    };

    commandList->SetDescriptorHeaps(static_cast<UINT>(std::size(heaps)), heaps);

    DirectX::SimpleMath::Vector2 player = focusedCamera ? DirectX::SimpleMath::Vector2(focusedCamera->GetParent()->GetRenderPosition()) : Vector2::Zero;

    focusedCamera->PrepareProjection(player, {width, height});

    const auto fullViewport = m_deviceResources->GetScreenViewport();
    auto scissor = m_deviceResources->GetScissorRect();
    spriteTransform = Matrix::Identity;
    if (editor.IsActive())
    {
        const auto& scene = editor.GetScene();
        spriteTransform = Matrix::CreateScale(scene.width / width, scene.height / height, 1.f)
            * Matrix::CreateTranslation(scene.x, scene.y, 0.f);
        const float background[] = { .10f, .11f, .13f, 1.f };
        commandList->ClearRenderTargetView(m_deviceResources->GetRenderTargetView(), background, 0, nullptr);
        scissor = { static_cast<LONG>(std::ceil(scene.x)), static_cast<LONG>(std::ceil(scene.y)),
            static_cast<LONG>(std::floor(scene.x + scene.width)), static_cast<LONG>(std::floor(scene.y + scene.height)) };
        commandList->ClearRenderTargetView(m_deviceResources->GetRenderTargetView(), DirectX::Colors::AliceBlue, 1, &scissor);
        const D3D12_VIEWPORT sceneViewport = { scene.x, scene.y, scene.width, scene.height, 0.f, 1.f };
        commandList->RSSetViewports(1, &sceneViewport);
    }
    commandList->RSSetScissorRects(1, &scissor);

    // Render Camera Objects
    RenderCameraComponents(commandList, camObjects);
    commandList->RSSetViewports(1, &fullViewport);
    const Matrix projection = spriteTransform * Matrix::CreateScale(2.f / width, -2.f / height, 1.f)
        * Matrix::CreateTranslation(-1.f, 1.f, 0.f);
    m_effect->SetProjection(projection);
    m_lineEffect->SetProjection(projection);

    // Collect every visible renderable, sort it by depth, then draw.
    BuildRenderQueue(txtObjects, imgObjects, triObjects, lnObjects, quadObjects);
    FlushRenderQueue(commandList);
    if (editor.IsActive())
        DrawEditor(editor, m_deviceResources);
    const auto fullScissor = m_deviceResources->GetScissorRect();
    commandList->RSSetScissorRects(1, &fullScissor);

    PIXEndEvent(commandList);

    // Show the new frame.
    PIXBeginEvent(PIX_COLOR_DEFAULT, L"Present");
    m_deviceResources->Present();
    m_graphicsMemory->Commit(m_deviceResources->GetCommandQueue());

    PIXEndEvent();
}

void DirectXUtility::DrawEditor(const EditorLayout& editor,
    const std::unique_ptr<DX::DeviceResources>& deviceResources)
{
    auto commandList = deviceResources->GetCommandList();
    const auto viewport = deviceResources->GetScreenViewport();
    m_spriteBatch->SetViewport(viewport);
    const auto fullScissor = deviceResources->GetScissorRect();
    commandList->RSSetScissorRects(1, &fullScissor);
    const float fontScale = 16.f / m_font->GetLineSpacing();
    m_spriteBatch->Begin(commandList);
    m_font->DrawString(m_spriteBatch.get(), L"Scene / Game    |    F1: Play / Edit",
        Vector2(8.f, 5.f), DirectX::Colors::White, 0.f, Vector2::Zero, fontScale);
    m_spriteBatch->End();

    for (const auto& panel : editor.GetPanels())
    {
        const auto& bounds = panel->bounds;
        RECT panelRect = { static_cast<LONG>(std::ceil(bounds.x)), static_cast<LONG>(std::ceil(bounds.y)),
            static_cast<LONG>(std::floor(bounds.x + bounds.width)), static_cast<LONG>(std::floor(bounds.y + bounds.height)) };
        const float panelColor[] = { .16f, .17f, .19f, 1.f };
        const float titleColor[] = { .22f, .24f, .27f, 1.f };
        commandList->ClearRenderTargetView(deviceResources->GetRenderTargetView(), panelColor, 1, &panelRect);
        RECT titleRect = panelRect;
        titleRect.bottom = std::min(panelRect.bottom, titleRect.top + static_cast<LONG>(EditorPanel::TitleHeight));
        commandList->ClearRenderTargetView(deviceResources->GetRenderTargetView(), titleColor, 1, &titleRect);
        commandList->RSSetScissorRects(1, &titleRect);
        m_spriteBatch->Begin(commandList);
        m_font->DrawString(m_spriteBatch.get(), panel->title.c_str(),
            Vector2(bounds.x + 8.f, bounds.y + 5.f), DirectX::Colors::White, 0.f, Vector2::Zero, fontScale);
        m_spriteBatch->End();

        panelRect.top = titleRect.bottom;
        if (panelRect.bottom <= panelRect.top) continue;
        commandList->RSSetScissorRects(1, &panelRect);
        m_spriteBatch->Begin(commandList);
        const size_t end = std::min(panel->rows.size(), panel->firstRow + panel->VisibleRows());
        for (size_t row = panel->firstRow; row < end; ++row)
        {
            m_font->DrawString(m_spriteBatch.get(), panel->rows[row].c_str(),
                Vector2(bounds.x + 8.f, bounds.y + EditorPanel::TitleHeight + 2.f
                    + static_cast<float>(row - panel->firstRow) * EditorPanel::RowHeight),
                DirectX::Colors::White, 0.f, Vector2::Zero, fontScale);
        }
        m_spriteBatch->End();
    }
}

void DirectXUtility::QueueRenderable(UIObject& object, RenderKind kind)
{
    if (!focusedCamera->CanRender(object.GetRenderPosition(), object.GetDimensions()))
    {
        return;
    }

    RenderEntry entry;
    entry.depth = object.GetZ();
    entry.kind = kind;
    entry.object = &object;
    renderQueue.push_back(entry);
}

void DirectXUtility::BuildRenderQueue(std::unordered_map<std::string, Text>& txtObjects, std::unordered_map<std::string, Image>& imgObjects,
    std::unordered_map<std::string, Triangle>& triObjects, std::unordered_map<std::string, Line>& lnObjects, std::unordered_map<std::string, Quad>& quadObjects)
{
    renderQueue.clear();

    // Objects are collected in their historical draw order so that a stable
    // sort keeps the previous behaviour whenever two objects share a z value.
    for (auto& [_, txt] : txtObjects)
    {
        QueueRenderable(txt, RenderKind::Text);
    }

    for (auto& [_, img] : imgObjects)
    {
        QueueRenderable(img, RenderKind::Image);
    }

    for (auto& [_, tri] : triObjects)
    {
        QueueRenderable(tri, RenderKind::Shape);
    }

    for (auto& [_, quad] : quadObjects)
    {
        QueueRenderable(quad, RenderKind::Shape);
    }

    for (auto& [_, line] : lnObjects)
    {
        QueueRenderable(line, RenderKind::Line);
    }

    // Painter's algorithm: draw the deepest objects first so that the lowest
    // z values end up on top, matching Unity's convention.
    std::stable_sort(renderQueue.begin(), renderQueue.end(),
        [](const RenderEntry& lhs, const RenderEntry& rhs)
        {
            return lhs.depth > rhs.depth;
        });
}

DirectXUtility::RenderBatchType DirectXUtility::GetBatchType(RenderKind kind)
{
    switch (kind)
    {
    case RenderKind::Text:
    case RenderKind::Image:
        return RenderBatchType::Sprite;

    case RenderKind::Shape:
        return RenderBatchType::Shape;

    case RenderKind::Line:
        return RenderBatchType::Line;
    }

    return RenderBatchType::None;
}

void DirectXUtility::DrawEntry(const RenderEntry& entry, const DirectX::SimpleMath::Vector2& camOffset)
{
    // The kind tag records the concrete type that was queued, so these casts
    // are always to the object's real type.
    switch (entry.kind)
    {
    case RenderKind::Text:
    {
        Text* txt = static_cast<Text*>(entry.object);
        txt->SetOrigin(m_font);
        txt->Draw(m_font, m_spriteBatch, camOffset);
        break;
    }

    case RenderKind::Image:
        static_cast<Image*>(entry.object)->Render(m_spriteBatch, m_resourceDescriptors, camOffset);
        break;

    case RenderKind::Shape:
        static_cast<const Shape*>(entry.object)->Draw(m_batch, camOffset);
        break;

    case RenderKind::Line:
        static_cast<const Line*>(entry.object)->DrawStickOrientation(m_batch, camOffset);
        break;
    }
}

void DirectXUtility::BeginBatch(RenderBatchType batchType, ID3D12GraphicsCommandList* commandList)
{
    switch (batchType)
    {
    case RenderBatchType::Sprite:
        m_spriteBatch->Begin(commandList, DirectX::SpriteSortMode_Deferred, spriteTransform);
        break;

    case RenderBatchType::Shape:
        m_effect->Apply(commandList);
        m_batch->Begin(commandList);
        break;

    case RenderBatchType::Line:
        // The camera offset is applied CPU-side in Line::DrawStickOrientation, which
        // also honours isStatic. Feeding camView2D in here as well would translate
        // every line by camOffset a second time, so keep this view at identity to
        // match the shape effect.
        m_lineEffect->SetView(DirectX::SimpleMath::Matrix::Identity);
        m_lineEffect->Apply(commandList);
        m_batch->Begin(commandList);
        break;

    default:
        break;
    }
}

void DirectXUtility::EndBatch(RenderBatchType batchType)
{
    switch (batchType)
    {
    case RenderBatchType::Sprite:
        m_spriteBatch->End();
        break;

    case RenderBatchType::Shape:
    case RenderBatchType::Line:
        m_batch->End();
        break;

    default:
        break;
    }
}

void DirectXUtility::FlushRenderQueue(ID3D12GraphicsCommandList* commandList)
{
    RenderBatchType activeBatch = RenderBatchType::None;
    const DirectX::SimpleMath::Vector2& camOffset = focusedCamera->GetOffset();

    for (const RenderEntry& entry : renderQueue)
    {
        // Objects of different kinds need different batches/effects, so only
        // reopen a batch when the required one actually changes.
        RenderBatchType requiredBatch = GetBatchType(entry.kind);

        if (requiredBatch != activeBatch)
        {
            EndBatch(activeBatch);
            BeginBatch(requiredBatch, commandList);
            activeBatch = requiredBatch;
        }

        DrawEntry(entry, camOffset);
    }

    EndBatch(activeBatch);
}

void DirectXUtility::PrepareDeviceDependentResources(const std::unique_ptr<DX::DeviceResources>& m_deviceResources, ID3D12Device* device, std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Camera>& camObjects)
{
    m_graphicsMemory = std::make_unique<GraphicsMemory>(device);

    m_resourceDescriptors = std::make_unique<DescriptorHeap>(device,
        EnumData::Descriptors::Count);

    ResourceUploadBatch resourceUpload(device);

    resourceUpload.Begin();

    m_font = std::make_unique<SpriteFont>(device, resourceUpload,
        L"myfile.spritefont",
        m_resourceDescriptors->GetCpuHandle(EnumData::Descriptors::MyFont),
        m_resourceDescriptors->GetGpuHandle(EnumData::Descriptors::MyFont));
    m_font->SetDefaultCharacter(L'?');

    for (auto& current : imgObjects)
    {
        current.second.PrepareResources(device, resourceUpload, m_resourceDescriptors);
    }

    for (auto& current : camObjects)
    {
        PrepareCameraObjects(current.second, device, resourceUpload, m_resourceDescriptors, m_deviceResources);
    }

    // Draw Resources
    RenderTargetState rtState(m_deviceResources->GetBackBufferFormat(),
        m_deviceResources->GetDepthBufferFormat());

    SpriteBatchPipelineStateDescription pd(rtState);
    m_spriteBatch = std::make_unique<SpriteBatch>(device, resourceUpload, pd);
    // --------------

    // SET IMAGE PIVOT
    for (auto& current : imgObjects)
    {
        current.second.SetImageOrigin();
    }
    // ------------------

    auto uploadResourcesFinished = resourceUpload.End(
        m_deviceResources->GetCommandQueue());

    // -- Prepare SHAPE/LINE Render --
    m_batch = std::make_unique<PrimitiveBatch<VertexType>>(device);

    EffectPipelineStateDescription ed(
        &VertexType::InputLayout,
        CommonStates::Opaque,
        CommonStates::DepthDefault,
        CommonStates::CullNone,
        rtState);

    EffectPipelineStateDescription line_pd(
        &VertexPositionColor::InputLayout,
        CommonStates::Opaque,
        CommonStates::DepthDefault,
        CommonStates::CullNone,
        rtState,
        D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE);

    m_effect = std::make_unique<BasicEffect>(device, EffectFlags::VertexColor, ed);
    m_lineEffect = std::make_unique<BasicEffect>(device, EffectFlags::VertexColor, line_pd);
    // --------------------------

    uploadResourcesFinished.wait();

    m_deviceResources->WaitForGpu();
}

void DirectXUtility::PrepareWindowDependentResources(RECT size, const D3D12_VIEWPORT& viewport, std::unordered_map<std::string, Camera>& camObjects)
{
    m_spriteBatch->SetViewport(viewport);

    Matrix proj;

    proj = Matrix::CreateScale(2.f / float(size.right), -2.f / float(size.bottom), 1.f) * Matrix::CreateTranslation(-1.f, 1.f, 0.f);

    m_effect->SetProjection(proj);
    m_lineEffect->SetProjection(proj);
}

void DirectXUtility::ResetAssets(std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Camera>& camObjects)
{
    m_graphicsMemory.reset();
    m_spriteBatch.reset();
    m_font.reset();

    for (auto& current : imgObjects)
    {
        current.second.ResetTexture();
    }

    for (auto& current : camObjects)
    {
        current.second.ResetResources();
    }

    m_resourceDescriptors.reset();
    m_effect.reset();
    m_lineEffect.reset();
    m_batch.reset();
}

void DirectXUtility::UpdateCollisions()
{
    std::unordered_map<int, std::unordered_map<std::string, BoxCollider>>& colliderLayers = resourceManager->GetColliderObjBank();
    std::vector<std::pair<int, int>>& colliderPairs = resourceManager->GetColliderLayerPairs();

    for (int i = 0; i < colliderPairs.size(); i++)
    {
        for (auto& curr_firstCollider : colliderLayers[colliderPairs[i].first])
        {
            for (auto& curr_SecCollider : colliderLayers[colliderPairs[i].second])
            {
                curr_firstCollider.second.IsColliding_SAT(curr_SecCollider.second);
            }
        }
    }
}

void DirectXUtility::RenderCameraComponents(ID3D12GraphicsCommandList* commandList, std::unordered_map<std::string, Camera>& camObjects)
{
    for (auto& [_, current] : camObjects)
    {
        if (current.GetFocus())
        {
            current.Render(commandList);
        }
    }
}

void DirectXUtility::PrepareCameraObjects(Camera& camObject, ID3D12Device* device, ResourceUploadBatch& resourceUpload, 
    std::unique_ptr<DirectX::DescriptorHeap>& m_resourceDescriptors, const std::unique_ptr<DX::DeviceResources>& m_deviceResources)
{
    camObject.PrepareResources(device);

    RenderTargetState rtState(m_deviceResources->GetBackBufferFormat(),
        m_deviceResources->GetDepthBufferFormat());

    EffectPipelineStateDescription sd(
        &GeometricPrimitive::VertexType::InputLayout,
        CommonStates::Opaque,
        CommonStates::DepthDefault,
        CommonStates::CullCounterClockwise,
        rtState);

    camObject.GetPtrRoomEffect() = std::make_shared<BasicEffect>(device,
        EffectFlags::Lighting | EffectFlags::Texture, sd);
    camObject.GetPtrRoomEffect()->EnableDefaultLighting();

    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, resourceUpload,
        L"roomtexture.dds",
        camObject.GetPtrRoomTex().ReleaseAndGetAddressOf()));

    camObject.GetPtrRoomEffect()->SetTexture(m_resourceDescriptors->GetFirstGpuHandle(),
        camObject.GetPtrStates()->LinearClamp());
}

Camera* DirectXUtility::GetFocusedCamera()
{
    for (auto& [name, cam] : resourceManager->GetBank<Camera>())
    {
        if (cam.GetFocus()) {
            return &cam;
        }
    }

    return nullptr;
}