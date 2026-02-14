/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CSystemURL.h
 *  PURPOSE:     System URL
 *
 *****************************************************************************/

#include <curl/include/curl/curl.h>

class CSystemURL;

class CSystemURL
{
public:
	static std::string GetStringFromURL(const std::string& strURL);
	static bool        IsInternet();
    static bool        SendMessageInDiscord(int iChannel, const std::string& strMessage);
	static void        SendMessageProblemInDiscord(const std::string& strMessage);
};

static CSystemURL* m_pSystemURL;