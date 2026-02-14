
#include "filesystem"

#pragma once

class FileInfo;

namespace fs = std::filesystem;

class FileInfo
{
public:
	FileInfo(const fs::path& path);
	~FileInfo();

	bool          ResetSize();
	unsigned long GetSize(bool bResetIndex = false);

	bool Read(unsigned long ulSize = INVALID_FILE_SIZE);
	bool Read(unsigned char** ucppBuffer, unsigned long ulSize = INVALID_FILE_SIZE);

	bool Write(unsigned char* ucpBuffer, unsigned long ulSize = INVALID_FILE_SIZE);

	void           ClearContent();
	unsigned char* GetContent();
private:
	void CopyContent(const unsigned char* pucInData, unsigned char* pucOutData, const unsigned long ulSize);

	HANDLE m_hFile;

	unsigned char* m_ucpBuffer;
	unsigned long  m_ulSize;
};