#pragma once
#include <string>
#include <vector>
#include <cstdint>

#include "Windows.h"

#pragma comment(lib, "shell32.lib")






namespace Utilities
{
	class CommandLine
	{
	public:
		static std::vector<std::wstring> GetArgumentsUtf16();
	};




	class String
	{
	public:
		static std::string ToString(const wchar_t* wcString, int32_t length);

		static bool StartsWith(const std::wstring& wString, const std::wstring& substring);
	};
};
