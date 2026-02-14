/*****************************************************************************
 *
 *  PROJECT:     Black Sun Games
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        vendor/module_limits/CVehicleLimits.hpp
 *  PURPOSE:     Vehicle limits
 *
 *****************************************************************************/

class CVehicleLimits;

// Standard model limits
#define MIN_MODEL_STANDARD 400
#define MAX_MODEL_STANDARD 611
#define MODEL_STANDARD MAX_MODEL_STANDARD - MIN_MODEL_STANDARD

// Editor model limits
#define MIN_MODEL_EDITOR 6283
#define MAX_MODEL_EDITOR 6404
#define MODEL_EDITOR MAX_MODEL_EDITOR - MIN_MODEL_EDITOR

// Next RP model limits
#define MIN_MODEL_NEXTRP 6526
#define MAX_MODEL_NEXTRP 6711
#define MODEL_NEXTRP MAX_MODEL_NEXTRP - MIN_MODEL_NEXTRP

// Next RP model limits 2
#define MIN_MODEL_NEXTRP2 11682
#define MAX_MODEL_NEXTRP2 11721
#define MODEL_NEXTRP2 MAX_MODEL_NEXTRP2 - MIN_MODEL_NEXTRP2

// BSG model
#define MIN_MODEL_BSG 16000
#define MAX_MODEL_BSG 16130
#define MODEL_BSG MAX_MODEL_BSG - MIN_MODEL_BSG

//
//
//

#define MODEL_INVALID 0

#define DEFAULT_PASSENGER 3
#define INVALID_PASSENGER 3

// List over all vehicles with their passenger max counts
const SFixedArray<unsigned char, MODEL_STANDARD + 1> g_ucMaxPassengers = {
    3, 1,   1,   1,   3,   3, 0,   1,  1, 3, 1, 1,   1, 3, 1, 1,  // 400->415
    3, 1,   3,   1,   3,   3, 1,   1,  1, 0, 3, 3,   3, 1, 0, 8,  // 416->431
    0, 1,   1,   255, 1,   8, 3,   1,  3, 0, 1, 1,   1, 3, 0, 1,  // 432->447
    0, 1,   255, 1,   0,   0, 0,   1,  1, 1, 3, 3,   1, 1, 1,     // 448->462
    1, 1,   1,   3,   3,   1, 1,   3,  1, 0, 0, 1,   1, 0, 1, 1,  // 463->478
    3, 1,   0,   3,   1,   0, 0,   0,  3, 1, 1, 3,   1, 3, 0, 1,  // 479->494
    1, 1,   3,   3,   1,   1, 1,   1,  1, 1, 1, 1,   3, 1, 0, 0,  // 495->510
    1, 0,   0,   1,   1,   3, 1,   1,  0, 0, 1, 1,   1, 1, 1, 1,  // 511->526
    1, 1,   3,   0,   0,   0, 1,   1,  1, 1, 1, 1,   0, 3, 1,     // 527->541
    1, 1,   1,   1,   3,   3, 1,   1,  3, 3, 1, 0,   1, 1, 1, 1,  // 542->557
    1, 1,   3,   3,   1,   1, 0,   1,  3, 3, 0, 255, 1, 0, 0,     // 558->572
    1, 0,   1,   1,   1,   1, 3,   3,  1, 3, 0, 255, 3, 1, 1, 1,  // 573->588
    1, 255, 255, 1,   1,   1, 0,   3,  3, 3, 1, 1,   1, 1, 1,     // 589->604
    3, 1,   255, 255, 255, 3, 255, 255
};

// List over all vehicles with their passenger max counts
const SFixedArray<unsigned char, MODEL_NEXTRP + 1> g_ucMaxPassengersNextRp = {
    1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 3, 3, 1, // 6526->6546
    3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, // 6547->6567
    1, 3, 1, 3, 1, 1, 1, 3, 3, 1, 3, 1, 3, 1, 1, 1, 1, 3, 3, 1, 1, // 6568->6588
    3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 3, 3, 1, 3, 3, 3, // 6589->6609
    3, 3, 1, 3, 1, 3, 1, 3, 1, 1, 3, 1, 3, 3, 3, 1, 1, 1, 3, 1, 3, // 6610->6630
    1, 3, 3, 1, 1, 3, 3, 3, 1, 1, 1, 3, 3, 3, 1, 1, 3, 3, 1, 1, 1, // 6631->6651
    0, 1, 3, 1, 1, 3, 1, 1, 3, 1, 1, 3, 3, 3, 1, 3, 1, 1, 1, 1, 1, // 6652->6672
    1, 1, 1, 1, 3, 1, 3, 1, 1, 3, 3, 1, 1, 3, 3, 1, 3, 3, 1, 3, 3, // 6673->6693
    1, 1, 1, 3, 1, 1, 0, 0, 1, 3, 1, 1, 3, 3, 3, 3, 1, 3           // 6694->6711
};

const SFixedArray<unsigned char, 40> g_ucMaxPassengersNextRp2 = {
    3, 3, 1, 3, 1, 3, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 1, 1, 3, 1, 3, // 11682->11702
    3, 1, 1, 3, 3, 3, 1, 3, 1, 1, 1, 3, 3, 3, 3, 1, 3, 3, 3 // 11703->11721
};

const SFixedArray<uchar, 131> g_ucMaxPassengersBSG = {
    1, 1, 1, 1, 1, 1, 3, 1, 3, 3, 3, 1, 3, 3, 3, 1, 3, 1, 1, 3, 1, // 16000->16020
    3, 3, 3, 1, 1, 3, 1, 3, 3, 1, 3, 1 // 16021->16032
};

class CVehicleLimits
{
public:
    //
    // Limits
    //
    static bool IsStandardModel(unsigned long ulModel)    { return ulModel >= MIN_MODEL_STANDARD && ulModel <= MAX_MODEL_STANDARD; }
    static bool IsValidModelEditor(unsigned long ulModel) { return ulModel >= MIN_MODEL_EDITOR && ulModel <= MAX_MODEL_EDITOR; }
    static bool IsValidModelNextRp(unsigned long ulModel) { return ulModel >= MIN_MODEL_NEXTRP && ulModel <= MAX_MODEL_NEXTRP; }
    static bool IsValidModelNextRp2(unsigned long ulModel)
    {
        if (ulModel == 11693) // NEXTRP gandoni
            return false;

        return ulModel >= MIN_MODEL_NEXTRP2 && ulModel <= MAX_MODEL_NEXTRP2;
    }


    static bool IsValidModelBSG(unsigned long ulModel) { return ulModel >= MIN_MODEL_BSG && ulModel <= MAX_MODEL_BSG; }

    //
    // Others
    //
    static bool IsValidModelLimits(unsigned long ulModel)
    {
        return IsValidModelEditor(ulModel) || IsValidModelNextRp(ulModel) || IsValidModelNextRp2(ulModel) || IsValidModelBSG(ulModel);
    }

    static bool IsValidModel(unsigned long ulModel)
    {
        // Not Train Fix
        if (IsTrainModel(ulModel))
            return false;

        return IsStandardModel(ulModel) || IsValidModelLimits(ulModel);
    }

    static bool IsTrainModel(unsigned long ulModel)
    {
        return ulModel == 449 || ulModel == 537 || ulModel == 538 || ulModel == 569 || ulModel == 590 || ulModel == 570;
    }

    // Bike models the limits
    static bool IsBikeModelNew(unsigned long ulModel)
    {
        return ulModel == 6289  || ulModel == 6292  || ulModel == 6332 || ulModel == 6342 || ulModel == 6347 || ulModel == 6702 ||
               ulModel == 16104 || ulModel == 16105 || ulModel == 16106;
    }

    static bool IsValidNewTruck(unsigned long ulModel)
    {
        return ulModel == 6668 || ulModel == 6669 || ulModel == 6670 || ulModel == 6671 || ulModel == 16108;
    }

    static bool IsValidTank(unsigned long ulModel)
    {
        return ulModel == 432 || ulModel == 16122;
    }

    static bool IsMonsterTruck(unsigned long ulModel)
    {
        return ulModel == 16101;
    }

    // All bike model
    static bool IsBikeModel(unsigned long ulModel)
    {
        // Not model 471
        return ulModel == 448  || ulModel == 461  || ulModel == 462  || ulModel == 463 || ulModel == 468  || ulModel == 521  ||
               ulModel == 522  || ulModel == 523  || ulModel == 581  || ulModel == 586 || IsBikeModelNew(ulModel);
    }

    static bool IsSirenModel(unsigned long ulModel)
    {
        return ulModel == 596 || ulModel == 597 || ulModel == 598 || ulModel == 599 || ulModel == 490 || ulModel == 601 ||
               ulModel == 528 || ulModel == 407 || ulModel == 416 || ulModel == 433 || ulModel == 427 || ulModel == 544 ||
               ulModel == 523 || ulModel == 432 || ulModel == 423 || ulModel == 420 || ulModel == 438;
    }

    static unsigned char GetMaxPassenger(unsigned long ulModel)
    {
        // Valid model?
        if (IsStandardModel(ulModel))
        {
            return g_ucMaxPassengers[ulModel - MIN_MODEL_STANDARD];
        }

        // Valid model?
        if (IsValidModelNextRp(ulModel))
        {
            return g_ucMaxPassengersNextRp[ulModel - MIN_MODEL_NEXTRP];
        }

        if (IsValidModelNextRp2(ulModel))
        {
            return g_ucMaxPassengersNextRp2[ulModel - MIN_MODEL_NEXTRP2];
        }

        if (ulModel >= 16000 && ulModel <= 16032)
        {
            return g_ucMaxPassengersBSG[ulModel - 16000];
        }

        if (ulModel >= 16033 && ulModel <= 16130)
        {
            return 3;
        }

        // Valid model?
        if (IsValidModelEditor(ulModel) || IsValidModelBSG(ulModel))
        {
            return DEFAULT_PASSENGER;
        }

        // If invalid model then we return invalid
        return INVALID_PASSENGER;
    }

    static unsigned long GetParentModel(unsigned long ulModel)
    {
        if (ulModel == 16102)
            return 481;

        if (ulModel == 16103)
            return 548;

        if (ulModel == 11688 || ulModel == 11689 || ulModel == 11690 || ulModel == 11697 || ulModel == 11698 || ulModel == 11699 ||
            ulModel == 11701 || ulModel == 11704 || ulModel == 11705 || ulModel == 11709 || ulModel == 11711 || ulModel == 11712 ||
            ulModel == 11713 || ulModel == 11718)
        {
            return 477;
        }

        if (ulModel == 11691 || ulModel == 11692 || ulModel == 11693 || ulModel == 11694 || ulModel == 11695 || ulModel == 11696 ||
            ulModel == 11700 || ulModel == 11702 || ulModel == 11703 || ulModel == 11707 || ulModel == 11708 || ulModel == 11710 ||
            ulModel == 11714 || ulModel == 11715 || ulModel == 11716 || ulModel == 11717 || ulModel == 11719 || ulModel == 11720 ||
            ulModel == 11721)
        {
            return 466;
        }

        if (IsMonsterTruck(ulModel))
            return 556;

        if (IsBikeModelNew(ulModel))
            return 581;

        if (IsValidNewTruck(ulModel))
            return 515;

        if (IsValidTank(ulModel))
            return 432;

        if (!IsStandardModel(ulModel))
            return MIN_MODEL_STANDARD;

        return ulModel;
    }
};