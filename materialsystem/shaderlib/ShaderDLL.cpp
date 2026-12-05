#include "shaderlib/ShaderDLL.h"
#include "materialsystem/IShader.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/materialsystem_config.h"
#include "mathlib/mathlib.h"
#include "tier1/tier1.h"
#include "tier1/convar.h"
#include "utlvector.h"
#include "../IShaderSystem.h"
#include "shaderDLL_Global.h"
#include "shaderlib_cvar.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

IMaterialSystemHardwareConfig *g_pHardwareConfig = NULL;
const MaterialSystem_Config_t *g_pConfig = NULL;
IShaderSystem *g_pSLShaderSystem = NULL;


class CShaderDLL : public IShaderDLLInternal, public IShaderDLL
{
public:
	CShaderDLL();

	// IShaderDLLInternal
	virtual bool Connect( CreateInterfaceFn factory, bool bIsMaterialSystem );
	virtual void Disconnect( bool bIsMaterialSystem );
	virtual int ShaderCount() const;
	virtual IShader *GetShader( int nShader );

	virtual bool Connect( CreateInterfaceFn factory );
	virtual void Disconnect();

	// IShaderDLL
	virtual void InsertShader( IShader *pShader );

private:
	CUtlVector< IShader * > m_ShaderDict;
};


static CShaderDLL *s_pShaderDLL;

IShaderDLL *GetShaderDLL()
{
	if ( !s_pShaderDLL )
	{
		s_pShaderDLL = new CShaderDLL;
	}
	return s_pShaderDLL;
}

IShaderDLLInternal *GetShaderDLLInternal()
{
	if ( !s_pShaderDLL )
	{
		s_pShaderDLL = new CShaderDLL;
	}
	return s_pShaderDLL;
}

EXPOSE_INTERFACE_FN( (InstantiateInterfaceFn)GetShaderDLLInternal, IShaderDLLInternal, SHADER_DLL_INTERFACE_VERSION );


CShaderDLL::CShaderDLL()
{
	MathLib_Init( 2.2f, 2.2f, 0.0f, 2, true, true, true, true );
}

bool CShaderDLL::Connect( CreateInterfaceFn factory, bool bIsMaterialSystem )
{
	g_pHardwareConfig = (IMaterialSystemHardwareConfig *)factory( MATERIALSYSTEM_HARDWARECONFIG_INTERFACE_VERSION, NULL );
	g_pConfig = (const MaterialSystem_Config_t *)factory( MATERIALSYSTEM_CONFIG_VERSION, NULL );
	g_pSLShaderSystem = (IShaderSystem *)factory( SHADERSYSTEM_INTERFACE_VERSION, NULL );

	if ( !bIsMaterialSystem )
	{
		ConnectTier1Libraries( &factory, 1 );
		InitShaderLibCVars( factory );
	}

	return ( g_pConfig != NULL ) && ( g_pHardwareConfig != NULL ) && ( g_pSLShaderSystem != NULL );
}

void CShaderDLL::Disconnect( bool bIsMaterialSystem )
{
	if ( !bIsMaterialSystem )
	{
		ConVar_Unregister();
		DisconnectTier1Libraries();
	}

	g_pHardwareConfig = NULL;
	g_pConfig = NULL;
	g_pSLShaderSystem = NULL;
}

bool CShaderDLL::Connect( CreateInterfaceFn factory )
{
	return Connect( factory, false );
}

void CShaderDLL::Disconnect()
{
	Disconnect( false );
}

int CShaderDLL::ShaderCount() const
{
	return m_ShaderDict.Count();
}

IShader *CShaderDLL::GetShader( int nShader )
{
	if ( ( nShader < 0 ) || ( nShader >= m_ShaderDict.Count() ) )
		return NULL;

	return m_ShaderDict[nShader];
}

void CShaderDLL::InsertShader( IShader *pShader )
{
	Assert( pShader );
	m_ShaderDict.AddToTail( pShader );
}
