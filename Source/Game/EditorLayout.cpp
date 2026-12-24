#include "pch.h"
#include "EditorLayout.h"
#include "Source/Managers/GameObjectManager.h"
#include "GameObject.h"

size_t EditorPanel::VisibleRows() const
{
    return static_cast<size_t>(std::max(0.f, bounds.height - TitleHeight) / RowHeight);
}

void EditorPanel::ClampScroll()
{
    const size_t visible = VisibleRows();
    firstRow = std::min(firstRow, rows.size() > visible ? rows.size() - visible : 0);
}

void EditorPanel::Scroll(int steps)
{
    if (steps < 0)
        firstRow -= std::min(firstRow, static_cast<size_t>(-steps));
    else
        firstRow += static_cast<size_t>(steps);
    ClampScroll();
}

DirectoriesPanel::DirectoriesPanel() : EditorPanel(L"Directories")
{
    root = std::filesystem::current_path();
    // Find the project when launched from an output folder.
    for (auto candidate = root; !candidate.empty(); candidate = candidate.parent_path())
    {
        if (std::filesystem::exists(candidate / L"ControllerUINew.vcxproj"))
        {
            root = candidate;
            break;
        }
        if (candidate == candidate.parent_path())
            break;
    }
    current = root;
}

void DirectoriesPanel::Refresh()
{
    rows.clear();
    destinations.clear();
    rows.push_back(L"Folder: " + current.lexically_relative(root).wstring());
    destinations.emplace_back();
    if (current != root)
    {
        rows.push_back(L"[..] Parent folder");
        destinations.push_back(current.parent_path());
    }

    std::error_code error;
    std::vector<std::pair<bool, std::filesystem::path>> entries;
    std::filesystem::directory_iterator it(current, error), end;
    while (!error && it != end)
    {
        const bool directory = it->is_directory(error);
        if (error) break;
        entries.emplace_back(directory, it->path());
        it.increment(error);
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b)
    {
        return a.first != b.first ? a.first > b.first : a.second.filename() < b.second.filename();
    });
    for (const auto& entry : entries)
    {
        rows.push_back((entry.first ? L"[+] " : L"    ") + entry.second.filename().wstring());
        destinations.push_back(entry.first ? entry.second : std::filesystem::path());
    }
    if (error)
    {
        const std::string message = "Directories: " + error.message() + "\n";
        OutputDebugStringA(message.c_str());
        rows.push_back(L"Cannot read folder (see debug output)");
        destinations.emplace_back();
    }
    ClampScroll();
}

void DirectoriesPanel::Activate(size_t row)
{
    if (row < destinations.size() && !destinations[row].empty())
    {
        current = destinations[row];
        firstRow = 0;
        Refresh();
    }
}

void HierarchyPanel::Refresh()
{
    rows.clear();
    for (const auto& entry : GameObjectManager::GetInstance()->GetBank<GameObject>())
    {
        const auto name = entry.second.GetName();
        const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, nullptr, 0);
        if (count == 0)
            throw std::runtime_error("Hierarchy object name is not valid UTF-8: " + name);
        std::wstring wide(static_cast<size_t>(count), L'\0');
        if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, &wide[0], count))
            throw std::runtime_error("Failed to convert hierarchy object name: " + name);
        wide.pop_back();
        rows.push_back(std::move(wide));
    }
    std::sort(rows.begin(), rows.end());
    ClampScroll();
}

EditorLayout::EditorLayout()
{
    panels.push_back(std::make_unique<DirectoriesPanel>());
    panels.push_back(std::make_unique<HierarchyPanel>());
    panels.push_back(std::make_unique<EditorPanel>(L"Properties"));
}

void EditorLayout::SetActive(bool value)
{
    active = value;
    if (active)
        for (auto& panel : panels) panel->Refresh();
}

void EditorLayout::Resize(float width, float height)
{
    scene = EditorGeometry::Scene(width, height);
    const float top = height * .60f;
    const float column = width / 3.f;
    for (size_t i = 0; i < panels.size(); ++i)
    {
        panels[i]->bounds = { column * static_cast<float>(i) + 4.f, top, column - 8.f, height - top - 4.f };
        panels[i]->ClampScroll();
    }
}

void EditorLayout::Update(EditorGeometry::Point mouse, bool clicked, int wheel)
{
    if (!active) return;
    panels[1]->Refresh();
    for (auto& panel : panels)
    {
        if (!panel->bounds.Contains(mouse)) continue;
        panel->Scroll(-wheel / WHEEL_DELTA * 3);
        const float rowY = mouse.y - panel->bounds.y - EditorPanel::TitleHeight;
        if (clicked && rowY >= 0 && rowY < panel->VisibleRows() * EditorPanel::RowHeight)
            panel->Activate(panel->firstRow + static_cast<size_t>(rowY / EditorPanel::RowHeight));
    }
}
