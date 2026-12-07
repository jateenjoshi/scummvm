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

// Capture mode (diagnostic, see U8_CAPTURE below) reads its settings from the environment.
#define FORBIDDEN_SYMBOL_EXCEPTION_getenv

#include "ultima/ultima8/ultima8.h"
#include "ultima/ultima8/gfx/palette.h"
#include "ultima/ultima8/gfx/palette_manager.h"
#include "ultima/ultima8/gfx/main_shape_archive.h"
#include "ultima/ultima8/gfx/shape_frame.h"
#include "ultima/ultima8/gfx/shape.h"
#include "common/tokenizer.h"
#include "ultima/ultima8/world/minimap.h"
#include "ultima/ultima8/world/item_factory.h"
#include "ultima/ultima8/world/monster_egg.h"
#include "ultima/ultima8/world/cave_generator.h"
#include "ultima/ultima8/misc/direction_util.h"
#include "ultima/ultima8/world/actors/anim_action.h"
#include "ultima/ultima8/world/village_generator.h"
#include "ultima/ultima8/world/position_info.h"
#include "ultima/ultima8/gfx/inbetween_frames.h"
#include "ultima/ultima8/gfx/sprite_overrides.h"

#include "common/file.h"
#include "common/memstream.h"
#include "image/bmp.h"
#include "image/png.h"
#include "ultima/ultima8/kernel/kernel.h"
#include "ultima/ultima8/world/actors/actor.h"
#include "ultima/ultima8/world/actors/actor_anim_process.h"
#include "ultima/ultima8/world/actors/animation.h"
#include "ultima/ultima8/world/actors/monster_info.h"
#include "ultima/ultima8/gfx/shape_info.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/world/actors/hit_feedback.h"
#include "common/rational.h"
#include "common/translation.h"
#include "graphics/fontman.h"
#include "graphics/font.h"
#include "common/compression/unzip.h"
#include "engines/dialogs.h"
#include "engines/util.h"
#include "ultima/ultima.h"
#include "ultima/ultima8/audio/audio_mixer.h"
#include "ultima/ultima8/audio/cru_music_process.h"
#include "ultima/ultima8/audio/midi_player.h"
#include "ultima/ultima8/audio/u8_music_process.h"
#include "ultima/ultima8/conf/config_file_manager.h"
#include "ultima/ultima8/filesys/savegame.h"
#include "ultima/ultima8/games/game_data.h"
#include "ultima/ultima8/gfx/cycle_process.h"
#include "ultima/ultima8/gfx/fonts/font_manager.h"
#include "ultima/ultima8/gfx/render_surface.h"
#include "ultima/ultima8/gumps/game_map_gump.h"
#include "ultima/ultima8/gumps/inventory_grid_gump.h"
#include "ultima/ultima8/gumps/slideout_paperdoll_gump.h"
#include "ultima/ultima8/gumps/inverter_gump.h"
#include "ultima/ultima8/gumps/menu_gump.h"
#include "ultima/ultima8/gumps/message_box_gump.h"
#include "ultima/ultima8/gumps/minimap_gump.h"
#include "ultima/ultima8/gumps/shape_viewer_gump.h"
#include "ultima/ultima8/kernel/delay_process.h"
#include "ultima/ultima8/kernel/object_manager.h"
#include "ultima/ultima8/usecode/regret_intrinsics.h"
#include "ultima/ultima8/usecode/remorse_intrinsics.h"
#include "ultima/ultima8/usecode/u8_intrinsics.h"
#include "ultima/ultima8/usecode/uc_process.h"
#include "ultima/ultima8/usecode/usecode.h"
#include "ultima/ultima8/usecode/uc_machine.h"
#include "ultima/ultima8/gumps/target_gump.h"
#include "ultima/ultima8/world/actors/actor_bark_notify_process.h"
#include "ultima/ultima8/world/actors/ambush_process.h"
#include "ultima/ultima8/world/actors/attack_process.h"
#include "ultima/ultima8/world/actors/auto_firer_process.h"
#include "ultima/ultima8/world/actors/avatar_death_process.h"
#include "ultima/ultima8/world/actors/avatar_gravity_process.h"
#include "ultima/ultima8/world/actors/battery_charger_process.h"
#include "ultima/ultima8/world/actors/clear_feign_death_process.h"
#include "ultima/ultima8/world/actors/combat_process.h"
#include "ultima/ultima8/world/actors/cru_avatar_mover_process.h"
#include "ultima/ultima8/world/actors/cru_healer_process.h"
#include "ultima/ultima8/world/actors/cru_pathfinder_process.h"
#include "ultima/ultima8/world/actors/guard_process.h"
#include "ultima/ultima8/world/actors/loiter_process.h"
#include "ultima/ultima8/world/actors/pace_process.h"
#include "ultima/ultima8/world/actors/pathfinder_process.h"
#include "ultima/ultima8/world/actors/click_attack_process.h"
#include "ultima/ultima8/world/actors/quick_avatar_mover_process.h"
#include "ultima/ultima8/world/actors/resurrection_process.h"
#include "ultima/ultima8/world/actors/rolling_thunder_process.h"
#include "ultima/ultima8/world/actors/scheduler_process.h"
#include "ultima/ultima8/world/actors/surrender_process.h"
#include "ultima/ultima8/world/actors/targeted_anim_process.h"
#include "ultima/ultima8/world/actors/teleport_to_egg_process.h"
#include "ultima/ultima8/world/actors/u8_avatar_mover_process.h"
#include "ultima/ultima8/world/bobo_boomer_process.h"
#include "ultima/ultima8/world/crosshair_process.h"
#include "ultima/ultima8/world/destroy_item_process.h"
#include "ultima/ultima8/world/egg_hatcher_process.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/gumps/ask_gump.h"
#include "ultima/ultima8/usecode/necro_spells.h"
#include "ultima/ultima8/gumps/spell_gallery_gump.h"
#include "ultima/ultima8/world/container.h"
#include "ultima/ultima8/world/loop_script.h"
#include "ultima/ultima8/usecode/uc_list.h"
#include "ultima/ultima8/world/actors/main_actor.h"
#include "ultima/ultima8/world/item_selection_process.h"
#include "ultima/ultima8/world/snap_process.h"
#include "ultima/ultima8/world/split_item_process.h"
#include "ultima/ultima8/world/super_sprite_process.h"
#include "ultima/ultima8/world/target_reticle_process.h"

#ifdef USE_IMGUI
#include "ultima/ultima8/debugtools.h"
#endif

//#define PAINT_TIMING 1

namespace Ultima {
namespace Ultima8 {

// Dungeon (experimental): generated cave levels, one at a time, in an empty
// map slot. The Recall item takes the Avatar to level 1; cave mouths lead up
// and down between levels.
static const int kDungeonMap = 60;            // an empty map slot in U8's data
static const int kVillageMap = 61;            // another, for the generated village
static const uint32 kMarkerShape = 508;       // teleport egg, frame 1: an inert destination
static const int32 kMouthTrigger = 64;        // the tunnel's end tile (128x128)
// Earlier builds put pentagram entrances here; saved games may still have them
static const struct { int _map; int32 _x, _y, _z; } kOldPentagrams[] = {
	{40, 16500, 15580, 48}, {41, 17824, 11648, 48}, {5, 6080, 23072, 48},
};

// a bit of a hack to prevent having to write a load function for
// every process
template<class T>
struct ProcessLoader {
	static Process *load(Common::ReadStream *rs, uint32 version) {
		T *p = new T();
		bool ok = p->loadData(rs, version);
		if (!ok) {
			delete p;
			p = nullptr;
		}
		return p;
	}
};

inline bool HasPreventSaveFlag(const Gump *g) { return g->hasFlags(Gump::FLAG_PREVENT_SAVE); }

Ultima8Engine *Ultima8Engine::_instance = nullptr;

Ultima8Engine::Ultima8Engine(OSystem *syst, const Ultima::UltimaGameDescription *gameDesc) :
		Engine(syst), _gameDescription(gameDesc), _randomSource("Ultima8"),
		_isRunning(false),  _gameInfo(nullptr),
		_configFileMan(nullptr), _saveCount(0), _game(nullptr), _lastError(Common::kNoError),
		_kernel(nullptr), _objectManager(nullptr), _mouse(nullptr), _ucMachine(nullptr),
		_screen(nullptr), _fontManager(nullptr), _paletteManager(nullptr), _gameData(nullptr),
		_world(nullptr), _desktopGump(nullptr), _gameMapGump(nullptr), _avatarMoverProcess(nullptr),
		_frameSkip(false), _frameLimit(true), _interpolate(true), _animationRate(100),
		_simRateMul(1),
		_avatarInStasis(false), _cruStasis(false), _showEditorItems(false), _inversion(0),
		_showTouching(false), _hackMoverEnabled(false), _diabloInventory(true), _timeOffset(0),
		_hasCheated(false), _cheatsEnabled(false),
		_necroCastStep(0), _necroCastIdle(0), _necroCastLastAsk(0),
		_necroCasting(false), _necroSavedCheats(false), _learnedNecro(0),
		_fontOverride(false), _fontAntialiasing(false), _audioMixer(0), _inverterGump(nullptr),
		_lerpFactor(256), _inBetweenFrame(false), _crusaderTeleporting(false), _moveKeyFrame(0),
		_highRes(false),
		_fpsDisplay(false), _fpsWindowStart(0), _fpsPaintFrames(0),
		_fpsSimFrames(0), _fpsPaintRate(0), _fpsSimRate(0), _fpsPaintMs(0.0) {
	_instance = this;
	for (int i = 0; i < 12; ++i)
		_necroHotkeys[i] = -1;
}

Ultima8Engine::~Ultima8Engine() {
	delete _kernel;
	delete _objectManager;
	delete _audioMixer;
	delete _ucMachine;
	delete _paletteManager;
	delete _mouse;
	delete _gameData;
	delete _world;
	delete _fontManager;
	delete _screen;
	delete _configFileMan;
	delete _gameInfo;

	_instance = nullptr;
}

Common::Error Ultima8Engine::run() {
	Common::Error result = initialize();
	if (result.getCode() == Common::kNoError) {
		result = runGame();
		deinitialize();
	}

	return result;
}

void Ultima8Engine::initializePath(const Common::FSNode& gamePath) {
	Engine::initializePath(gamePath);

	// Crusader: No Regret (DOS/German)
	SearchMan.addSubDirectoryMatching(gamePath, "data", 0, 4);
}

Common::Error Ultima8Engine::initialize() {
	debug(1, "-- Initializing Pentagram --");

	// Call syncSoundSettings to get default volumes set
	syncSoundSettings();

	// Try and set up the data archive
	Common::Archive *archive = Common::makeZipArchive("ultima8.dat");
	if (!archive) {
		GUIErrorMessageFormat(_("Unable to locate the '%s' engine data file."), "ultima8.dat");
		return Common::kPathDoesNotExist;
	}
	SearchMan.add("ultima8.dat", archive);

	setDebugger(new Debugger());

	_gameInfo = nullptr;
	_configFileMan = new ConfigFileManager();
	_fontManager = new FontManager();
	_kernel = new Kernel();

	//!! move this elsewhere
	_kernel->addProcessLoader("DelayProcess",
							  ProcessLoader<DelayProcess>::load);
	_kernel->addProcessLoader("GravityProcess",
							  ProcessLoader<GravityProcess>::load);
	_kernel->addProcessLoader("AvatarGravityProcess",
							  ProcessLoader<AvatarGravityProcess>::load);
	_kernel->addProcessLoader("PaletteFaderProcess",
							  ProcessLoader<PaletteFaderProcess>::load);
	_kernel->addProcessLoader("TeleportToEggProcess",
							  ProcessLoader<TeleportToEggProcess>::load);
	_kernel->addProcessLoader("ActorAnimProcess",
							  ProcessLoader<ActorAnimProcess>::load);
	_kernel->addProcessLoader("TargetedAnimProcess",
							  ProcessLoader<TargetedAnimProcess>::load);
	_kernel->addProcessLoader("AvatarMoverProcess", // parent class for backward compatibility
							  ProcessLoader<U8AvatarMoverProcess>::load);
	_kernel->addProcessLoader("U8AvatarMoverProcess",
							  ProcessLoader<U8AvatarMoverProcess>::load);
	_kernel->addProcessLoader("CruAvatarMoverProcess",
							  ProcessLoader<CruAvatarMoverProcess>::load);
	_kernel->addProcessLoader("QuickAvatarMoverProcess",
							  ProcessLoader<QuickAvatarMoverProcess>::load);
	_kernel->addProcessLoader("PathfinderProcess",
							  ProcessLoader<PathfinderProcess>::load);
	_kernel->addProcessLoader("ClickAttackProcess",
							  ProcessLoader<ClickAttackProcess>::load);
	_kernel->addProcessLoader("CruPathfinderProcess",
							  ProcessLoader<CruPathfinderProcess>::load);
	_kernel->addProcessLoader("SpriteProcess",
							  ProcessLoader<SpriteProcess>::load);
	_kernel->addProcessLoader("CameraProcess",
							  ProcessLoader<CameraProcess>::load);
	_kernel->addProcessLoader("MusicProcess", // parent class name for save game backwards-compatibility.
							  ProcessLoader<U8MusicProcess>::load);
	_kernel->addProcessLoader("U8MusicProcess",
							  ProcessLoader<U8MusicProcess>::load);
	_kernel->addProcessLoader("RemorseMusicProcess", // name was changed, keep this for backward-compatibility.
							  ProcessLoader<CruMusicProcess>::load);
	_kernel->addProcessLoader("CruMusicProcess",
							  ProcessLoader<CruMusicProcess>::load);
	_kernel->addProcessLoader("AudioProcess",
							  ProcessLoader<AudioProcess>::load);
	_kernel->addProcessLoader("EggHatcherProcess",
							  ProcessLoader<EggHatcherProcess>::load);
	_kernel->addProcessLoader("UCProcess",
							  ProcessLoader<UCProcess>::load);
	_kernel->addProcessLoader("GumpNotifyProcess",
							  ProcessLoader<GumpNotifyProcess>::load);
	_kernel->addProcessLoader("ResurrectionProcess",
							  ProcessLoader<ResurrectionProcess>::load);
	_kernel->addProcessLoader("DeleteActorProcess",
		ProcessLoader<DestroyItemProcess>::load);  // YES, this is intentional
	_kernel->addProcessLoader("DestroyItemProcess",
							  ProcessLoader<DestroyItemProcess>::load);
	_kernel->addProcessLoader("SplitItemProcess",
							  ProcessLoader<SplitItemProcess>::load);
	_kernel->addProcessLoader("ClearFeignDeathProcess",
							  ProcessLoader<ClearFeignDeathProcess>::load);
	_kernel->addProcessLoader("LoiterProcess",
							  ProcessLoader<LoiterProcess>::load);
	_kernel->addProcessLoader("AvatarDeathProcess",
							  ProcessLoader<AvatarDeathProcess>::load);
	_kernel->addProcessLoader("GrantPeaceProcess",
							  ProcessLoader<GrantPeaceProcess>::load);
	_kernel->addProcessLoader("CombatProcess",
							  ProcessLoader<CombatProcess>::load);
	_kernel->addProcessLoader("FireballProcess",
							  ProcessLoader<FireballProcess>::load);
	_kernel->addProcessLoader("HealProcess",
							  ProcessLoader<HealProcess>::load);
	_kernel->addProcessLoader("SchedulerProcess",
							  ProcessLoader<SchedulerProcess>::load);
	_kernel->addProcessLoader("InverterProcess",
							  ProcessLoader<InverterProcess>::load);
	_kernel->addProcessLoader("ActorBarkNotifyProcess",
							  ProcessLoader<ActorBarkNotifyProcess>::load);
	_kernel->addProcessLoader("AmbushProcess",
							  ProcessLoader<AmbushProcess>::load);
	_kernel->addProcessLoader("TargetReticleProcess",
							  ProcessLoader<TargetReticleProcess>::load);
	_kernel->addProcessLoader("SurrenderProcess",
							  ProcessLoader<SurrenderProcess>::load);
	_kernel->addProcessLoader("CruHealerProcess",
							  ProcessLoader<CruHealerProcess>::load);
	_kernel->addProcessLoader("BatteryChargerProcess",
							  ProcessLoader<BatteryChargerProcess>::load);
	_kernel->addProcessLoader("CycleProcess",
							  ProcessLoader<CycleProcess>::load);
	_kernel->addProcessLoader("GuardProcess",
							  ProcessLoader<GuardProcess>::load);
	_kernel->addProcessLoader("SnapProcess",
							  ProcessLoader<SnapProcess>::load);
	_kernel->addProcessLoader("CrosshairProcess",
							  ProcessLoader<CrosshairProcess>::load);
	_kernel->addProcessLoader("ItemSelectionProcess",
							  ProcessLoader<ItemSelectionProcess>::load);
	_kernel->addProcessLoader("PaceProcess",
							  ProcessLoader<PaceProcess>::load);
	_kernel->addProcessLoader("SuperSpriteProcess",
							  ProcessLoader<SuperSpriteProcess>::load);
	_kernel->addProcessLoader("AttackProcess",
							  ProcessLoader<AttackProcess>::load);
	_kernel->addProcessLoader("AutoFirerProcess",
							  ProcessLoader<AutoFirerProcess>::load);
	_kernel->addProcessLoader("BoboBoomerProcess",
							  ProcessLoader<BoboBoomerProcess>::load);
	_kernel->addProcessLoader("RollingThunderProcess",
							  ProcessLoader<RollingThunderProcess>::load);

	_objectManager = new ObjectManager();
	_mouse = new Mouse();

	// Audio Mixer
	_audioMixer = new AudioMixer(_mixer);

	debug(1, "-- Pentagram Initialized -- ");

	if (setupGame()) {
		Common::Error result = startupGame();
		if (result.getCode() != Common::kNoError)
			return result;
	} else {
		// Couldn't setup the game, should never happen?
		warning("game failed to initialize");
	}
	paint();

#ifdef USE_IMGUI
	ImGuiCallbacks callbacks;
	bool drawImGui = debugChannelSet(-1, kDebugImGui);
	callbacks.init = Ultima8::onImGuiInit;
	callbacks.render = drawImGui ? Ultima8::onImGuiRender : nullptr;
	callbacks.cleanup = Ultima8::onImGuiCleanup;
	_system->setImGuiCallbacks(callbacks);
#endif

	return Common::kNoError;
}

void Ultima8Engine::deinitialize() {
	debug(1, "-- Shutting down Game -- ");

	// Save config here....

	// reset mouse cursor
	_mouse->popAllCursors();
	_mouse->pushMouseCursor(Mouse::MOUSE_NORMAL);

	delete _world;
	_world = nullptr;

	_objectManager->reset();

	delete _ucMachine;
	_ucMachine = nullptr;

	// This process will be cleared in kernel reset.
	_avatarMoverProcess = nullptr;

	_kernel->reset();
	_paletteManager->reset();
	_fontManager->resetGameFonts();

	delete _game;
	_game = nullptr;

	delete _gameData;
	_gameData = nullptr;

	if (_audioMixer) {
		_audioMixer->closeMidiOutput();
		_audioMixer->reset();
		delete _audioMixer;
		_audioMixer = nullptr;
	}

	_desktopGump = nullptr;
	_gameMapGump = nullptr;
	_inverterGump = nullptr;

	_timeOffset = -(int32)Kernel::get_instance()->getFrameNum();
	_saveCount = 0;
	_hasCheated = false;

	_configFileMan->clearRoot("bindings");
	_configFileMan->clearRoot("language");
	_configFileMan->clearRoot("weapons");
	_configFileMan->clearRoot("armour");
	_configFileMan->clearRoot("monsters");
	_configFileMan->clearRoot("game");
	_gameInfo = nullptr;

#ifdef USE_IMGUI
	_system->setImGuiCallbacks(ImGuiCallbacks());
#endif

	debug(1, "-- Game Shutdown -- ");
}

void Ultima8Engine::pauseEngineIntern(bool pause) {
	if (_mixer)
		_mixer->pauseAll(pause);
	if (_audioMixer) {
		MidiPlayer *midiPlayer = _audioMixer->getMidiPlayer();
		if (midiPlayer)
			midiPlayer->pause(pause);
	}

	// This will normally be non-null except in the case of
	// a fatal error on startup (eg missing files)
	if (_avatarMoverProcess)
		_avatarMoverProcess->resetMovementFlags();
}

bool Ultima8Engine::hasFeature(EngineFeature f) const {
	return
		(f == kSupportsSubtitleOptions) ||
		   (f == kSupportsReturnToLauncher) ||
		   (f == kSupportsLoadingDuringRuntime) ||
		   (f == kSupportsSavingDuringRuntime) ||
		   (f == kSupportsChangingOptionsDuringRuntime);
}

Common::Language Ultima8Engine::getLanguage() const {
	return _gameDescription->desc.language;
}

bool Ultima8Engine::setupGame() {
	GameInfo *info = new GameInfo;
	info->_name = _gameDescription->desc.gameId;
	info->_type = GameInfo::GAME_UNKNOWN;
	info->version = 0;
	info->_language = GameInfo::GAMELANG_UNKNOWN;
	info->_ucOffVariant = GameInfo::GAME_UC_DEFAULT;

	if (info->_name == "ultima8")
		info->_type = GameInfo::GAME_U8;
	else if (info->_name == "remorse")
		info->_type = GameInfo::GAME_REMORSE;
	else if (info->_name == "regret")
		info->_type = GameInfo::GAME_REGRET;

	if (info->_type == GameInfo::GAME_REMORSE) {
		switch (_gameDescription->desc.flags & ADGF_USECODE_MASK) {
		case ADGF_USECODE_DEMO:
			info->_ucOffVariant = GameInfo::GAME_UC_DEMO;
			break;
		case ADGF_USECODE_ORIG:
			info->_ucOffVariant = GameInfo::GAME_UC_ORIG;
			break;
		case ADGF_USECODE_ES:
			info->_ucOffVariant = GameInfo::GAME_UC_REM_ES;
			break;
		case ADGF_USECODE_FR:
			info->_ucOffVariant = GameInfo::GAME_UC_REM_FR;
			break;
		case ADGF_USECODE_JA:
			info->_ucOffVariant = GameInfo::GAME_UC_REM_JA;
			break;
		default:
			break;
		}
	} else if (info->_type == GameInfo::GAME_REGRET) {
		switch (_gameDescription->desc.flags & ADGF_USECODE_MASK) {
		case ADGF_USECODE_DEMO:
			info->_ucOffVariant = GameInfo::GAME_UC_DEMO;
			break;
		case ADGF_USECODE_ORIG:
			info->_ucOffVariant = GameInfo::GAME_UC_ORIG;
			break;
		case ADGF_USECODE_DE:
			info->_ucOffVariant = GameInfo::GAME_UC_REG_DE;
			break;
		default:
			break;
		}
	}

	switch (_gameDescription->desc.language) {
	case Common::EN_ANY:
		info->_language = GameInfo::GAMELANG_ENGLISH;
		break;
	case Common::FR_FRA:
		info->_language = GameInfo::GAMELANG_FRENCH;
		break;
	case Common::DE_DEU:
		info->_language = GameInfo::GAMELANG_GERMAN;
		break;
	case Common::ES_ESP:
		info->_language = GameInfo::GAMELANG_SPANISH;
		break;
	case Common::JA_JPN:
		info->_language = GameInfo::GAMELANG_JAPANESE;
		break;
	default:
		error("Unknown language");
		break;
	}

	if (info->_type == GameInfo::GAME_UNKNOWN) {
		warning("%s: unknown, skipping", info->_name.c_str());
		delete info;
		return false;
	}

	// output detected game info
	Common::String details = info->getPrintDetails();
	debug(1, "%s: %s", info->_name.c_str(), details.c_str());

	_gameInfo = info;
	return true;
}

Common::Error Ultima8Engine::startupGame() {
	debug(1, "-- Initializing Game: %s --", _gameInfo->_name.c_str());

	if (ConfMan.hasKey("usehighres")) {
		_highRes = ConfMan.getBool("usehighres");
	}

	if (GAME_IS_U8) {
		ConfMan.registerDefault("width", _highRes ? U8_HIRES_SCREEN_WIDTH : U8_DEFAULT_SCREEN_WIDTH);
		ConfMan.registerDefault("height", _highRes ? U8_HIRES_SCREEN_HEIGHT : U8_DEFAULT_SCREEN_HEIGHT);
	} else {
		ConfMan.registerDefault("width", _highRes ? CRUSADER_HIRES_SCREEN_WIDTH : CRUSADER_DEFAULT_SCREEN_WIDTH);
		ConfMan.registerDefault("height", _highRes ? CRUSADER_HIRES_SCREEN_HEIGHT : CRUSADER_DEFAULT_SCREEN_HEIGHT);
	}

	int width = ConfMan.getInt("width");
	int height = ConfMan.getInt("height");
	Common::Error err = changeVideoMode(width, height);
	if (err.getCode() != Common::kNoError)
		return err;

	// Show the splash screen immediately now that the screen has been set up
	_mouse->setMouseCursor(Mouse::MOUSE_NONE);
	showSplashScreen();

	_gameData = new GameData(_gameInfo);

	if (_gameInfo->_type == GameInfo::GAME_U8) {
		_ucMachine = new UCMachine(U8Intrinsics, ARRAYSIZE(U8Intrinsics));
	} else if (_gameInfo->_type == GameInfo::GAME_REMORSE) {
		switch (_gameInfo->_ucOffVariant) {
		case GameInfo::GAME_UC_DEMO:
			_ucMachine = new UCMachine(RemorseDemoIntrinsics, ARRAYSIZE(RemorseDemoIntrinsics));
			break;
		case GameInfo::GAME_UC_REM_ES:
			_ucMachine = new UCMachine(RemorseEsIntrinsics, ARRAYSIZE(RemorseEsIntrinsics));
			break;
		case GameInfo::GAME_UC_REM_FR:
			_ucMachine = new UCMachine(RemorseFrIntrinsics, ARRAYSIZE(RemorseFrIntrinsics));
			break;
		case GameInfo::GAME_UC_REM_JA:
			warning("TODO: Create Remorse JA intrinsic list");
			_ucMachine = new UCMachine(RemorseIntrinsics, ARRAYSIZE(RemorseIntrinsics));
			break;
		case GameInfo::GAME_UC_ORIG:
			warning("TODO: Create Remorse original version intrinsic list");
			_ucMachine = new UCMachine(RemorseIntrinsics, ARRAYSIZE(RemorseIntrinsics));
			break;
		default:
			_ucMachine = new UCMachine(RemorseIntrinsics, ARRAYSIZE(RemorseIntrinsics));
			break;
		}
	} else if (_gameInfo->_type == GameInfo::GAME_REGRET) {
		switch (_gameInfo->_ucOffVariant) {
		case GameInfo::GAME_UC_DEMO:
			_ucMachine = new UCMachine(RegretDemoIntrinsics, ARRAYSIZE(RegretDemoIntrinsics));
			break;
		case GameInfo::GAME_UC_REG_DE:
			_ucMachine = new UCMachine(RegretDeIntrinsics, ARRAYSIZE(RegretDeIntrinsics));
			break;
		case GameInfo::GAME_UC_ORIG: // 1.06 is the original CD release too?
		default:
			_ucMachine = new UCMachine(RegretIntrinsics, ARRAYSIZE(RegretIntrinsics));
			break;
		}
	} else {
		warning("Invalid game type.");
	}

	_inBetweenFrame = false;
	_lerpFactor = 256;

	// Initialize _world
	_world = new World();
	_world->initMaps();

	_game = Game::createGame(getGameInfo());

	ConfMan.registerDefault("font_override", false);
	ConfMan.registerDefault("font_antialiasing", true);
	ConfMan.registerDefault("frameSkip", false);
	ConfMan.registerDefault("frameLimit", true);
	// Position interpolation looks nice on U8, but causes Crusader to look janky.
	ConfMan.registerDefault("interpolate", _gameInfo->_type == GameInfo::GAME_U8);
	ConfMan.registerDefault("inbetweens", true);
	ConfMan.registerDefault("spriteoverrides", true);
	ConfMan.registerDefault("cheat", false);
	// Run the U8 simulation at 60fps instead of the original fixed 30fps.
	// On by default; set to false to restore the original 30fps behavior.
	ConfMan.registerDefault("ultima8_60fps", false);

	bool loaded = _game->loadFiles();
	if (!loaded)
		return Common::kNoGameDataFoundError;

	applyGameSettings();

	// Create Midi Driver for Ultima 8
	if (getGameInfo()->_type == GameInfo::GAME_U8)
		_audioMixer->openMidiOutput();

	int saveSlot = ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1;
	if (saveSlot == -1 && ConfMan.hasKey("lastSave"))
		saveSlot = ConfMan.getInt("lastSave");

	if (!newGame(saveSlot))
		return Common::kNoGameDataFoundError;

	debug(1, "-- Game Initialized --");
	return Common::kNoError;
}

//
// To time the frames, we use "fast" ticks which come 3000 times a second.
//
static uint32 _fastTicksNow() {
	return g_system->getMillis() * 3;
}

void Ultima8Engine::onNecroEffectRun(uint16 ucClass, uint16 offset) {
	int idx = necroSpellForEffect(ucClass, offset);
	if (idx >= 0 && !isNecroSpellLearned(idx)) {
		markNecroSpellLearned(idx);
		debugC(kDebugObject, "Necromancy spell learned (cast): %s", g_necroSpells[idx]._name);
	}
}

void Ultima8Engine::scanNecroFoci() {
	MainActor *av = getMainActor();
	if (!av)
		return;
	// Constructing a Necromancy spell with reagents yields a focus item of
	// shape 746 whose frame is the spell's spell-book index. Possessing one
	// means the spell has been constructed, so mark it learned (the bit is
	// sticky and persisted, so it stays learned after the focus is used up).
	UCList itemlist(2);
	LOOPSCRIPT(script, LS_SHAPE_EQUAL(746));
	av->containerSearch(&itemlist, script, sizeof(script), true);
	for (uint32 i = 0; i < itemlist.getSize(); ++i) {
		Item *it = getItem(itemlist.getuint16(i));
		if (!it)
			continue;
		uint32 frame = it->getFrame();
		if ((int)frame < kNumNecromancySpells && !isNecroSpellLearned(frame)) {
			markNecroSpellLearned(frame);
			debugC(kDebugObject, "Necromancy spell learned (focus): %s", g_necroSpells[frame]._name);
		}
	}
}

bool Ultima8Engine::castNecroSpell(const Common::String &spellName, int target) {
	if (spellName.empty() || !canCastSpellNow() || spellCooldownLeft() > 0)
		return false;
	MainActor *av = getMainActor();
	if (!av)
		return false;
	int idx = -1;
	for (int i = 0; i < g_numNecroSpells; i++)
		if (spellName.equalsIgnoreCase(g_necroSpells[i]._name))
			idx = i;
	if (idx < 0)
		return false;

	// Diablo-style: the spell goes to whatever is under the cursor right now, so a
	// targeted spell doesn't wait for a second click. Nothing under it (or only the
	// Avatar) -> the normal target cursor appears.
	TargetGump::_autoTarget = target > 0 ? target : 0;
	if (target < 0 && _gameMapGump && _mouse) {
		int32 mx, my;
		_mouse->getMouseCoords(mx, my);
		const uint16 under = _desktopGump ? _desktopGump->TraceObjId(mx, my) : 0;
		if (under && under != kMainActorId && getItem(under))
			TargetGump::_autoTarget = under;
	}

	// Start the spell's effect routine directly, exactly as the original game's
	// spell book does (spawn <class>:<offset> with the Avatar as "this" and the
	// same arguments) - no menus, no cheat-mode toggling, no frames of navigation.
	const NecroSpellDef &sp = g_necroSpells[idx];
	ActorAnimProcess::_avatarQuickTurnUntil = g_system->getMillis() + 1000;
	_lastSpellCast = g_system->getMillis();
	UCProcess *p = new UCProcess(sp._effectClass, sp._effectOffset,
	                             UCMachine::objectToPtr(kMainActorId), 2,
	                             sp._argBytes ? sp._args : nullptr, sp._argBytes);
	ActorAnimProcess::_castPid = Kernel::get_instance()->addProcessExec(p);
	ActorAnimProcess::_castFired = false;
	debugC(kDebugObject, "Cast %s directly (auto target %u)", g_necroSpells[idx]._name, TargetGump::_autoTarget);
	return true;
}

float Ultima8Engine::spellCooldownLeft() const {
	if (!_lastSpellCast)
		return 0;
	const uint32 since = g_system->getMillis() - _lastSpellCast;
	return since >= SPELL_COOLDOWN_MS ? 0 : 1.0f - (float)since / SPELL_COOLDOWN_MS;
}

// Procedural levels (experimental): spec "map,file" - teleport the Avatar into
// that (empty) map and build it from the file: a "start x y z" line, then one
// "shape frame x y z [quality [mapnum]]" line per item.
bool Ultima8Engine::loadGeneratedLevel(const char *spec, bool wipe) {
	char path[512] = {0};
	int m = 0;
	if (sscanf(spec, "%d,%511[^\n]", &m, path) != 2)
		return false;
	Common::File f;
	if (!f.open(Common::FSNode(Common::Path(path, '/')))) {
		warning("GEN: can't open %s", path);
		return false;
	}
	CaveLevel level;
	bool hasStart = false;
	while (!f.eos()) {
		Common::String line = f.readLine();
		int sh, fr, x, y, z, q = 0, mn = -1;
		if (sscanf(line.c_str(), "start %d %d %d", &x, &y, &z) == 3) {
			level._start = Point3(x, y, z);
			hasStart = true;
			continue;
		}
		const int n = sscanf(line.c_str(), "%d %d %d %d %d %d %d", &sh, &fr, &x, &y, &z, &q, &mn);
		if (n < 5)
			continue;
		CaveItem it;
		it._shape = sh;
		it._frame = fr;
		it._x = x;
		it._y = y;
		it._z = z;
		it._quality = q;
		it._mapNum = n >= 7 ? mn : -1;   // monster eggs keep their activity in mapnum
		level._items.push_back(it);
	}
	if (!hasStart) {
		warning("GEN: %s has no start line", path);
		return false;
	}
	return buildGeneratedLevel(m, level, wipe, 0);
}

// Teleport the Avatar into map slot m and build the level there. Only into an
// empty map, never on top of a real one - unless wipe (the dungeon's own slot,
// whose previous level gets cleared). depth > 0: a dungeon level, whose
// monsters killed earlier in this trip stay dead.
bool Ultima8Engine::buildGeneratedLevel(int m, const CaveLevel &level, bool wipe, int depth) {
	MainActor *av = getMainActor();
	if (!av)
		return false;
	if (m < 0 || m > 255) {
		warning("GEN: map %d doesn't exist - U8 has map slots 0-255 (60 is an empty one)", m);
		return false;
	}
	const uint16 fromMap = av->getMapNum();
	const Point3 from = av->getLocation();
	av->teleport(m, level._start.x, level._start.y, level._start.z);
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	if (cm->getNum() != (uint32)m) {
		warning("GEN: couldn't switch to map %d", m);
		return false;
	}
	Common::Array<Item *> previous;
	for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
		for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
			for (Item *item : *cm->getItemList(cx, cy))
				if (item->getObjId() >= 256 || (item->getObjId() != kMainActorId && dynamic_cast<Actor *>(item)))
					previous.push_back(item);   // anything but the Avatar
	if (!previous.empty() && !wipe) {
		warning("GEN: map %d isn't empty - pick an empty map slot (e.g. 60)", m);
		av->teleport(fromMap, from.x, from.y, from.z);   // back where we were
		return false;
	}
	for (Item *item : previous)
		item->destroy();

	_genEggs.clear();
	_genPortals.clear();
	_genPortalMap = m;
	int placed = 0;
	uint16 eggIndex = 0;
	for (const CaveItem &it : level._items) {
		if (it._shape == 500) {   // monster egg
			const uint16 idx = eggIndex++;
			if (depth > 0 && _genSpentEggs.contains(((uint32)depth << 16) | idx))
				continue;           // killed earlier this trip
			if (getenv("U8_GEN_NOMONSTERS"))
				continue;           // (diagnostic)
			Item *item = ItemFactory::createItem(it._shape, it._frame, it._quality, 0, 0, it._mapNum >= 0 ? it._mapNum : m, 0, true);
			if (!item)
				continue;
			item->move(it._x, it._y, it._z);
			placed++;
			GenEgg g;
			g._egg = item->getObjId();
			g._index = idx;
			_genEggs.push_back(g);
			continue;
		}
		Item *item = ItemFactory::createItem(it._shape, it._frame, it._quality, 0, 0, it._mapNum >= 0 ? it._mapNum : m, 0, true);
		if (!item)
			continue;
		item->move(it._x, it._y, it._z);
		placed++;
		addGenPortalMarker(item);
	}
	_genMap = m;
	_genPortalArmed = false;
	debug("GEN placed %d items on map %d (%u monster eggs, %u portals)", placed, m, _genEggs.size(), _genPortals.size());
	return true;
}

// Monsters on a generated level, Diablo-style: each monster egg hatches (U8's
// own MonsterEgg::hatch - stats and AI from the game data) when the Avatar
// comes within range. A monster that dies stays dead; one left alive despawns
// when the Avatar moves away (U8's fast-area cleanup) and its egg re-arms, so
// only monsters near the Avatar use one of the ~255 actor slots.
// What villagers say now and then (a villager near the Avatar, every few seconds)
static const char *const kVillagerLines[] = {
	"Good day to thee.", "Fair weather today.", "Hast thou been to the market?",
	"The caves are no place for the likes of me.", "Mind the mushrooms, stranger.",
	"The harvest will be good this year.", "Have a care at night.", "Welcome, traveller.",
	"I hear the tavern's ale is good.", "Thou art not from these parts.", "May the Titans watch over thee.",
	"Busy, busy, busy.", "Hmm?", "Lovely day for it.",
};

void Ultima8Engine::runGenSpawner() {
	if (_genMap < 0 || _genEggs.empty())
		return;
	MainActor *av = getMainActor();
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	if (!av || av->isDead() || cm->getNum() != (uint32)_genMap)
		return;
	if (++_genSpawnTick % 10)      // a few times a second is plenty
		return;
	const Point3 a = av->getLocation();
	const int32 R = 1000;           // hatch range (world units, ~8 tiles)
	const int chunk = cm->getChunkSize();
	for (GenEgg &g : _genEggs) {
		if (g._spent)
			continue;
		if (g._monster) {
			Actor *mon = getActor(g._monster);
			if (!mon || mon->getShape() != g._shape) {
				g._monster = 0;          // despawned: re-arm
			} else if (_genMap == kVillageMap && !mon->isDead()) {
				// a villager: stays within reach of home (loitering drifts), now and then speaks
				const MonsterEgg *home = dynamic_cast<MonsterEgg *>(getItem(g._egg));
				const Point3 m = mon->getLocation();
				if (home && !Kernel::get_instance()->findProcess(mon->getObjId(), PathfinderProcess::PATHFINDER_PROC_TYPE)) {
					const Point3 h = home->getLocation();
					if (ABS(m.x - h.x) + ABS(m.y - h.y) > 700)
						Kernel::get_instance()->addProcess(new PathfinderProcess(mon, h));
				}
				const uint32 nowMs = g_system->getMillis();
				if (nowMs >= _genNextBark && ABS(m.x - a.x) + ABS(m.y - a.y) < 400 &&
				        getRandomSource().getRandomNumber(3) == 0) {
					mon->bark(kVillagerLines[getRandomSource().getRandomNumber(ARRAYSIZE(kVillagerLines) - 1)]);
					_genNextBark = nowMs + 5000 + getRandomSource().getRandomNumber(5000);
				}
				continue;
			} else if (mon->isDead()) {
				g._spent = true;         // killed: stays dead (for the rest of this trip)
				if (_genDepth > 0 && g._index != 0xFFFF)
					_genSpentEggs[((uint32)_genDepth << 16) | g._index] = true;
				debug(1, "GEN monster %u killed - egg %u spent", g._monster, g._egg);
				continue;
			} else {
				continue;
			}
		}
		MonsterEgg *egg = dynamic_cast<MonsterEgg *>(getItem(g._egg));
		if (!egg)
			continue;
		const Point3 e = egg->getLocation();
		const int64 dx = e.x - a.x, dy = e.y - a.y;
		if (dx * dx + dy * dy > int64(R) * R || !cm->isChunkFast(e.x / chunk, e.y / chunk))
			continue;
		const uint16 id = egg->hatch();
		if (id) {
			g._monster = id;
			g._shape = egg->getMonsterShape();
			Actor *born = getActor(id);
			debug(1, "GEN hatched monster %u (shape %u) from egg %u%s", id, g._shape, g._egg,
			      born && !born->hasAnim(Animation::walk) ? " (can't walk)" : "");
		}
	}
}

// Generated levels carry marker eggs (shape 508 frame 1, quality 0xF0-0xF3):
// the end of the cave mouth leading up / down, and where the Avatar arrives
// by each.
void Ultima8Engine::addGenPortalMarker(const Item *item) {
	if (item->getShape() != kMarkerShape || item->getFrame() != 1)
		return;
	if (item->getQuality() == 0xF4) {   // a way out of the village (each marker one)
		GenPortal p;
		p._kind = kPortalExit;
		p._end = p._arrive = item->getLocation();
		_genPortals.push_back(p);
		return;
	}
	if ((item->getQuality() & 0xFC) != 0xF0)
		return;
	const uint q = item->getQuality() & 3;
	const GenPortalKind kind = (q & 1) ? kPortalDown : kPortalUp;
	GenPortal *p = nullptr;
	for (GenPortal &g : _genPortals)
		if (g._kind == kind)
			p = &g;
	if (!p) {
		_genPortals.push_back(GenPortal());
		p = &_genPortals.back();
		p->_kind = kind;
	}
	if (q & 2)
		p->_arrive = item->getLocation();
	else
		p->_end = item->getLocation();
}

bool Ultima8Engine::dungeonAvailable() const {
	const MainActor *av = getMainActor();
	return av && av->getMapNum() != kDungeonMap;
}

void Ultima8Engine::requestDungeonRecall() {
	_genRecallPending = true;
}

bool Ultima8Engine::villageAvailable() const {
	const MainActor *av = getMainActor();
	return av && av->getMapNum() != kVillageMap;
}

void Ultima8Engine::requestVillageRecall() {
	_villageRecallPending = true;
}

// The village (experimental): one per game - its seed is chosen on the first
// visit and kept in saved games, and its map slot keeps everything in it from
// one visit to the next. The Avatar arrives where the main road comes in.
// (U8_VILLAGE=<file> builds one from a village.py file instead, every visit.)
void Ultima8Engine::enterVillage() {
	MainActor *av = getMainActor();
	if (!av)
		return;
	bool built = false;
	if (const char *file = getenv("U8_VILLAGE")) {
		built = loadGeneratedLevel(Common::String::format("%d,%s", kVillageMap, file).c_str(), true);
	} else {
		if (!_villageSeed) {
			if (const char *s = getenv("U8_VILLAGE_SEED"))
				_villageSeed = (uint32)strtoul(s, nullptr, 0);
			else
				_villageSeed = (getRandomSource().getRandomNumber(0x7FFFFFFE) + 1) ^ g_system->getMillis();
		}
		CaveLevel level;
		const uint32 t0 = g_system->getMillis();
		VillageGenerator gen(_villageSeed);
		if (!gen.generate(level))
			return;
		// already there from an earlier visit? Then just walk in.
		av->teleport(kVillageMap, level._start.x, level._start.y, level._start.z);
		CurrentMap *cm = World::get_instance()->getCurrentMap();
		bool there = false;
		for (int cy = 0; cy < MAP_NUM_CHUNKS && !there; cy++)
			for (int cx = 0; cx < MAP_NUM_CHUNKS && !there; cx++)
				for (const Item *item : *cm->getItemList(cx, cy))
					if (item->getObjId() >= 256) {
						there = true;
						break;
					}
		if (there) {
			built = true;     // (its ways out and villagers are found as the map is entered)
		} else {
			debug("GEN generated the village (seed %u, %u items) in %u ms", _villageSeed, level._items.size(), g_system->getMillis() - t0);
			built = buildGeneratedLevel(kVillageMap, level, true, 0);
		}
	}
	if (!built)
		return;
	GameMapGump::invalidateMapBounds();
	haltAvatarAfterTransition();
	_genPortalNear = -1;
	av->bark("The village");
	debug("GEN entered the village (%u ways out)", _genPortals.size());
}

// A new trip into the dungeon: new caves (one seed per trip, each level's layout
// from it, so a level looks the same when you come back to it during the trip),
// every monster back, no level explored yet.
void Ultima8Engine::startDungeonTrip() {
	if (const char *s = getenv("U8_DUNGEON_SEED"))
		_genTripSeed = (uint32)strtoul(s, nullptr, 0);
	else
		_genTripSeed = (getRandomSource().getRandomNumber(0x7FFFFFFE) + 1) ^ g_system->getMillis();
	_genSpentEggs.clear();
	if (MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>()))
		mmg->clearLevels();
	debug("GEN new dungeon trip, seed %u", _genTripSeed);
}

// Dungeon travel (experimental, needs U8_DUNGEON=<dir of depth1.txt..depthN.txt>):
// "Cave Dungeon" in the Recall item's list builds level 1 and puts the Avatar
// at its way up; walking to the end of a level's cave mouths goes one level
// up or down (up from level 1: back where the Recall was used).
void Ultima8Engine::runGenPortals() {
	MainActor *av = getMainActor();
	if (!av || av->isDead())
		return;
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	const int map = (int)cm->getNum();
	applyPendingDungeonMaps();

	if (_villageRecallPending) {
		_villageRecallPending = false;
		if (map != kVillageMap) {
			_villageReturnMap = map;
			_villageReturn = av->getLocation();
			enterVillage();
		}
		return;
	}
	if (_genRecallPending) {
		_genRecallPending = false;
		if (map != kDungeonMap) {
			_genReturnMap = map;
			_genReturn = av->getLocation();
			startDungeonTrip();
			enterDungeonLevel(1, false);
		}
		return;
	}

	if (map != _genPortalMap) {
		// Arrived on another map (or loaded a game)
		_genPortals.clear();
		_genPortalMap = map;
		if (map == kDungeonMap) {
			// a level from a saved game
			rescanDungeonLevel();
		} else if (map == kVillageMap) {
			// the village, from a saved game or come back to: its ways out and
			// its villagers' eggs (villagers that were about hatch again)
			_genDepth = 0;
			_genMap = map;
			_genEggs.clear();
			Common::Array<Item *> folk;
			for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
				for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
					for (Item *item : *cm->getItemList(cx, cy)) {
						addGenPortalMarker(item);
						if (dynamic_cast<MonsterEgg *>(item)) {
							GenEgg g;
							g._egg = item->getObjId();
							_genEggs.push_back(g);
						} else if (item->getObjId() != kMainActorId && dynamic_cast<Actor *>(item)) {
							folk.push_back(item);
						}
					}
			for (Item *f : folk)
				f->destroy();
		} else {
			_genDepth = 0;
			// pentagram entrances from earlier builds: gone
			Common::Array<Item *> old;
			for (const auto &e : kOldPentagrams) {
				if (e._map != map)
					continue;
				for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
					for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
						for (Item *item : *cm->getItemList(cx, cy))
							if (item->getShape() == 110 && item->getLocation() == Point3(e._x, e._y, e._z))
								old.push_back(item);
			}
			for (Item *item : old)
				item->destroy();
		}
	}
	if (_genPortals.empty())
		return;

	// Near a cave mouth: say where it goes (once per approach)
	const Point3 a = av->getCentre();
	int near = -1;
	for (uint i = 0; i < _genPortals.size(); i++)
		if (ABS(a.x - _genPortals[i]._end.x) < 300 && ABS(a.y - _genPortals[i]._end.y) < 300)
			near = i;
	if (near != _genPortalNear) {
		_genPortalNear = near;
		if (near >= 0) {
			Common::String where;
			if (_genPortals[near]._kind == kPortalExit)
				where = "Out of the village";
			else if (_genPortals[near]._kind == kPortalDown)
				where = Common::String::format("Down to level %d", _genDepth + 1);
			else if (_genDepth > 1)
				where = Common::String::format("Up to level %d", _genDepth - 1);
			else
				where = "Out of the caves";
			av->bark(where);
		}
	}

	// At the end of a cave mouth?
	const GenPortal *on = nullptr;
	for (const GenPortal &p : _genPortals)
		if (ABS(a.x - p._end.x) < kMouthTrigger && ABS(a.y - p._end.y) < kMouthTrigger &&
		        ABS(av->getLocation().z - p._end.z) <= 24)
			on = &p;
	if (!on) {
		if (g_system->getMillis() >= _genArrivedAt + 1000)
			_genPortalArmed = true;
		return;
	}
	if (!_genPortalArmed)
		return;
	_genPortalArmed = false;
	const GenPortalKind kind = on->_kind;
	if (kind == kPortalExit) {
		// out of the village: back where the Recall was used
		if (_villageReturnMap < 0) {   // (unknown after loading an old game)
			_villageReturnMap = 40;
			_villageReturn = Point3(16240, 15240, 48);   // central Tenebrae
		}
		debug("GEN leaving the village");
		av->teleport(_villageReturnMap, _villageReturn.x, _villageReturn.y, _villageReturn.z);
		haltAvatarAfterTransition();
		return;
	}
	debug("GEN cave mouth %s at depth %d", kind == kPortalUp ? "up" : "down", _genDepth);
	if (kind == kPortalDown) {
		enterDungeonLevel(_genDepth + 1, false);
	} else if (_genDepth > 1) {
		enterDungeonLevel(_genDepth - 1, true);
	} else {
		// out of the dungeon: back where the Recall was used
		if (MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>()))
			mmg->switchLevel(kDungeonMap, _genDepth, 0);
		GameMapGump::invalidateMapBounds();
		_genDepth = 0;
		_genMap = -1;
		_genEggs.clear();
		if (_genReturnMap < 0) {   // (unknown after loading a game in the dungeon)
			_genReturnMap = 40;
			_genReturn = Point3(16240, 15240, 48);   // central Tenebrae
		}
		av->teleport(_genReturnMap, _genReturn.x, _genReturn.y, _genReturn.z);
		haltAvatarAfterTransition();
	}
}

// After a level change the Avatar stands still: no click-to-move path or held
// mouse button carries it on (into the way back, two tiles ahead), and the
// cave mouths only work again a moment later.
// Stop whatever walk the Avatar is on (click-to-move, a held mouse button)
void Ultima8Engine::haltAvatarMovement() {
	MainActor *av = getMainActor();
	if (av && getenv("U8_BOAT_TRACE"))
		debug("HALT before:%s", Kernel::get_instance()->describeProcesses(av->getObjId()).c_str());
	if (av)
		Kernel::get_instance()->killProcesses(av->getObjId(), PathfinderProcess::PATHFINDER_PROC_TYPE, true);
	if (AvatarMoverProcess *mover = getAvatarMoverProcess()) {
		mover->onMouseUp(Mouse::BUTTON_LEFT);
		mover->onMouseUp(Mouse::BUTTON_RIGHT);
		mover->resetMovementFlags();
	}
	if (av && !av->isDead()) {
		// (and the steps it had queued: a run carries on by itself otherwise)
		av->killAllButFallAnims(false);
		av->setLastAnim(Animation::stand);
	}
	if (av && getenv("U8_BOAT_TRACE"))
		debug("HALT after:%s", Kernel::get_instance()->describeProcesses(av->getObjId()).c_str());
}

void Ultima8Engine::haltAvatarAfterTransition() {
	haltAvatarMovement();
	_genPortalArmed = false;
	_genArrivedAt = g_system->getMillis();
}

// This trip's layout of dungeon level 'depth' (a layout with no room for its
// ways in and out is skipped for the next seed)
bool Ultima8Engine::generateDungeonLevel(int depth, CaveLevel &level) const {
	uint32 seed = _genTripSeed * 2654435761u + (uint32)depth * 0x9E3779B9u;
	for (int tries = 0; tries < 20; tries++, seed += 7919) {
		CaveGenerator gen(seed, depth);
		if (gen.generate(level))
			return true;
	}
	return false;
}

// A dungeon level we arrived on without building it (a loaded game): find its
// ways out and its monster eggs. Which egg is which (for monsters killed on it
// staying dead) comes from generating its layout again and matching places.
// Monsters that were about are cleared - their eggs hatch them again.
void Ultima8Engine::rescanDungeonLevel() {
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	if (!_genDepth)
		_genDepth = 1;
	_genMap = cm->getNum();
	_genEggs.clear();
	_genPortals.clear();
	Common::HashMap<uint64, uint16> eggIndex;
	CaveLevel level;
	if (_genTripSeed && !getenv("U8_DUNGEON") && generateDungeonLevel(_genDepth, level)) {
		uint16 idx = 0;
		for (const CaveItem &it : level._items)
			if (it._shape == 500)
				eggIndex[((uint64)(uint32)it._x << 32) | (uint32)it._y] = idx++;
	}
	Common::Array<Item *> monsters;
	for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
		for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
			for (Item *item : *cm->getItemList(cx, cy)) {
				addGenPortalMarker(item);
				if (dynamic_cast<MonsterEgg *>(item)) {
					const Point3 p = item->getLocation();
					GenEgg g;
					g._egg = item->getObjId();
					const uint64 key = ((uint64)(uint32)p.x << 32) | (uint32)p.y;
					if (eggIndex.contains(key)) {
						g._index = eggIndex[key];
						g._spent = _genSpentEggs.contains(((uint32)_genDepth << 16) | g._index);
					}
					_genEggs.push_back(g);
				} else if (item->getObjId() != kMainActorId && dynamic_cast<Actor *>(item)) {
					monsters.push_back(item);
				}
			}
	for (Item *m : monsters)
		m->destroy();
	uint spent = 0, known = 0;
	for (const GenEgg &g : _genEggs) {
		spent += g._spent;
		known += g._index != 0xFFFF;
	}
	debug("GEN dungeon level %d picked up again: %u eggs (%u matched, %u killed), %u ways out", _genDepth, _genEggs.size(),
	      known, spent, _genPortals.size());
}

// Saved games: the dungeon trip (its seed, the level the Avatar is on, where
// the Recall was used, monsters killed) and the other levels' explored areas.
// The level itself is saved with the map like any other.
void Ultima8Engine::saveDungeon(Common::WriteStream *ws) {
	applyPendingDungeonMaps();
	ws->writeUint32LE(3);   // format (2: + the village's way back, 3: + the village's seed)
	ws->writeUint32LE(_genTripSeed);
	ws->writeSint32LE(_genDepth);
	ws->writeSint32LE(_genReturnMap);
	ws->writeSint32LE(_genReturn.x);
	ws->writeSint32LE(_genReturn.y);
	ws->writeSint32LE(_genReturn.z);
	ws->writeUint32LE(_genSpentEggs.size());
	for (const auto &i : _genSpentEggs)
		ws->writeUint32LE(i._key);
	ws->writeSint32LE(_villageReturnMap);
	ws->writeSint32LE(_villageReturn.x);
	ws->writeSint32LE(_villageReturn.y);
	ws->writeSint32LE(_villageReturn.z);
	ws->writeUint32LE(_villageSeed);
	MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>());
	if (mmg)
		mmg->saveLevels(ws);
	else
		ws->writeUint32LE(0);
}

void Ultima8Engine::loadDungeon(Common::ReadStream *rs, uint32 version) {
	_genTripSeed = 0;
	_genDepth = 0;
	_genReturnMap = -1;
	_genSpentEggs.clear();
	_genPendingMaps.clear();
	_genEggs.clear();
	_genPortals.clear();
	_genPortalMap = -1;      // find the level's ways out and eggs again
	_genMap = -1;
	_genPortalArmed = false;
	_genArrivedAt = g_system->getMillis();
	_genRecallPending = false;
	_villageRecallPending = false;
	_villageReturnMap = -1;
	const uint32 format = rs ? rs->readUint32LE() : 0;
	_villageSeed = 0;
	if (format < 1 || format > 3)
		return;
	_genTripSeed = rs->readUint32LE();
	_genDepth = rs->readSint32LE();
	_genReturnMap = rs->readSint32LE();
	_genReturn.x = rs->readSint32LE();
	_genReturn.y = rs->readSint32LE();
	_genReturn.z = rs->readSint32LE();
	const uint32 spent = rs->readUint32LE();
	for (uint32 i = 0; i < spent && !rs->eos(); i++)
		_genSpentEggs[rs->readUint32LE()] = true;
	if (format >= 2) {
		_villageReturnMap = rs->readSint32LE();
		_villageReturn.x = rs->readSint32LE();
		_villageReturn.y = rs->readSint32LE();
		_villageReturn.z = rs->readSint32LE();
	}
	if (format >= 3)
		_villageSeed = rs->readUint32LE();
	// the other levels' explored areas go to the minimap gump once it's there
	byte b[1024];
	uint32 n;
	while ((n = rs->read(b, sizeof(b))) > 0)
		for (uint32 i = 0; i < n; i++)
			_genPendingMaps.push_back(b[i]);
	_genPendingVersion = version;
	debug("GEN loaded dungeon state: trip seed %u, level %d, %u monsters killed", _genTripSeed, _genDepth, spent);
}

void Ultima8Engine::applyPendingDungeonMaps() {
	if (_genPendingMaps.empty())
		return;
	MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>());
	if (!mmg)
		return;
	Common::MemoryReadStream ms(_genPendingMaps.data(), _genPendingMaps.size());
	mmg->loadLevels(&ms, _genPendingVersion, kDungeonMap);
	_genPendingMaps.clear();
}

// Build dungeon level 'depth' (deeper than the files go: the last one again)
// and put the Avatar in front of its way up - or, coming back up from below,
// in front of its way down.
void Ultima8Engine::enterDungeonLevel(int depth, bool fromBelow) {
	MainActor *av = getMainActor();
	if (!av || depth < 1)
		return;
	bool built = false;
	if (const char *dir = getenv("U8_DUNGEON")) {
		// pre-made levels from files (dir/depth1.txt ...; past the last: the last)
		Common::String file;
		for (int d = depth; d >= 1 && file.empty(); d--) {
			const Common::String f = Common::String::format("%s/depth%d.txt", dir, d);
			if (Common::FSNode(Common::Path(f, '/')).exists())
				file = f;
		}
		if (file.empty()) {
			warning("GEN: no dungeon levels in %s (depth1.txt, depth2.txt, ...)", dir);
			return;
		}
		built = loadGeneratedLevel(Common::String::format("%d,%s", kDungeonMap, file.c_str()).c_str(), true);
	} else {
		// generated: this trip's seed + the level; a layout with no room for
		// its ways in and out is skipped for the next seed
		if (!_genTripSeed)
			startDungeonTrip();
		CaveLevel level;
		const uint32 t0 = g_system->getMillis();
		if (generateDungeonLevel(depth, level)) {
			debug("GEN generated level %d (%u items) in %u ms", depth, level._items.size(), g_system->getMillis() - t0);
			built = buildGeneratedLevel(kDungeonMap, level, true, depth);
		}
	}
	if (!built)
		return;
	// The levels share one map slot: each keeps its own explored area (the
	// automap and fog-of-war memory), and the automap re-measures the map
	if (MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>()))
		mmg->switchLevel(kDungeonMap, _genDepth, depth);
	GameMapGump::invalidateMapBounds();
	_genDepth = depth;
	int arrivedBy = -1;
	for (uint i = 0; i < _genPortals.size(); i++)
		if (_genPortals[i]._kind == (fromBelow ? kPortalDown : kPortalUp)) {
			av->teleport(kDungeonMap, _genPortals[i]._arrive.x, _genPortals[i]._arrive.y, _genPortals[i]._arrive.z);
			arrivedBy = i;
			break;
		}
	haltAvatarAfterTransition();
	_genPortalNear = arrivedBy;   // the mouth behind is the way back: say so on the way in
	av->bark(Common::String::format("Cave level %d - the way %s is behind you", depth, fromBelow ? "down" : "back up"));
	for (const GenPortal &p : _genPortals)
		debug("GEN level %d way %s: doorway %d,%d arrive %d,%d", depth, p._kind == kPortalDown ? "down" : "up",
		      p._end.x, p._end.y, p._arrive.x, p._arrive.y);
	debug("GEN entered dungeon level %d", depth);
}

// ---------------------------------------------------------------- boating --
// Boating (experimental). U8's rowing boats (shape 638) are props; here the
// Avatar can row one: board it (double-click it, or step onto it), and while
// in it the sea counts as ground for the Avatar alone (CurrentMap::_seaWalker)
// and the boat keeps itself under the Avatar; stepping off onto the shore
// leaves the boat moored there.
static const uint32 kBoatShape = 638;

// Is there sea under this point (any sea item whose footprint holds it)?
static bool seaUnder(CurrentMap *cm, int32 x, int32 y) {
	const int chunk = cm->getChunkSize();
	for (int cy = y / chunk - 1; cy <= y / chunk + 1; cy++)
		for (int cx = x / chunk - 1; cx <= x / chunk + 1; cx++) {
			if (cx < 0 || cy < 0 || cx >= MAP_NUM_CHUNKS || cy >= MAP_NUM_CHUNKS)
				continue;
			for (const Item *item : *cm->getItemList(cx, cy)) {
				const ShapeInfo *si = item->getShapeInfo();
				if (!si || !si->is_sea())
					continue;
				const Box b = item->getWorldBox();
				if (x > b._x - b._xd && x <= b._x && y > b._y - b._yd && y <= b._y)
					return true;
			}
		}
	return false;
}

uint32 Ultima8Engine::useBoat(Item *boat) {
	MainActor *av = getMainActor();
	if (!av || av->isDead())
		return 0;
	const Box bb = boat->getWorldBox();
	const int32 bcx = bb._x - bb._xd / 2, bcy = bb._y - bb._yd / 2;
	if (_boatId == boat->getObjId()) {
		// already in it: step out onto the nearest dry ground
		CurrentMap *cm = World::get_instance()->getCurrentMap();
		CurrentMap::_seaWalker = 0;      // (judge the ground as on foot)
		for (int r = 160; r <= 640; r += 48)
			for (int a = 0; a < 16; a++) {
				const int32 x = bcx + (int32)(r * cos(a * M_PI / 8)) + 32, y = bcy + (int32)(r * sin(a * M_PI / 8)) + 32;
				for (int32 z = bb._z; z <= bb._z + 24; z += 8) {
					const PositionInfo info = cm->getPositionInfo(x, y, z, av->getShape(), av->getObjId());
					bool dry = true;     // (no water anywhere under the Avatar, nor just round it)
					for (int dx = -96; dx <= 96 && dry; dx += 48)
						for (int dy = -96; dy <= 96 && dry; dy += 48)
							dry = !seaUnder(cm, x - 32 + dx, y - 32 + dy);
					if (dry && info.valid && info.supported && info.land && !info.land->getShapeInfo()->is_sea()) {
						debug("BOAT landing at %d,%d,%d on shape %u", x, y, z, info.land->getShape());
						_boatLandT = g_system->getMillis();
						endBoating();
						haltAvatarMovement();      // (a walk begun afloat would take it back into the water)
						av->move(x, y, z);
						return 0;
					}
				}
			}
		CurrentMap::_seaWalker = av->getObjId();
		av->bark("No place to land here.");
		return 0;
	}
	const Point3 a = av->getCentre();
	if (ABS(a.x - bcx) + ABS(a.y - bcy) > 360) {
		av->bark("Thou art too far from the boat.");
		return 0;
	}
	// push off: the boat goes into the nearest open water (all of it on sea),
	// the Avatar in it
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	auto afloat = [&](int32 cx, int32 cy) {
		for (int dx = -1; dx <= 1; dx++)
			for (int dy = -1; dy <= 1; dy++)
				if (!seaUnder(cm, cx + dx * (bb._xd / 2 - 4), cy + dy * (bb._yd / 2 - 4)))
					return false;
		return true;
	};
	int32 lx = bcx, ly = bcy;
	bool found = afloat(bcx, bcy);
	for (int r = 32; r <= 512 && !found; r += 32)
		for (int k = 0; k < 24 && !found; k++) {
			const int32 x = bcx + (int32)(r * cos(k * M_PI / 12)), y = bcy + (int32)(r * sin(k * M_PI / 12));
			if (afloat(x, y)) {
				lx = x; ly = y; found = true;
			}
		}
	if (!found) {
		av->bark("The boat is too far from the water.");
		return 0;
	}
	int32 waterZ = bb._z;
	{
		// the water's surface there
		const int chunk = cm->getChunkSize();
		for (int cy = ly / chunk - 1; cy <= ly / chunk + 1; cy++)
			for (int cx = lx / chunk - 1; cx <= lx / chunk + 1; cx++) {
				if (cx < 0 || cy < 0 || cx >= MAP_NUM_CHUNKS || cy >= MAP_NUM_CHUNKS)
					continue;
				for (const Item *item : *cm->getItemList(cx, cy)) {
					if (!item->getShapeInfo()->is_sea())
						continue;
					const Box b = item->getWorldBox();
					if (lx > b._x - b._xd && lx <= b._x && ly > b._y - b._yd && ly <= b._y)
						waterZ = b._z + b._zd;
				}
			}
	}
	_boatId = boat->getObjId();
	_boatMap = cm->getNum();
	CurrentMap::_seaWalker = av->getObjId();
	CurrentMap::_seaBoat = _boatId;
	_boatLastX = lx;
	_boatLastY = ly;
	boat->move(lx + bb._xd / 2, ly + bb._yd / 2, waterZ);
	haltAvatarMovement();
	av->move(lx + 32, ly + 32, waterZ + bb._zd);        // into the boat
	debug("BOAT boarded %u, launched at %d,%d,%d", _boatId, lx, ly, waterZ);
	return 0;
}

void Ultima8Engine::endBoating() {
	debug("BOAT left %u", _boatId);
	_boatId = 0;
	CurrentMap::_seaWalker = 0;
	CurrentMap::_seaBoat = 0;
}

void Ultima8Engine::runBoating() {
	MainActor *av = getMainActor();
	if (!av)
		return;
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	const Point3 loc = av->getLocation();
	if (!_boatId) {
		if (getenv("U8_BOAT_TRACE") && _boatLandT && g_system->getMillis() - _boatLandT < 30000)
			debug("BOAT trace after landing: avatar %d,%d,%d anim %d dir %d procs%s", loc.x, loc.y, loc.z, (int)av->getLastAnim(), (int)av->getDir(), Kernel::get_instance()->describeProcesses(av->getObjId()).c_str());
		// standing in a boat (stepped onto it, or a saved game): boating again
		const PositionInfo info = cm->getPositionInfo(loc.x, loc.y, loc.z, av->getShape(), av->getObjId());
		if (info.land && info.land->getShape() == kBoatShape && seaUnder(cm, loc.x - 32, loc.y - 32)) {   // (afloat)
			_boatId = info.land->getObjId();
			_boatMap = cm->getNum();
			CurrentMap::_seaWalker = av->getObjId();
			CurrentMap::_seaBoat = _boatId;
			_boatLastX = av->getCentre().x;
			_boatLastY = av->getCentre().y;
			debug("BOAT stepped into %u", _boatId);
		}
		return;
	}
	Item *boat = getItem(_boatId);
	if (!boat || av->isDead() || _boatMap != cm->getNum()) {
		debug("BOAT end: boat %p dead %d boatmap %d map %d avatar %d,%d,%d", (void *)boat, av->isDead(), boat ? (int)boat->getMapNum() : -1, cm->getNum(), av->getLocation().x, av->getLocation().y, av->getLocation().z);
		endBoating();
		return;
	}
	const Point3 c = av->getCentre();
	Box bb = boat->getWorldBox();
	if (getenv("U8_BOAT_TRACE")) {
		static uint32 lastT = 0;
		if (g_system->getMillis() - lastT >= 250) {
			lastT = g_system->getMillis();
			debug("BOAT trace avatar %d,%d,%d dir %d boat %d,%d flip %d", loc.x, loc.y, loc.z, (int)av->getDir(), boat->getLocation().x, boat->getLocation().y, boat->hasFlags(Item::FLG_FLIPPED) ? 1 : 0);
		}
	}
	// the boat lies along the way the Avatar is going (judged from how it has
	// moved: mostly along x or mostly along y; a diagonal keeps it as it was)
	{
		const int32 dx = c.x - _boatLastX, dy = c.y - _boatLastY;
		if (ABS(dx) + ABS(dy) >= 96) {
			int along = 0;                      // 1: x, 2: y
			if (ABS(dx) > 2 * ABS(dy))
				along = 1;
			else if (ABS(dy) > 2 * ABS(dx))
				along = 2;
			if (along && (along == 1) != boat->hasFlags(Item::FLG_FLIPPED)) {
				debug("BOAT turned along %c (moved %d,%d)", along == 1 ? 'x' : 'y', dx, dy);
				if (along == 1)
					boat->setFlag(Item::FLG_FLIPPED);
				else
					boat->clearFlag(Item::FLG_FLIPPED);
				bb = boat->getWorldBox();
			}
			_boatLastX = c.x;
			_boatLastY = c.y;
		}
	}
	int32 waterZ = 0;
	{
		const PositionInfo info = cm->getPositionInfo(loc.x, loc.y, loc.z, av->getShape(), av->getObjId());
		if (info.land && info.land->getShapeInfo()->is_sea())
			waterZ = info.land->getLocation().z;
		else
			waterZ = bb._z;
	}
	const int32 nx = c.x + bb._xd / 2, ny = c.y + bb._yd / 2;
	const Point3 bl = boat->getLocation();
	if (bl.x != nx || bl.y != ny || bl.z != waterZ)
		boat->move(nx, ny, waterZ);
}

void Ultima8Engine::ensureMiniMapGump() {
	// The minimap gump records explored areas (and saves them) while it exists,
	// even hidden - keep one around so the automap knows where you've been.
	Gump *desktop = getDesktopGump();
	if (!desktop || !getMainActor() || desktop->FindGump<MiniMapGump>())
		return;
	MiniMapGump *mmg = new MiniMapGump(4, 4);
	mmg->InitGump(0);
	mmg->setRelativePosition(Gump::TOP_LEFT, 4, 4);
	mmg->HideGump();
	_miniMapAutoHidden = true;
}

int Ultima8Engine::currentSpell() const {
	if (_currentSpell >= 0)
		return _currentSpell;
	for (int fk = 0; fk < 12; fk++)
		if (_necroHotkeys[fk] >= 0 && _necroHotkeys[fk] < g_numNecroSpells)
			return _necroHotkeys[fk];
	for (int i = 0; i < g_numNecroSpells; i++)
		if (isNecroSpellLearned(i))
			return i;
	return -1;
}

bool Ultima8Engine::castCurrentSpell(uint16 target) {
	const int spell = currentSpell();
	if (spell < 0 || spell >= g_numNecroSpells || !isNecroSpellLearned(spell))
		return false;
	return castNecroSpell(g_necroSpells[spell]._name, target);
}

void Ultima8Engine::tickNecroCast() {
	if (!_necroCasting)
		return;

	Gump *desktop = getDesktopGump();
	AskGump *ask = desktop ? dynamic_cast<AskGump *>(desktop->FindGump<AskGump>()) : nullptr;

	if (!ask) {
		// No menu yet (still opening) or it has closed. During cleanup, a few
		// idle frames with no menu means the spell book has fully closed (or a
		// target cursor is up for a targeted spell) -- we're done.
		if (_necroCastStep >= 3 && ++_necroCastIdle > 30) {
			setCheatMode(_necroSavedCheats);
			_necroCasting = false;
		}
		return;
	}
	if (ask->getObjId() == _necroCastLastAsk)
		return; // already acted on this menu this open; wait for the next one
	_necroCastIdle = 0;

	// Content-driven navigation: pick whichever answer moves toward the target,
	// based on what menu is actually showing. This is robust to a stray menu
	// left over from a previous cast (the cheat spell book loops after casting).
	// _necroCastStep < 3 = still heading to the spell; 3 = cast done, backing out.
	Common::String needle;
	bool firing = false;
	if (_necroCastStep < 3) {
		if (ask->hasAnswerContaining("Spell Book"))
			needle = "Spell Book";
		else if (ask->hasAnswerContaining("Earth"))
			needle = "Earth";
		else if (ask->hasAnswerContaining(_necroCastName)) {
			needle = _necroCastName;
			firing = true; // selecting the spell casts it
		} else {
			needle = "Done"; // unexpected menu -- back out
		}
	} else {
		needle = "Done"; // post-cast cleanup: exit the looping spell book
	}

	if (ask->selectAnswerContaining(needle)) {
		_necroCastLastAsk = ask->getObjId();
		if (firing)
			_necroCastStep = 3;
	} else {
		// Couldn't find the expected option: dismiss this menu and stop.
		ask->Close();
		setCheatMode(_necroSavedCheats);
		_necroCasting = false;
	}
}

Common::Error Ultima8Engine::runGame() {
	_isRunning = true;

	// Run the paint loop uncapped: disable vsync so screen->update() doesn't
	// block on the display refresh. The sim is fixed at 30fps and in-between
	// frames are interpolated, so a higher paint rate means finer interpolation
	// and visibly smoother motion. On macOS the window compositor still presents
	// whole frames at the refresh rate, so there's no tearing; the extra frames
	// just sharpen interpolation timing.
	g_system->beginGFXTransaction();
	g_system->setFeatureState(OSystem::kFeatureVSync, false);
	g_system->endGFXTransaction();

	int32 next_ticks = _fastTicksNow();  // Next time is right now!

	// Capture mode (diagnostic): with U8_CAPTURE=<dir> set, hold run + forward on
	// the Avatar in straight segments (turning one step between them), save a
	// crop around the screen centre (the camera follows the Avatar) at ~60fps to
	// <dir>/f<millis>.png, log facing + frame once per capture, then quit.
	// U8_CAPTURE_ORIG=1 switches the replacement sprites off for a reference run.
	const char *capDir = getenv("U8_CAPTURE");
	_captureDir = capDir ? capDir : "";
	// The replacement-sprite switch is remembered in the config ('l'), so set it explicitly.
	if (capDir)
		GameMapGump::_fogEverywhere = getenv("U8_FOG_EVERYWHERE") != nullptr;
	if (capDir)
		GameMapGump::_seeThroughWalls = getenv("U8_SEE_THROUGH_OFF") == nullptr;
	if (capDir)
		GameMapGump::_fogOff = getenv("U8_FOG_OFF") != nullptr;
	if (capDir)
		SpriteOverrides::setEnabled(getenv("U8_CAPTURE_ORIG") == nullptr);
	const int capSegMs = getenv("U8_CAPTURE_SEG_MS") ? atoi(getenv("U8_CAPTURE_SEG_MS")) : 2500;
	const int capSegs = getenv("U8_CAPTURE_SEGS") ? atoi(getenv("U8_CAPTURE_SEGS")) : 8;
	uint32 capStart = 0;

	Common::Event event;
	while (_isRunning) {
		_inBetweenFrame = true;  // Will get set false if it's not an _inBetweenFrame

		runGenSpawner();
		runGenPortals();
		runBoating();
		// Procedural levels (experimental): with U8_GEN_MAP="map,file" set, build
		// that level and move the Avatar into it shortly after a game is loaded.
		if (_captureDir.empty() && !_captureGenDone && getenv("U8_GEN_MAP") && getMainActor()) {
			const uint32 t = g_system->getMillis();
			if (!_genAt)
				_genAt = t + 1000;
			else if (t >= _genAt) {
				_captureGenDone = true;
				loadGeneratedLevel(getenv("U8_GEN_MAP"));
			}
		}
		if (!_captureDir.empty() && getMainActor()) {
			// Segment n runs facing 2n (of 16, i.e. the 8 sprite facings in turn).
			// Each run cycle is started directly on the Avatar; when it ends he is
			// put back on his starting spot, so obstacles can't stop him.
			Actor *av = getMainActor();
			const uint32 now = g_system->getMillis();
			if (!capStart)
				capStart = now + 1500;          // let the loaded save settle first
			if (now >= capStart && getenv("U8_DUMP_ACTORS")) {
				// one-off dump of every NPC's hit points and their possible references
				for (uint16 id = 1; id < 256; id++) {
					const Actor *a = getActor(id);
					if (!a)
						continue;
					const ShapeInfo *si = a->getShapeInfo();
					const MonsterInfo *mi = si ? si->_monsterInfo : nullptr;
					debug("ACTOR %u shape %u hp %d str %d 2str %u dead %d monster %d-%d", id, a->getShape(), a->getHP(),
					      a->getStr(), a->getMaxHP(), a->isDead() ? 1 : 0, mi ? mi->_minHp : -1, mi ? mi->_maxHp : -1);
				}
				_isRunning = false;
			}
			if (getenv("U8_GEN_MAP") && !_captureGenDone && now >= capStart) {
				_captureGenDone = true;
				loadGeneratedLevel(getenv("U8_GEN_MAP"));
			}
			if (getenv("U8_USE_ITEM") && !_captureUseDone && now >= capStart + 500) {
				// Diagnostic: use the first item of that shape the Avatar carries
				// (or a new one), as a double-click would.
				_captureUseDone = true;
				const uint32 shape = atoi(getenv("U8_USE_ITEM"));
				UCList items(2);
				LOOPSCRIPT(script, LS_SHAPE_EQUAL(shape));
				av->containerSearch(&items, script, sizeof(script), true);
				Item *it = items.getSize() ? getItem(items.getuint16(0)) : nullptr;
				if (!it) {
					it = ItemFactory::createItem(shape, 0, 0, 0, 0, 0, 0, true);
					if (it)
						it->moveToContainer(av);
					debug("USE: Avatar had no shape %u - gave one", shape);
				}
				if (it) {
					debug("USE: using item %u (shape %u)", it->getObjId(), shape);
					it->callUsecodeEvent_use();
				}
			}
			if (getenv("U8_WALK_TO")) {
				// Diagnostic: "ms,x,y[;ms,x,y...]" - at those times, click-to-move the Avatar there
				const Common::Array<Common::String> walks = Common::StringTokenizer(getenv("U8_WALK_TO"), ";").split();
				int ms = 0, wx = 0, wy = 0;
				if (_captureWalks < (int)walks.size() && sscanf(walks[_captureWalks].c_str(), "%d,%d,%d", &ms, &wx, &wy) == 3 &&
				        now >= capStart + (uint32)ms) {
					_captureWalks++;
					_kernel->addProcess(new PathfinderProcess(av, Point3(wx, wy, av->getLocation().z), true, true));
					debug("WALK to %d,%d", wx, wy);
				}
			}
			if (getenv("U8_GEN_PLACE") && !_capturePlaceDone && now >= capStart + 200) {
				// Diagnostic: "file[;file...]" - add the items ("shape frame x y z
				// [quality]") to the current map as they are (nothing is saved)
				_capturePlaceDone = true;
				int placed = 0;
				for (const Common::String &path : Common::StringTokenizer(getenv("U8_GEN_PLACE"), ";").split()) {
					Common::File f;
					if (!f.open(Common::FSNode(Common::Path(path, '/'))))
						continue;
					while (!f.eos()) {
						const Common::String line = f.readLine();
						int sh, fr, x, y, z, q = 0;
						if (sscanf(line.c_str(), "%d %d %d %d %d %d", &sh, &fr, &x, &y, &z, &q) < 5)
							continue;
						CurrentMap *cmap = World::get_instance()->getCurrentMap();
						if (sh == 163) {   // a floor tile replaces the ground there (grass etc.)
							Common::Array<Item *> under;
							for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
								for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
									for (Item *g : *cmap->getItemList(cx, cy)) {
										const Point3 gp = g->getLocation();
										const ShapeInfo *gi = g->getShapeInfo();
										if (gi && gi->is_land() && gi->_z == 0 && gp.z == z && gp.x == x && gp.y == y)
											under.push_back(g);
									}
							for (Item *g : under)
								g->destroy();
						}
						Item *it = ItemFactory::createItem(sh, fr, q, 0, 0, cmap->getNum(), 0, true);
						if (it) {
							it->move(x, y, z);
							placed++;
						}
					}
				}
				debug("PLACE: %d items", placed);
			}
			if (getenv("U8_SAVE_AT") && !_captureSaveDone) {
				// Diagnostic: "ms,slot" - save the game then (use a private savepath!)
				int ms = 0, slot = 0;
				if (sscanf(getenv("U8_SAVE_AT"), "%d,%d", &ms, &slot) == 2 && now >= capStart + (uint32)ms) {
					_captureSaveDone = true;
					const Common::Error err = saveGameState(slot, "dungeon test");
					debug("SAVE slot %d: %s", slot, err.getCode() == Common::kNoError ? "ok" : err.getDesc().c_str());
				}
			}
			if (getenv("U8_GEN_VILLAGE") && !_captureGenDone && now >= capStart) {
				// Diagnostic: straight into the generated village (value: its seed)
				_captureGenDone = true;
				_villageSeed = (uint32)strtoul(getenv("U8_GEN_VILLAGE"), nullptr, 0);
				_villageReturnMap = av->getMapNum();
				_villageReturn = av->getLocation();
				enterVillage();
			}
			if (getenv("U8_GEN_DEPTH") && !_captureGenDone && now >= capStart) {
				// Diagnostic: straight into generated dungeon level N
				_captureGenDone = true;
				_genReturnMap = av->getMapNum();
				_genReturn = av->getLocation();
				startDungeonTrip();
				enterDungeonLevel(atoi(getenv("U8_GEN_DEPTH")), false);
			}
			if (getenv("U8_GEN_KILL_AT") && now >= capStart + (uint32)atoi(getenv("U8_GEN_KILL_AT"))) {
				// Diagnostic: from then on, kill every monster hatched on the generated level
				int killed = 0;
				for (const GenEgg &g : _genEggs)
					if (Actor *mon = getActor(g._monster))
						if (!mon->isDead()) {
							mon->setHP(0);
							mon->die(0, 0, dir_north);
							killed++;
						}
				if (killed)
					debug("GEN test: killed %d monsters", killed);
			}
			if (getenv("U8_HOLD") && now >= capStart + 1500) {
				// Diagnostic: "x,y,z" - keep the Avatar standing there (for stills)
				int hx = 0, hy = 0, hz = 0;
				if (sscanf(getenv("U8_HOLD"), "%d,%d,%d", &hx, &hy, &hz) == 3 && av->getLocation() != Point3(hx, hy, hz))
					av->move(hx, hy, hz);
			}
			if (getenv("U8_USE_NEAR") && _captureUseNearDone < 8) {
				// Diagnostic: "shape[,ms,ms...]" - use the nearest item of that shape on the
				// map, as a double-click would, at each time (default 1500)
				Common::Array<Common::String> parts;
				Common::String spec(getenv("U8_USE_NEAR"));
				for (Common::String::size_type p0 = 0; p0 <= spec.size();) {
					Common::String::size_type p1 = spec.findFirstOf(',', p0);
					if (p1 == Common::String::npos)
						p1 = spec.size();
					parts.push_back(spec.substr(p0, p1 - p0));
					p0 = p1 + 1;
				}
				const uint idx = 1 + _captureUseNearDone;
				const bool more = parts.size() > 1 ? idx < parts.size() : !_captureUseNearDone;
				const uint32 when = parts.size() > 1 && more ? atoi(parts[idx].c_str()) : 1500;
				if (more && now >= capStart + when) {
				_captureUseNearDone++;
				const uint32 shape = atoi(parts[0].c_str());
				CurrentMap *cm = World::get_instance()->getCurrentMap();
				Item *best = nullptr;
				int32 bestD = 0x7FFFFFFF;
				for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
					for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
						for (Item *item : *cm->getItemList(cx, cy))
							if (item->getShape() == shape) {
								const int32 d = ABS(item->getLocation().x - av->getLocation().x) + ABS(item->getLocation().y - av->getLocation().y);
								if (d < bestD) { bestD = d; best = item; }
							}
				if (best) {
					debug("USE NEAR: item %u (shape %u) at %d,%d,%d", best->getObjId(), shape, best->getLocation().x, best->getLocation().y, best->getLocation().z);
					best->use();
				} else {
					debug("USE NEAR: no shape %u on this map", shape);
				}
				}
			}
			if (getenv("U8_ASK_PICK") && _captureUseDone && now >= capStart + 1500) {
				// Diagnostic: pick the answer containing this text in an open Ask list
				if (AskGump *ask = _desktopGump ? dynamic_cast<AskGump *>(_desktopGump->FindGump<AskGump>()) : nullptr) {
					debug("ASK picking '%s': %d", getenv("U8_ASK_PICK"), ask->selectAnswerContaining(getenv("U8_ASK_PICK")) ? 1 : 0);
				}
			}
			if (getenv("U8_FIND_SHAPE") && now >= capStart) {
				// Diagnostic: "s1,s2,..." - every placement of those shapes on every map.
				Common::Array<uint32> want;
				for (const Common::String &tok : Common::StringTokenizer(getenv("U8_FIND_SHAPE"), ",").split())
					want.push_back(atoi(tok.c_str()));
				World *w = World::get_instance();
				for (uint32 m = 0; m < 256; m++) {
					if (!w->switchMap(m))
						continue;
					CurrentMap *cm = w->getCurrentMap();
					for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
						for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
							for (const Item *item : *cm->getItemList(cx, cy))
								for (uint32 s : want)
									if (item->getShape() == s) {
										const Point3 p = item->getLocation();
										debug("FOUND %u %u map %u at %d %d %d q %u mapnum %u", s, item->getFrame(), m, p.x, p.y, p.z, item->getQuality(), item->getMapNum());
									}
				}
				_isRunning = false;
			}
			if (getenv("U8_CLASS_NAMES") && now >= capStart) {
				// Diagnostic: the usecode class name of every shape (U8 names its
				// shape classes, e.g. DOOR), then quit.
				Usecode *uc = GameData::get_instance()->getMainUsecode();
				for (uint32 c = 0; c < 2048; c++) {
					const char *n = uc->get_class_name(c);
					if (n && *n)
						debug("CLASS %u %s", c, n);
				}
				_isRunning = false;
			}
			if (getenv("U8_DUMP_ANIM") && now >= capStart) {
				// Diagnostic: "shape,action[,action...]" - the frames of those animations by direction
				Common::String spec(getenv("U8_DUMP_ANIM"));
				int shape = atoi(spec.c_str());
				for (Common::String::size_type p0 = spec.findFirstOf(','); p0 != Common::String::npos; p0 = spec.findFirstOf(',', p0 + 1)) {
					const int action = atoi(spec.c_str() + p0 + 1);
					const AnimAction *aa = GameData::get_instance()->getMainShapes()->getAnim(shape, action);
					if (!aa) {
						debug("ANIM %d/%d: none", shape, action);
						continue;
					}
					for (int d = 0; d < 8; d++) {
						Common::String fr;
						for (uint i = 0; i < aa->getSize(); i++) {
							const AnimFrame &f = aa->getFrame(Direction_FromUsecodeDir(d), i);
							fr += Common::String::format(" %d%s", f._frame, f.is_flipped() ? "f" : "");
						}
						debug("ANIM %d/%d dir %d:%s", shape, action, d, fr.c_str());
					}
				}
				quitGame();
			}
			if (getenv("U8_SHAPE_SHEET") && now >= capStart) {
				// Diagnostic: "first,count,file[,frame]" - one frame of each shape on an
				// 8-column grid of 160px cells (scaled down to fit), as a 24-bit BMP.
				int first = 0, count = 64, fr = 0, start = 0;   // (start: with frame -1, the first frame shown)
				char out[512] = {0};
				if (sscanf(getenv("U8_SHAPE_SHEET"), "%d,%d,%511[^,],%d,%d", &first, &count, out, &fr, &start) >= 3) {
					const int C = 160, cols = 8, rows = (count + cols - 1) / cols;
					const int W = C * cols, H = C * rows;
					Common::Array<byte> img(W * H * 3, 40);
					Palette *pal = PaletteManager::get_instance()->getPalette(PaletteManager::Pal_Game);
					for (int i = 0; i < count; i++) {
						// frame < 0: every frame of shape 'first' instead
						const Shape *sh = GameData::get_instance()->getMainShapes()->getShape(fr < 0 ? first : first + i);
						const int ox = (i % cols) * C, oy = (i / cols) * C;
						for (int k = 0; k < C; k++) {   // cell border
							for (int c = 0; c < 3; c++) {
								img[((oy + k) * W + ox) * 3 + c] = 90;
								img[(oy * W + ox + k) * 3 + c] = 90;
							}
						}
						if (!sh || sh->frameCount() == 0)
							continue;
						if (fr < 0 && (uint)(start + i) >= sh->frameCount())
							continue;
						const ShapeFrame *f = sh->getFrame(fr < 0 ? start + i : MIN<uint>(fr, sh->frameCount() - 1));
						const int s = MAX(1, (MAX(f->_width, f->_height) + C - 5) / (C - 4));
						for (int y = 0; y < f->_height / s; y++)
							for (int x = 0; x < f->_width / s; x++) {
								const int sx = x * s - f->_xoff, sy = y * s - f->_yoff;
								if (!f->hasPoint(sx, sy))
									continue;
								byte r, g, b;
								pal->get(f->getPixel(sx, sy), r, g, b);
								byte *p = &img[((oy + 2 + y) * W + ox + 2 + x) * 3];
								p[0] = b; p[1] = g; p[2] = r;
							}
					}
					Common::DumpFile df;
					if (df.open(Common::Path(out, '/'))) {
						const uint32 rowBytes = W * 3;
						df.writeByte('B'); df.writeByte('M');
						df.writeUint32LE(54 + rowBytes * H); df.writeUint32LE(0); df.writeUint32LE(54);
						df.writeUint32LE(40); df.writeSint32LE(W); df.writeSint32LE(-H);
						df.writeUint16LE(1); df.writeUint16LE(24); df.writeUint32LE(0);
						df.writeUint32LE(rowBytes * H); df.writeUint32LE(2835); df.writeUint32LE(2835);
						df.writeUint32LE(0); df.writeUint32LE(0);
						df.write(img.data(), img.size());
					}
				}
				_isRunning = false;
			}
			if (getenv("U8_SHAPE_STATS") && now >= capStart) {
				// Diagnostic: "s1,s2,..." - per frame: size, offsets, opaque pixels and
				// the share of them that are near-black. Then quit.
				Common::String list(getenv("U8_SHAPE_STATS"));
				Palette *pal = PaletteManager::get_instance()->getPalette(PaletteManager::Pal_Game);
				Common::Array<Common::String> toks;
				for (const Common::String &tok : Common::StringTokenizer(list, ",").split()) {
					int a = 0, b = 0;
					if (sscanf(tok.c_str(), "%d-%d", &a, &b) == 2) {
						for (int n = a; n <= b; n++)
							toks.push_back(Common::String::format("%d", n));
					} else {
						toks.push_back(tok);
					}
				}
				for (const Common::String &tok : toks) {
					const Shape *sh = GameData::get_instance()->getMainShapes()->getShape(atoi(tok.c_str()));
					if (!sh)
						continue;
					const ShapeInfo *si = GameData::get_instance()->getMainShapes()->getShapeInfo(atoi(tok.c_str()));
					if (si)
						debug("SHAPEINFO %s fp %u %u %u flags %04x family %u frames %u", tok.c_str(),
						      si->_x * 32, si->_y * 32, si->_z * 8, si->_flags, si->_family, sh->frameCount());
					for (uint fr = 0; fr < sh->frameCount(); fr++) {
						const ShapeFrame *f = sh->getFrame(fr);
						int opaque = 0, dark = 0;
						for (int y = 0; y < f->_height; y++)
							for (int x = 0; x < f->_width; x++) {
								if (!f->hasPoint(x - f->_xoff, y - f->_yoff))
									continue;
								byte r, g, b;
								pal->get(f->getPixel(x - f->_xoff, y - f->_yoff), r, g, b);
								opaque++;
								if (r + g + b < 40)
									dark++;
							}
						debug("SHAPE %s frame %u size %dx%d off %d,%d opaque %d dark %d%%", tok.c_str(), fr,
						      f->_width, f->_height, f->_xoff, f->_yoff, opaque, opaque ? dark * 100 / opaque : 0);
					}
				}
				_isRunning = false;
			}
			if (getenv("U8_MAP_ITEMS") && now >= capStart + (getenv("U8_MAP_ITEMS_AT") ? atoi(getenv("U8_MAP_ITEMS_AT")) : 0)) {
				// Diagnostic: "map,x0,y0,x1,y1" - every item whose origin lies in the
				// world rectangle: shape frame x y z, footpad (world units), shape
				// flags, family, fixed?. Then quit.
				int m = 0, x0 = 0, y0 = 0, x1 = 0, y1 = 0;
				if (sscanf(getenv("U8_MAP_ITEMS"), "%d,%d,%d,%d,%d", &m, &x0, &y0, &x1, &y1) == 5 &&
				        ((int)World::get_instance()->getCurrentMap()->getNum() == m || World::get_instance()->switchMap(m))) {
					CurrentMap *cm = World::get_instance()->getCurrentMap();
					cm->setWholeMapFast();
					for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
						for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
							for (const Item *item : *cm->getItemList(cx, cy)) {
								const Point3 p = item->getLocation();
								if (p.x < x0 || p.x >= x1 || p.y < y0 || p.y >= y1)
									continue;
								const ShapeInfo *si = item->getShapeInfo();
								int32 fx = 0, fy = 0, fz = 0;
								item->getFootpadWorld(fx, fy, fz);
								debug("ITEM %u %u %d %d %d fp %d %d %d flags %04x fam %u fixed %d q %u mapnum %u npc %u",
								      item->getShape(), item->getFrame(), p.x, p.y, p.z, fx, fy, fz,
								      si ? si->_flags : 0, si ? si->_family : 0, item->hasExtFlags(Item::EXT_FIXED) ? 1 : 0,
								      item->getQuality(), item->getMapNum(), item->getNpcNum());
							}
				}
				_isRunning = false;
			}
			if (getenv("U8_MAP_SURVEY") && now >= capStart) {
				// Diagnostic: every map's item/shape statistics plus an overhead
				// colour image (<capDir>/map_<n>.png), then quit. Nothing is saved.
				World *w = World::get_instance();
				for (uint32 m = 0; m < 256; m++) {
					if (!w->switchMap(m))
						continue;
					CurrentMap *cm = w->getCurrentMap();
					cm->setWholeMapFast();
					Common::HashMap<uint32, uint32> shapes;
					uint32 total = 0;
					int cx0 = 99, cx1 = -1, cy0 = 99, cy1 = -1;
					for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++)
						for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++)
							for (const Item *item : *cm->getItemList(cx, cy)) {
								shapes[item->getShape()]++;
								total++;
								cx0 = MIN(cx0, cx); cx1 = MAX(cx1, cx);
								cy0 = MIN(cy0, cy); cy1 = MAX(cy1, cy);
							}
					if (!total)
						continue;
					// top 12 shapes by count
					Common::Array<Common::Pair<uint32, uint32> > top;
					for (const auto &e : shapes)
						top.push_back(Common::Pair<uint32, uint32>(e._value, e._key));
					Common::sort(top.begin(), top.end(), [](const Common::Pair<uint32, uint32> &a, const Common::Pair<uint32, uint32> &b) { return a.first > b.first; });
					Common::String line = Common::String::format("SURVEY map %u items %u shapes %u chunks x%d-%d y%d-%d top:", m, total, shapes.size(), cx0, cx1, cy0, cy1);
					for (uint i = 0; i < top.size() && i < 12; i++)
						line += Common::String::format(" %u(%u)", top[i].second, top[i].first);
					debug("%s", line.c_str());
					MiniMap mm(m);
					mm.update(*cm);
					mm.dump(Common::Path(_captureDir + Common::String::format("/map_%03u.png", m)));
				}
				_isRunning = false;
			}
			if (getenv("U8_TELEPORT") && now >= capStart + 2500 * _captureTeleported) {
				// "map,x,y,z[;map,x,y,z...]": one stop every 2.5s
				Common::String all(getenv("U8_TELEPORT"));
				Common::String stop;
				int idx = 0;
				for (uint i = 0, start = 0; i <= all.size(); i++) {
					if (i == all.size() || all[i] == ';') {
						if (idx++ == _captureTeleported)
							stop = Common::String(all.c_str() + start, i - start);
						start = i + 1;
					}
				}
				int m = 0, x = 0, y = 0, z = 0;
				if (!stop.empty() && sscanf(stop.c_str(), "%d,%d,%d,%d", &m, &x, &y, &z) == 4)
					av->teleport(m, x, y, z);
				_captureTeleported++;
			}
			if (now >= capStart && (now / 1000) != (_captureLastMapLog / 1000)) {
				_captureLastMapLog = now;
				const Point3 cam = CameraProcess::GetCameraLocation();
				if (getenv("U8_LOG_GEN_ACTORS")) {   // diagnostic: where the hatched monsters / villagers are
					Common::String l("GENACTORS");
					for (const GenEgg &g : _genEggs)
						if (const Actor *m = getActor(g._monster))
							l += Common::String::format(" %u@%d,%d", m->getShape(), m->getLocation().x, m->getLocation().y);
					debug("%s", l.c_str());
				}
				debug("CAPTURE map %u avatar %d,%d,%d fast %d cam %d,%d,%d", World::get_instance()->getCurrentMap()->getNum(),
				      av->getLocation().x, av->getLocation().y, av->getLocation().z,
				      av->hasFlags(Item::FLG_FASTAREA) ? 1 : 0, cam.x, cam.y, cam.z);
				if (CameraProcess *cp = CameraProcess::GetCameraProcess()) {
					const Item *roof = getItem(cp->findRoof(256));
					if (roof)
						debug("CAPTURE roof shape %u frame %u at %d,%d,%d", roof->getShape(), roof->getFrame(),
						      roof->getLocation().x, roof->getLocation().y, roof->getLocation().z);
				}
			}
			if (getenv("U8_MINIMAP_TEST") && !_captureCastDone && now >= capStart + (getenv("U8_MINIMAP_AT") ? atoi(getenv("U8_MINIMAP_AT")) : 300)) { // show the minimap
				_captureCastDone = true;
				ensureMiniMapGump();
				if (getenv("U8_MINIMAP_FULL")) // reveal the whole current map
					if (MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(getDesktopGump()->FindGump<MiniMapGump>()))
						mmg->generate();
				GameMapGump::toggleAutomap();
			}
			if (getenv("U8_GALLERY_TEST") && !_captureCastDone && now >= capStart + 300) { // show the spell gallery
				_captureCastDone = true;
				SpellGalleryGump *g = new SpellGalleryGump();
				g->InitGump(0);
				g->setSelectedSpell(12);          // Aerial Servant
				assignNecroHotkey(0, 2);          // F1 Rock Flesh
				assignNecroHotkey(1, 19);         // F2 Flame Bolt
			}
			if (_captureRecastAt && now >= _captureRecastAt) {
				_captureRecastAt = 0;
				debug("CASTTEST t=%u second cast", now);
				castCurrentSpell(_captureRecastTgt);
			}
			if (now >= capStart && getenv("U8_CAST_TEST") && !_captureCastDone && now >= capStart + 500) {
				// cast test: cast a necromancy spell by name through the hotkey path
				_captureCastDone = true;
				// aim at the nearest other NPC, as if the cursor were over it
				int tgt = 0, best = 1 << 30;
				const Point3 ap = av->getLocation();
				for (uint16 id = 2; id < 256; id++) {
					const Actor *a = getActor(id);
					if (a && !a->isDead() && a->getMapNum() == av->getMapNum()) {
						const Point3 q = a->getLocation();
						const int dist = ABS(q.x - ap.x) + ABS(q.y - ap.y);
						if (dist < best) { best = dist; tgt = id; }
					}
				}
				debug("CASTTEST t=%u start %s at npc %d", now, getenv("U8_CAST_TEST"), tgt);
				for (int i = 0; i < g_numNecroSpells; i++)
					if (Common::String(getenv("U8_CAST_TEST")).equalsIgnoreCase(g_necroSpells[i]._name))
						setCurrentSpell(i);
				GameMapGump::Set_clickToCast(true);   // show the indicator as if 'x' were held
				castCurrentSpell(tgt);
				_captureRecastAt = getenv("U8_CAST_AGAIN_MS") ? now + atoi(getenv("U8_CAST_AGAIN_MS")) : 0;
				_captureRecastTgt = tgt;
			}
			if (now >= capStart && getenv("U8_HITS_TEST") && now - _captureLastHit > 350) {
				// hit-feedback test: every 350ms a nearby NPC (every 4th time the Avatar)
				// takes 3-14 damage, recorded like a real hit (this run only)
				_captureLastHit = now;
				static uint32 n = 0;
				Actor *target = nullptr;
				if (++n % 4 == 0) {
					target = av;
				} else {
					const Point3 ap = av->getLocation();
					for (uint16 id = 2 + (n % 50); id < 256 && !target; id++) {
						Actor *a = getActor(id);
						if (a && !a->isDead() && a->getMapNum() == av->getMapNum()) {
							const Point3 p = a->getLocation();
							if (ABS(p.x - ap.x) < 400 && ABS(p.y - ap.y) < 400)
								target = a;
						}
					}
				}
				if (target) {
					const int dmg = 3 + (n * 7) % 12;
					target->getFullHP();
					if (target->getHP() > dmg + 1)
						target->setHP(target->getHP() - dmg);
					HitFeedback::add(target->getObjId(), dmg, target == av);
				}
			}
			if (now >= capStart && !_captureOn && getenv("U8_BARS_TEST")) {
				// health-bar test: halve every NPC's hit points (this run only) and show
				// bars for damaged NPCs regardless of alignment
				GameMapGump::_barsTest = true;
				for (uint16 id = 2; id < 256; id++) {
					Actor *a = getActor(id);
					if (a && !a->isDead() && a->getHP() > 1) {
						a->getFullHP();
						a->setHP(a->getHP() * (id % 2 ? 1 : 2) / 3);
					}
				}
			}
			if (now >= capStart) {
				if (!_captureOn)
					_captureHome = av->getLocation();   // where the save put him
				const int seg = (now - capStart) / capSegMs;
				if (seg >= capSegs) {
					_isRunning = false;
				} else {
					_captureOn = true;
					// Hold run + forward like a player would; at the start of each segment
					// (and whenever he is blocked) put him back home facing the segment's
					// direction.
					const Direction dir = static_cast<Direction>((seg * 2) % 16);
					const Point3 here = av->getLocation();
					if (here != _captureLastPos) {
						_captureLastPos = here;
						_captureMovedAt = now;
					}
					if (getenv("U8_CAPTURE_WANDER")) {
						// just turn at each segment; wherever he ends up stays
						if (seg != _captureSeg) {
							av->setDir(dir);
							_captureSeg = seg;
						}
					} else if (seg != _captureSeg || now - _captureMovedAt > 200) {
						av->move(_captureHome);
						av->setDir(dir);
						_captureSeg = seg;
						_captureMovedAt = now;
						debug("CAPTURE reset seg %d dir %d at %u", seg, (int)dir, now);
					}
					if (!getenv("U8_CAPTURE_NOMOVE")) {
						handleActionDown(ACTION_MOVE_RUN);
						handleActionDown(ACTION_MOVE_FORWARD);
					}
				}
			}
		}

		// Keep exploration recording for the automap (cheap when it already exists).
		if (_kernel->getTickNum() % 60 == 0)
			ensureMiniMapGump();

		if (!_frameLimit) {
			for (unsigned int tick = 0; tick < Kernel::TICKS_PER_FRAME; tick++) {
				_kernel->runProcesses();
				// Gumps run at the fixed UI cadence (TICKS_PER_SECOND, 60/sec).
				// When the sim runs faster the kernel ticks proportionally more
				// often, so only run gumps every _simRateMul-th tick to keep
				// gump timers (barks, credits, fades) on their original clock.
				if (_kernel->getTickNum() % _simRateMul == 0)
					_desktopGump->run();
			}
			_inBetweenFrame = false;
			next_ticks = _animationRate + _fastTicksNow();
			_lerpFactor = 256;
		} else {
			int32 ticks = _fastTicksNow();
			int32 diff = next_ticks - ticks;

			while (diff < 0) {
				next_ticks += _animationRate;
				for (unsigned int tick = 0; tick < Kernel::TICKS_PER_FRAME; tick++) {
					_kernel->runProcesses();
					// Gumps at the fixed UI cadence (see above).
					if (_kernel->getTickNum() % _simRateMul == 0)
						_desktopGump->run();
				}
#if 0
				debug(1, "--- NEW FRAME ---");
#endif
				_inBetweenFrame = false;

				ticks = _fastTicksNow();

				// If frame skipping is off, we will only recalc next
				// ticks IF the frames are taking up 'way' too much time.
				if (!_frameSkip && diff <= -_animationRate * 2) next_ticks = _animationRate + ticks;

				diff = next_ticks - ticks;
				if (!_frameSkip) break;
			}

			// Calculate the lerp_factor
			_lerpFactor = ((_animationRate - diff) * 256) / _animationRate;
			if (!_interpolate || _kernel->isPaused() || _lerpFactor > 256)
				_lerpFactor = 256;
		}

		// get & handle all events in queue
		while (_isRunning && pollEvent(event)) {
			handleEvent(event);
		}
		handleDelayedEvents();

		tickNecroCast();   // drive any in-flight necromancy free-cast

		// Update the mouse
		_mouse->update();

		// Freeze the world into the immutable render snapshot the painter
		// consumes. Only when the sim actually advanced this iteration
		// (!_inBetweenFrame); in-between frames reuse the last snapshot and
		// just re-interpolate, matching the old per-paint lerp cadence.
		if (!_inBetweenFrame && _gameMapGump)
			_gameMapGump->buildRenderSnapshot();

		// FPS sampling (only while the overlay is shown): every painted iteration
		// counts as a paint; iterations where the sim actually advanced count as a
		// sim frame. Recompute the rates once per second.
		if (_fpsDisplay) {
			_fpsPaintFrames++;
			if (!_inBetweenFrame)
				_fpsSimFrames++;
			uint32 nowMs = g_system->getMillis();
			if (_fpsWindowStart == 0)
				_fpsWindowStart = nowMs;
			else if (nowMs - _fpsWindowStart >= 1000) {
				_fpsPaintRate = _fpsPaintFrames;
				_fpsSimRate = _fpsSimFrames;
				_fpsPaintFrames = 0;
				_fpsSimFrames = 0;
				_fpsWindowStart = nowMs;
			}
		}

		// Paint Screen
		paint();

		if (_lastError.getCode() != Common::kNoError) {
			return _lastError;
		}

		// No frame delay: vsync is disabled (see top of runGame) and we want the
		// loop to paint as fast as it can for the smoothest interpolation. Note
		// this keeps one CPU core busy; cap it with a small delayMillis() here if
		// battery/heat matters more than maximum paint rate.
	}
	return Common::kNoError;
}

// Paint the _screen
void Ultima8Engine::paint() {
#ifdef PAINT_TIMING
	static long prev = 0;
	static long t = 0;
	static long tdiff = 0;
	static long tpaint = 0;
	long now = g_system->getMillis();

	if (prev != 0)
		tdiff += now - prev;
	prev = now;
	++t;
#endif

	if (!_screen) // need to worry if the graphics system has been started. Need nicer way.
		return;

	// Begin _painting
	_screen->BeginPainting();

#ifdef PAINT_TIMING
	tpaint -= g_system->getMillis();
#endif

	Common::Rect32 r = _screen->getSurfaceDims();
	if (_highRes)
		_screen->fill32(TEX32_PACK_RGB(0, 0, 0), r);

#ifdef DEBUG
	// Fill the screen with an annoying color so we can see fast area bugs
	_screen->fill32(TEX32_PACK_RGB(0x10, 0xFF, 0x10), r);
#endif

	extern double g_gumpHogMs;
	extern const char *g_gumpHogName;
	extern bool g_gumpProfiling;
	// Drives the per-gump paint timing for this frame; when off, Gump::Paint
	// skips its getMillis() calls entirely.
	g_gumpProfiling = _fpsDisplay;
	if (_fpsDisplay) {
		g_gumpHogMs = 0.0;
		g_gumpHogName = "";
	}
	uint32 paintStart = _fpsDisplay ? g_system->getMillis() : 0;
	_desktopGump->Paint(_screen, _lerpFactor, false);
	if (_fpsDisplay) {
		// Smooth the per-frame paint cost (1ms timer resolution, so this is a
		// rough gauge for sub-ms paints).
		double ms = (double)(g_system->getMillis() - paintStart);
		_fpsPaintMs = _fpsPaintMs * 0.9 + ms * 0.1;
	}
#ifdef PAINT_TIMING
	tpaint += g_system->getMillis();

	if (t % 150 == 0) { // every ~5 seconds
		debug("Ultima8Engine: Paint average %.03f millis", (float)tpaint / t);
	}
#endif

	// End _painting
	_screen->EndPainting();

	if (_captureOn) {
		// Capture mode: a crop around the screen centre, at most every 16ms.
		const uint32 now = g_system->getMillis();
		if (now - _captureLast >= 16) {
			_captureLast = now;
			const Graphics::Surface &s = _screen->getRawSurface()->rawSurface();
			const int C = 120;
			Common::Rect rc(s.w / 2 - C, s.h / 2 - C, s.w / 2 + C, s.h / 2 + C);
			if (getenv("U8_CAPTURE_FULL"))
				rc = Common::Rect(0, 0, s.w, s.h);
			Graphics::Surface sub = s.getSubArea(rc);
			Common::DumpFile f;
			if (f.open(Common::Path(Common::String::format("%s/f%08u.bmp", _captureDir.c_str(), now)), true)) {
				Image::writeBMP(f, sub);
				f.close();
			}
			const Actor *av = getMainActor();
			if (av)
				debug("CAPTURE f%08u dir %d frame %u shape %u", now, (int)av->getDir(), av->getFrame(), av->getShape());
		}
	}

	Graphics::Screen *screen = getScreen();
	if (screen) {
		if (_fpsDisplay)
			drawFpsOverlay(screen);
		screen->update();
	}
}

void Ultima8Engine::drawFpsOverlay(Graphics::Screen *screen) {
	const Graphics::Font *font =
		Graphics::FontManager::instance().getFontByUsage(Graphics::FontManager::kConsoleFont);
	if (!font)
		return;

	double mapMs = 0.0, sortMs = 0.0, blitMs = 0.0;
	uint32 items = 0;
	if (_gameMapGump) {
		mapMs = _gameMapGump->getProfMapMs();
		sortMs = _gameMapGump->getProfSortMs();
		blitMs = _gameMapGump->getProfBlitMs();
		items = _gameMapGump->getProfItemCount();
	}

	extern double g_gumpHogMs;
	extern const char *g_gumpHogName;

	const int N = 10;
	Common::String lines[N];
	lines[8] = Common::String::format("inbetween %s", !InbetweenFrames::isLoaded() ? "no data"
		: InbetweenFrames::isEnabled() ? "on (o)" : "off (o)");
	lines[9] = Common::String::format("new art %s", !SpriteOverrides::isLoaded() ? "no data"
		: SpriteOverrides::isEnabled() ? "on (l)" : "off (l)");
	lines[0] = Common::String::format("sim   %3d fps", _fpsSimRate);
	lines[1] = Common::String::format("paint %3d fps", _fpsPaintRate);
	lines[2] = Common::String::format("paint %4.1f ms", _fpsPaintMs);
	lines[3] = Common::String::format("  map %4.1f ms", mapMs);
	lines[4] = Common::String::format("  sort %4.1f ms", sortMs);
	lines[5] = Common::String::format("  blit %4.1f ms", blitMs);
	lines[6] = Common::String::format("items %5u", items);
	lines[7] = Common::String::format("hog %s %.1f", g_gumpHogName, g_gumpHogMs);

	const int lh = font->getFontHeight();
	int boxW = 0;
	for (int i = 0; i < N; i++)
		boxW = MAX(boxW, font->getStringWidth(lines[i]));

	const int x = 6, y = 6, pad = 3;
	uint32 bg = screen->format.ARGBToColor(255, 0, 0, 0);
	uint32 fg = screen->format.RGBToColor(255, 255, 0);
	screen->fillRect(Common::Rect(x - pad, y - pad,
		x + boxW + pad, y + lh * N + pad), bg);
	for (int i = 0; i < N; i++)
		font->drawString(screen, lines[i], x, y + lh * i, boxW, fg);
}

Common::Error Ultima8Engine::changeVideoMode(int width, int height) {
	if (_screen) {
		Common::Rect32 old_dims = _screen->getSurfaceDims();
		if (width == old_dims.width() && height == old_dims.height())
			return Common::kNoError;
	}

	// Set Screen Resolution
	debug(1, "Setting Video Mode %dx%d...", width, height);

	initGraphics(width, height, nullptr);

	Graphics::PixelFormat format = g_system->getScreenFormat();
	if (format.bytesPerPixel != 2 && format.bytesPerPixel != 4) {
		return Common::kUnsupportedColorMode;
	}

	if (_screen)
		delete _screen;

	// Set up blitting surface
	Graphics::ManagedSurface *surface = new Graphics::Screen(width, height, format);
	_screen = new RenderSurface(surface);

	if (!_paletteManager) {
		_paletteManager = new PaletteManager(format);
	} else {
		_paletteManager->PixelFormatChanged(format);
	}

	if (!_desktopGump) {
		_desktopGump = new DesktopGump(0, 0, width, height);
		_desktopGump->InitGump(0);
		_desktopGump->MakeFocus();
	} else {
		_desktopGump->setDims(Common::Rect32(0, 0, width, height));
		_desktopGump->RenderSurfaceChanged();
	}

	paint();

	return Common::kNoError;
}

void Ultima8Engine::handleEvent(const Common::Event &event) {
	// Handle the fact that we can get 2 modals stacking.
	// We want the focussed one preferably.
	Gump *modal = dynamic_cast<ModalGump *>(_desktopGump->GetFocusChild());
	if (!modal)
		modal = _desktopGump->FindGump<ModalGump>();
	if (modal) {
		_avatarMoverProcess->resetMovementFlags();
	}

	Common::Keymapper *const keymapper = _eventMan->getKeymapper();
	keymapper->setEnabledKeymapType(modal ? Common::Keymap::kKeymapTypeGui : Common::Keymap::kKeymapTypeGame);

	switch (event.type) {
	case Common::EVENT_KEYDOWN:
		if (modal) {
			// Paste from Clip-Board on Ctrl-V - Note this should be a flag of some sort
			if (event.kbd.keycode == Common::KEYCODE_v && (event.kbd.flags & Common::KBD_CTRL)) {
				if (!g_system->hasTextInClipboard())
					return;

				Common::String text = g_system->getTextFromClipboard();

				// Only read the first line of text
				while (!text.empty() && text.firstChar() >= ' ')
					modal->OnTextInput(text.firstChar());

				return;
			}

			if (event.kbd.ascii >= ' ' &&
				event.kbd.ascii <= 255 &&
				!(event.kbd.ascii >= 0x7F && // control chars
				  event.kbd.ascii <= 0x9F)) {
				modal->OnTextInput(event.kbd.ascii);
			}

			modal->OnKeyDown(event.kbd.keycode, event.kbd.flags);
		}
		break;
	case Common::EVENT_KEYUP:
		if (modal) {
			modal->OnKeyUp(event.kbd.keycode);
		}
		break;

	case Common::EVENT_MOUSEMOVE:
		_mouse->setMouseCoords(event.mouse.x, event.mouse.y);
		break;

	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_MBUTTONDOWN:
	case Common::EVENT_RBUTTONDOWN: {
		Mouse::MouseButton button = Mouse::BUTTON_LEFT;
		if (event.type == Common::EVENT_RBUTTONDOWN)
			button = Mouse::BUTTON_RIGHT;
		else if (event.type == Common::EVENT_MBUTTONDOWN)
			button = Mouse::BUTTON_MIDDLE;

		_mouse->setMouseCoords(event.mouse.x, event.mouse.y);
		_mouse->buttonDown(button);
		break;
	}

	case Common::EVENT_LBUTTONUP:
	case Common::EVENT_MBUTTONUP:
	case Common::EVENT_RBUTTONUP: {
		Mouse::MouseButton button = Mouse::BUTTON_LEFT;
		if (event.type == Common::EVENT_RBUTTONUP)
			button = Mouse::BUTTON_RIGHT;
		else if (event.type == Common::EVENT_MBUTTONUP)
			button = Mouse::BUTTON_MIDDLE;

		_mouse->setMouseCoords(event.mouse.x, event.mouse.y);
		_mouse->buttonUp(button);
		break;
	}

	case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
		handleActionDown((KeybindingAction)event.customType);
		break;

	case Common::EVENT_CUSTOM_ENGINE_ACTION_END:
		handleActionUp((KeybindingAction)event.customType);
		break;

	case Common::EVENT_QUIT:
	case Common::EVENT_RETURN_TO_LAUNCHER:
		_isRunning = false;
		break;

	default:
		break;
	}
}

void Ultima8Engine::handleDelayedEvents() {
	//uint32 now = g_system->getMillis();

	_mouse->handleDelayedEvents();
}

bool Ultima8Engine::closeInventoryPanels() {
	Gump *desktop = getDesktopGump();
	if (!desktop)
		return false;

	InventoryGridGump *grid =
		dynamic_cast<InventoryGridGump *>(desktop->FindGump<InventoryGridGump>());
	SlideoutPaperdollGump *pd =
		dynamic_cast<SlideoutPaperdollGump *>(desktop->FindGump<SlideoutPaperdollGump>());

	// Slide both back out (each self-closes when fully off screen). Allowed even
	// in stasis. Returns whether anything was open.
	if (grid)
		grid->startClose();
	if (pd)
		pd->startClose();
	return grid || pd;
}

void Ultima8Engine::toggleInventoryPanels() {
	// If either panel is open, close both.
	if (closeInventoryPanels())
		return;

	if (isAvatarInStasis())
		return;

	// Open both via the same usecode "use" path the vanilla 'i'/'z' use; the
	// branch in Item::openGump builds the slide-out subclasses.
	MainActor *av = getMainActor();
	if (!av)
		return;
	Item *backpack = getItem(av->getEquip(ShapeInfo::SE_BACKPACK));
	if (backpack)
		backpack->callUsecodeEvent_use();
	av->callUsecodeEvent_use();
}

void Ultima8Engine::handleActionDown(KeybindingAction action) {
	if (!isAvatarInStasis() && QuickAvatarMoverProcess::isEnabled()) {
		QuickAvatarMoverProcess *moverProcess = QuickAvatarMoverProcess::get_instance();
		if (moverProcess && moverProcess->onActionDown(action)) {
			return;
		}
	}

	if (!isAvatarInStasis()) {
		if (_avatarMoverProcess && _avatarMoverProcess->onActionDown(action)) {
			moveKeyEvent();
			return;
		}
	}

	switch (action) {
	case ACTION_QUICKSAVE:
		if (canSaveGameStateCurrently()) {
			Common::Error result = saveGameState(1, "QuickSave");
			if (result.getCode() != Common::kNoError) {
				GUIErrorMessageFormat("Saving game failed: %s\n", result.getDesc().c_str());
			}
		} else {
			Mouse::get_instance()->flashCrossCursor();
		}
		break;
	case ACTION_SAVE:
		saveGameDialog();
		break;
	case ACTION_LOAD:
		loadGameDialog();
		break;
	case ACTION_BEDROLL:
		if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			av->useInventoryItem(534);
		}
		break;
	case ACTION_COMBAT:
		if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			if (GAME_IS_U8) {
				// Held combat (U8): drawing the weapon while the key is down
				// puts the avatar in combat so left-click attacks (handled in
				// GameMapGump); releasing (handleActionUp) sheathes again.
				if (av && !av->isInCombat())
					av->setInCombat(0);
				GameMapGump::Set_clickToAttack(true);
			} else {
				// Crusader keeps the original toggle.
				av->toggleInCombat();
			}
		}
		break;
	case ACTION_BACKPACK:
		if (_diabloInventory) {
			toggleInventoryPanels();
		} else if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			Item *backpack = getItem(av->getEquip(ShapeInfo::SE_BACKPACK));
			if (backpack)
				backpack->callUsecodeEvent_use();
		}
		break;
	case ACTION_KEYRING:
		if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			av->useInventoryItem(79);
		}
		break;
	case ACTION_AUTOMAP:
		ensureMiniMapGump();
		GameMapGump::toggleAutomap();
		break;
	case ACTION_MINIMAP: {
		Gump *desktop = getDesktopGump();
		Gump *mmg = desktop->FindGump<MiniMapGump>();
		if (mmg && _miniMapAutoHidden) {
			// the always-recording one made by ensureMiniMapGump: just show it
			_miniMapAutoHidden = false;
			mmg->UnhideGump();
		} else if (!mmg) {
			mmg = new MiniMapGump(4, 4);
			mmg->InitGump(0);
			mmg->setRelativePosition(Gump::TOP_LEFT, 4, 4);
		} else if (mmg->IsHidden()) {
			mmg->UnhideGump();
		} else {
			mmg->HideGump();
		}
	} break;
	case ACTION_RECALL:
		if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			av->useInventoryItem(833);
		}
		break;
	case ACTION_INVENTORY:
		if (_diabloInventory) {
			toggleInventoryPanels();
		} else if (!isAvatarInStasis()) {
			MainActor *av = getMainActor();
			av->callUsecodeEvent_use();
		}
		break;
	case ACTION_NEXT_WEAPON:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->nextWeapon();
		}
		break;
	case ACTION_NEXT_INVENTORY:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->nextInvItem();
		}
		break;
	case ACTION_USE_INVENTORY:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			ObjId activeitemid = av->getActiveInvItem();
			if (activeitemid) {
				Item *item = getItem(activeitemid);
				if (item) {
					av->useInventoryItem(item);
				}
			}
		}
		break;
	case ACTION_USE_MEDIKIT:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->useInventoryItem(0x351);
		}
		break;
	case ACTION_USE_ENERGYCUBE:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->useInventoryItem(0x582);
		}
		break;
	case ACTION_SELECT_ITEMS:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			// Clear this flag on selection to match original behavior.
			setCrusaderTeleporting(false);

			ItemSelectionProcess *proc = ItemSelectionProcess::get_instance();
			if (proc)
				proc->selectNextItem(false);
		}
		break;
	case ACTION_DETONATE_BOMB:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->detonateBomb();
		}
		break;
	case ACTION_DROP_WEAPON:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			MainActor *av = getMainActor();
			av->dropWeapon();
		}
		break;
	case ACTION_USE_SELECTION:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			ItemSelectionProcess *proc = ItemSelectionProcess::get_instance();
			if (proc)
				proc->useSelectedItem();
		}
		break;
	case ACTION_GRAB_ITEMS:
		if (!isAvatarInStasis() && isAvatarControlled()) {
			// Clear this flag on selection to match original behavior.
			setCrusaderTeleporting(false);

			ItemSelectionProcess *proc = ItemSelectionProcess::get_instance();
			if (proc)
				proc->selectNextItem(true);
		}
		break;
	case ACTION_MENU:
		// In Crusader escape is also used to stop controlling another NPC
		if (_world && _world->getControlledNPCNum() != kMainActorId) {
			_world->setControlledNPCNum(kMainActorId);
		} else if (isCruStasis()) {
			moveKeyEvent();
		} else {
			Gump *gump = getDesktopGump()->FindGump<ModalGump>();
			if (gump) {
				// ensure any modal gump gets the message to close before we open the menu.
				gump->Close();
			} else {
				MenuGump::showMenu();
			}
		}
		break;
	case ACTION_CLOSE_GUMPS:
		getDesktopGump()->CloseItemDependents();
		break;
	case ACTION_CAMERA_AVATAR:
		if (!isCruStasis()) {
			Actor *actor = getControlledActor();
			if (actor) {
				Point3 pt = actor->getCentre();
				if (pt.x > 0 || pt.y > 0)
					CameraProcess::SetCameraProcess(new CameraProcess(pt));
			}
		}
		break;
	case ACTION_HIGHLIGHT_ITEMS:
		GameMapGump::Set_highlightItems(true);
		break;
	case ACTION_TOGGLE_FPS:
		setFpsDisplay(!_fpsDisplay);
		break;
	case ACTION_TOGGLE_INBETWEENS:
		InbetweenFrames::setEnabled(!InbetweenFrames::isSwitchedOn());
		ConfMan.setBool("inbetweens", InbetweenFrames::isSwitchedOn());
		break;
	case ACTION_TOGGLE_SPRITE_OVERRIDES:
		SpriteOverrides::setEnabled(!SpriteOverrides::isSwitchedOn());
		ConfMan.setBool("spriteoverrides", SpriteOverrides::isSwitchedOn());
		break;
	case ACTION_CLICK_TO_MOVE:
		GameMapGump::Set_clickToMove(true);
		break;
	case ACTION_CLICK_TO_CAST:
		GameMapGump::Set_clickToCast(true);
		break;
	case ACTION_DEC_SORT_ORDER:
		if (_gameMapGump)
			_gameMapGump->IncSortOrder(-1);
		break;
	case ACTION_INC_SORT_ORDER:
		if (_gameMapGump)
			_gameMapGump->IncSortOrder(1);
		break;
	case ACTION_FRAME_BY_FRAME:
		if (_kernel) {
			bool fbf = !_kernel->isFrameByFrame();
			_kernel->setFrameByFrame(fbf);
			if (fbf)
				_kernel->pause();
			else
				_kernel->unpause();
		}
		break;
	case ACTION_ADVANCE_FRAME:
		if (_kernel) {
			if (_kernel->isFrameByFrame())
				_kernel->unpause();
		}
		break;
	case ACTION_SHAPE_VIEWER:
		ShapeViewerGump::U8ShapeViewer();
		break;
	case ACTION_TOGGLE_TOUCHING:
		_showTouching = !_showTouching;
		break;
	case ACTION_TOGGLE_PAINT:
		_showEditorItems = !_showEditorItems;
		break;
	case ACTION_TOGGLE_STASIS:
		_avatarInStasis = !_avatarInStasis;
		break;
	case ACTION_CLIPPING:
		if (areCheatsEnabled()) {
			QuickAvatarMoverProcess::toggleClipping();
		}
		break;

	case ACTION_SPELL_GALLERY: {
		Gump *desktop = getDesktopGump();
		Gump *g = desktop ? desktop->FindGump<SpellGalleryGump>() : nullptr;
		if (g) {
			g->Close();
		} else if (!isAvatarInStasis()) {
			SpellGalleryGump *sg = new SpellGalleryGump();
			sg->InitGump(0);
		}
		break;
	}

	case ACTION_SPELL_F1: case ACTION_SPELL_F2: case ACTION_SPELL_F3:
	case ACTION_SPELL_F4: case ACTION_SPELL_F5: case ACTION_SPELL_F6:
	case ACTION_SPELL_F7: case ACTION_SPELL_F8: case ACTION_SPELL_F9:
	case ACTION_SPELL_F10: case ACTION_SPELL_F11: case ACTION_SPELL_F12: {
		int fkey = action - ACTION_SPELL_F1;
		Gump *desktop = getDesktopGump();
		SpellGalleryGump *gallery = desktop ?
			dynamic_cast<SpellGalleryGump *>(desktop->FindGump<SpellGalleryGump>()) : nullptr;
		if (gallery && gallery->selectedSpell() >= 0) {
			// Gallery open with a spell selected: (re)assign this hotkey.
			assignNecroHotkey(fkey, gallery->selectedSpell());
		} else {
			// Otherwise make this hotkey's spell the current one ('x' + click casts it).
			int spell = necroHotkeySpell(fkey);
			if (spell >= 0 && spell < g_numNecroSpells)
				setCurrentSpell(spell);
		}
		break;
	}
	default:
		break;
	}
}

void Ultima8Engine::handleActionUp(KeybindingAction action) {
	if (QuickAvatarMoverProcess::isEnabled()) {
		QuickAvatarMoverProcess *moverProcess = QuickAvatarMoverProcess::get_instance();
		if (moverProcess && moverProcess->onActionUp(action)) {
			return;
		}
	}

	if (_avatarMoverProcess && _avatarMoverProcess->onActionUp(action)) {
		moveKeyEvent();
		return;
	}

	switch (action) {
	case ACTION_HIGHLIGHT_ITEMS:
		GameMapGump::Set_highlightItems(false);
		break;
	case ACTION_CLICK_TO_MOVE:
		GameMapGump::Set_clickToMove(false);
		break;
	case ACTION_CLICK_TO_CAST:
		GameMapGump::Set_clickToCast(false);
		break;
	case ACTION_COMBAT:
		// Releasing the held combat key (U8) ends click-to-attack and
		// sheathes (a running swing loop sees !isInCombat and stops).
		if (GAME_IS_U8) {
			GameMapGump::Set_clickToAttack(false);
			if (!isAvatarInStasis()) {
				MainActor *av = getMainActor();
				if (av && av->isInCombat())
					av->clearInCombat();
			}
		}
		break;
	default:
		break;
	}
}

void Ultima8Engine::writeSaveInfo(Common::WriteStream *ws) {
	TimeDate timeInfo;
	g_system->getTimeAndDate(timeInfo);

	ws->writeUint16LE(static_cast<uint16>(timeInfo.tm_year + 1900));
	ws->writeByte(static_cast<uint8>(timeInfo.tm_mon + 1));
	ws->writeByte(static_cast<uint8>(timeInfo.tm_mday));
	ws->writeByte(static_cast<uint8>(timeInfo.tm_hour));
	ws->writeByte(static_cast<uint8>(timeInfo.tm_min));
	ws->writeByte(static_cast<uint8>(timeInfo.tm_sec));
	ws->writeUint32LE(_saveCount);
	ws->writeUint32LE(getGameTimeInSeconds());

	uint8 c = (_hasCheated ? 1 : 0);
	ws->writeByte(c);

	// write _game-specific info
	_game->writeSaveInfo(ws);
}

bool Ultima8Engine::canSaveGameStateCurrently(Common::U32String *msg) {
	// Can't save when avatar in stasis during cutscenes
	if (_avatarInStasis || _cruStasis)
		return false;

	// Check for gumps that prevent saving
	if (_desktopGump->FindGump(&HasPreventSaveFlag, true))
	{
		return false;
	}

	// Check for processes that prevent saving
	if (!_kernel->canSave()) {
		return false;
	}

	// Don't allow saving when avatar is dead.
	MainActor *av = getMainActor();
	if (!av || av->hasActorFlags(Actor::ACT_DEAD))
		return false;

	return true;
}

Common::Error Ultima8Engine::loadGameState(int slot) {
	Common::Error result = Engine::loadGameState(slot);
	if (result.getCode() == Common::kNoError)
		ConfMan.setInt("lastSave", slot);
	else
		ConfMan.setInt("lastSave", -1);

	ConfMan.flushToDisk();

	return result;
}

Common::Error Ultima8Engine::saveGameState(int slot, const Common::String &desc, bool isAutosave) {
	Common::Error result = Engine::saveGameState(slot, desc, isAutosave);

	if (!isAutosave) {
		if (result.getCode() == Common::kNoError)
			ConfMan.setInt("lastSave", slot);
		else
			ConfMan.setInt("lastSave", -1);
	}

	ConfMan.flushToDisk();

	return result;
}

Common::Error Ultima8Engine::saveGameStream(Common::WriteStream *stream, bool isAutosave) {
	// Hack - don't save mouse over status for gumps
	Gump *gump = _mouse->getMouseOverGump();
	if (gump)
		gump->onMouseLeft();

	Gump *modalGump = _desktopGump->FindGump<ModalGump>();
	if (modalGump)
		modalGump->HideGump();

	_mouse->pushMouseCursor(Mouse::MOUSE_WAIT);

	// Redraw to indicate busy and for save thumbnail
	paint();

	if (modalGump)
		modalGump->UnhideGump();

	_saveCount++;

	SavegameWriter *sgw = new SavegameWriter(stream);
	Common::MemoryWriteStreamDynamic buf(DisposeAfterUse::YES);

	_gameInfo->save(&buf);
	sgw->writeFile("GAME", &buf);
	buf.seek(0);

	writeSaveInfo(&buf);
	sgw->writeFile("INFO", &buf);
	buf.seek(0);

	_kernel->save(&buf);
	sgw->writeFile("KERNEL", &buf);
	buf.seek(0);

	_objectManager->save(&buf);
	sgw->writeFile("OBJECTS", &buf);
	buf.seek(0);

	_world->save(&buf);
	sgw->writeFile("WORLD", &buf);
	buf.seek(0);

	_world->saveMaps(&buf);
	sgw->writeFile("MAPS", &buf);
	buf.seek(0);

	_world->getCurrentMap()->save(&buf);
	sgw->writeFile("CURRENTMAP", &buf);
	buf.seek(0);

	_ucMachine->saveStrings(&buf);
	sgw->writeFile("UCSTRINGS", &buf);
	buf.seek(0);

	_ucMachine->saveGlobals(&buf);
	sgw->writeFile("UCGLOBALS", &buf);
	buf.seek(0);

	_ucMachine->saveLists(&buf);
	sgw->writeFile("UCLISTS", &buf);
	buf.seek(0);

	save(&buf);
	sgw->writeFile("APP", &buf);
	buf.seek(0);

	saveDungeon(&buf);
	sgw->writeFile("DUNGEON", &buf);
	buf.seek(0);

	sgw->finish();

	delete sgw;

	// Restore mouse over
	if (gump) gump->onMouseOver();

	debug(1, "Done");

	_mouse->popMouseCursor();

	return Common::kNoError;
}

void Ultima8Engine::resetEngine() {
	debug(1, "-- Resetting Engine --");

	// kill music
	if (_audioMixer) _audioMixer->reset();

	// now, reset everything (order matters)
	_world->reset();
	_ucMachine->reset();

	// This process will be cleared by kernel reset.
	_avatarMoverProcess = nullptr;

	// ObjectManager, Kernel have to be last, because they kill
	// all processes/objects
	_objectManager->reset();
	_kernel->reset();
	_paletteManager->resetTransforms();

	// Reset thet gumps
	_desktopGump = nullptr;
	_gameMapGump = nullptr;
	_inverterGump = nullptr;

	// reset mouse cursor
	_mouse->popAllCursors();
	_mouse->pushMouseCursor(Mouse::MOUSE_NORMAL);

	_timeOffset = -(int32)Kernel::get_instance()->getFrameNum();
	_inversion = 0;
	_saveCount = 0;
	_hasCheated = false;

	debug(1, "-- Engine Reset --");
}

void Ultima8Engine::setupCoreGumps() {
	debug(1, "Setting up core game gumps...");

	Common::Rect32 dims = _screen->getSurfaceDims();

	debug(1, "Creating Desktop...");
	_desktopGump = new DesktopGump(0, 0, dims.width(), dims.height());
	_desktopGump->InitGump(0);
	_desktopGump->MakeFocus();

	ConfMan.registerDefault("fadedModal", true);
	bool faded_modal = ConfMan.getBool("fadedModal");
	DesktopGump::SetFadedModal(faded_modal);

	if (GAME_IS_U8) {
		debug(1, "Creating Inverter...");
		_inverterGump = new InverterGump(0, 0, dims.width(), dims.height());
		_inverterGump->InitGump(0);
	}
	debug(1, "Creating GameMapGump...");
	_gameMapGump = new GameMapGump(0, 0, dims.width(), dims.height());
	_gameMapGump->InitGump(0);

	// TODO: clean this up
	if (GAME_IS_U8) {
		assert(_desktopGump->getObjId() == 256);
		assert(_inverterGump->getObjId() == 257);
		assert(_gameMapGump->getObjId() == 258);
	}

	for (uint16 i = 259; i < 384; ++i)
		_objectManager->reserveObjId(i);
}

bool Ultima8Engine::newGame(int saveSlot) {
	debug(1, "Starting New Game (slot %d)... ", saveSlot);

	resetEngine();

	setupCoreGumps();

	if (!_game->startGame())
		return false;

	debug(1, "Create Camera...");
	CameraProcess::SetCameraProcess(new CameraProcess(kMainActorId));

	debug(1, "Create persistent Processes...");
	if (GAME_IS_U8)
		_avatarMoverProcess = new U8AvatarMoverProcess();
	else
		_avatarMoverProcess = new CruAvatarMoverProcess();
	_kernel->addProcess(_avatarMoverProcess);

	if (GAME_IS_U8)
		_kernel->addProcess(new HealProcess());

	_kernel->addProcess(new SchedulerProcess());

	if (_audioMixer) _audioMixer->createProcesses();

	//	av->teleport(40, 16240, 15240, 64); // central Tenebrae
	//	av->teleport(3, 11391, 1727, 64); // docks, near gate
	//	av->teleport(39, 16240, 15240, 64); // West Tenebrae
	//	av->teleport(41, 12000, 15000, 64); // East Tenebrae
	//	av->teleport(8, 14462, 15178, 48); // before entrance to Mythran's house
	//	av->teleport(40, 13102,9474,48); // entrance to Mordea's throne room
	//	av->teleport(54, 14783,5959,8); // shrine of the Ancient Ones; Hanoi
	//	av->teleport(5, 5104,22464,48); // East road (tenebrae end)

	if (GAME_IS_CRUSADER) {
		_kernel->addProcess(new TargetReticleProcess());
		_kernel->addProcess(new ItemSelectionProcess());
		_kernel->addProcess(new CrosshairProcess());
		_kernel->addProcess(new CycleProcess());
		_kernel->addProcess(new SnapProcess());
	}

	_game->startInitialUsecode(saveSlot);

	if (saveSlot == -1)
		ConfMan.setInt("lastSave", -1);

	return true;
}

void Ultima8Engine::syncSoundSettings() {
	Engine::syncSoundSettings();

	// Update music volume
	AudioMixer *audioMixer = AudioMixer::get_instance();
	MidiPlayer *midiPlayer = audioMixer ? audioMixer->getMidiPlayer() : nullptr;
	if (midiPlayer)
		midiPlayer->syncSoundSettings();
}

void Ultima8Engine::applyGameSettings() {
	Engine::applyGameSettings();

	bool fontOverride = ConfMan.getBool("font_override");
	bool fontAntialiasing = ConfMan.getBool("font_antialiasing");

	if (_fontOverride != fontOverride || _fontAntialiasing != fontAntialiasing) {
		_fontOverride = fontOverride;
		_fontAntialiasing = fontAntialiasing;

		_fontManager->resetGameFonts();

		// TODO: assign names to these fontnumbers somehow
		_fontManager->loadTTFont(0, "Vera.ttf", 18, 0xFFFFFF, 0);
		_fontManager->loadTTFont(1, "VeraBd.ttf", 12, 0xFFFFFF, 0);
		// GameWidget's version number information:
		_fontManager->loadTTFont(2, "Vera.ttf", 8, 0xA0A0A0, 0);
	}

	_gameData->setupFontOverrides();

	_frameSkip = ConfMan.getBool("frameSkip");
	_frameLimit = ConfMan.getBool("frameLimit");
	_interpolate = ConfMan.getBool("interpolate");
	InbetweenFrames::setEnabled(ConfMan.getBool("inbetweens"));
	SpriteOverrides::setEnabled(ConfMan.getBool("spriteoverrides"));
	_cheatsEnabled = ConfMan.getBool("cheat");

	// Sim-rate multiplier (U8 only). Doubling it runs the simulation at 60fps:
	// the sim-frame interval (_animationRate, in 3000/sec fast-ticks) is halved
	// and the kernel's game-frame length is scaled so getFrameNum() and every
	// frame-based timer stay defined in 30fps frames. Crusader is unaffected.
	// Read once here (before gameplay processes are created in newGame()).
	_simRateMul = (GAME_IS_U8 && ConfMan.getBool("ultima8_60fps")) ? 2 : 1;
	_animationRate = 100 / _simRateMul;
	if (_kernel)
		_kernel->setGameFrameTicks(Kernel::TICKS_PER_FRAME * _simRateMul);
}

void Ultima8Engine::openConfigDialog() {
	GUI::ConfigDialog dlg;
	dlg.runModal();

	g_system->applyBackendSettings();
	applyGameSettings();
	syncSoundSettings();
}

Common::Error Ultima8Engine::loadGameStream(Common::SeekableReadStream *stream) {
	SavegameReader *sg = new SavegameReader(stream);
	SavegameReader::State state = sg->isValid();
	if (state == SavegameReader::SAVE_CORRUPT) {
		delete sg;
		return Common::Error(Common::kReadingFailed, "Invalid or corrupt savegame");
	}

	if (state != SavegameReader::SAVE_VALID) {
		delete sg;
		return Common::Error(Common::kReadingFailed, "Unsupported savegame version");
	}

	_mouse->pushMouseCursor(Mouse::MOUSE_WAIT);

	// Redraw to indicate busy
	paint();

	Common::SeekableReadStream *ds;
	GameInfo saveinfo;
	ds = sg->getDataSource("GAME");
	uint32 version = sg->getVersion();
	bool ok = saveinfo.load(ds, version);

	if (!ok) {
		delete sg;
		return Common::Error(Common::kReadingFailed, "Invalid or corrupt savegame: missing GameInfo");
	}

	if (!_gameInfo->match(saveinfo, true)) {
		Common::String message = "Game mismatch\n";
		message += "Running _game: " + _gameInfo->getPrintDetails()  + "\n";
		message += "Savegame    : " + saveinfo.getPrintDetails();

#ifdef DEBUG
		ConfMan.registerDefault("ignore_savegame_mismatch", true);
		bool ignore = ConfMan.getBool("ignore_savegame_mismatch");

		if (!ignore) {
			error("%s", message.c_str());
		}
		debug(1, "%s", message.c_str());
#else
		delete sg;
		return Common::Error(Common::kReadingFailed, message);
#endif
	}

	resetEngine();

	setupCoreGumps();

	// and load everything back (order matters)
	// for each entry, check that we read exactly the number of bytes
	// expected - anything else suggests a corrupt save (or a bug)
	bool totalok = true;

	Common::String message;

	// UCSTRINGS, UCGLOBALS, UCLISTS don't depend on anything else,
	// so load these first
	ds = sg->getDataSource("UCSTRINGS");
	ok = _ucMachine->loadStrings(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "UCSTRINGS: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "UCSTRINGS: failed\n";
	delete ds;

	ds = sg->getDataSource("UCGLOBALS");
	ok = _ucMachine->loadGlobals(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "UCGLOBALS: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "UCGLOBALS: failed\n";
	delete ds;

	ds = sg->getDataSource("UCLISTS");
	ok = _ucMachine->loadLists(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "UCLISTS: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "UCLISTS: failed\n";
	delete ds;

	// KERNEL must be before OBJECTS, for the egghatcher
	// KERNEL must be before APP, for the _avatarMoverProcess
	ds = sg->getDataSource("KERNEL");
	ok = _kernel->load(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "KERNEL: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "KERNEL: failed\n";
	delete ds;

	ds = sg->getDataSource("APP");
	ok = load(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "APP: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "APP: failed\n";
	delete ds;

	// WORLD must be before OBJECTS, for the egghatcher
	ds = sg->getDataSource("WORLD");
	ok = _world->load(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "WORLD: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "WORLD: failed\n";
	delete ds;

	ds = sg->getDataSource("CURRENTMAP");
	ok = _world->getCurrentMap()->load(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "CURRENTMAP: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "CURRENTMAP: failed\n";
	delete ds;

	ds = sg->getDataSource("OBJECTS");
	ok = _objectManager->load(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "OBJECTS: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "OBJECTS: failed\n";
	delete ds;

	ds = sg->getDataSource("MAPS");
	ok = _world->loadMaps(ds, version);
	ok &= (ds->pos() == ds->size() && !ds->eos());
	totalok &= ok;
	debug(1, "MAPS: %s", (ok ? "ok" : "failed"));
	if (!ok) message += "MAPS: failed\n";
	delete ds;

	// The cave dungeon (absent in older saves: not in the dungeon)
	ds = sg->hasDataSource("DUNGEON") ? sg->getDataSource("DUNGEON") : nullptr;
	loadDungeon(ds, version);
	delete ds;

	// Reset mouse cursor
	_mouse->popAllCursors();
	_mouse->pushMouseCursor(Mouse::MOUSE_NORMAL);

	/*
	// In case of bugs, ensure persistent processes are around?
	if (!TargetReticleProcess::get_instance())
		_kernel->addProcess(new TargetReticleProcess());
	if (!ItemSelectionProcess::get_instance())
		_kernel->addProcess(new ItemSelectionProcess());
	if (!CrosshairProcess::get_instance())
		_kernel->addProcess(new CrosshairProcess());
	if (!CycleProcess::get_instance())
		_kernel->addProcess(new CycleProcess());
	if (!SnapProcess::get_instance())
		_kernel->addProcess(new SnapProcess());
	 */

	if (!totalok) {
		delete sg;
		return Common::Error(Common::kReadingFailed, message);
	}

	debug(1, "Done");

	delete sg;
	return Common::kNoError;
}

void Ultima8Engine::setError(Common::Error &error) {
	_lastError = error;
}

Gump *Ultima8Engine::getGump(uint16 gumpid) {
	return dynamic_cast<Gump *>(ObjectManager::get_instance()->
		getObject(gumpid));
}

void Ultima8Engine::addGump(Gump *gump) {
	// TODO: At some point, this will have to _properly_ choose to
	// which 'layer' to add the gump: inverted, scaled or neither.

	assert(_desktopGump);

	if (dynamic_cast<ShapeViewerGump *>(gump) || dynamic_cast<MiniMapGump *>(gump) ||
		dynamic_cast<MessageBoxGump *>(gump)// ||
		//(_fontOverrides && (dynamic_cast<BarkGump *>(gump) ||
		//                dynamic_cast<AskGump *>(gump)))
	) {
		_desktopGump->AddChild(gump);
	} else if (dynamic_cast<GameMapGump *>(gump)) {
		if (GAME_IS_U8)
			_inverterGump->AddChild(gump);
		else
			_desktopGump->AddChild(gump);
	} else if (dynamic_cast<InverterGump *>(gump)) {
		_desktopGump->AddChild(gump);
	} else if (dynamic_cast<DesktopGump *>(gump)) {
	} else {
		_desktopGump->AddChild(gump);
	}
}

bool Ultima8Engine::isAvatarControlled() const {
	return (_world && _world->getControlledNPCNum() == kMainActorId);
}

uint32 Ultima8Engine::getGameTimeInSeconds() {
	// 1 second per every 30 frames
	return (Kernel::get_instance()->getFrameNum() + _timeOffset) / Kernel::FRAMES_PER_SECOND; // constant!
}

void Ultima8Engine::moveKeyEvent() {
	_moveKeyFrame = Kernel::get_instance()->getFrameNum();
}

bool Ultima8Engine::moveKeyDownRecently() {
	uint32 nowframe = Kernel::get_instance()->getFrameNum();
	return (nowframe - _moveKeyFrame) < 2 * Kernel::FRAMES_PER_SECOND;
}

void Ultima8Engine::save(Common::WriteStream *ws) {
	uint8 s = (_avatarInStasis ? 1 : 0);
	ws->writeByte(s);

	if (GAME_IS_CRUSADER) {
		uint8 f = (_crusaderTeleporting ? 1 : 0);
		ws->writeByte(f);
	}

	int32 absoluteTime = Kernel::get_instance()->getFrameNum() + _timeOffset;
	ws->writeUint32LE(static_cast<uint32>(absoluteTime));
	ws->writeUint16LE(_avatarMoverProcess->getPid());

	PaletteManager::get_instance()->saveTransforms(*ws);

	ws->writeUint16LE(static_cast<uint16>(_inversion));

	ws->writeUint32LE(_saveCount);

	uint8 c = (_hasCheated ? 1 : 0);
	ws->writeByte(c);

	// Necromancy spell book (learned set + F-key assignments). Save version >= 7.
	ws->writeUint32LE(_learnedNecro);
	for (int i = 0; i < 12; ++i)
		ws->writeByte((uint8)_necroHotkeys[i]);
}

bool Ultima8Engine::load(Common::ReadStream *rs, uint32 version) {
	_avatarInStasis = (rs->readByte() != 0);

	if (GAME_IS_CRUSADER) {
		_crusaderTeleporting = (rs->readByte() != 0);
		_cruStasis = false;
	}

	// no gump should be moused over after load
	_mouse->resetMouseOverGump();

	int32 absoluteTime = static_cast<int32>(rs->readUint32LE());
	_timeOffset = absoluteTime - Kernel::get_instance()->getFrameNum();

	uint16 amppid = rs->readUint16LE();
	_avatarMoverProcess = dynamic_cast<AvatarMoverProcess *>(Kernel::get_instance()->getProcess(amppid));

	if (!PaletteManager::get_instance()->loadTransforms(*rs))
		return false;

	_inversion = rs->readUint16LE();

	_saveCount = rs->readUint32LE();

	_hasCheated = (rs->readByte() != 0);

	// Necromancy spell book -- only present in save version >= 7. Older saves
	// keep the constructor defaults (nothing learned, no hotkeys).
	if (version >= 7) {
		_learnedNecro = rs->readUint32LE();
		for (int i = 0; i < 12; ++i)
			_necroHotkeys[i] = (int8)rs->readByte();
	}

	// Integrity checks
	if (!_avatarMoverProcess) {
		warning("No AvatarMoverProcess.  Corrupt savegame?");
		return false;
	}
	if (_saveCount > 1024*1024) {
		warning("Improbable savecount %d.  Corrupt savegame?", _saveCount);
		return false;
	}

	return true;
}

//
// Intrinsics
//

uint32 Ultima8Engine::I_avatarCanCheat(const uint8 * /*args*/,
									   unsigned int /*argsize*/) {
	return Ultima8Engine::get_instance()->areCheatsEnabled() ? 1 : 0;
}


uint32 Ultima8Engine::I_makeAvatarACheater(const uint8 * /*args*/,
										   unsigned int /*argsize*/) {
	Ultima8Engine::get_instance()->makeCheater();
	return 0;
}

uint32 Ultima8Engine::I_getCurrentTimerTick(const uint8 * /*args*/,
											unsigned int /*argsize*/) {
	// number of ticks of a 60Hz timer, with the default animrate of 30Hz
	return Kernel::get_instance()->getTickNum();
}

uint32 Ultima8Engine::I_setAvatarInStasis(const uint8 *args, unsigned int argsize) {
	ARG_SINT16(stasis);
	Ultima8Engine *eng = get_instance();
	eng->setAvatarInStasis(stasis != 0);
	if (stasis) {
		// Was it a spell's effect script that froze the Avatar?
		const UCProcess *p = dynamic_cast<const UCProcess *>(Kernel::get_instance()->getRunningProcess());
		if (p)
			for (int i = 0; i < g_numNecroSpells; i++)
				if (g_necroSpells[i]._effectClass == p->getClassId())
					eng->_stasisFromSpell = true;
		debugC(kDebugObject, "Avatar stasis on (by %s)", eng->_stasisFromSpell ? "spell" : "other");
	}
	return 0;
}

uint32 Ultima8Engine::I_getAvatarInStasis(const uint8 * /*args*/, unsigned int /*argsize*/) {
	if (get_instance()->_avatarInStasis)
		return 1;
	else
		return 0;
}

uint32 Ultima8Engine::I_setCruStasis(const uint8 *args, unsigned int argsize) {
	get_instance()->setCruStasis(true);
	return 0;
}

uint32 Ultima8Engine::I_clrCruStasis(const uint8 *args, unsigned int argsize) {
	get_instance()->setCruStasis(false);
	return 0;
}

uint32 Ultima8Engine::I_getTimeInGameHours(const uint8 * /*args*/,
										   unsigned int /*argsize*/) {
	// 900 seconds per _game hour
	return get_instance()->getGameTimeInSeconds() / 900;
}

uint32 Ultima8Engine::I_getCrusaderTeleporting(const uint8 * /*args*/,
											   unsigned int /*argsize*/) {
	return get_instance()->isCrusaderTeleporting() ? 1 : 0;
}

uint32 Ultima8Engine::I_setCrusaderTeleporting(const uint8 * /*args*/,
											   unsigned int /*argsize*/) {
	get_instance()->setCrusaderTeleporting(true);
	return 0;
}

uint32 Ultima8Engine::I_clrCrusaderTeleporting(const uint8 * /*args*/,
											   unsigned int /*argsize*/) {
	get_instance()->setCrusaderTeleporting(false);
	return 0;
}

uint32 Ultima8Engine::I_getTimeInMinutes(const uint8 * /*args*/,
										 unsigned int /*argsize*/) {
	// 60 seconds per minute
	return get_instance()->getGameTimeInSeconds() / 60;
}

uint32 Ultima8Engine::I_getTimeInSeconds(const uint8 * /*args*/,
										 unsigned int /*argsize*/) {
	return get_instance()->getGameTimeInSeconds();
}

uint32 Ultima8Engine::I_setTimeInGameHours(const uint8 *args,
										   unsigned int /*argsize*/) {
	ARG_UINT16(newhour);

	// 1 _game hour per every 27000 frames
	int32 absolute = newhour * 27000;
	get_instance()->_timeOffset = absolute - Kernel::get_instance()->getFrameNum();

	return 0;
}

uint32 Ultima8Engine::I_closeItemGumps(const uint8 *args, unsigned int /*argsize*/) {
	Ultima8Engine *g = Ultima8Engine::get_instance();
	g->getDesktopGump()->CloseItemDependents();

	return 0;
}

uint32 Ultima8Engine::I_moveKeyDownRecently(const uint8 *args, unsigned int /*argsize*/) {
	Ultima8Engine *g = Ultima8Engine::get_instance();
	return g->moveKeyDownRecently() ? 1 : 0;
}

Graphics::Screen *Ultima8Engine::getScreen() const {
	Graphics::Screen *scr = dynamic_cast<Graphics::Screen *>(_screen->getRawSurface());
	assert(scr);
	return scr;
}

void Ultima8Engine::showSplashScreen() {
	Image::PNGDecoder png;
	Common::File f;

	// Get splash _screen image
	if (!f.open("pentagram.png") || !png.loadStream(f))
		return;

	// Blit the splash image to the _screen
	Graphics::Screen *scr = Ultima8Engine::get_instance()->getScreen();
	const Graphics::Surface *srcSurface = png.getSurface();

	Common::Rect dest(0, 0, scr->w, scr->h);

	// Splash screen is expected to be 640x480.
	// If the window has a different aspect ratio or corrected aspect ratio,
	// then scale to appropriate size and center.
	frac_t aspectRatio = Common::Rational(scr->w, scr->h).toFrac();
	if (aspectRatio != Common::Rational(320, 240).toFrac() &&
		aspectRatio != Common::Rational(320, 200).toFrac()) {
		Common::Rational scaleFactorX(scr->w, srcSurface->w);
		Common::Rational scaleFactorY(scr->h, srcSurface->h);
		Common::Rational scale = scaleFactorX < scaleFactorY ? scaleFactorX : scaleFactorY;

		dest.setWidth((srcSurface->w * scale).toInt());
		dest.setHeight((srcSurface->h * scale).toInt());
		dest.moveTo((scr->w - dest.width()) / 2, (scr->h - dest.height()) / 2);
	}

	scr->blitFrom(*srcSurface, Common::Rect(0, 0, srcSurface->w, srcSurface->h), dest);
	scr->update();
	// Handle a single event to get the splash screen shown
	Common::Event event;
	pollEvent(event);
}

bool Ultima8Engine::pollEvent(Common::Event &event) {
	// This used to present the screen on a 50ms timer to pace the frame, but
	// that predates the render-snapshot loop: runGame() now calls paint() (and
	// thus screen->update()) every iteration. With vsync on, the extra present
	// added a second refresh-blocking wait per frame, capping the loop at ~30fps
	// and causing 60/30 judder. paint() is now the sole presenter, so the loop
	// holds a solid 60fps.
	return g_system->getEventManager()->pollEvent(event);
}

} // End of namespace Ultima8
} // End of namespace Ultima
