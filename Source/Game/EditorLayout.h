#pragma once

#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace EditorGeometry
{
    struct Point { float x, y; };
    struct Bounds
    {
        float x = 0, y = 0, width = 0, height = 0;
        bool Contains(Point p) const
        {
            return p.x >= x && p.y >= y && p.x < x + width && p.y < y + height;
        }
    };

    inline Bounds Scene(float width, float height)
    {
        // Preserve the full game's aspect ratio inside the upper workspace.
        const float availableWidth = width - 16.f;
        const float availableHeight = height * .60f - 40.f;
        const float scale = std::max(.01f, std::min(availableWidth / width, availableHeight / height));
        return { (width - width * scale) * .5f, 32.f, width * scale, height * scale };
    }

    inline Point ToGame(Point p, Bounds scene, float width, float height)
    {
        return { (p.x - scene.x) * width / scene.width, (p.y - scene.y) * height / scene.height };
    }
}

class EditorPanel
{
public:
    static constexpr float TitleHeight = 28.f;
    static constexpr float RowHeight = 22.f;
    explicit EditorPanel(std::wstring title) : title(std::move(title)) {}
    virtual ~EditorPanel() = default;

    /// <summary>
    /// Rebuilds the visible entries for the current directory.
    /// </summary>
    virtual void Refresh() {}

    /// <summary>
    /// Opens directory represented by clicked row.
    /// </summary>
    /// <param name="row">The index of the row to activate.</param>
    virtual void Activate(size_t row) {}

    /// <summary>
	/// Moves the first visible row by the specified number of steps, positive or negative, and clamps the result to valid bounds.
    /// </summary>
    /// <param name="steps"></param>
    void Scroll(int steps);

    /// <summary>
    /// Calculates how many rows can be displayed in the panel based on its height and the row height.
    /// </summary>
    /// <returns>The number of visible rows.</returns>
    size_t VisibleRows() const;

    /// <summary>
    /// Clamps the current scroll position to valid bounds.
    /// </summary>
    void ClampScroll();

    std::wstring title;
    EditorGeometry::Bounds bounds;
    std::vector<std::wstring> rows;
    size_t firstRow = 0;
};

class DirectoriesPanel : public EditorPanel
{
private:
    std::filesystem::path root;
    std::filesystem::path current;
    std::vector<std::filesystem::path> destinations;

public:
    DirectoriesPanel();
    void Refresh() override;
    void Activate(size_t row) override;
};

class HierarchyPanel : public EditorPanel
{
public:
    HierarchyPanel() : EditorPanel(L"World Map / Hierarchy") {}
    void Refresh() override;
};

class EditorLayout
{
private:
    bool active = false;
    EditorGeometry::Bounds scene;
    std::vector<std::unique_ptr<EditorPanel>> panels;

public:
    EditorLayout();
    
    /// <summary>
	/// Enables/Disables the editor layout. Refreshed each panel's content when activated.
    /// </summary>
    /// <param name="value"></param>
    void SetActive(bool value);

    /// <summary>
    /// Indicates whether the object is currently active.
    /// </summary>
    /// <returns>true if the object is active; otherwise, false.</returns>
    bool IsActive() const { return active; }

    /// <summary>
    /// Computes the each layout's size and position based on screen dimensions.
    /// </summary>
    /// <param name="width"></param>
    /// <param name="height"></param>
    void Resize(float width, float height);

    /// <summary>
    /// Updates editor state based on current mouse input.
    /// </summary>
    /// <param name="mouse">The current mouse position as a point in editor geometry coordinates.</param>
    /// <param name="clicked">Indicates whether a mouse click occurred.</param>
    /// <param name="wheel">The mouse wheel movement amount (typically a delta value).</param>
    void Update(EditorGeometry::Point mouse, bool clicked, int wheel);

    /// <summary>
    /// Gets the scene bounds.
    /// </summary>
    /// <returns>A constant reference to the scene bounds.</returns>
    const EditorGeometry::Bounds& GetScene() const { return scene; }

    /// <summary>
    /// Gets the collection of editor panels.
    /// </summary>
    /// <returns>A constant reference to the vector of panel pointers.</returns>
    const std::vector<std::unique_ptr<EditorPanel>>& GetPanels() const { return panels; }
};
