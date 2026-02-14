/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/GameHook/CEcryptFiles.h
 *  PURPOSE:     Read ecrypt game files
 *
 *****************************************************************************/

class CEcryptFiles;

class CEcryptFiles
{
public:
	CEcryptFiles();
	~CEcryptFiles();

	void Install();
};

static CEcryptFiles* m_pEcryptFiles;