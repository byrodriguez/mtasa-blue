/*****************************************************************************
 *
 *  PROJECT:     Multi Theft Auto v1.0
 *               (Shared logic for modifications)
 *  LICENSE:     See LICENSE in the top level directory
 *  FILE:        mods/shared_logic/CClientProjectile.cpp
 *  PURPOSE:     Projectile entity class
 *
 *****************************************************************************/

#include <StdInc.h>
#include <game/CProjectileInfo.h>

#define AIRBOMB_MAX_LIFETIME 60000

/* An instance of this class is created when GTA creates a projectile, it automatically
   destroys itself when GTA is finished with the projectile, this could/should eventually be
   used as a server created element and streamed.
*/
CClientProjectile::CClientProjectile(class CClientManager* pManager, CProjectile* pProjectile, CProjectileInfo* pProjectileInfo, CClientEntity* pCreator,
                                     CClientEntity* pTarget, eWeaponType weaponType, CVector* pvecOrigin, CVector* pvecTarget, float fForce, bool bLocal)
    : ClassInit(this), CClientEntity(INVALID_ELEMENT_ID)
{
    CClientEntityRefManager::AddEntityRefs(ENTITY_REF_DEBUG(this, xorstr_("CClientProjectile")), &m_pCreator, &m_pTarget, NULL);

    m_pManager = pManager;
    m_pProjectileManager = pManager->GetProjectileManager();
    m_pProjectile = pProjectile;
    m_pProjectileInfo = pProjectileInfo;

    SetTypeName(xorstr_("projectile"));

    m_pCreator = pCreator;
    m_pTarget = pTarget;
    m_weaponType = weaponType;

    m_pvecOrigin = pvecOrigin ? new CVector(*pvecOrigin) : nullptr;
    m_pvecTarget = pvecTarget ? new CVector(*pvecTarget) : nullptr;

    m_fForce = fForce;
    m_bLocal = bLocal;
    m_llCreationTime = GetTickCount64_();

    m_pInitiateData = nullptr;
    m_bInitiate = true;

    m_pProjectileManager->AddToList(this);
    m_bLinked = true;

    if (pCreator)
    {
        switch (pCreator->GetType())
        {
            case CCLIENTPLAYER:
            case CCLIENTPED:
                static_cast<CClientPed*>(pCreator)->AddProjectile(this);
                break;
            case CCLIENTVEHICLE:
                static_cast<CClientVehicle*>(pCreator)->AddProjectile(this);
                break;
            default:
                break;
        }
    }
}

CClientProjectile::~CClientProjectile()
{
    // If our creator is getting destroyed, this should be null
    if (m_pCreator)
    {
        switch (m_pCreator->GetType())
        {
            case CCLIENTPLAYER:
            case CCLIENTPED:
                static_cast<CClientPed*>((CClientEntity*)m_pCreator)->RemoveProjectile(this);
                break;
            case CCLIENTVEHICLE:
                static_cast<CClientVehicle*>((CClientEntity*)m_pCreator)->RemoveProjectile(this);
                break;
            default:
                break;
        }
    }

    if (m_pvecOrigin)
        delete m_pvecOrigin;
    if (m_pvecTarget)
        delete m_pvecTarget;

    if (m_pInitiateData)
        delete m_pInitiateData;

    Unlink();

    SAFE_DELETE(m_pProjectile);

    CClientEntityRefManager::RemoveEntityRefs(0, &m_pCreator, &m_pTarget, nullptr);
}

void CClientProjectile::Unlink()
{
    // Are we still linked? (this bool will be set to false when our manager is being destroyed)
    if (m_bLinked)
    {
        m_pProjectileManager->RemoveFromList(this);
        m_bLinked = false;
        SAFE_DELETE(m_pProjectile);
    }
}

void CClientProjectile::DoPulse()
{
    // We use initiate data to set values on creation (as it doesn't exist until a frame after our projectile hook)
    if (m_bInitiate)
    {
        if (m_pInitiateData)
        {
            if (m_pInitiateData->pvecPosition)
                SetPosition(*m_pInitiateData->pvecPosition);
            if (m_pInitiateData->pvecRotation)
                SetRotationRadians(*m_pInitiateData->pvecRotation);
            if (m_pInitiateData->pvecVelocity)
                SetVelocity(*m_pInitiateData->pvecVelocity);
            if (m_pInitiateData->usModel)
                SetModel(m_pInitiateData->usModel);
        }

        // Handle net sync and script event
        g_pClientGame->ProjectileInitiateHandler(this);

        m_bInitiate = false;
    }

    // Update our position/rotation if we're attached
    DoAttaching();

    if (m_bCorrected == false && m_pProjectile && m_weaponType == eWeaponType::WEAPONTYPE_REMOTE_SATCHEL_CHARGE)
    {
        m_bCorrected = m_pProjectile->CorrectPhysics();
    }
}

void CClientProjectile::Initiate(CVector& vecPosition, CVector& vecRotation, CVector& vecVelocity, unsigned short usModel)
{
    dassert(!m_pInitiateData);

    // Store our initiation data
    m_pInitiateData = new CProjectileInitiateData;
    m_pInitiateData->pvecPosition = new CVector(vecPosition);

    m_pInitiateData->pvecRotation = vecRotation != CVector(0, 0, 0) ? new CVector(vecRotation) : nullptr;
    m_pInitiateData->pvecVelocity = vecVelocity != CVector(0, 0, 0) ? new CVector(vecVelocity) : nullptr;

    m_pInitiateData->usModel = usModel;
}

void CClientProjectile::Destroy(bool bBlow)
{
    if (m_pProjectile)
    {
        m_pProjectile->Destroy(bBlow);
    }
}

bool CClientProjectile::IsActive()
{
    // Ensure airbomb is cleaned up
    if (m_weaponType == WEAPONTYPE_FREEFALL_BOMB && GetTickCount64_() - m_llCreationTime > AIRBOMB_MAX_LIFETIME)
        return false;
    return (m_pProjectile && m_pProjectileInfo->IsActive());
}

bool CClientProjectile::GetMatrix(CMatrix& matrix) const
{
    if (m_pProjectile)
    {
        if (m_pProjectile->GetMatrix(&matrix))
        {
            // Jax: If the creator is a ped, we need to invert X and Y on Direction and Was for CMultiplayer::ConvertMatrixToEulerAngles
            if (m_pCreator && IS_PED(m_pCreator))
            {
                matrix.vFront.fX = 0.0f - matrix.vFront.fX;
                matrix.vFront.fY = 0.0f - matrix.vFront.fY;
                matrix.vUp.fX = 0.0f - matrix.vUp.fX;
                matrix.vUp.fY = 0.0f - matrix.vUp.fY;
            }
            return true;
        }
    }
    return false;
}

bool CClientProjectile::SetMatrix(const CMatrix& matrix_)
{
    CMatrix matrix(matrix_);

    // Jax: If the creator is a ped, we need to invert X and Y on Direction and Was for CMultiplayer::ConvertEulerAnglesToMatrix
    if (m_pCreator && IS_PED(m_pCreator))
    {
        matrix.vFront.fX = 0.0f - matrix.vFront.fX;
        matrix.vFront.fY = 0.0f - matrix.vFront.fY;
        matrix.vUp.fX = 0.0f - matrix.vUp.fX;
        matrix.vUp.fY = 0.0f - matrix.vUp.fY;
    }

    if (m_pProjectile)
        m_pProjectile->SetMatrix(&matrix);
    return true;
}

void CClientProjectile::GetPosition(CVector& vecPosition) const
{
    vecPosition = m_pProjectile ? *m_pProjectile->GetPosition() : CVector();
}

void CClientProjectile::SetPosition(const CVector& vecPosition)
{
    if (m_pProjectile)
        m_pProjectile->SetPosition(const_cast<CVector*>(&vecPosition));
}

void CClientProjectile::GetRotationRadians(CVector& vecRotation) const
{
    CMatrix matrix;
    GetMatrix(matrix);
    g_pMultiplayer->ConvertMatrixToEulerAngles(matrix, vecRotation.fX, vecRotation.fY, vecRotation.fZ);
}

void CClientProjectile::GetRotationDegrees(CVector& vecRotation) const
{
    GetRotationRadians(vecRotation);
    ConvertRadiansToDegrees(vecRotation);
}

void CClientProjectile::SetRotationRadians(const CVector& vecRotation)
{
    CMatrix matrix;
    GetPosition(matrix.vPos);
    g_pMultiplayer->ConvertEulerAnglesToMatrix(matrix, vecRotation.fX, vecRotation.fY, vecRotation.fZ);
    SetMatrix(matrix);
}

void CClientProjectile::SetRotationDegrees(const CVector& vecRotation)
{
    CVector vecTemp = vecRotation;
    ConvertDegreesToRadians(vecTemp);
    SetRotationRadians(vecTemp);
}

void CClientProjectile::GetVelocity(CVector& vecVelocity)
{
    if (m_pProjectile)
        m_pProjectile->GetMoveSpeed(&vecVelocity);
    else
        vecVelocity = CVector();
}

void CClientProjectile::SetVelocity(CVector& vecVelocity)
{
    if (m_pProjectile)
        m_pProjectile->SetMoveSpeed(&vecVelocity);
}

unsigned short CClientProjectile::GetModel()
{
    return m_pProjectile ? m_pProjectile->GetModelIndex() : 0;
}

void CClientProjectile::SetModel(unsigned short usModel)
{
    if (m_pProjectile)
        m_pProjectile->SetModelIndex(usModel);
}

void CClientProjectile::SetCounter(DWORD dwCounter)
{
    if (m_pProjectile)
        m_pProjectileInfo->SetCounter(dwCounter);
}

DWORD CClientProjectile::GetCounter()
{
    return m_pProjectile ? m_pProjectileInfo->GetCounter() : 0;
}

CClientEntity* CClientProjectile::GetSatchelAttachedTo()
{
    if (!m_pProjectile)
        return nullptr;

    auto pAttachedToSA = m_pProjectile->GetAttachedEntity();
    if (!pAttachedToSA)
        return nullptr;

    
    return g_pGame->GetPools()->GetClientEntity(reinterpret_cast<DWORD*>(pAttachedToSA->GetInterface()));
}
