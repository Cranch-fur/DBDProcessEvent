#include "Utilities.h"
#include <shellapi.h>






std::vector<std::wstring> Utilities::CommandLine::GetArgumentsUtf16()
{
    std::vector<std::wstring> outArguments;
    int32_t argCount = 0;

    if (LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argCount))
    {
        for (int32_t argId = 0; argId < argCount; ++argId)
        {
            if (argv[argId])
                outArguments.push_back(std::wstring(argv[argId]));
        }

        LocalFree(argv);
    }

    return outArguments;
}




std::string Utilities::String::ToString(const wchar_t* wcString, int32_t length)
{
    if (wcString == nullptr || length <= 0)
        return std::string();

    int32_t size = WideCharToMultiByte(CP_UTF8, 0, wcString, length, nullptr, 0, nullptr, nullptr);
    if (size <= 0)
        return std::string();

    std::string outString(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wcString, length, outString.data(), size, nullptr, nullptr);
    return outString;
}


bool Utilities::String::StartsWith(const std::wstring& wString, const std::wstring& substring)
{
    if (substring.empty())
        return true;

    if (wString.empty() || wString.length() < substring.length())
        return false;

    return wString.compare(0, substring.length(), substring) == 0;
}
