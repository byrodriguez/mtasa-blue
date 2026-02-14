/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        vendor/module_limits/CObjectLimits.hpp
 *  PURPOSE:     Object limits
 *
 *****************************************************************************/

class CObjectLimits;

class CObjectLimits
{
public:
    static bool IsValidModel(unsigned long ulObjectModel)
    {
        return ulObjectModel <= 20000;
    }
};