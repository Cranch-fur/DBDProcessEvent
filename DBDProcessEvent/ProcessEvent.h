#pragma once
#include "Utilities.h"
#include "MinHook.h"
#include "UnrealTypes.h"
#include "Offsets.h"

#include <mutex>
#include <vector>






class ProcessEvent
{
private:
	static inline const std::wstring processEventLogCommandLineArgument = L"-processEventLog";
	static inline bool isLoggingEnabled = false;

	/* Hook. */
	using ProcessEvent_t = void(__fastcall*)(UE::UObject*, UE::UObject*, void*);
	using AppendString_t = void(__fastcall*)(const UE::FName*, UE::FString&);
	static inline ProcessEvent_t oProcessEvent = nullptr;
	static inline AppendString_t AppendString = nullptr;

	/*
		Log queue: the hook only formats the line and queues it; a separate thread prints it.
		Printing to the console is slow, doing it inside ProcessEvent would stall the game thread.
	*/
	static inline std::mutex logMutex;
	static inline std::vector<std::string> logQueue;
	static inline size_t droppedLogLines = 0;
	static inline const size_t MAX_QUEUED_LOG_LINES = 200000;   // drop (and count) lines past this instead of eating memory.
	static inline const size_t MAX_STRING_VALUE_LENGTH = 128;   // longer string parameters are cut off.

	static std::string GetFNameString(const UE::FName* name);
	static std::string GetName(const UE::UObject* object);
	static std::string GetEnumValueName(const UE::UObject* enumObject, int64_t value);
	static std::string FormatValue(const UE::FProperty* property, const uint8_t* valuePtr);
	static void FormatParams(const UE::UObject* function, const uint8_t* parms, std::string& out);
	static void SafeFormatParams(const UE::UObject* function, const uint8_t* parms, std::string& out);
	static void LogEvent(const UE::UObject* object, const UE::UObject* function, const void* parms);
	static DWORD WINAPI LogWorker();

	static void __fastcall hkProcessEvent(UE::UObject* object, UE::UObject* function, void* parms);


public:
	static void Init();
};
