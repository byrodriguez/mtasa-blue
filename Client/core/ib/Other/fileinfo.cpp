
#include "StdInc.h"
#include "fileinfo.h"

FileInfo::FileInfo(const fs::path& path)
{
	m_hFile = CreateFileW(path.wstring().c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

	m_ucpBuffer = nullptr;
	m_ulSize = INVALID_FILE_SIZE;

	if (m_hFile)
	{
		LARGE_INTEGER fs;
		if (GetFileSizeEx(m_hFile, &fs))
		{
			m_ulSize = fs.QuadPart;
		}
		else
		{
			m_ulSize = INVALID_FILE_SIZE;
		}
	}
}

FileInfo::~FileInfo()
{
	if (m_ucpBuffer)
	{
		delete[] m_ucpBuffer;
		m_ucpBuffer = nullptr;
	}

	CloseHandle(m_hFile);
}

bool FileInfo::ResetSize()
{
	if (!m_hFile)
		return false;

	LARGE_INTEGER fs;
	if (!GetFileSizeEx(m_hFile, &fs))
		return false;
	m_ulSize = fs.QuadPart;

	return m_ulSize != INVALID_FILE_SIZE;
}

unsigned long FileInfo::GetSize(bool bResetIndex)
{
	if (!m_hFile)
		return INVALID_FILE_SIZE;

	if (m_ulSize == INVALID_FILE_SIZE || bResetIndex)
	{
		if (!ResetSize())
			return INVALID_FILE_SIZE;
	}

	return m_ulSize;
}

bool FileInfo::Read(unsigned long ulSize)
{
	if (!m_hFile || m_ulSize == INVALID_FILE_SIZE)
		return false;

	SAFE_DELETE(m_ucpBuffer);

	m_ucpBuffer = new unsigned char[ulSize == INVALID_FILE_SIZE ? m_ulSize : ulSize];
	DWORD dwReadBytes = 0;

	return ReadFile(m_hFile, m_ucpBuffer, ulSize == INVALID_FILE_SIZE ? m_ulSize : ulSize, &dwReadBytes, nullptr);
}

bool FileInfo::Read(unsigned char** ucppBuffer, unsigned long ulSize)
{
	if (!m_hFile || m_ulSize == INVALID_FILE_SIZE)
		return false;

	unsigned long ulNormalSize = ulSize == INVALID_FILE_SIZE ? m_ulSize : ulSize;

	*ucppBuffer = new unsigned char[ulNormalSize];
	DWORD dwReadBytes = 0;

	if (!ReadFile(m_hFile, *ucppBuffer, ulNormalSize, &dwReadBytes, nullptr))
		return false;

	SAFE_DELETE(m_ucpBuffer);
	CopyContent(*ucppBuffer, m_ucpBuffer, ulNormalSize);

	return true;
}

bool FileInfo::Write(unsigned char* ucpBuffer, unsigned long ulSize)
{
	return true;
}

void FileInfo::ClearContent()
{
	if (m_ucpBuffer)
	{
		delete[] m_ucpBuffer;
		m_ucpBuffer = nullptr;
	}
}

unsigned char* FileInfo::GetContent()
{
	if (!m_hFile || !m_ucpBuffer)
		return nullptr;

	unsigned long  ulSize = m_ulSize != INVALID_FILE_SIZE ? m_ulSize : sizeof(m_ucpBuffer);
	unsigned char* ucpBuffer = new unsigned char[ulSize];

	CopyContent(m_ucpBuffer, ucpBuffer, ulSize);

	return ucpBuffer;
}

void FileInfo::CopyContent(const unsigned char* pucInData, unsigned char* pucOutData, const unsigned long ulSize)
{
	std::memcpy(pucOutData, pucInData, ulSize);
}