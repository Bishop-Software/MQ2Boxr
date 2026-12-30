#pragma once
#include "boxr_logger.h"
#include <exception>
#include <map>
#include <string>
#include <vector>
#include <mq/Plugin.h>

#define MACRO_PAUSED_QUERY "${Macro.Paused}"

class BoxrException : public std::runtime_error {
public:
	BoxrException(const std::string& message) : runtime_error(message) {}
};

class InvalidBoxConfigurationException : public BoxrException {
public:
	InvalidBoxConfigurationException(const std::string& message) : BoxrException(message) {}
};

class UnsupportedBoxException : public BoxrException {
public:
	UnsupportedBoxException(const std::string& message) : BoxrException(message) {}
};

class UnsupportedBoxrOperationException : public BoxrException {
public:
	UnsupportedBoxrOperationException(const std::string& message) : BoxrException(message) {}
};

class BoxControl {
public:
	virtual const char* GetKey() = 0;
	virtual const char* GetName() = 0;
	virtual bool IsRunning() = 0;
	virtual void Pause() = 0;
	virtual void Unpause() = 0;
	virtual void Chase() = 0;
	virtual void Camp() = 0;
	virtual void Manual() = 0;
	virtual void BurnNow() = 0;
	virtual void SetRaidAssistNum(int raidAssistNum) = 0;

	virtual std::string GetPauseQuery() = 0;

	virtual ~BoxControl() = default;
};

// The verbs a box can be asked to perform.
enum class BoxAction { Pause, Unpause, Chase, Camp, Manual, BurnNow, RaidAssistNum };

// One thing to do as part of an action: send a command, or print a message.
// Command text may contain {num} (raid assist number) and {name} (raid assist name).
struct BoxStep {
	enum class Kind { Command, Log };

	Kind kind = Kind::Command;
	std::string text;
	bool delayed = false;   // prefix with MACRO_COMMAND_DELAY, so the macro can /doevents in between
	std::string condition;  // MQ boolean expression; the step is skipped when false. Empty = always.
};

// How to tell that a box is the one controlling this character.
struct BoxDetection {
	enum class Kind { MacroPrefix, MacroContains, LuaScript };

	Kind kind;
	std::string value;
};

// Everything that makes one box different from another, as data.
struct BoxDefinition {
	std::string key;
	std::string name;
	BoxDetection detection;
	std::string pauseQuery;
	std::map<BoxAction, std::vector<BoxStep>> actions;  // a missing action is "not supported"
};

// A BoxControl that does whatever its BoxDefinition says.
class DefinedBoxControl : public BoxControl {
public:
	explicit DefinedBoxControl(BoxDefinition definition) : definition(std::move(definition)) {}

	const char* GetKey() override { return definition.key.c_str(); }
	const char* GetName() override { return definition.name.c_str(); }
	bool IsRunning() override;
	void Pause() override { Run(BoxAction::Pause); }
	void Unpause() override { Run(BoxAction::Unpause); }
	void Chase() override { Run(BoxAction::Chase); }
	void Camp() override { Run(BoxAction::Camp); }
	void Manual() override { Run(BoxAction::Manual); }
	void BurnNow() override { Run(BoxAction::BurnNow); }
	void SetRaidAssistNum(int raidAssistNum) override { Run(BoxAction::RaidAssistNum, raidAssistNum); }
	std::string GetPauseQuery() override { return definition.pauseQuery; }

private:
	void Run(BoxAction action, int raidAssistNum = 0);
	BoxDefinition definition;
};

class RGMercsControl : public BoxControl {
public:
	const char* GetKey() override { return "rgmercs"; }
	const char* GetName() override { return "rgmercs"; }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return MACRO_PAUSED_QUERY; }
};

class RGMercsLuaControl : public BoxControl {
public:
	const char* GetKey() override { return "rgmercs.lua"; }
	const char* GetName() override { return "RGMercs - Lua edition"; }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return MACRO_PAUSED_QUERY; }
};

class KissAssistControl : public BoxControl {
public:
	const char* GetKey() override { return "kissassist"; }
	const char* GetName() override { return "KissAssist"; }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return MACRO_PAUSED_QUERY; }
};

class MuleAssistControl : public KissAssistControl {
public:
	const char* GetKey() override { return "muleassist"; }
	const char* GetName() override { return "MuleAssist"; }
	bool IsRunning() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
};

class AlsoKissAssistControl : public KissAssistControl {
public:
	const char* GetKey() override { return "alsokissassist"; }
	const char* GetName() override { return "AlsoKissAssist"; }
	bool IsRunning() override;
	void SetRaidAssistNum(int raidAssistNum) override;
};

class CwtnControl : public BoxControl {
public:
	const char* GetKey() override { return "cwtn"; }
	const char* GetName() override { return GetClassPlugin(); }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return "${CWTN.Paused}"; }

private:
	bool IsClassPluginLoaded();
	const char* GetClassPlugin();
	const char* GetClassCommand();
};

class EntropyControl : public BoxControl {
public:
	const char* GetKey() override { return "entropy"; }
	const char* GetName() override { return "Entropy"; }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return MACRO_PAUSED_QUERY; }
};

class XGenControl : public BoxControl {
public:
	const char* GetKey() override { return "xgen"; }
	const char* GetName() override { return "Xgen"; }
	bool IsRunning() override;
	void Pause() override;
	void Unpause() override;
	void Chase() override;
	void Camp() override;
	void Manual() override;
	void BurnNow() override;
	void SetRaidAssistNum(int raidAssistNum) override;
	inline std::string GetPauseQuery() { return MACRO_PAUSED_QUERY; }
};

#define NOOP_MESSAGE "MQ2Boxr does not have support for whatever is running this toon, sorry."
#define LOG_NOOP_WARNING LOGGER.info(NOOP_MESSAGE)
#define THROW_NOOP_EXCEPTION  throw UnsupportedBoxException(NOOP_MESSAGE)
class NoopControl : public BoxControl {
public:
	const char* GetKey() override { return "noop"; }
	const char* GetName() override { return "Nothing"; }
	bool IsRunning() override { return true; }
	void Pause() override { LOG_NOOP_WARNING; };
	void Unpause() override { LOG_NOOP_WARNING; }
	void Chase() override { LOG_NOOP_WARNING; }
	void Camp() override { LOG_NOOP_WARNING; }
	void Manual() override { LOG_NOOP_WARNING; }
	void BurnNow() override { LOG_NOOP_WARNING; }
	void SetRaidAssistNum(int raidAssistNum) override { LOG_NOOP_WARNING; }
	inline std::string GetPauseQuery() { THROW_NOOP_EXCEPTION; }
};

class MasterBoxControl {
public:
	MasterBoxControl(MasterBoxControl const&) = delete;
	void operator=(MasterBoxControl const&) = delete;

	static MasterBoxControl& getInstance() {
		static MasterBoxControl instance;
		return instance;
	}

	void Pause();
	void Unpause();
	void Chase();
	void Camp();
	void Manual();
	void BurnNow();
	void RaidAssistNum(int raidAssistNum);
	bool IsPaused();
	std::string Current();

private:
	MasterBoxControl();
	std::vector<std::shared_ptr<BoxControl>> boxes;
	std::shared_ptr<BoxControl> GetBox();
	std::shared_ptr<NoopControl> noopControl = std::make_shared<NoopControl>();
};
