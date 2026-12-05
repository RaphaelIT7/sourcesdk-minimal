#include "icvar.h"
#include "tier1/convar.h"
#include "shaderlib_cvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class CShaderLibConVarAccessor : public IConCommandBaseAccessor
{
public:
	virtual bool RegisterConCommandBase( ConCommandBase *pCommand )
	{
		g_pCVar->RegisterConCommand( pCommand );

		// values given on the command line win
		const char *pValue = g_pCVar->GetCommandLineValue( pCommand->GetName() );
		if ( pValue && !pCommand->IsCommand() )
		{
			static_cast<ConVar *>( pCommand )->SetValue( pValue );
		}
		return true;
	}
};

CShaderLibConVarAccessor g_ConVarAccessor;

void InitShaderLibCVars( CreateInterfaceFn cvarFactory )
{
	if ( g_pCVar )
	{
		ConVar_Register( FCVAR_MATERIAL_SYSTEM_THREAD, &g_ConVarAccessor );
	}
}
