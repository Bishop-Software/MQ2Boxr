#include <fmt/format.h>

#include "boxr.h"

#include "boxr_util.h"

// Need to pace macro commands; the macro has to issue a /doevents between
// each command.
#define MACRO_COMMAND_DELAY "/timed 3 "

template <typename... T>
void boxrRunCommandf(fmt::format_string<T...> fmt, T&&... args) {
	auto command = fmt::vformat(fmt, fmt::make_format_args(args...));
	if (LOGGER.isDebugEnabled()) {
		DoCommandf(command.c_str());
		LOGGER.debug("Running Command: {}", command);
	} else {
		DoCommandf("/squelch %s", command.c_str());
	}
}

void MasterBoxControl::Pause() {
	auto box = GetBox();
	LOGGER.info("Pausing {}", box->GetName());
	box->Pause();
}

void MasterBoxControl::Unpause() {
	auto box = GetBox();
	LOGGER.info("Unpausing {}", box->GetName());
	box->Unpause();
}

void MasterBoxControl::Chase() {
	LOGGER.info("Setting \ayCHASE\ax mode");
	GetBox()->Chase();
}

void MasterBoxControl::Camp() {
	LOGGER.info("Setting \ayCAMP\ax mode");
	GetBox()->Camp();
}

void MasterBoxControl::Manual() {
	LOGGER.info("Setting \ayMANUAL\ax mode");
	GetBox()->Manual();
}

void MasterBoxControl::BurnNow() {
	LOGGER.info("Burn phase NOW!");
	GetBox()->BurnNow();
}

void MasterBoxControl::RaidAssistNum(int raidAssistNum) {
#if !defined(ROF2EMU) && !defined(UFEMU)
	LOGGER.info("Setting \a-tRaidAssistNum\ax to \at{}\ax (\at{}\ax)", raidAssistNum, GetRaidMainAssistName(raidAssistNum));
	LOGGER.debug("RaidAssist 1: {}", GetCharInfo()->raidData.MainAssistNames[0]);
	LOGGER.debug("RaidAssist 2: {}", GetCharInfo()->raidData.MainAssistNames[1]);
	LOGGER.debug("RaidAssist 3: {}", GetCharInfo()->raidData.MainAssistNames[2]);
	GetBox()->SetRaidAssistNum(raidAssistNum);
#endif
}

bool MasterBoxControl::IsPaused() {
	auto box = GetBox();
	try {
		LOGGER.debug("Checking if \aw{}\ax is paused by evaluating '\ay{}\ax'", box->GetName(), box->GetPauseQuery());
		return EvaluateBooleanMacroExpression(box->GetPauseQuery());
	} catch (std::runtime_error &e) {
		throw InvalidBoxConfigurationException(fmt::format("Unable to determine whether \aw{}\ax is paused: {}", box->GetName(), e.what()));
	}
}

std::string MasterBoxControl::Current() {
	return GetBox()->GetKey();
}

// Pausing doesn't stop MQ2Twist, so a bard would keep singing.
static BoxStep StopBardTwist() {
	return { BoxStep::Kind::Command, "/twist off", false, "${Me.Class.ShortName.Equal[BRD]}" };
}

// The parts every macro box has in common: detected by the macro's name, and
// paused with /mqp. The caller adds the remaining actions.
static BoxDefinition MacroBoxDefinition(std::string key, std::string name, std::string macroPrefix, bool stopTwistOnPause) {
	using Kind = BoxStep::Kind;

	BoxDefinition box;
	box.key = std::move(key);
	box.name = std::move(name);
	box.detection = { BoxDetection::Kind::MacroPrefix, std::move(macroPrefix) };
	box.pauseQuery = MACRO_PAUSED_QUERY;
	box.actions[BoxAction::Pause] = { { Kind::Command, "/mqp on" } };
	if (stopTwistOnPause) {
		box.actions[BoxAction::Pause].push_back(StopBardTwist());
	}
	box.actions[BoxAction::Unpause] = { { Kind::Command, "/mqp off" } };
	return box;
}

static BoxDefinition RGMercsDefinition() {
	using Kind = BoxStep::Kind;

	// No BurnNow: not supported.
	BoxDefinition rgmercs = MacroBoxDefinition("rgmercs", "rgmercs", "rgmercs", true);
	rgmercs.actions[BoxAction::Chase] = { { Kind::Command, "/rg chaseon" } };
	rgmercs.actions[BoxAction::Camp] = { { Kind::Command, "/rg camphard" } };
	rgmercs.actions[BoxAction::Manual] = {
		{ Kind::Command, "/rg chaseoff" },
		{ Kind::Command, "/rg campoff", true },
	};
	rgmercs.actions[BoxAction::RaidAssistNum] = {
		{ Kind::Command, "/rg AssistOutside 1" },
		{ Kind::Command, "/rg OutsideAssistList {name}", true },
	};
	return rgmercs;
}

static BoxDefinition KissAssistDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition kissassist = MacroBoxDefinition("kissassist", "KissAssist", "kiss", true);
	kissassist.actions[BoxAction::Chase] = { { Kind::Command, "/chaseon" } };
	kissassist.actions[BoxAction::Camp] = { { Kind::Command, "/camphere on" } };
	kissassist.actions[BoxAction::Manual] = {
		{ Kind::Command, "/chaseoff" },
		{ Kind::Command, "/camphere off ", true },
	};
	kissassist.actions[BoxAction::BurnNow] = { { Kind::Command, "/burn on doburn" } };
	kissassist.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/switchma {name} tank 1" } };
	return kissassist;
}

static BoxDefinition MuleAssistDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition muleassist = MacroBoxDefinition("muleassist", "MuleAssist", "muleassist", true);
	muleassist.actions[BoxAction::Chase] = { { Kind::Command, "/chaseon" } };
	muleassist.actions[BoxAction::Camp] = { { Kind::Command, "/camphere on" } };
	muleassist.actions[BoxAction::Manual] = {
		{ Kind::Command, "/chaseoff" },
		{ Kind::Command, "/camphere off ", true },
	};
	muleassist.actions[BoxAction::BurnNow] = { { Kind::Command, "/burn" } };
	muleassist.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/changema {name}" } };
	return muleassist;
}

static BoxDefinition AlsoKissAssistDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition alsokissassist = MacroBoxDefinition("alsokissassist", "AlsoKissAssist", "alsokissassist", true);
	alsokissassist.detection.kind = BoxDetection::Kind::MacroContains;
	alsokissassist.actions[BoxAction::Chase] = { { Kind::Command, "/chaseon" } };
	alsokissassist.actions[BoxAction::Camp] = { { Kind::Command, "/camphere on" } };
	alsokissassist.actions[BoxAction::Manual] = {
		{ Kind::Command, "/chaseoff" },
		{ Kind::Command, "/camphere off ", true },
	};
	alsokissassist.actions[BoxAction::BurnNow] = { { Kind::Command, "/burn on doburn" } };
	alsokissassist.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/switchma {name}" } };
	return alsokissassist;
}

static BoxDefinition EntropyDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition entropy = MacroBoxDefinition("entropy", "Entropy", "entropy", false);
	entropy.actions[BoxAction::Chase] = { { Kind::Command, "/tie on" } };
	entropy.actions[BoxAction::Camp] = {
		{ Kind::Command, "/tie off" },
		{ Kind::Command, "/home set on", true },
	};
	entropy.actions[BoxAction::Manual] = { { Kind::Command, "/env auto off" } };
	entropy.actions[BoxAction::BurnNow] = {
		{ Kind::Command, "/burn force on" },
		{ Kind::Log, "Will burn all the time. Use \ay/burn force off\ax to stop burning." },
	};
	entropy.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/cc ass smart {num}" } };
	return entropy;
}

static BoxDefinition XGenDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition xgen = MacroBoxDefinition("xgen", "Xgen", "xgen", false);
	xgen.actions[BoxAction::Chase] = {
		{ Kind::Command, "/cc follow" },
		{ Kind::Command, "/cc camp off", true },
	};
	xgen.actions[BoxAction::Camp] = {
		{ Kind::Command, "/cc camp on" },
		{ Kind::Command, "/cc follow off", true },
	};
	xgen.actions[BoxAction::Manual] = { { Kind::Command, "/cc manual" } };
	xgen.actions[BoxAction::BurnNow] = {
		{ Kind::Command, "/cc burnonce" },
		{ Kind::Log, "Will burn current mob only." },
	};
	xgen.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/cc setassist {num}" } };
	return xgen;
}

static BoxDefinition RGMercsLuaDefinition() {
	using Kind = BoxStep::Kind;

	// No RaidAssistNum: not supported.
	BoxDefinition rgmercsLua;
	rgmercsLua.key = "rgmercs.lua";
	rgmercsLua.name = "RGMercs - Lua edition";
	rgmercsLua.detection = { BoxDetection::Kind::LuaScript, "rgmercs" };
	rgmercsLua.pauseQuery = "${RGMercs.Paused}";  // TLO registered by the script
	rgmercsLua.actions[BoxAction::Pause] = { { Kind::Command, "/rgl pause" }, StopBardTwist() };
	rgmercsLua.actions[BoxAction::Unpause] = { { Kind::Command, "/rgl unpause" } };
	rgmercsLua.actions[BoxAction::Chase] = { { Kind::Command, "/rgl chaseon" } };
	rgmercsLua.actions[BoxAction::Camp] = { { Kind::Command, "/rgl campon" } };
	rgmercsLua.actions[BoxAction::Manual] = {
		{ Kind::Command, "/rgl chaseoff" },
		{ Kind::Command, "/rgl campoff" },
	};
	rgmercsLua.actions[BoxAction::BurnNow] = { { Kind::Command, "/rgl set BurnAlways 1" } };
	return rgmercsLua;
}

static BoxDefinition KissAssistLuaDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition kissassistLua;
	kissassistLua.key = "kissassist-lua";
	kissassistLua.name = "KissAssist - Lua edition";
	// /kactl pause is a soft pause: the script stays RUNNING while paused, and
	// reports the pause through its own TLO.
	kissassistLua.detection = { BoxDetection::Kind::LuaScript, "kissassist-lua" };
	kissassistLua.pauseQuery = "${KissAssist.Paused}";
	// No StopBardTwist: the script does its own cleanup on pause.
	kissassistLua.actions[BoxAction::Pause] = { { Kind::Command, "/kactl pause on" } };
	kissassistLua.actions[BoxAction::Unpause] = { { Kind::Command, "/kactl pause off" } };
	kissassistLua.actions[BoxAction::Chase] = { { Kind::Command, "/kactl mode chase" } };
	kissassistLua.actions[BoxAction::Camp] = { { Kind::Command, "/kactl mode camp here" } };
	// Sets camp and chase together, so it needs no second command.
	kissassistLua.actions[BoxAction::Manual] = { { Kind::Command, "/kactl mode manual" } };
	kissassistLua.actions[BoxAction::BurnNow] = { { Kind::Command, "/kactl burn" } };
	kissassistLua.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/kactl ma {name} tank" } };
	return kissassistLua;
}

static BoxDefinition CwtnDefinition() {
	using Kind = BoxStep::Kind;

	BoxDefinition cwtn;
	cwtn.key = "cwtn";
	cwtn.name = "CWTN";
	cwtn.detection = { BoxDetection::Kind::CwtnPlugin, "" };
	cwtn.pauseQuery = "${CWTN.Paused}";
	cwtn.actions[BoxAction::Pause] = { { Kind::Command, "/{class} pause on" } };
	cwtn.actions[BoxAction::Unpause] = { { Kind::Command, "/{class} pause off" } };
	cwtn.actions[BoxAction::Chase] = { { Kind::Command, "/{class} mode chase" } };
	cwtn.actions[BoxAction::Camp] = {
		{ Kind::Command, "/{class} mode assist" },
		{ Kind::Command, "/{class} resetcamp" },
	};
	cwtn.actions[BoxAction::Manual] = { { Kind::Command, "/{class} mode manual" } };
	cwtn.actions[BoxAction::BurnNow] = { { Kind::Command, "/{class} BurnNow" } };
	cwtn.actions[BoxAction::RaidAssistNum] = { { Kind::Command, "/{class} raidassistnum {num}" } };
	return cwtn;
}

MasterBoxControl::MasterBoxControl() {
	// Assume that if a macro is running, it is controlling the character, even if
	// a the class's CWTN plugin is loaded (since otherwise, why start the macro?)
	boxes.push_back(std::make_shared<DefinedBoxControl>(RGMercsDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(KissAssistDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(MuleAssistDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(EntropyDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(AlsoKissAssistDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(XGenDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(RGMercsLuaDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(KissAssistLuaDefinition()));
	boxes.push_back(std::make_shared<DefinedBoxControl>(CwtnDefinition()));
}

std::shared_ptr<BoxControl> MasterBoxControl::GetBox() {
	for (const auto& box : boxes) {
		if (box->IsRunning()) {
			LOGGER.debug("Detected running: {}", box->GetName());
			return box;
		}
	}
	return this->noopControl;
}

static const char* ActionName(BoxAction action) {
	switch (action) {
	case BoxAction::Pause: return "Pause";
	case BoxAction::Unpause: return "Unpause";
	case BoxAction::Chase: return "Chase";
	case BoxAction::Camp: return "Camp";
	case BoxAction::Manual: return "Manual";
	case BoxAction::BurnNow: return "BurnNow";
	case BoxAction::RaidAssistNum: return "RaidAssistNum";
	}
	return "?";
}

std::optional<BoxAction> ParseAction(std::string_view name) {
	for (BoxAction action : { BoxAction::Pause, BoxAction::Unpause, BoxAction::Chase, BoxAction::Camp,
			BoxAction::Manual, BoxAction::BurnNow, BoxAction::RaidAssistNum }) {
		if (ci_equals(name, ActionName(action))) {
			return action;
		}
	}
	return std::nullopt;
}

void MasterBoxControl::DryRun(const std::string& key, BoxAction action, int raidAssistNum) {
	std::string keys;
	for (const auto& box : boxes) {
		if (ci_equals(key, box->GetKey())) {
			LOGGER.info("Dry run of \ay{}\ax for \aw{}\ax, nothing is sent:", ActionName(action), box->GetKey());
			box->DryRun(action, raidAssistNum);
			return;
		}
		keys += keys.empty() ? "" : ", ";
		keys += box->GetKey();
	}
	LOGGER.error("/boxr dryrun: unknown box '{}'. Valid boxes are: {}", key, keys);
}

static void ReplaceAll(std::string& text, std::string_view from, std::string_view to) {
	for (size_t pos = text.find(from); pos != std::string::npos; pos = text.find(from, pos + to.size())) {
		text.replace(pos, from.size(), to);
	}
}

// The CWTN plugin for this character's class, or nullptr if there is none.
static const char* GetCwtnClassPlugin() {
	switch (GetPcProfile()->Class) {
	case Bard:
		return "MQ2Bard";
	case Beastlord:
		return "MQ2Bst";
	case Berserker:
		return "MQ2BerZerker";
	case Cleric:
		return "MQ2Cleric";
	case Druid:
		return "MQ2Druid";
	case Enchanter:
		return "MQ2Enchanter";
	case Mage:
		return "MQ2Mage";
	case Monk:
		return "MQ2Monk";
	case Necromancer:
		return "MQ2Necro";
	case Paladin:
		return "MQ2Paladin";
	case Ranger:
		return "MQ2Ranger";
	case Rogue:
		return "MQ2Rogue";
	case Shadowknight:
		return "MQ2Eskay";
	case Shaman:
		return "MQ2Shaman";
	case Warrior:
		return "MQ2War";
	case Wizard:
		return "MQ2Wizard";
	default:
		return nullptr;
	}
}

const char* DefinedBoxControl::GetName() {
	if (definition.detection.kind == BoxDetection::Kind::CwtnPlugin) {
		if (const char* classPlugin = GetCwtnClassPlugin()) {
			return classPlugin;
		}
	}
	return definition.name.c_str();
}

bool DefinedBoxControl::IsRunning() {
	const std::string& value = definition.detection.value;
	switch (definition.detection.kind) {
	case BoxDetection::Kind::MacroPrefix:
		return ci_starts_with(gszMacroName, value);
	case BoxDetection::Kind::MacroContains:
		return strstr(gszMacroName, value.c_str()) != nullptr;
	case BoxDetection::Kind::LuaScript:
		return EvaluateBooleanMacroExpression(fmt::format("${{Lua.Script[{}].Status.Equal[RUNNING]}}", value));
	case BoxDetection::Kind::CwtnPlugin: {
		const char* classPlugin = GetCwtnClassPlugin();
		return classPlugin != nullptr && IsPluginLoaded(classPlugin);
	}
	}
	return false;
}

void DefinedBoxControl::Run(BoxAction action, int raidAssistNum, bool dryRun) {
	auto found = definition.actions.find(action);
	if (found == definition.actions.end()) {
		LOGGER.info("{} is not supported for {}", ActionName(action), definition.name);
		return;
	}

	for (const BoxStep& step : found->second) {
		std::string text = step.text;
		ReplaceAll(text, "{class}", ClassInfo[GetPcProfile()->Class].ShortName);
		if (action == BoxAction::RaidAssistNum) {
			ReplaceAll(text, "{num}", std::to_string(raidAssistNum));
			const char* raidAssistName = GetRaidMainAssistName(raidAssistNum);
			if (dryRun && (!raidAssistName || !*raidAssistName)) {
				raidAssistName = "<raid assist name>";
			}
			ReplaceAll(text, "{name}", raidAssistName ? raidAssistName : "");
		}
		if (step.delayed) {
			text = MACRO_COMMAND_DELAY + text;
		}

		bool isLog = step.kind == BoxStep::Kind::Log;
		if (!step.condition.empty() && !EvaluateBooleanMacroExpression(step.condition)) {
			if (dryRun) {
				LOGGER.info("  would skip: {} (only if {})", text, step.condition);
			}
		} else if (dryRun) {
			LOGGER.info("  would {}: {}", isLog ? "print" : "send", text);
		} else if (isLog) {
			LOGGER.info("{}", text);
		} else {
			boxrRunCommandf("{}", text);
		}
	}
}
