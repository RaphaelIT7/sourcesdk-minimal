//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Client-side base for doors and other toggle entities.
//
// $NoKeywords: $
//=============================================================================//
#if !defined( C_BASETOGGLE_H )
#define C_BASETOGGLE_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseentity.h"

class C_BaseToggle : public C_BaseEntity
{
public:
	DECLARE_CLASS( C_BaseToggle, C_BaseEntity );

	virtual void GetGroundVelocityToApply( Vector &vecGroundVel );
	virtual C_BaseEntity *GetPredictionOwner( void );
	virtual bool PredictionIsPhysicallySimulated( void );

	CBaseHandle		m_hPredictionOwner;
	Vector			m_vecMoveStart;
	float			m_flMoveStartTime;
	Vector			m_vecFinalDest;
	int				m_movementType;
	float			m_flMoveTargetTime;
	bool			m_bWasMoving;
};

#endif // C_BASETOGGLE_H
