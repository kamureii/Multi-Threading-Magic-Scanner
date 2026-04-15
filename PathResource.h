#pragma once
#include <unordered_map>
#include <vector>
#include <string>
class PathResource
{
public:
	static const std::vector<BYTE>* GetResourcePath(const CString& extension);

private:
	static std::unordered_map<std::wstring, std::vector<BYTE>> m_dictionary;

	static bool m_bIsInitialized;

	static void Initialize();
};

