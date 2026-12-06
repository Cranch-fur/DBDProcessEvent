#include "ProcessEvent.h"
#include "MinHook.h"






std::string ProcessEvent::GetFNameString(const UE::FName* name)
{
	wchar_t buffer[1024];
	UE::FString tempString{ buffer, 0, 1024 };
	AppendString(name, tempString);

	if (tempString.Data != buffer || tempString.Num <= 1 || tempString.Num > 1024)
		return "?";

	return Utilities::String::ToString(tempString.Data, tempString.Num - 1); // exclude null terminator.
}

std::string ProcessEvent::GetName(const UE::UObject* object)
{
	if (object == nullptr)
		return "None";

	return GetFNameString(&object->Name);
}

std::string ProcessEvent::GetEnumValueName(const UE::UObject* enumObject, int64_t value)
{
	if (enumObject != nullptr)
	{
		const UE::TArrayRaw* names = reinterpret_cast<const UE::TArrayRaw*>(reinterpret_cast<const uint8_t*>(enumObject) + UE::UEnum_Names);
		const uint8_t* pairs = static_cast<const uint8_t*>(names->Data);

		for (int32_t i = 0; pairs != nullptr && i < names->Num; i++)
		{
			const uint8_t* pair = pairs + i * UE::UEnum_NamePairSize;
			if (*reinterpret_cast<const int64_t*>(pair + UE::UEnum_NamePairValue) == value)
				return GetFNameString(reinterpret_cast<const UE::FName*>(pair));
		}
	}

	return std::to_string(value);
}

static std::string FormatFString(const UE::FString* string, size_t maxLength)
{
	if (string->Data == nullptr || string->Num <= 1)
		return "\"\"";

	int32_t length = string->Num - 1;
	bool isCut = static_cast<size_t>(length) > maxLength;
	if (isCut)
		length = static_cast<int32_t>(maxLength);

	return "\"" + Utilities::String::ToString(string->Data, length) + (isCut ? "...\"" : "\"");
}

std::string ProcessEvent::FormatValue(const UE::FProperty* property, const uint8_t* valuePtr)
{
	const std::string type = GetFNameString(&property->Field.ClassPrivate->Name);
	const uint8_t* extra = reinterpret_cast<const uint8_t*>(property) + sizeof(UE::FProperty);
	char buffer[128];

	if (type == "BoolProperty")
	{
		const UE::FBoolPropertyData* data = reinterpret_cast<const UE::FBoolPropertyData*>(extra);
		return (valuePtr[data->ByteOffset] & data->FieldMask) ? "true" : "false";
	}
	if (type == "IntProperty")    return std::to_string(*reinterpret_cast<const int32_t*>(valuePtr));
	if (type == "Int8Property")   return std::to_string(*reinterpret_cast<const int8_t*>(valuePtr));
	if (type == "Int16Property")  return std::to_string(*reinterpret_cast<const int16_t*>(valuePtr));
	if (type == "Int64Property")  return std::to_string(*reinterpret_cast<const int64_t*>(valuePtr));
	if (type == "UInt16Property") return std::to_string(*reinterpret_cast<const uint16_t*>(valuePtr));
	if (type == "UInt32Property") return std::to_string(*reinterpret_cast<const uint32_t*>(valuePtr));
	if (type == "UInt64Property") return std::to_string(*reinterpret_cast<const uint64_t*>(valuePtr));
	if (type == "FloatProperty")  { snprintf(buffer, sizeof(buffer), "%g", *reinterpret_cast<const float*>(valuePtr)); return buffer; }
	if (type == "DoubleProperty") { snprintf(buffer, sizeof(buffer), "%g", *reinterpret_cast<const double*>(valuePtr)); return buffer; }

	if (type == "ByteProperty")
	{
		const UE::FBytePropertyData* data = reinterpret_cast<const UE::FBytePropertyData*>(extra);
		return data->Enum ? GetEnumValueName(data->Enum, *valuePtr) : std::to_string(*valuePtr);
	}
	if (type == "EnumProperty")
	{
		const UE::FEnumPropertyData* data = reinterpret_cast<const UE::FEnumPropertyData*>(extra);
		int64_t value = 0;
		switch (property->ElementSize)
		{
			case 1: value = *reinterpret_cast<const int8_t*>(valuePtr); break;
			case 2: value = *reinterpret_cast<const int16_t*>(valuePtr); break;
			case 4: value = *reinterpret_cast<const int32_t*>(valuePtr); break;
			case 8: value = *reinterpret_cast<const int64_t*>(valuePtr); break;
		}
		return GetEnumValueName(data->Enum, value);
	}

	if (type == "StrProperty")
		return FormatFString(reinterpret_cast<const UE::FString*>(valuePtr), MAX_STRING_VALUE_LENGTH);
	if (type == "NameProperty")
		return GetFNameString(reinterpret_cast<const UE::FName*>(valuePtr));
	if (type == "TextProperty")
	{
		const uint8_t* textData = *reinterpret_cast<const uint8_t* const*>(valuePtr);
		if (textData == nullptr)
			return "\"\"";
		return FormatFString(reinterpret_cast<const UE::FString*>(textData + 0x28), MAX_STRING_VALUE_LENGTH);
	}

	if (type == "ObjectProperty" || type == "ClassProperty" || type == "InterfaceProperty")
		return GetName(*reinterpret_cast<const UE::UObject* const*>(valuePtr));

	if (type == "StructProperty")
	{
		const UE::FStructPropertyData* data = reinterpret_cast<const UE::FStructPropertyData*>(extra);
		std::string structName = GetName(data->Struct);

		/* Common math structs - float in UE4 builds, double in UE5 builds, told apart by size. */
		if (structName == "Vector" || structName == "Rotator")
		{
			if (property->ElementSize == 12) { const float* v = reinterpret_cast<const float*>(valuePtr);  snprintf(buffer, sizeof(buffer), "%s(%g, %g, %g)", structName.c_str(), v[0], v[1], v[2]); return buffer; }
			if (property->ElementSize == 24) { const double* v = reinterpret_cast<const double*>(valuePtr); snprintf(buffer, sizeof(buffer), "%s(%g, %g, %g)", structName.c_str(), v[0], v[1], v[2]); return buffer; }
		}
		if (structName == "Vector2D")
		{
			if (property->ElementSize == 8)  { const float* v = reinterpret_cast<const float*>(valuePtr);  snprintf(buffer, sizeof(buffer), "Vector2D(%g, %g)", v[0], v[1]); return buffer; }
			if (property->ElementSize == 16) { const double* v = reinterpret_cast<const double*>(valuePtr); snprintf(buffer, sizeof(buffer), "Vector2D(%g, %g)", v[0], v[1]); return buffer; }
		}
		if (structName == "LinearColor" && property->ElementSize == 16)
		{
			const float* v = reinterpret_cast<const float*>(valuePtr);
			snprintf(buffer, sizeof(buffer), "LinearColor(%g, %g, %g, %g)", v[0], v[1], v[2], v[3]);
			return buffer;
		}

		return "{" + structName + "}";
	}

	if (type == "ArrayProperty")
	{
		const UE::TArrayRaw* array = reinterpret_cast<const UE::TArrayRaw*>(valuePtr);
		return "[" + std::to_string(array->Num) + " elements]";
	}

	/* Delegates, maps, sets, soft/weak pointers, ... - just show the type. */
	return "<" + type + ">";
}

void ProcessEvent::FormatParams(const UE::UObject* function, const uint8_t* parms, std::string& out)
{
	const UE::FField* field = *reinterpret_cast<const UE::FField* const*>(reinterpret_cast<const uint8_t*>(function) + UE::UStruct_ChildProperties);
	bool isFirst = true;

	for (; field != nullptr; field = field->Next)
	{
		const UE::FProperty* property = reinterpret_cast<const UE::FProperty*>(field);
		uint64_t flags = property->PropertyFlags;

		if ((flags & UE::CPF_Parm) == 0 || (flags & UE::CPF_ReturnParm))
			continue;

		/* Pure out parameters (out without ref) aren't filled in yet when the call starts. */
		if ((flags & UE::CPF_OutParm) && (flags & UE::CPF_ReferenceParm) == 0)
			continue;

		if (!isFirst)
			out += ", ";
		isFirst = false;

		out += GetFNameString(&property->Field.Name);
		out += '=';
		out += FormatValue(property, parms + property->Offset);
	}
}

void ProcessEvent::SafeFormatParams(const UE::UObject* function, const uint8_t* parms, std::string& out)
{
	__try
	{
		FormatParams(function, parms, out);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		out += "<failed to read parameters>";
	}
}

void ProcessEvent::LogEvent(const UE::UObject* object, const UE::UObject* function, const void* parms)
{
	std::string line = GetName(object);
	line += " -> ";
	if (function != nullptr && function->Outer != nullptr)
	{
		line += GetName(function->Outer);
		line += '.';
	}
	line += GetName(function);

	line += '(';
	if (function != nullptr && parms != nullptr)
		SafeFormatParams(function, static_cast<const uint8_t*>(parms), line);
	line += ')';

	std::lock_guard<std::mutex> lock(logMutex);
	if (logQueue.size() >= MAX_QUEUED_LOG_LINES)
	{
		droppedLogLines++;
		return;
	}
	logQueue.push_back(std::move(line));
}

DWORD WINAPI ProcessEvent::LogWorker()
{
	std::vector<std::string> lines;
	lines.reserve(4096);

	while (true)
	{
		size_t dropped = 0;
		{
			std::lock_guard<std::mutex> lock(logMutex);
			lines.swap(logQueue);
			dropped = droppedLogLines;
			droppedLogLines = 0;
		}

		for (const std::string& line : lines)
			printf("[DBDProcessEvent] %s\n", line.c_str());

		if (dropped > 0)
			printf("[DBDProcessEvent] (%llu events dropped, console can't keep up)\n", (unsigned long long)dropped);

		lines.clear();
		Sleep(10);
	}

	return 0;
}




void __fastcall ProcessEvent::hkProcessEvent(UE::UObject* object, UE::UObject* function, void* parms)
{
	/* Re-entrancy guard per thread (logging itself never calls ProcessEvent, but stay safe). */
	static thread_local bool isLogging = false;

	if (isLoggingEnabled && !isLogging)
	{
		isLogging = true;
		LogEvent(object, function, parms);
		isLogging = false;
	}

	oProcessEvent(object, function, parms);
}




void ProcessEvent::Init()
{
	printf("[DBDProcessEvent] Starting initialization sequence...\n");

	std::vector<std::wstring> processArguments = Utilities::CommandLine::GetArgumentsUtf16();
	for (std::wstring& arg : processArguments)
	{
		if (Utilities::String::StartsWith(arg, processEventLogCommandLineArgument))
		{
			wprintf(L"[DBDProcessEvent] Found command line argument \"%ls\"\n", arg.c_str());
			isLoggingEnabled = true;
		}
	}

	if (isLoggingEnabled == false)
	{
		printf("[DBDProcessEvent] Failed to locate command line argument, ProcessEvent won't be hooked\n");
		return;
	}

	/* Wait until the engine has created its objects (same check as the SDK-based mods, done by hand). */
	uintptr_t imageBase = reinterpret_cast<uintptr_t>(GetModuleHandle(nullptr));
	const UE::TUObjectArray* gObjects = reinterpret_cast<const UE::TUObjectArray*>(imageBase + Offsets::GObjects);
	while (gObjects->Objects == nullptr || gObjects->NumElements == 0)
	{
		Sleep(10);
	}

	printf("[DBDProcessEvent] Game is initialized, hooking ProcessEvent...\n");
	AppendString = reinterpret_cast<AppendString_t>(imageBase + Offsets::AppendString);
	void* processEventAddress = reinterpret_cast<void*>(imageBase + Offsets::ProcessEvent);

	/*
		Only one mod installs its ProcessEvent hook at a time. Each mod has its own MinHook, so two mods hooking
		at the same moment can both copy the original bytes and the second patch overwrites the first, silently
		cutting that mod out. One at a time, each hook chains onto the previous one instead.
		Same mutex name in every DBD mod that hooks ProcessEvent.
	*/
	HANDLE hookMutex = CreateMutexW(nullptr, FALSE, L"Local\\DBD_ProcessEventHook");
	if (hookMutex != nullptr && WaitForSingleObject(hookMutex, 10000) == WAIT_TIMEOUT)
		printf("[DBDProcessEvent] Another mod held the ProcessEvent hook lock for 10 s, hooking anyway\n");

	MH_STATUS initStatus = MH_Initialize();
	bool isHooked = (initStatus == MH_OK || initStatus == MH_ERROR_ALREADY_INITIALIZED) &&
		MH_CreateHook(processEventAddress, reinterpret_cast<void*>(&hkProcessEvent), reinterpret_cast<void**>(&oProcessEvent)) == MH_OK &&
		MH_EnableHook(processEventAddress) == MH_OK;

	if (hookMutex != nullptr)
	{
		ReleaseMutex(hookMutex);
		CloseHandle(hookMutex);
	}

	if (!isHooked)
	{
		printf("[DBDProcessEvent] Failed to hook ProcessEvent at 0x%p (MH_Initialize: %d)\n", processEventAddress, static_cast<int>(initStatus));
		return;
	}

	if (HANDLE hThread = CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)LogWorker, nullptr, 0, nullptr))
		CloseHandle(hThread);

	printf("[DBDProcessEvent] ProcessEvent hooked, logging every call\n");
}
