#pragma once

#include "pch.h"
#include "DeviceResources.h"
#include "Source/Game/GameObject.h"
#include "Source/UI_Objects/Image.h"
#include "Source/UI_Objects/Text.h"
#include "Source/UI_Objects/Line.h"
#include "Source/Components/Camera.h"
#include "Source/UI_Objects/Shapes/Quad.h"
#include "Source/UI_Objects/Shapes/Triangle.h"
#include "Source/UI_Objects/UIObject.h"
#include "Source/Game/EditorLayout.h"

class DirectXUtility {
private: 
    // If using the DirectX Tool Kit for DX12, uncomment this line:
	std::unique_ptr<DirectX::GraphicsMemory> m_graphicsMemory;

    // Prepares bitfont for sprites.
    std::unique_ptr<DirectX::DescriptorHeap> m_resourceDescriptors;
    std::unique_ptr<DirectX::SpriteFont> m_font;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;

    // Shape Resources.
    using VertexType = DirectX::VertexPositionColor;
    std::unique_ptr<DirectX::BasicEffect> m_effect;
    std::unique_ptr<DirectX::BasicEffect> m_lineEffect;
    std::unique_ptr<DirectX::PrimitiveBatch<VertexType>> m_batch;

    GameObjectManager* resourceManager;
    Camera* focusedCamera = nullptr;

    // Identifies which batch/effect a renderable needs, so the sorted draw
    // pass knows when it must close one batch and open another.
    enum class RenderBatchType
    {
        None,
        Sprite,
        Shape,
        Line
    };

    // Concrete type of a queued renderable, used to dispatch to the correct
    // draw call. Adding a new renderable means adding a value here plus a
    // case in GetBatchType and DrawEntry.
    enum class RenderKind
    {
        Text,
        Image,
        Shape,
        Line
    };

    // A single renderable resolved into "what to draw" plus "how deep it is".
    // depth caches GetZ() so the sort does not re-walk the parent chain.
    struct RenderEntry
    {
        float depth = DefaultValues::Z_DEFAULT;
        RenderKind kind = RenderKind::Text;
        UIObject* object = nullptr;
    };

    // Reused between frames so the per-frame sort does not reallocate.
    std::vector<RenderEntry> renderQueue;

    int frameCount = 0;
    float width = 0.f;
    float height = 0.f;
    DirectX::SimpleMath::Matrix spriteTransform = DirectX::SimpleMath::Matrix::Identity;
    void DrawEditor(const EditorLayout& editor, const std::unique_ptr<DX::DeviceResources>& deviceResources);

public: 
    DirectXUtility();

    /// <summary>
    /// Awakens all game objects, typically initializing them before gameplay or update logic runs.
    /// </summary>
    void AwakeGameObjects();
    
    /// <summary>
    /// Updates all game objects with the elapsed time since the last update.
    /// </summary>
    /// <param name="elapsedTime">The elapsed time since the last update.</param>
    void UpdateGameObjects(float elapsedTime);

    /// <summary>
    /// Clears the current render target and depth/stencil buffers using the provided device resources.
    /// </summary>
    /// <param name="m_deviceResources">A smart pointer reference to the DirectX device resources used to access the graphics context and buffers to clear.</param>
    void CleanScreen(const std::unique_ptr<DX::DeviceResources>& m_deviceResources);

    /// <summary>
    /// Renders all game object collections using the provided device resources, command list, and editor layout.
    /// </summary>
    /// <param name="m_deviceResources">A smart pointer reference to the DirectX device resources used during rendering.</param>
    /// <param name="commandList">The Direct3D 12 graphics command list used to record draw commands.</param>
    /// <param name="txtObjects">A map of text objects keyed by name to be rendered.</param>
    /// <param name="imgObjects">A map of image objects keyed by name to be rendered.</param>
    /// <param name="triObjects">A map of triangle objects keyed by name to be rendered.</param>
    /// <param name="lnObjects">A map of line objects keyed by name to be rendered.</param>
    /// <param name="quadObjects">A map of quad objects keyed by name to be rendered.</param>
    /// <param name="camObjects">A map of camera objects keyed by name, used for view/camera-related rendering context.</param>
    /// <param name="editor">The editor layout/configuration data that influences rendering behavior.</param>
    void RenderAllGameObjects(const std::unique_ptr<DX::DeviceResources>& m_deviceResources, ID3D12GraphicsCommandList* commandList, std::unordered_map<std::string, Text>& txtObjects,
        std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Triangle>& triObjects, std::unordered_map<std::string, Line>& lnObjects, std::unordered_map<std::string, Quad>& quadObjects, std::unordered_map<std::string, Camera>& camObjects, const EditorLayout& editor);

    /// <summary>
    /// Builds the render queue using collections of text, image, triangle, line, and quad objects.
    /// </summary>
    /// <param name="txtObjects">A map of text objects keyed by string identifier.</param>
    /// <param name="imgObjects">A map of image objects keyed by string identifier.</param>
    /// <param name="triObjects">A map of triangle objects keyed by string identifier.</param>
    /// <param name="lnObjects">A map of line objects keyed by string identifier.</param>
    /// <param name="quadObjects">A map of quad objects keyed by string identifier.</param>
    void BuildRenderQueue(std::unordered_map<std::string, Text>& txtObjects, std::unordered_map<std::string, Image>& imgObjects,
        std::unordered_map<std::string, Triangle>& triObjects, std::unordered_map<std::string, Line>& lnObjects, std::unordered_map<std::string, Quad>& quadObjects);

    /// <summary>
    /// Flushes the render queue by executing all queued render commands using the provided command list.
    /// </summary>
    /// <param name="commandList">The Direct3D 12 graphics command list used to record draw commands.</param>
    void FlushRenderQueue(ID3D12GraphicsCommandList* commandList);

    /// <summary>
    /// Gets the render batch type for the specified render kind.
    /// </summary>
    /// <param name="kind">The render kind.</param>
    /// <returns>The corresponding render batch type.</returns>
    static RenderBatchType GetBatchType(RenderKind kind);

    /// <summary>
    /// Draws a render entry with the specified camera offset.
    /// </summary>
    /// <param name="entry">The render entry to draw.</param>
    /// <param name="camOffset">The camera offset to apply.</param>
    void DrawEntry(const RenderEntry& entry, const DirectX::SimpleMath::Vector2& camOffset);

    /// <summary>
    /// Queues a renderable UI object for rendering.
    /// </summary>
    /// <param name="object">The UI object to queue.</param>
    /// <param name="kind">The kind of renderable object.</param>
    void QueueRenderable(UIObject& object, RenderKind kind);

    /// <summary>
    /// Begins a render batch of the specified type.
    /// </summary>
    /// <param name="batchType">The type of render batch to begin.</param>
    /// <param name="commandList">The Direct3D 12 graphics command list used to record draw commands.</param>
    void BeginBatch(RenderBatchType batchType, ID3D12GraphicsCommandList* commandList);

    /// <summary>
    /// Ends a render batch of the specified type.
    /// </summary>
    /// <param name="batchType">The type of render batch to end.</param>
    void EndBatch(RenderBatchType batchType);

    /// <summary>
    /// Renders the camera components using the provided command list and camera objects.
    /// </summary>
    /// <param name="commandList">The Direct3D 12 graphics command list used to record draw commands.</param>
    /// <param name="camObjects">A map of camera objects keyed by string identifier.</param>
    void RenderCameraComponents(ID3D12GraphicsCommandList* commandList, std::unordered_map<std::string, Camera>& camObjects);

    /// <summary>
    /// Prepares device-dependent resources for rendering.
    /// </summary>
    /// <param name="m_deviceResources">A unique pointer to the device resources.</param>
    /// <param name="device">The Direct3D 12 device.</param>
    /// <param name="imgObjects">A map of image objects keyed by string identifier.</param>
    /// <param name="camObjects">A map of camera objects keyed by string identifier.</param>
    void PrepareDeviceDependentResources(const std::unique_ptr<DX::DeviceResources>& m_deviceResources, ID3D12Device* device, std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Camera>& camObjects);

    /// <summary>
    /// Prepares window-dependent resources for rendering.
    /// </summary>
    /// <param name="size">The size of the window.</param>
    /// <param name="viewport">The Direct3D 12 viewport.</param>
    /// <param name="camObjects">A map of camera objects keyed by string identifier.</param>
    void PrepareWindowDependentResources(RECT size, const D3D12_VIEWPORT& viewport, std::unordered_map<std::string, Camera>& camObjects);

    /// <summary>
    /// Resets the assets for the specified image and camera objects.
    /// </summary>
    /// <param name="imgObjects">A map of image objects keyed by string identifier.</param>
    /// <param name="camObjects">A map of camera objects keyed by string identifier.</param>
    void ResetAssets(std::unordered_map<std::string, Image>& imgObjects, std::unordered_map<std::string, Camera>& camObjects);

    /// <summary>
    /// Updates the collision states.
    /// </summary>
    void UpdateCollisions();

    /// <summary>
    /// Prepares the specified camera object for rendering.
    /// </summary>
    /// <param name="camObject">The camera object to prepare.</param>
    /// <param name="device">The Direct3D 12 device.</param>
    /// <param name="resourceUpload">The resource upload batch.</param>
    /// <param name="m_resourceDescriptors">A unique pointer to the descriptor heap.</param>
    /// <param name="m_deviceResources">A unique pointer to the device resources.</param>
    void PrepareCameraObjects(Camera& camObject, ID3D12Device* device, ResourceUploadBatch& resourceUpload, std::unique_ptr<DirectX::DescriptorHeap>& m_resourceDescriptors, const std::unique_ptr<DX::DeviceResources>& m_deviceResources);

    // Getters & Setters.
    
    /// <summary>
    /// Gets the camera that is currently focused.
    /// </summary>
    /// <returns>A pointer to the currently focused camera.</returns>
    Camera* GetFocusedCamera();
};