#include "pch.h"
#include "PathResource.h"

std::unordered_map<std::wstring, std::vector<BYTE>> PathResource::m_dictionary;

bool PathResource::m_bIsInitialized = false;

void PathResource::Initialize()
{
	if (m_bIsInitialized)
		return;

	m_dictionary[L".exe"] = { 0x4D, 0x5A }; // MZ
	m_dictionary[L".dll"] = { 0x4D, 0x5A }; // MZ
	m_dictionary[L".sys"] = { 0x4D, 0x5A }; // MZ
	m_dictionary[L".txt"] = { 0xEF, 0xBB, 0xBF }; // UTF-8 BOM
	m_dictionary[L".jpg"] = { 0xFF, 0xD8, 0xFF }; // JPEG
	m_dictionary[L".png"] = { 0x89, 0x50, 0x4E, 0x47 }; // PNG
	m_dictionary[L".pdf"] = { 0x25, 0x50, 0x44, 0x46 }; // PDF
	m_dictionary[L".docx"] = { 0x50, 0x4B, 0x03, 0x04 }; // ZIP (Office Open XML)
	m_dictionary[L".xlsx"] = { 0x50, 0x4B, 0x03, 0x04 }; // ZIP (Office Open XML)
	m_dictionary[L".pptx"] = { 0x50, 0x4B, 0x03, 0x04 }; // ZIP (Office Open XML)
	m_dictionary[L".zip"] = { 0x50, 0x4B, 0x03, 0x04 }; // ZIP
	m_dictionary[L".rar"] = { 0x52, 0x61, 0x72, 0x21 }; // RAR
	m_dictionary[L".7z"] = { 0x37, 0x7A, 0xBC, 0xAF }; // 7-Zip
	m_dictionary[L".mp3"] = { 0xFF, 0xFB }; // MP3
	m_dictionary[L".mp4"] = { 0x00, 0x00, 0x00, 0x18, 0x66, 0x74, 0x79, 0x70 }; // MP4
	m_dictionary[L".avi"] = { 0x52, 0x49, 0x46, 0x46 }; // AVI
	m_dictionary[L".mkv"] = { 0x1A, 0x45, 0xDF, 0xA3 }; // MKV
	m_dictionary[L".flac"] = { 0x66, 0x4C, 0x61, 0x43 }; // FLAC
	m_dictionary[L".iso"] = { 0x43, 0x44, 0x30, 0x30 }; // ISO 9660
	m_dictionary[L".tar"] = { 0x75, 0x73, 0x74, 0x61, 0x72 }; // TAR
	m_dictionary[L".gz"] = { 0x1F, 0x8B }; // GZIP
	m_dictionary[L".bz2"] = { 0x42, 0x5A, 0x68 }; // BZIP2

	m_bIsInitialized = true;
}

const std::vector<BYTE>* PathResource::GetResourcePath(const CString& extension)
{
	Initialize();
	std::wstring ext = extension.GetString();
	auto it = m_dictionary.find(ext);
	if (it != m_dictionary.end())
	{
		return &it->second;
	}
	return nullptr;
}