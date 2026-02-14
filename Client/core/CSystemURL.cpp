/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CSystemURL.cpp
 *  PURPOSE:     System URL
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CSystemURL.h"
#include <wininet.h>

#pragma comment(lib, "wininet.lib")

size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* output)
{
    size_t total_size = size * nmemb;
    output->append(static_cast<char*>(contents), total_size);
    return total_size;
}

std::string CSystemURL::GetStringFromURL(const std::string& strURL)
{
    // Инициализация библиотеки libcurl
    auto pCurl = curl_easy_init();

    std::string strReturn;

    if (pCurl)
    {
        // Устанавливаем URL
        curl_easy_setopt(pCurl, CURLOPT_URL, strURL.c_str());

        // Устанавливаем функцию обратного вызова для записи данных
        std::string response;
        curl_easy_setopt(pCurl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(pCurl, CURLOPT_WRITEDATA, &response);

        // Выполняем GET-запрос
        CURLcode res = curl_easy_perform(pCurl);

        // Проверяем результат запроса
        if (res != CURLE_OK)
        {
            strReturn = xorstr_("NULL");
        }
        else
        {
            strReturn = response;
        }

        // Освобождаем ресурсы
        curl_easy_cleanup(pCurl);
    }

    return strReturn;
}

bool CSystemURL::IsInternet()
{
    DWORD flags;
    return InternetGetConnectedState(&flags, 0);
}

std::string GetDiscordChannelByID(int iChannel)
{
    switch (iChannel)
    {
        case 1: // crash_old
            return xorstr_("https://discord.com/api/webhooks/1171115145628487711/"
                   "IHu8acCP65uoaTd8tcR8ydc_L7UJaCv92Y5YvJOh14nJOFbQUzwatBm02J1YZKppysIi");
        case 2: // error_system
            return xorstr_("https://discord.com/api/webhooks/1171116218208493671/"
                   "7vD9gtWUkpEl0OZsj2eAoUxt6zcaxMIKAyAhfdCzELqhq-_DBjBQHBcUJS37jrz61caN");
        case 3: // other_logs
            return xorstr_("https://discord.com/api/webhooks/1171116030567915720/"
                   "dEOcwoBl61eYJrqduE3kxJE6a2R3AZf1WA41nLEQ4lQGFw9VqknlHZ969yjiRPwAEVlY");
        case 4: // lua_dumper
            return xorstr_("https://discord.com/api/webhooks/1175225872362504192/"
                   "hIopqgDtBooJ3-IWGFhmujCMw44SweehB-pxfo-41e_ESxs-ZhC3L4SpXN0ZUyAgtEih");
        case 5: // spoofer_prov_hack
            return xorstr_("https://discord.com/api/webhooks/1181937499493384284/"
                   "5bokkYmgKeKF8p9B7T8fUr1swjU3VZLtQ7fZs-ZKU_XEzvLrEYHNgVgMmlBeDjuHgLW2");
        case 6: // crash (new)
            return xorstr_("https://discord.com/api/webhooks/1193903448555528425/"
                   "Nz4vIPQqn-BMy1LeEYBVhK70Y_0b13wY4VQaefeRLkYemX8Ycz3CHDfEarmmsjOyX5ST");
        case 7: // invalid_ip
            return xorstr_("https://discord.com/api/webhooks/1193909384795934920/"
                   "-mqYZUa6WHsrkgYWQ8clqyLMtt_cggXkhGY92W35_YMGVO4rtJY8WLHxquyKW5QJi3qL");
        case 8: // hack_dll_cheat
            return xorstr_("https://discord.com/api/webhooks/1195238940291125378/"
                   "qlistawCxsEHh7FvGxPSoh2QPiSBC6k6jGmX6QD6Riml7IqNwAiAsu9QepNi3eRGtWIy");
        case 9: // file_hash
            return xorstr_("https://discord.com/api/webhooks/1195698721145499659/"
                   "LNKNk6OjA_6k1auf4FwLxkIvMOY4uTMYdy4npqA9IStI7nOm0pWLv0esnWkoybhCB0S6");
        case 10: // all_file_hash
            return xorstr_("https://discord.com/api/webhooks/1215816388657152020/"
                   "jF3yKdxl1vBhCfBbJ_IcR3VxK78SbEEk0J2nig-bnUvpiwWMDcYO75C67UVa3sI9-KYh");

    }
    return "";
}

bool CSystemURL::SendMessageInDiscord(int iChannel, const std::string& strMessage)
{
    // URL web-hook bot Discord
    const auto& strChannelUrl = GetDiscordChannelByID(iChannel);
    if (strChannelUrl.empty())
        return false;

    auto pCurl = curl_easy_init();
    if (!pCurl)
        return false;

    // Install URL and method POST
    curl_easy_setopt(pCurl, CURLOPT_URL, strChannelUrl.c_str());
    curl_easy_setopt(pCurl, CURLOPT_POST, 1L);

    // Install data for POST-request
    std::string postData = xorstr_("content=") + strMessage;
    curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, postData.c_str());

    // Executing the request
    CURLcode res = curl_easy_perform(pCurl);

    // Cleanup resources
    curl_easy_cleanup(pCurl);

    return true;
}

void CSystemURL::SendMessageProblemInDiscord(const std::string& strMessage)
{
    // URL вебхука бота Discord
    const std::string& webhookUrl = xorstr_("https://discord.com/api/webhooks/1171765665670119454/"
                                    "JLi4hlfLZhdBRVxDrQ5L6jGIXHEEqUoQto2PeOe-t1ydx3R16K1jh9wRgQn4UDUtyjM6");

    auto pCurl = curl_easy_init();

    if (pCurl)
    {
        // Устанавливаем URL и метод POST
        curl_easy_setopt(pCurl, CURLOPT_URL, webhookUrl.c_str());
        curl_easy_setopt(pCurl, CURLOPT_POST, 1L);

        // Устанавливаем данные для POST-запроса
        const auto& strData = xorstr_("content=") + strMessage;
        curl_easy_setopt(pCurl, CURLOPT_POSTFIELDS, strData.c_str());

        // Выполняем запрос
        CURLcode res = curl_easy_perform(pCurl);

        // Освобождаем ресурсы
        curl_easy_cleanup(pCurl);
    }
}