/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        Client/core/CSFML.h
 *  PURPOSE:     Client SFML
 *
 *****************************************************************************/

#pragma once

#include "CCore.h"
#include <SFML/Audio.hpp>

class CSFML
{
public:
	void LoadUsoundFromBuffer(sf::SoundBuffer& SoundBuffer, const SString& strFileName);
	void LoadSoundFromBuffer(sf::SoundBuffer& SoundBuffer, const SString& strFileName);
};

static CSFML* m_pSFML;