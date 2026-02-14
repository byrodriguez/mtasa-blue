/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        vendor/module_limits/CPedLimits.hpp
 *  PURPOSE:     Ped Limits
 *
 *****************************************************************************/

class CPedLimits;

class CPedLimits
{
public:
	static bool IsValidPedModel(unsigned short usModel)
	{
        if (!(usModel <= 312 || usModel >= 6712 && usModel <= 6912 || usModel >= 13891 && usModel <= 13896 ||
              usModel >= 17306 && usModel <= 17342)) // 17628
            return false;

        switch (usModel)
        {
            case 74:            // Missing skin
            case 149:
            case 208:
                return false;
        }

        return true;
	}
};