#include "stdafx.h"
#include "Language.h"

Language *Language::singleton = nullptr;

Language::Language()
{
	loadDefaults();
}

void Language::loadDefaults()
{
	// Main menu
	translations[L"menu.singleplayer"] = L"Singleplayer";
	translations[L"menu.multiplayer"] = L"Multiplayer";
	translations[L"menu.mods"] = L"Mods and Texture Packs";
	translations[L"menu.options"] = L"Options...";
	translations[L"menu.quit"] = L"Quit Game";

	// GUI common
	translations[L"gui.done"] = L"Done";
	translations[L"gui.cancel"] = L"Cancel";
	translations[L"gui.yes"] = L"Yes";
	translations[L"gui.no"] = L"No";
	translations[L"gui.toMenu"] = L"Back to title screen";

	// Options
	translations[L"options.title"] = L"Options";
	translations[L"options.video"] = L"Video Settings...";
	translations[L"options.videoTitle"] = L"Video Settings";
	translations[L"options.controls"] = L"Controls...";
	translations[L"options.music"] = L"Music";
	translations[L"options.sound"] = L"Sound";
	translations[L"options.invertMouse"] = L"Invert Mouse";
	translations[L"options.sensitivity"] = L"Sensitivity";
	translations[L"options.sensitivity.min"] = L"*yawn*";
	translations[L"options.sensitivity.max"] = L"HYPERSPEED!!!";
	translations[L"options.renderDistance"] = L"Render Distance";
	translations[L"options.viewBobbing"] = L"View Bobbing";
	translations[L"options.anaglyph"] = L"3D Anaglyph";
	translations[L"options.advancedOpengl"] = L"Advanced OpenGL";
	translations[L"options.framerateLimit"] = L"Performance";
	translations[L"options.difficulty"] = L"Difficulty";
	translations[L"options.graphics"] = L"Graphics";
	translations[L"options.graphics.fancy"] = L"Fancy";
	translations[L"options.graphics.fast"] = L"Fast";
	translations[L"options.ao"] = L"Smooth Lighting";
	translations[L"options.guiScale"] = L"GUI Scale";
	translations[L"options.fov"] = L"FOV";
	translations[L"options.fov.min"] = L"Normal";
	translations[L"options.fov.max"] = L"Quake Pro";
	translations[L"options.gamma"] = L"Brightness";
	translations[L"options.gamma.min"] = L"Moody";
	translations[L"options.gamma.max"] = L"Bright";
	translations[L"options.renderClouds"] = L"Clouds";
	translations[L"options.particles"] = L"Particles";
	translations[L"options.on"] = L"ON";
	translations[L"options.off"] = L"OFF";

	// Render distance
	translations[L"options.renderDistance.far"] = L"Far";
	translations[L"options.renderDistance.normal"] = L"Normal";
	translations[L"options.renderDistance.short"] = L"Short";
	translations[L"options.renderDistance.tiny"] = L"Tiny";

	// Difficulty
	translations[L"options.difficulty.peaceful"] = L"Peaceful";
	translations[L"options.difficulty.easy"] = L"Easy";
	translations[L"options.difficulty.normal"] = L"Normal";
	translations[L"options.difficulty.hard"] = L"Hard";

	// GUI scale
	translations[L"options.guiScale.auto"] = L"Auto";
	translations[L"options.guiScale.small"] = L"Small";
	translations[L"options.guiScale.normal"] = L"Normal";
	translations[L"options.guiScale.large"] = L"Large";

	// Performance / framerate
	translations[L"performance.max"] = L"Max FPS";
	translations[L"performance.balanced"] = L"Balanced";
	translations[L"performance.powersaver"] = L"Power saver";

	// Particles
	translations[L"options.particles.all"] = L"All";
	translations[L"options.particles.decreased"] = L"Decreased";
	translations[L"options.particles.minimal"] = L"Minimal";

	// Select world
	translations[L"selectWorld.title"] = L"Select World";
	translations[L"selectWorld.world"] = L"World";
	translations[L"selectWorld.conversion"] = L"Must be converted!";
	translations[L"selectWorld.select"] = L"Play Selected World";
	translations[L"selectWorld.create"] = L"Create New World";
	translations[L"selectWorld.delete"] = L"Delete";
	translations[L"selectWorld.rename"] = L"Rename";
	translations[L"selectWorld.deleteQuestion"] = L"Are you sure you want to delete this world?";
	translations[L"selectWorld.deleteWarning"] = L"will be lost forever! (A long time!)";
	translations[L"selectWorld.deleteButton"] = L"Delete";
	translations[L"selectWorld.renameButton"] = L"Rename";
	translations[L"selectWorld.renameTitle"] = L"Rename World";
	translations[L"selectWorld.newWorld"] = L"New World";
	translations[L"selectWorld.enterName"] = L"World Name";
	translations[L"selectWorld.resultFolder"] = L"Will be saved in:";
	translations[L"selectWorld.enterSeed"] = L"Seed for the World Generator";
	translations[L"selectWorld.seedInfo"] = L"Leave blank for a random seed";

	// Create world
	translations[L"testWorld"] = L"New World";
	translations[L"selectWorld.gameMode"] = L"Game Mode";
	translations[L"selectWorld.gameMode.survival"] = L"Survival";
	translations[L"selectWorld.gameMode.survival.line1"] = L"Search for resources, crafting, gain";
	translations[L"selectWorld.gameMode.survival.line2"] = L"levels, health and hunger";
	translations[L"selectWorld.gameMode.creative"] = L"Creative";
	translations[L"selectWorld.gameMode.creative.line1"] = L"Unlimited resources, free flying and";
	translations[L"selectWorld.gameMode.creative.line2"] = L"destroy blocks instantly";

	// Controls
	translations[L"controls.title"] = L"Controls";

	// Multiplayer
	translations[L"multiplayer.title"] = L"Play Multiplayer";
	translations[L"multiplayer.connect"] = L"Connect";
	translations[L"multiplayer.info1"] = L"Minecraft Multiplayer is currently not finished, but";
	translations[L"multiplayer.info2"] = L"there is some stuff that works.";
	translations[L"multiplayer.ipinfo"] = L"Enter the IP of a server to connect to it:";
	translations[L"multiplayer.stopSleeping"] = L"Leave Bed";
	translations[L"multiplayer.downloadingTerrain"] = L"Downloading terrain...";

	// Connect
	translations[L"connect.connecting"] = L"Connecting to the server...";
	translations[L"connect.authorizing"] = L"Logging in...";

	// Stats
	translations[L"stat.generalButton"] = L"General";
	translations[L"stat.blocksButton"] = L"Blocks";
	translations[L"stat.itemsButton"] = L"Items";
}

Language *Language::getInstance()
{
	if (!singleton)
		singleton = new Language();
	return singleton;
}

wstring Language::getElement(wstring elementId, ...)
{
	va_list args;
	va_start(args, elementId);
	return getElement(elementId, args);
}

wstring Language::getElement(const wstring& elementId, va_list args)
{
	auto it = translations.find(elementId);
	if (it != translations.end())
		return it->second;
	return elementId;
}

wstring Language::getElementName(const wstring& elementId)
{
	auto it = translations.find(elementId);
	if (it != translations.end())
		return it->second;
	return elementId;
}

wstring Language::getElementDescription(const wstring& elementId)
{
	auto it = translations.find(elementId);
	if (it != translations.end())
		return it->second;
	return elementId;
}
