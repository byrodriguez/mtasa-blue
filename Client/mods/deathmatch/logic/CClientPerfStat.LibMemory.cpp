/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/deathmatch/logic/CClientPerfStat.LibMemory.cpp
 *  PURPOSE:     Performance stats manager class
 *
 *  Multi Theft Auto is available from http://www.multitheftauto.com/
 *
 *****************************************************************************/

#include "StdInc.h"
#include "CDynamicLibrary.h"

namespace
{
    //
    // CLibMemory
    //
    class CLibMemory
    {
    public:
        CLibMemory() { memset(this, 0, sizeof(*this)); }

        int Delta;
        int Current;
        int Max;
    };

    typedef std::map<SString, CLibMemory> CLibMemoryMap;
    class CAllLibMemory
    {
    public:
        CLibMemoryMap LibMemoryMap;
    };

    typedef unsigned long (*PFNGETALLOCSTATS)(uint, void*, unsigned long);

    struct CLibraryInfo
    {
        SString          strName;
        CDynamicLibrary* pLibrary;
        PFNGETALLOCSTATS pfnGetAllocStats;
    };
}            // namespace

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl
//
//
//
///////////////////////////////////////////////////////////////
class CClientPerfStatLibMemoryImpl : public CClientPerfStatLibMemory
{
public:
    CClientPerfStatLibMemoryImpl();
    virtual ~CClientPerfStatLibMemoryImpl();

    // CClientPerfStatModule
    virtual const SString& GetCategoryName();
    virtual void           DoPulse();
    virtual void           GetStats(CClientPerfStatResult* pOutResult, const std::map<SString, int>& optionMap, const SString& strFilter);

    // CClientPerfStatLibMemory

    // CClientPerfStatLibMemoryImpl
    void UpdateLibMemory(const SString& strLibName, int iMemUsed, int iMemUsedMax);
    void GetLibMemoryStats(CClientPerfStatResult* pResult, const std::map<SString, int>& strOptionMap, const SString& strFilter);

    SString                   m_strCategoryName;
    CAllLibMemory             AllLibMemory;
    std::vector<CLibraryInfo> m_LibraryList;
};

///////////////////////////////////////////////////////////////
//
// Temporary home for global object
//
//
//
///////////////////////////////////////////////////////////////
static CClientPerfStatLibMemoryImpl* g_pClientPerfStatLibMemoryImp = NULL;

CClientPerfStatLibMemory* CClientPerfStatLibMemory::GetSingleton()
{
    if (!g_pClientPerfStatLibMemoryImp)
        g_pClientPerfStatLibMemoryImp = new CClientPerfStatLibMemoryImpl();
    return g_pClientPerfStatLibMemoryImp;
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::CClientPerfStatLibMemoryImpl
//
//
//
///////////////////////////////////////////////////////////////
CClientPerfStatLibMemoryImpl::CClientPerfStatLibMemoryImpl()
{
    m_strCategoryName = xorstr_("Lib memory");
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::CClientPerfStatLibMemoryImpl
//
//
//
///////////////////////////////////////////////////////////////
CClientPerfStatLibMemoryImpl::~CClientPerfStatLibMemoryImpl()
{
    for (unsigned int i = 0; i < m_LibraryList.size(); i++)
    {
        CLibraryInfo& info = m_LibraryList[i];
        SAFE_DELETE(info.pLibrary);
    }
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::GetCategoryName
//
//
//
///////////////////////////////////////////////////////////////
const SString& CClientPerfStatLibMemoryImpl::GetCategoryName()
{
    return m_strCategoryName;
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::UpdateLibMemory
//
//
//
///////////////////////////////////////////////////////////////
void CClientPerfStatLibMemoryImpl::UpdateLibMemory(const SString& strLibName, int iMemUsed, int iMemUsedMax)
{
    CLibMemory* pLibMemory = MapFind(AllLibMemory.LibMemoryMap, strLibName);
    if (!pLibMemory)
    {
        MapSet(AllLibMemory.LibMemoryMap, strLibName, CLibMemory());
        pLibMemory = MapFind(AllLibMemory.LibMemoryMap, strLibName);
    }

    pLibMemory->Delta += iMemUsed - pLibMemory->Current;
    pLibMemory->Current = iMemUsed;
    pLibMemory->Max = std::max(pLibMemory->Max, iMemUsedMax);
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::DoPulse
//
//
//
///////////////////////////////////////////////////////////////
void CClientPerfStatLibMemoryImpl::DoPulse()
{
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::GetStats
//
//
//
///////////////////////////////////////////////////////////////
void CClientPerfStatLibMemoryImpl::GetStats(CClientPerfStatResult* pResult, const std::map<SString, int>& optionMap, const SString& strFilter)
{
    pResult->Clear();
    GetLibMemoryStats(pResult, optionMap, strFilter);
}

///////////////////////////////////////////////////////////////
//
// CClientPerfStatLibMemoryImpl::GetLibMemoryStats
//
//
//
///////////////////////////////////////////////////////////////
void CClientPerfStatLibMemoryImpl::GetLibMemoryStats(CClientPerfStatResult* pResult, const std::map<SString, int>& strOptionMap, const SString& strFilter)
{
    //
    // Set option flags
    //
    bool bHelp = MapContains(strOptionMap, xorstr_("h"));
    bool bMoreInfo = MapContains(strOptionMap, xorstr_("i"));
    bool bTopTags = MapContains(strOptionMap, xorstr_("t"));

    //
    // Process help
    //
    if (bHelp)
    {
        pResult->AddColumn(xorstr_("Lib memory help"));
        pResult->AddRow()[0] = xorstr_("Option h - This help");
        pResult->AddRow()[0] = xorstr_("Option t - Top allocations");
        pResult->AddRow()[0] = xorstr_("Option i - More information");
        return;
    }

    // Fetch mem stats from dlls
    {
        if (m_LibraryList.size() == 0)
        {
            struct
            {
                bool        bModDir;
                const char* szName;
            } libs[] = {
                {false, "cgui"}, {false, "core"}, {true, "client"}, {false, "game_sa"}, {false, "multiplayer_sa"}, {false, "netc"}, {false, "xmll"},
            };

            for (unsigned int i = 0; i < NUMELMS(libs); i++)
            {
                CLibraryInfo info;
                bool         bModDir = libs[i].bModDir;
                info.strName = libs[i].szName;
                #if MTA_DEBUG
                info.strName += "_d";
                #endif
                #ifdef WIN32
                info.strName += ".dll";
                #else
                info.strName += ".so";
                #endif
                info.pLibrary = new CDynamicLibrary();

                SString strPathFilename;
                if (bModDir)
                    strPathFilename = CalcMTASAPath(PathJoin(xorstr_("mods"), xorstr_("deathmatch"), info.strName));
                else
                    strPathFilename = CalcMTASAPath(PathJoin(xorstr_("mta"), info.strName));

                if (info.pLibrary->Load(strPathFilename))
                {
                    info.pfnGetAllocStats = reinterpret_cast<PFNGETALLOCSTATS>(info.pLibrary->GetProcedureAddress(xorstr_("GetAllocStats")));
                    if (info.pfnGetAllocStats)
                    {
                        m_LibraryList.push_back(info);
                        continue;
                    }
                }
                delete info.pLibrary;
            }
        }

        for (unsigned int i = 0; i < m_LibraryList.size(); i++)
        {
            CLibraryInfo& info = m_LibraryList[i];
            unsigned long stats[9];
            unsigned long numgot = info.pfnGetAllocStats(0, stats, NUMELMS(stats));
            if (numgot >= 2)
                UpdateLibMemory(info.strName, (stats[0] + 1023) / 1024, (stats[1] + 1023) / 1024);
        }
    }

    pResult->AddColumn(xorstr_("name"));
    pResult->AddColumn(xorstr_("change"));
    pResult->AddColumn(xorstr_("current"));
    pResult->AddColumn(xorstr_("max"));

    if (bMoreInfo)
    {
        pResult->AddColumn(xorstr_("ActiveAllocs"));
        pResult->AddColumn(xorstr_("DupeAllocs"));
        pResult->AddColumn(xorstr_("UniqueAllocs"));
        pResult->AddColumn(xorstr_("ReAllocs"));
        pResult->AddColumn(xorstr_("Frees"));
        pResult->AddColumn(xorstr_("UnmatchedFrees"));
        pResult->AddColumn(xorstr_("DupeMem"));
    }
    else if (bTopTags)
    {
        pResult->AddColumn(xorstr_("1"));
        pResult->AddColumn(xorstr_("2"));
        pResult->AddColumn(xorstr_("3"));
        pResult->AddColumn(xorstr_("4"));
        pResult->AddColumn(xorstr_("5"));
    }

    // Calc totals
    if (strFilter == "")
    {
        int calcedCurrent = 0;
        int calcedDelta = 0;
        int calcedMax = 0;
        for (CLibMemoryMap::iterator iter = AllLibMemory.LibMemoryMap.begin(); iter != AllLibMemory.LibMemoryMap.end(); ++iter)
        {
            CLibMemory& LibMemory = iter->second;
            calcedCurrent += LibMemory.Current;
            calcedDelta += LibMemory.Delta;
            calcedMax += LibMemory.Max;
        }

        // Add row
        SString* row = pResult->AddRow();

        int c = 0;
        row[c++] = xorstr_("Lib totals");

        if (labs(calcedDelta) >= 1)
        {
            row[c] = SString(xorstr_("%d KB"), calcedDelta);
            calcedDelta = 0;
        }
        c++;

        row[c++] = SString(xorstr_("%d KB"), calcedCurrent);
        row[c++] = SString(xorstr_("%d KB"), calcedMax);
    }

    // For each lib
    for (CLibMemoryMap::iterator iter = AllLibMemory.LibMemoryMap.begin(); iter != AllLibMemory.LibMemoryMap.end(); ++iter)
    {
        CLibMemory&    LibMemory = iter->second;
        const SString& strName = iter->first;

        // Apply filter
        if (strFilter != "" && strName.find(strFilter) == SString::npos)
            continue;

        SString* row = pResult->AddRow();

        int c = 0;
        row[c++] = strName;

        if (labs(LibMemory.Delta) >= 1)
        {
            row[c] = SString(xorstr_("%d KB"), LibMemory.Delta);
            LibMemory.Delta = 0;
        }
        c++;

        row[c++] = SString(xorstr_("%d KB"), LibMemory.Current);
        row[c++] = SString(xorstr_("%d KB"), LibMemory.Max);

        if (bMoreInfo)
        {
            for (unsigned int i = 0; i < m_LibraryList.size(); i++)
            {
                CLibraryInfo& info = m_LibraryList[i];
                if (strName == info.strName)
                {
                    unsigned long stats[9];
                    unsigned long numgot = info.pfnGetAllocStats(0, stats, NUMELMS(stats));
                    if (numgot >= 9)
                    {
                        row[c++] = SString(xorstr_("%d"), stats[2]);
                        row[c++] = SString(xorstr_("%d"), stats[3]);
                        row[c++] = SString(xorstr_("%d"), stats[4]);
                        row[c++] = SString(xorstr_("%d"), stats[5]);
                        row[c++] = SString(xorstr_("%d"), stats[6]);
                        row[c++] = SString(xorstr_("%d"), stats[7]);
                        row[c++] = SString(xorstr_("%d KB"), (stats[8] + 1023) / 1024);
                    }
                    break;
                }
            }
        }
        else if (bTopTags)
        {
            for (unsigned int i = 0; i < m_LibraryList.size(); i++)
            {
                CLibraryInfo& info = m_LibraryList[i];
                if (strName == info.strName)
                {
                    SAllocTrackingTagInfo stats[5];
                    unsigned long         numgot = info.pfnGetAllocStats(1, stats, NUMELMS(stats));
                    for (uint i = 0; i < numgot && i < 5; i++)
                    {
                        const SAllocTrackingTagInfo& info = stats[i];
                        row[c++] = SString(xorstr_("[%d KB (%d) {%s}]"), info.size / 1024, info.countAllocs, info.tag);
                    }
                    break;
                }
            }
        }
    }
}
