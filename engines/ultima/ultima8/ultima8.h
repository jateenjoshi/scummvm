
/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef ULTIMA8_ULTIMA8
#define ULTIMA8_ULTIMA8

#include "common/random.h"
#include "common/stream.h"
#include "graphics/screen.h"
#include "ultima/detection.h"
#include "ultima/ultima8/usecode/necro_spells.h"
#include "ultima/ultima8/games/game_info.h"
#include "ultima/ultima8/gfx/render_surface.h"
#include "ultima/ultima8/metaengine.h"
#include "ultima/ultima8/usecode/intrinsics.h"
#include "ultima/ultima8/misc/point3.h"

namespace Ultima {
namespace Ultima8 {

class Debugger;
class Item;
struct CaveLevel;
class Kernel;
class UCMachine;
class Game;
class Gump;
class GameMapGump;
class MenuGump;
class InverterGump;
class RenderSurface;
class PaletteManager;
class GameData;
class World;
class ObjectManager;
class FontManager;
class Mouse;
class AvatarMoverProcess;
class Texture;
class AudioMixer;
class ConfigFileManager;

#define GAME_IS_U8 (Ultima8Engine::get_instance()->getGameInfo()->_type == GameInfo::GAME_U8)
#define GAME_IS_REMORSE (Ultima8Engine::get_instance()->getGameInfo()->_type == GameInfo::GAME_REMORSE)
#define GAME_IS_REGRET (Ultima8Engine::get_instance()->getGameInfo()->_type == GameInfo::GAME_REGRET)
#define GAME_IS_CRUSADER (GAME_IS_REMORSE || GAME_IS_REGRET)
#define GAME_IS_DEMO (Ultima8Engine::get_instance()->getGameInfo()->_ucOffVariant == GameInfo::GAME_UC_DEMO)

class Ultima8Engine : public Engine {
	friend class Debugger;
private:
	Common::RandomSource _randomSource;

	bool _isRunning;
	GameInfo *_gameInfo;
	const UltimaGameDescription *_gameDescription;

	// minimal system
	ConfigFileManager *_configFileMan;

	static Ultima8Engine *_instance;

	bool _fontOverride;
	bool _fontAntialiasing;
	// Audio Mixer
	AudioMixer *_audioMixer;
	uint32 _saveCount;

	// full system
	Game *_game;
	Common::Error _lastError;

	Kernel *_kernel;
	ObjectManager *_objectManager;
	UCMachine *_ucMachine;
	RenderSurface *_screen;
	Mouse *_mouse;
	PaletteManager *_paletteManager;
	GameData *_gameData;
	World *_world;
	FontManager *_fontManager;

	Gump *_desktopGump;
	GameMapGump *_gameMapGump;
	InverterGump *_inverterGump;
	AvatarMoverProcess *_avatarMoverProcess;

	// Various dependency flags
	// Timing stuff
	int32 _lerpFactor;       //!< Interpolation factor for this frame (0-256)
	bool _inBetweenFrame;    //!< Set true if we are doing an inbetween frame

	// On-screen FPS / frame-time diagnostic overlay (toggle: 'p' or 'fps').
	bool _fpsDisplay;            //!< Whether to draw the overlay
	uint32 _fpsWindowStart;      //!< Start of the current 1s sampling window (ms)
	uint32 _fpsPaintFrames;      //!< Painted frames counted this window
	uint32 _fpsSimFrames;        //!< Sim frames (ticks advanced) counted this window
	int _fpsPaintRate;           //!< Last computed painted FPS
	int _fpsSimRate;             //!< Last computed sim FPS
	double _fpsPaintMs;          //!< Smoothed cost of one map+gump paint (ms)

	bool _highRes;			 //!< Set to true to enable larger screen size
	bool _frameSkip;         //!< Set to true to enable frame skipping (default false)
	bool _frameLimit;        //!< Set to true to enable frame limiting (default true)
	bool _interpolate;       //!< Set to true to enable interpolation (default true)
	int32 _animationRate;    //!< The animation rate, frames per second in "fast" ticks (3000 per second). Affects all processes! (default 100 = 30 fps)
	int _simRateMul;         //!< U8 sim-rate multiplier: 1 = 30fps (default), 2 = 60fps sim. Scales _animationRate and the kernel game-frame length.

	// Sort of Camera Related Stuff, move somewhere else

	bool _avatarInStasis;    //!< If this is set to true, Avatar can't move,
	//!< nor can Avatar start more usecode
	bool _showEditorItems;   //!< If true, paint items with the SI_EDITOR flag
	bool _showTouching;      //!< If true, highlight items touching Avatar
	bool _hackMoverEnabled;  //!< If true, any item can be moved
	bool _diabloInventory;   //!< If true, 'i'/'z' open the Diablo-style slide-out panels
	int32 _timeOffset;
	bool _hasCheated;
	bool _cheatsEnabled;
	// Capture mode (diagnostic; U8_CAPTURE)
	Common::String _captureDir;
	bool _captureOn = false;
	uint32 _captureLast = 0;
	Point3 _captureHome, _captureLastPos;
	uint32 _captureMovedAt = 0;
	int _captureSeg = -1;
	uint32 _captureLastHit = 0;
	bool _captureCastDone = false;
	int _captureTeleported = 0;
	bool _captureGenDone = false;
	bool _captureUseDone = false;
	int _captureWalks = 0;
	bool _captureSaveDone = false;
	bool _capturePlaceDone = false;
	uint _captureUseNearDone = 0;
	bool _captureKillDone = false;
	uint32 _genAt = 0;
	// Generated level (experimental): its map and monster eggs
	struct GenEgg {
		uint16 _egg = 0;
		uint16 _monster = 0;  // hatched monster, 0 = none (armed)
		uint32 _shape = 0;
		bool _spent = false;  // its monster was killed
		uint16 _index = 0xFFFF;  // its place among the level's eggs (0xFFFF: unknown)
	};
	Common::Array<GenEgg> _genEggs;
	int _genMap = -1;
	uint32 _genSpawnTick = 0;
	uint32 _genNextBark = 0;          // when a villager may next speak
	// Dungeon (experimental): generated cave levels; the Recall item leads to
	// level 1, cave mouths up and down between levels
	enum GenPortalKind { kPortalUp, kPortalDown, kPortalExit };
	struct GenPortal {
		GenPortalKind _kind = kPortalUp;
		Point3 _end;      // the end of the cave mouth: walking in here leaves
		Point3 _arrive;   // where the Avatar arrives by it
	};
	Common::Array<GenPortal> _genPortals;
	int _genPortalMap = -1;          // map _genPortals belong to
	int _genDepth = 0;               // dungeon level, 0 = not in the dungeon
	bool _genPortalArmed = false;    // the Avatar left the mouth ends since arriving
	bool _genRecallPending = false;
	bool _villageRecallPending = false;  // "Village" picked in the Recall item's list
	int _villageReturnMap = -1;      // where that Recall was used (the village's way out)
	Point3 _villageReturn;
	uint32 _villageSeed = 0;
	uint16 _boatId = 0;
	uint32 _boatMap = 0;
	int32 _boatLastX = 0, _boatLastY = 0;
	uint32 _boatLandT = 0;   // where the boat was last turned             // ... on this map              // the boat the Avatar is rowing (0: none)         // this game's village (0: not visited yet)
	uint32 _genArrivedAt = 0;
	int _genPortalNear = -1;         // the cave mouth the Avatar was last told about        // when the Avatar last changed level  // "Cave Dungeon" picked in the Recall item's list
	uint32 _genTripSeed = 0;
	Common::Array<byte> _genPendingMaps;   // loaded explored areas, for the minimap gump
	uint32 _genPendingVersion = 0;         // this trip into the dungeon: its levels' layouts
	Common::HashMap<uint32, bool> _genSpentEggs;   // (depth << 16 | egg index) killed this trip
	int _genReturnMap = -1;          // where the Recall was used (level 1's way up)
	Point3 _genReturn;
	uint32 _captureLastMapLog = 0;
	uint32 _captureRecastAt = 0;
	int _captureRecastTgt = 0;

	// Necromancy free-cast driver: replays the avatar's "look" cheat-menu
	// (Spell Book -> Earth -> <spell>) to cast a spell with no reagents. Driven
	// per-frame from the main loop via tickNecroCast().
	Common::String _necroCastName;  //!< target spell name while a cast is in flight
	int _necroCastStep;             //!< 0..2 = nav, 3 = post-cast menu cleanup
	int _necroCastIdle;             //!< frames seen with no menu (cleanup timeout)
	uint16 _necroCastLastAsk;       //!< objId of the AskGump we last acted on
	bool _necroCasting;             //!< a cast is in progress
	bool _necroSavedCheats;         //!< cheat-mode value to restore when done

	//! Bitmask of Necromancy spells the avatar has "learned" (constructed at
	//! least once), indexed by g_necroSpells[]. Persisted with the save game.
	uint32 _learnedNecro;
	//! F1..F12 -> Necromancy spell index assignment (-1 = unassigned). Persisted.
	int8 _necroHotkeys[12];
	int _currentSpell = -1;
	uint32 _lastSpellCast = 0;
	bool _stasisFromSpell = false;
	bool _miniMapAutoHidden = false; //!< the minimap gump was made hidden, just to record exploration //!< current stasis was set by a spell effect script

	unsigned int _inversion;
	bool _crusaderTeleporting; //!< Flag used by the usecode to know if Crusader is currently teleporting
	uint32 _moveKeyFrame; //!< An imperfect way for the Crusader usecode to stop remote camera viewing.
	bool _cruStasis; //!< A slightly different kind of stasis for Crusader that stops some keyboard events
private:
	/**
	 * Shows the Pentagram splash screen
	 */
	void showSplashScreen();

	//! write savegame info (time, ..., game-specifics)
	void writeSaveInfo(Common::WriteStream *ws);

	//! save CoreApp/Ultima8Engine data
	void save(Common::WriteStream *ws);

	//! load CoreApp/Ultima8Engine data
	bool load(Common::ReadStream *rs, uint32 version);

	//! reset engine (including World, UCMachine, a.o.)
	void resetEngine();

	//! create core gumps (DesktopGump, GameMapGump, ConsoleGump, ...)
	void setupCoreGumps();

	//! Does a Full reset of the Engine (including shutting down Video)
//	void fullReset();

	void handleDelayedEvents();

	bool pollEvent(Common::Event &event);
protected:
	// Engine APIs
	Common::Error run() override;

	Common::Error initialize();
	void deinitialize();

	void pauseEngineIntern(bool pause) override;

public:
	Ultima8Engine(OSystem *syst, const Ultima::UltimaGameDescription *gameDesc);
	~Ultima8Engine() override;

	void initializePath(const Common::FSNode &gamePath) override;

	static Ultima8Engine *get_instance() {
		return _instance;
	}

	bool hasFeature(EngineFeature f) const override;

	Common::Language getLanguage() const;

	bool setupGame();
	Common::Error startupGame();

	Common::Error changeVideoMode(int width, int height);

	//! Get current GameInfo struct
	const GameInfo *getGameInfo() const {
		return _gameInfo;
	}

	RenderSurface *getRenderScreen() {
		return _screen;
	}

	Graphics::Screen *getScreen() const;

	Common::Error runGame();
	virtual void handleEvent(const Common::Event &event);

	void handleActionDown(KeybindingAction action);
	void handleActionUp(KeybindingAction action);

	//! Toggle the Diablo-style slide-out inventory grid + character panels.
	void toggleInventoryPanels();
	//! Slide both panels closed if open (e.g. when a targeting cursor engages so
	//! the world is clickable). Returns true if anything was open.
	bool closeInventoryPanels();
	bool isDiabloInventory() const {
		return _diabloInventory;
	}
	void setDiabloInventory(bool flag) {
		_diabloInventory = flag;
	}

	void paint();

	//! Draw the FPS / frame-time diagnostic overlay onto the final screen.
	void drawFpsOverlay(Graphics::Screen *screen);

	static const int U8_DEFAULT_SCREEN_WIDTH = 320;
	static const int U8_DEFAULT_SCREEN_HEIGHT = 200;
	static const int CRUSADER_DEFAULT_SCREEN_WIDTH = 640;
	static const int CRUSADER_DEFAULT_SCREEN_HEIGHT = 480;

	static const int U8_HIRES_SCREEN_WIDTH = 640;
	static const int U8_HIRES_SCREEN_HEIGHT = 400;
	static const int CRUSADER_HIRES_SCREEN_WIDTH = 1024;
	static const int CRUSADER_HIRES_SCREEN_HEIGHT = 768;

	INTRINSIC(I_getCurrentTimerTick);
	INTRINSIC(I_setAvatarInStasis);
	INTRINSIC(I_getAvatarInStasis);
	INTRINSIC(I_getTimeInGameHours);
	INTRINSIC(I_getTimeInMinutes);
	INTRINSIC(I_getTimeInSeconds);
	INTRINSIC(I_setTimeInGameHours);
	INTRINSIC(I_avatarCanCheat);
	INTRINSIC(I_getCrusaderTeleporting);
	INTRINSIC(I_setCrusaderTeleporting);
	INTRINSIC(I_clrCrusaderTeleporting);
	INTRINSIC(I_makeAvatarACheater);
	INTRINSIC(I_closeItemGumps);
	INTRINSIC(I_setCruStasis);
	INTRINSIC(I_clrCruStasis);
	INTRINSIC(I_moveKeyDownRecently);

	void setAvatarInStasis(bool stat) {
		_avatarInStasis = stat;
		_stasisFromSpell = false;
	}
	//! Hotkey spells may be cast unless the Avatar is frozen by something other
	//! than a spell's own script (a cutscene, conversation, ...). Spells such as
	//! Flame Bolt freeze him until they resolve; that shouldn't block the next cast.
	bool canCastSpellNow() const {
		return !_avatarInStasis || _stasisFromSpell;
	}
	bool isAvatarInStasis() const {
		return _avatarInStasis;
	}
	bool isAvatarControlled() const;
	bool isShowEditorItems() const {
		return _showEditorItems;
	}
	void setShowEditorItems(bool flag) {
		_showEditorItems = flag;
	}
	bool isShowTouchingItems() const {
		return _showTouching;
	}
	void setShowTouchingItems(bool flag) {
		_showTouching = flag;
	}
	bool isFpsDisplay() const {
		return _fpsDisplay;
	}
	void setFpsDisplay(bool flag) {
		_fpsDisplay = flag;
		// Restart the sampling window so a re-enable doesn't report a stale rate.
		if (!flag)
			_fpsWindowStart = _fpsPaintFrames = _fpsSimFrames = 0;
	}

	bool isHackMoverEnabled() const {
		return _hackMoverEnabled;
	}
	void setHackMoverEnabled(bool flag) {
		_hackMoverEnabled = flag;
	}

	bool isCrusaderTeleporting() const {
		return _crusaderTeleporting;
	}
	void setCrusaderTeleporting(bool flag) {
		_crusaderTeleporting = flag;
	}
	void setCruStasis(bool flag) {
		_cruStasis = flag;
	}
	bool isCruStasis() const {
		return _cruStasis;
	}

	void moveKeyEvent();
	bool moveKeyDownRecently();

	uint32 getGameTimeInSeconds();

	GameMapGump *getGameMapGump() {
		return _gameMapGump;
	}
	Gump *getDesktopGump() {
		return _desktopGump;
	}
	Gump *getGump(uint16 gumpid);

	//! add a gump to the right core gump (such as desktopgump)
	//! \param gump the gump to be added
	void addGump(Gump *gump);

	AvatarMoverProcess *getAvatarMoverProcess() {
		return _avatarMoverProcess;
	}

	Common::RandomSource &getRandomSource() {
		return _randomSource;
	}

	/**
	 * Notifies the engine that the sound settings may have changed
	 */
	void syncSoundSettings() override;

	/**
	* Notifies the engine that the game settings may have changed
	*/
	void applyGameSettings() override;

	/**
	* Opens the config dialog and apply setting after close
	*/
	void openConfigDialog();

	/**
	 * Returns true if a savegame can be loaded
	 */
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override { return true; }

	/**
	 * Returns true if the game can be saved
	 */
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;

	/**
	 * Load a game
	 */
	Common::Error loadGameState(int slot) override;

	/**
	 * Saves the game
	 */
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;

	/**
	 * Load a game state
	 */
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	/**
	 * Handles saving savegame state to a stream
	 */
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave) override;

	//! start a new game
	//! \return true if successful.
	bool newGame(int saveSlot = -1);

	//! Sets an error to end the engine run loop
	//! \param error The error to return from the engine
	void setError(Common::Error &error);
public:
	unsigned int getInversion() const {
		return _inversion;
	}
	void setInversion(unsigned int i) {
		_inversion = i & 0xFFFF;
	}
	bool isInverted() {
		return (_inversion >= 0x4000 && _inversion < 0xC000);
	}
public:
	bool areCheatsEnabled() const {
		return _cheatsEnabled;
	}
	void setCheatMode(bool enabled) {
		_cheatsEnabled = enabled;
	}
	bool hasCheated() const {
		return _hasCheated;
	}
	void makeCheater() {
		_hasCheated = true;
	}
	//! Free-cast a Necromancy spell by name (no reagents) by replaying the
	//! avatar's cheat-menu spell book. Returns true if the cast was started.
	//! target: an object to aim at, 0 = none, -1 = whatever is under the cursor.
	bool castNecroSpell(const Common::String &spellName, int target = -1);
	//! Per-frame driver for an in-flight castNecroSpell(); no-op when idle.
	void tickNecroCast();

	//! Necromancy spell-book state (indexed by g_necroSpells[]).
	bool isNecroSpellLearned(int idx) const {
		// TEMP (testing): every Necromancy spell counts as learned. Remove with the
		// other tmp-play cheats; the real learned bits are still tracked and saved.
		return idx >= 0 && idx < g_numNecroSpells;
		//return idx >= 0 && idx < 32 && (_learnedNecro & (1u << idx)) != 0;
	}
	void markNecroSpellLearned(int idx) {
		if (idx >= 0 && idx < 32) _learnedNecro |= (1u << idx);
	}
	//! Called from the usecode machine when a spell effect routine begins, to
	//! record that its spell has been constructed/cast.
	void onNecroEffectRun(uint16 ucClass, uint16 offset);
	//! Scan the avatar's inventory for constructed Necromancy spell foci
	//! (shape 746, frame == spell index) and mark those spells learned.
	void scanNecroFoci();
	//! F-key (0..11 for F1..F12) <-> Necromancy spell index (-1 = none).
	void assignNecroHotkey(int fkey, int spellIdx) {
		if (fkey >= 0 && fkey < 12) _necroHotkeys[fkey] = (int8)spellIdx;
	}
	//! The spell 'x' + left-click casts (index into g_necroSpells, -1 = none);
	//! F1-F12 pick it. Runtime only: defaults to the first hotkeyed spell.
	int currentSpell() const;
	void setCurrentSpell(int idx) { _currentSpell = idx; }
	bool castCurrentSpell(uint16 target);
	void ensureMiniMapGump();
	bool loadGeneratedLevel(const char *spec, bool wipe = false);
	bool buildGeneratedLevel(int map, const CaveLevel &level, bool wipe, int depth);
	bool generateDungeonLevel(int depth, CaveLevel &level) const;
	void rescanDungeonLevel();
	void saveDungeon(Common::WriteStream *ws);
	void loadDungeon(Common::ReadStream *rs, uint32 version);
	void applyPendingDungeonMaps();
	void startDungeonTrip();
	void runGenSpawner();
	void runGenPortals();
	bool dungeonAvailable() const;   // the Recall item can offer the cave dungeon
	bool villageAvailable() const;   // ... and the village
	uint32 useBoat(Item *boat);      // board a rowing boat / step out of it
	void runBoating();
	void haltAvatarMovement();
	void endBoating();
	void requestVillageRecall();
	//! The current dungeon level's cave mouths (empty outside the dungeon), for the automap
	const Common::Array<GenPortal> &genPortals() const { return _genPortals; }
	bool genPortalsOnMap(uint32 map) const { return _genPortalMap == (int)map && _genDepth > 0; }
	static bool genPortalGoesDown(const GenPortal &p) { return p._kind == kPortalDown; }
	void requestDungeonRecall();
	void enterDungeonLevel(int depth, bool fromBelow);
	void enterVillage();
	void addGenPortalMarker(const Item *item);
	void haltAvatarAfterTransition();
	//! Minimum time between hotkey casts (Diablo-style cast recovery).
	static const uint32 SPELL_COOLDOWN_MS = 600;
	//! 0..1: how much of the cooldown is left (0 = ready).
	float spellCooldownLeft() const;
	int necroHotkeySpell(int fkey) const {
		return (fkey >= 0 && fkey < 12) ? _necroHotkeys[fkey] : -1;
	}
	bool isInterpolationEnabled() const {
		return _interpolate;
	}
	//! U8 sim-rate multiplier: 1 = 30fps sim (default/legacy), 2 = 60fps sim.
	int getSimRateMul() const {
		return _simRateMul;
	}
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
