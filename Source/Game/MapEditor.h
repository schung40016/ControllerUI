#pragma once
#include "pch.h"
#include "Source/CustomObjects/Controller.h"
#include "Source/CustomObjects/Box.h"
#include "Source/CustomObjects/Player.h"
#include "Source/CustomObjects/Debugger.h"
#include "Source/Managers/SpriteManager.h"
#include "ExternalLibraries/json.hpp"
#include "EditorLayout.h"

class MapEditor
{
private:
	class GameObjectManager* resourceManager;
	class InputManager* inputManager;

	bool isEditMode = false;
    EditorLayout layout;
    int previousWheel = 0;

	// Previous frame's left mouse state, used to detect a single click instead of a held button.
	bool wasLeftMouseDown = false;

	// Incrementing suffix that keeps every placed box's name unique.
	int nextPlacedBoxId = 0;
	const std::string placedBoxPrefix = "editorBox_";

	// Create custom objects:
	std::vector<Box> blocks = {};
	Player player;
	Controller controller;
	Debugger debugger;
	SpriteManager playerSpriteManager;

	std::vector<std::pair<int, int>> worldColliderLayerPairs = {};

	// JSON directories:
	const std::string jsonWorldPath = "JSON/World.json";
	const std::string jsonSpritePath = "JSON/Sprites.json";

	/// <summary>
	/// Loads the world and sprite data from JSON files, initializes game objects, and prepares collision layers.
	/// </summary>
	void Load();

	/// <summary>
	/// Loads objects from a JSON scanner input.
	/// </summary>
	/// <param name="scanner">A JSON value containing the scanner data used to load objects.</param>
	void LoadObjects(nlohmann::json scanner);

	/// <summary>
	/// Loads scripts using the provided scanner configuration data.
	/// </summary>
	/// <param name="scanner">A JSON object containing scanner data or settings used to load scripts.</param>
	void LoadScripts(nlohmann::json scanner);

	/// <summary>
	/// Saves the current world and sprite data to JSON files.
	/// </summary>
	void Save();

	/// <summary>
	/// Prepares the collision layers for the world.
	/// </summary>
	void PrepCollisionLayers();

	/// <summary>
	/// Prepares the game objects for the world.
	/// </summary>
	void PrepareObjects();

	/// <summary>
	/// Prepares the sprites for the world.
	/// </summary>
	void PrepareSprites();

	/// <summary>
	/// Gets the camera offset.
	/// </summary>
	/// <returns>The camera offset as a 2D vector.</returns>
	DirectX::SimpleMath::Vector2 GetCameraOffset();

	/// <summary>
	/// Places a box at the specified position.
	/// </summary>
	/// <param name="position">The position where the box should be placed.</param>
	void PlaceBox(const DirectX::SimpleMath::Vector2& position);

	/// <summary>
	/// Generates a unique name for a placed box.
	/// </summary>
	/// <returns>A unique name for the placed box.</returns>
	std::string GenerateBoxName();

	/// <summary>
	/// Gets a JSON scanner for the specified path.
	/// </summary>
	/// <param name="path">The path to the JSON file.</param>
	/// <returns>An input file stream for the JSON file.</returns>
	std::ifstream GetJsonScanner(const std::string& path);

public:
    const EditorLayout& GetLayout() const { return layout; }
	MapEditor();
	
	/// <summary>
	/// Updates the map editor state.
	/// </summary>
	void Update();
	
	/// <summary>
	/// Initializes the map editor.
	/// </summary>
	void Initialize();
};