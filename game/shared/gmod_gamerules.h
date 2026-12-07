#ifndef GMOD_GAMERULES_H
#define GMOD_GAMERULES_H
#pragma once

#include "gamerules.h"
#include "hl2mp/hl2mp_gamerules.h"

#ifdef CLIENT_DLL

	#define CGMODRules C_GMODRules

#else

	#include "takedamageinfo.h"

#endif


class CLuaObject;

//
// gmod_gamerules.h
//

class CGMODRules : public CHL2MPRules
{
public:
	DECLARE_CLASS( CGMODRules, CHL2MPRules );

	CGMODRules();
	virtual ~CGMODRules() {};

#ifdef CLIENT_DLL

	virtual void Update( float frametime );
	virtual bool ShouldCollide( int, int );
	virtual const unsigned char* GetEncryptionKey();
	virtual void Precache();
	virtual void Think();
	virtual void CreateStandardEntities();
	virtual void DeathNotice( C_BasePlayer *pVictim, const CTakeDamageInfo &info );
	virtual const char* GetGameDescription();
	virtual void ClientDisconnected( edict_t *pClient );
	virtual bool ClientCommand( C_BaseEntity *pEdict, const CCommand &args );
	virtual bool FPlayerCanTakeDamage( C_BasePlayer *pPlayer, C_BaseEntity *pAttacker );
	virtual bool ShouldAutoAim( C_BasePlayer *pPlayer, edict_t *target );
	virtual bool FlPlayerFallDeathDoesScreenFade( C_BasePlayer *pl );

#else

	virtual void LevelInitPreEntity();

	virtual bool ShouldCollide( int, int );
	virtual const unsigned char* GetEncryptionKey();
	virtual void Precache();
	virtual void Think();
	virtual void OnSkillLevelChanged( int );
	virtual bool IsTeamplay();
	virtual const char* GetGameDescription();
	virtual void ClientDisconnected( edict_t *pClient );
	virtual float FlPlayerFallDamage( CBasePlayer *pPlayer );
	virtual bool FPlayerCanTakeDamage( CBasePlayer *pPlayer, CBaseEntity *pAttacker );
	virtual bool ShouldAutoAim( CBasePlayer *pPlayer, edict_t *target );
	virtual bool FlPlayerFallDeathDoesScreenFade( CBasePlayer *pl );
	virtual bool ClientCommand( CBaseEntity *pEdict, const CCommand &args );
	virtual void ClientSettingsChanged( CBasePlayer *pPlayer );
	virtual void DeathNotice( CBasePlayer *pVictim, const CTakeDamageInfo &info );
	virtual bool CanHavePlayerItem( CBasePlayer *pPlayer, CBaseCombatWeapon *pItem );
	virtual bool CanHaveItem( CBasePlayer *pPlayer, CItem *pItem );
	virtual int ItemShouldRespawn( CItem *pItem );
	virtual void InitDefaultAIRelationships();
	virtual const char* AIClassText( int classType );
	virtual void CreateStandardEntities();
	virtual bool ShouldBurningPropsEmitLight();
	virtual void CleanUpMap( CLuaObject &callback );
	virtual bool IsAlyxInDarknessMode();

#endif

private:

	CNetworkVar( float, m_fTimeScale );
	CNetworkVar( int, m_iSkillLevel );
	CUtlVector<EHANDLE> m_hUnused;
	int m_iLastSkillConVarValue;
	float m_flLastHealthDropTime;
	float m_flLastGrenadeDropTime;
};

inline CGMODRules* GMODGameRules()
{
	return static_cast<CGMODRules*>(g_pGameRules);
}

#endif // GMOD_GAMERULES_H
