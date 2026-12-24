#pragma once
#include "pch.h"
#include "MapEditor.h"

// Responsible for initializing all our game objects.
class World
{
private:
	MapEditor editor;

public:
    const EditorLayout& GetEditorLayout() const { return editor.GetLayout(); }
	World();

	/// <summary>
	/// Initializes the world and its components.
	/// </summary>
	void Initialize();

	/// <summary>
	/// Updates the world state.
	/// </summary>
	/// <param name="elapsedTime">The elapsed time since the last update.</param>
	void Update(float elapsedTime);
};