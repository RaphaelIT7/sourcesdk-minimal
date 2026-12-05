#include "shaderlib/BaseShader.h"
#include "shaderlib/ShaderDLL.h"
#include "shaderlib/cshader.h"
#include "tier0/dbg.h"
#include "materialsystem/imaterial.h"
#include "materialsystem/imaterialvar.h"
#include "materialsystem/itexture.h"
#include "materialsystem/ishaderapi.h"
#include "materialsystem/imaterialsystemhardwareconfig.h"
#include "materialsystem/materialsystem_config.h"
#include "mathlib/vmatrix.h"
#include "tier1/convar.h"
#include "tier1/strtools.h"
#include "../IShaderSystem.h"
#include "shaderDLL_Global.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


static ConVar mat_fullbright( "mat_fullbright", "0", FCVAR_CHEAT );

bool g_shaderConfigDumpEnable = false;

const char *CBaseShader::s_pTextureGroupName = NULL;
IMaterialVar **CBaseShader::s_ppParams;
IShaderShadow *CBaseShader::s_pShaderShadow;
IShaderDynamicAPI *CBaseShader::s_pShaderAPI;
IShaderInit *CBaseShader::s_pShaderInit;
int CBaseShader::s_nModulationFlags;
CMeshBuilder *CBaseShader::s_pMeshBuilder;


// 0x1800cace0 in 2026.09.17
static ShaderParamInfo_t s_StandardParams[NUM_SHADER_MATERIAL_VARS] =
{
	{ "$flags",					"flags",				SHADER_PARAM_TYPE_INTEGER,	"0",				SHADER_PARAM_NOT_EDITABLE },
	{ "$flags_defined",			"flags_defined",		SHADER_PARAM_TYPE_INTEGER,	"0",				SHADER_PARAM_NOT_EDITABLE },
	{ "$flags2",				"flags2",				SHADER_PARAM_TYPE_INTEGER,	"0",				SHADER_PARAM_NOT_EDITABLE },
	{ "$flags_defined2",		"flags2_defined",		SHADER_PARAM_TYPE_INTEGER,	"0",				SHADER_PARAM_NOT_EDITABLE },
	{ "$color",					"color",				SHADER_PARAM_TYPE_COLOR,	"[1 1 1]",			0 },
	{ "$alpha",					"alpha",				SHADER_PARAM_TYPE_FLOAT,	"1.0",				0 },
	{ "$basetexture",			"Base Texture with lighting built in",	SHADER_PARAM_TYPE_TEXTURE,	"shadertest/BaseTexture",	0 },
	{ "$frame",					"Animation Frame",		SHADER_PARAM_TYPE_INTEGER,	"0",				0 },
	{ "$basetexturetransform",	"Base Texture Texcoord Transform",		SHADER_PARAM_TYPE_MATRIX,	"center .5 .5 scale 1 1 rotate 0 translate 0 0",	0 },
	{ "$flashlighttexture",		"flashlight spotlight shape texture",	SHADER_PARAM_TYPE_TEXTURE,	"effects/flashlight001",	SHADER_PARAM_NOT_EDITABLE },
	{ "$flashlighttextureframe",	"Animation Frame for $flashlight",	SHADER_PARAM_TYPE_INTEGER,	"0",				SHADER_PARAM_NOT_EDITABLE },
	{ "$color2",				"color2",				SHADER_PARAM_TYPE_COLOR,	"[1 1 1]",			0 },
	{ "$srgbtint",				"tint value to be applied when running on new-style srgb parts",	SHADER_PARAM_TYPE_COLOR,	"[1 1 1]",	0 },
};


CBaseShader::CBaseShader()
{
	GetShaderDLL()->InsertShader( this );
}


//-----------------------------------------------------------------------------
// Parameters. GMod's build checks the index
//-----------------------------------------------------------------------------
int CBaseShader::GetNumParams() const
{
	return NUM_SHADER_MATERIAL_VARS;
}

char const *CBaseShader::GetParamName( int nParamIndex ) const
{
	if ( nParamIndex < 0 || nParamIndex >= NUM_SHADER_MATERIAL_VARS )
		return NULL;

	return s_StandardParams[nParamIndex].m_pName;
}

const char *CBaseShader::GetParamHelp( int nParamIndex ) const
{
	if ( nParamIndex < 0 || nParamIndex >= NUM_SHADER_MATERIAL_VARS )
		return NULL;

	return s_StandardParams[nParamIndex].m_pHelp;
}

const char *CBaseShader::GetParamDefault( int nParamIndex ) const
{
	if ( nParamIndex < 0 || nParamIndex >= NUM_SHADER_MATERIAL_VARS )
		return NULL;

	return s_StandardParams[nParamIndex].m_pDefaultValue;
}

int CBaseShader::GetParamFlags( int nParamIndex ) const
{
	if ( nParamIndex < 0 || nParamIndex >= NUM_SHADER_MATERIAL_VARS )
		return 0;

	return s_StandardParams[nParamIndex].m_nFlags;
}

ShaderParamType_t CBaseShader::GetParamType( int nParamIndex ) const
{
	if ( nParamIndex < 0 || nParamIndex >= NUM_SHADER_MATERIAL_VARS )
	{
		Error( "CBaseShader::GetParamType unrecoverable error!" );
	}

	return s_StandardParams[nParamIndex].m_Type;
}

int CBaseShader::FindParamIndex( const char *pName ) const
{
	int nNumParams = GetNumParams();
	for ( int i = 0; i < nNumParams; i++ )
	{
		if ( Q_strnicmp( GetParamName( i ), pName, 64 ) == 0 )
			return i;
	}
	return -1;
}


//-----------------------------------------------------------------------------
// Entry points from materialsystem
//-----------------------------------------------------------------------------
void CBaseShader::InitShaderParams( IMaterialVar **ppParams, const char *pMaterialName )
{
	s_ppParams = ppParams;

	OnInitShaderParams( ppParams, pMaterialName );

	s_ppParams = NULL;
}

void CBaseShader::InitShaderInstance( IMaterialVar **ppParams, IShaderInit *pShaderInit, const char *pMaterialName, const char *pTextureGroupName )
{
	s_ppParams = ppParams;
	s_pShaderInit = pShaderInit;
	s_pTextureGroupName = pTextureGroupName;

	OnInitShaderInstance( ppParams, pShaderInit, pMaterialName );

	s_pTextureGroupName = NULL;
	s_ppParams = NULL;
	s_pShaderInit = NULL;
}

void CBaseShader::DrawElements( IMaterialVar **ppParams, int nModulationFlags, IShaderShadow *pShaderShadow, IShaderDynamicAPI *pShaderAPI,
	VertexCompressionType_t vertexCompression, CBasePerMaterialContextData **pContextDataPtr )
{
	s_ppParams = ppParams;
	s_pShaderAPI = pShaderAPI;
	s_pShaderShadow = pShaderShadow;
	s_nModulationFlags = nModulationFlags;
	s_pMeshBuilder = pShaderAPI ? pShaderAPI->GetVertexModifyBuilder() : NULL;

	if ( IsSnapshotting() )
	{
		SetInitialShadowState();
	}

	OnDrawElements( ppParams, pShaderShadow, pShaderAPI, vertexCompression, pContextDataPtr );

	s_nModulationFlags = 0;
	s_ppParams = NULL;
	s_pShaderAPI = NULL;
	s_pShaderShadow = NULL;
	s_pMeshBuilder = NULL;
}

int CBaseShader::ComputeModulationFlags( IMaterialVar **params, IShaderDynamicAPI *pShaderAPI )
{
	s_pShaderAPI = pShaderAPI;

	int mod = 0;
	if ( GetAlpha( params ) < 1.0f )
	{
		mod |= SHADER_USING_ALPHA_MODULATION;
	}

	float color[3];
	GetColorParameter( params, color );

	if ( ( color[0] != 1.0 ) || ( color[1] != 1.0 ) || ( color[2] != 1.0 ) )
	{
		mod |= SHADER_USING_COLOR_MODULATION;
	}

	if ( UsingFlashlight( params ) )
	{
		mod |= SHADER_USING_FLASHLIGHT;
	}

	if ( UsingEditor( params ) )
	{
		mod |= SHADER_USING_EDITOR;
	}

	if ( IS_FLAG2_SET( MATERIAL_VAR2_USE_FIXED_FUNCTION_BAKED_LIGHTING ) && IS_FLAG2_SET( MATERIAL_VAR2_NEEDS_BAKED_LIGHTING_SNAPSHOTS ) )
	{
		mod |= SHADER_USING_FIXED_FUNCTION_BAKED_LIGHTING;
	}

	s_pShaderAPI = NULL;

	return mod;
}

bool CBaseShader::NeedsPowerOfTwoFrameBufferTexture( IMaterialVar **params, bool bCheckSpecificToThisFrame ) const
{
	return CShader_IsFlag2Set( params, MATERIAL_VAR2_NEEDS_POWER_OF_TWO_FRAME_BUFFER_TEXTURE );
}

bool CBaseShader::NeedsFullFrameBufferTexture( IMaterialVar **params, bool bCheckSpecificToThisFrame ) const
{
	return CShader_IsFlag2Set( params, MATERIAL_VAR2_NEEDS_FULL_FRAME_BUFFER_TEXTURE );
}

bool CBaseShader::IsTranslucent( IMaterialVar **params ) const
{
	return IS_FLAG_SET( MATERIAL_VAR_TRANSLUCENT );
}


//-----------------------------------------------------------------------------
// Snapshot state
//-----------------------------------------------------------------------------
void CBaseShader::SetInitialShadowState()
{
	s_pShaderShadow->SetDefaultState();

	int nFlags = s_ppParams[FLAGS]->GetIntValue();
	if ( nFlags & MATERIAL_VAR_IGNOREZ )
	{
		s_pShaderShadow->EnableDepthTest( false );
		s_pShaderShadow->EnableDepthWrites( false );
	}

	if ( nFlags & MATERIAL_VAR_DECAL )
	{
		s_pShaderShadow->EnablePolyOffset( SHADER_POLYOFFSET_DECAL );
		s_pShaderShadow->EnableDepthWrites( false );
	}

	if ( nFlags & MATERIAL_VAR_NOCULL )
	{
		s_pShaderShadow->EnableCulling( false );
	}

	if ( nFlags & MATERIAL_VAR_ZNEARER )
	{
		s_pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_NEARER );
	}

	if ( nFlags & MATERIAL_VAR_WIREFRAME )
	{
		s_pShaderShadow->PolyMode( SHADER_POLYMODEFACE_FRONT_AND_BACK, SHADER_POLYMODE_LINE );
	}

	if ( nFlags & MATERIAL_VAR_ALLOWALPHATOCOVERAGE )
	{
		s_pShaderShadow->EnableAlphaToCoverage( true );
	}
}

void CBaseShader::Draw( bool bMakeActualDrawCall )
{
	if ( IsSnapshotting() )
	{
		// the no transparency debug mode, unless the material has MATERIAL_VAR_NO_DEBUG_OVERRIDE
		if ( g_pConfig->bNoTransparency && !( CurrentMaterialVarFlags() & MATERIAL_VAR_NO_DEBUG_OVERRIDE ) )
		{
			s_pShaderShadow->EnableDepthWrites( true );
			s_pShaderShadow->EnableBlending( false );
		}

		GetShaderSystem()->TakeSnapshot();
	}
	else
	{
		GetShaderSystem()->DrawSnapshot( bMakeActualDrawCall );
	}
}

bool CBaseShader::IsUsingGraphics()
{
	return GetShaderSystem()->IsUsingGraphics();
}

bool CBaseShader::CanUseEditorMaterials()
{
	return GetShaderSystem()->CanUseEditorMaterials();
}

CMeshBuilder *CBaseShader::MeshBuilder()
{
	return s_pMeshBuilder;
}


//-----------------------------------------------------------------------------
// Textures
//-----------------------------------------------------------------------------
void CBaseShader::LoadTexture( int nTextureVar, int nAdditionalCreationFlags )
{
	if ( !s_ppParams || nTextureVar == -1 )
		return;

	IMaterialVar *pNameVar = s_ppParams[nTextureVar];
	if ( pNameVar && pNameVar->IsDefined() )
	{
		s_pShaderInit->LoadTexture( pNameVar, s_pTextureGroupName, nAdditionalCreationFlags );
	}
}

void CBaseShader::LoadBumpMap( int nTextureVar )
{
	if ( !s_ppParams || nTextureVar == -1 )
		return;

	IMaterialVar *pNameVar = s_ppParams[nTextureVar];
	if ( pNameVar && pNameVar->IsDefined() )
	{
		s_pShaderInit->LoadBumpMap( pNameVar, s_pTextureGroupName );
	}
}

void CBaseShader::LoadCubeMap( int nTextureVar, int nAdditionalCreationFlags )
{
	if ( !s_ppParams || nTextureVar == -1 )
		return;

	IMaterialVar *pNameVar = s_ppParams[nTextureVar];
	if ( pNameVar && pNameVar->IsDefined() )
	{
		s_pShaderInit->LoadCubeMap( s_ppParams, pNameVar, nAdditionalCreationFlags );
	}
}

ShaderAPITextureHandle_t CBaseShader::GetShaderAPITextureBindHandle( int nTextureVar, int nFrameVar, int nTextureChannel )
{
	IMaterialVar *pTextureVar = s_ppParams[nTextureVar];
	IMaterialVar *pFrameVar = ( nFrameVar != -1 ) ? s_ppParams[nFrameVar] : NULL;
	int nFrame = pFrameVar ? pFrameVar->GetIntValue() : 0;
	return GetShaderSystem()->GetShaderAPITextureBindHandle( pTextureVar->GetTextureValue(), nFrame, nTextureChannel );
}

void CBaseShader::BindTexture( Sampler_t sampler1, Sampler_t sampler2, int nTextureVar, int nFrameVar )
{
	IMaterialVar *pTextureVar = s_ppParams[nTextureVar];
	IMaterialVar *pFrameVar = ( nFrameVar != -1 ) ? s_ppParams[nFrameVar] : NULL;
	if ( !pTextureVar )
		return;

	int nFrame = pFrameVar ? pFrameVar->GetIntValue() : 0;
	if ( sampler2 == Sampler_t( -1 ) )
	{
		GetShaderSystem()->BindTexture( sampler1, pTextureVar->GetTextureValue(), nFrame );
	}
	else
	{
		GetShaderSystem()->BindTexture( sampler1, sampler2, pTextureVar->GetTextureValue(), nFrame );
	}
}

void CBaseShader::BindTexture( Sampler_t sampler1, int nTextureVar, int nFrameVar )
{
	IMaterialVar *pTextureVar = s_ppParams[nTextureVar];
	IMaterialVar *pFrameVar = ( nFrameVar != -1 ) ? s_ppParams[nFrameVar] : NULL;
	if ( !pTextureVar )
		return;

	int nFrame = pFrameVar ? pFrameVar->GetIntValue() : 0;
	GetShaderSystem()->BindTexture( sampler1, pTextureVar->GetTextureValue(), nFrame );
}

void CBaseShader::BindTexture( Sampler_t sampler1, ITexture *pTexture, int nFrame )
{
	GetShaderSystem()->BindTexture( sampler1, pTexture, nFrame );
}

void CBaseShader::BindTexture( Sampler_t sampler1, Sampler_t sampler2, ITexture *pTexture, int nFrame )
{
	if ( sampler2 == Sampler_t( -1 ) )
	{
		GetShaderSystem()->BindTexture( sampler1, pTexture, nFrame );
	}
	else
	{
		GetShaderSystem()->BindTexture( sampler1, sampler2, pTexture, nFrame );
	}
}

void CBaseShader::GetTextureDimensions( float *pOutWidth, float *pOutHeight, int nTextureVar )
{
	IMaterialVar *pTextureVar = s_ppParams[nTextureVar];
	if ( pTextureVar && pTextureVar->GetTextureValue() )
	{
		*pOutWidth = pTextureVar->GetTextureValue()->GetActualWidth();
		*pOutHeight = pTextureVar->GetTextureValue()->GetActualHeight();
	}
}

bool CBaseShader::TextureIsTranslucent( int textureVar, bool isBaseTexture )
{
	if ( textureVar < 0 )
		return false;

	IMaterialVar **params = s_ppParams;
	if ( params[textureVar]->GetType() != MATERIAL_VAR_TYPE_TEXTURE )
		return false;

	if ( !isBaseTexture )
		return params[textureVar]->GetTextureValue()->IsTranslucent();

	// the base texture's alpha means something else with these
	if ( IS_FLAG_SET( MATERIAL_VAR_OPAQUETEXTURE ) )
		return false;

	if ( CurrentMaterialVarFlags() & ( MATERIAL_VAR_SELFILLUM | MATERIAL_VAR_BASEALPHAENVMAPMASK ) )
		return false;

	if ( CurrentMaterialVarFlags() & ( MATERIAL_VAR_TRANSLUCENT | MATERIAL_VAR_ALPHATEST ) )
		return params[textureVar]->GetTextureValue()->IsTranslucent();

	return false;
}


//-----------------------------------------------------------------------------
// Alpha and color
//-----------------------------------------------------------------------------
float CBaseShader::GetAlpha( IMaterialVar **ppParams )
{
	if ( !ppParams )
	{
		ppParams = s_ppParams;
	}

	if ( !ppParams )
		return 1.0f;

	if ( ppParams[FLAGS]->GetIntValue() & MATERIAL_VAR_NOALPHAMOD )
		return 1.0f;

	return clamp( ppParams[ALPHA]->GetFloatValue(), 0.0f, 1.0f );
}

void CBaseShader::GetColorParameter( IMaterialVar **params, float *pColorOut ) const
{
	float flColor2[3];
	params[COLOR]->GetVecValue( pColorOut, 3 );
	params[COLOR2]->GetVecValue( flColor2, 3 );

	pColorOut[0] *= flColor2[0];
	pColorOut[1] *= flColor2[1];
	pColorOut[2] *= flColor2[2];

	if ( g_pHardwareConfig->UsesSRGBCorrectBlending() )
	{
		float flSRGBTint[3];
		params[SRGBTINT]->GetVecValue( flSRGBTint, 3 );

		pColorOut[0] *= flSRGBTint[0];
		pColorOut[1] *= flSRGBTint[1];
		pColorOut[2] *= flSRGBTint[2];
	}
}

void CBaseShader::ApplyColor2Factor( float *pColorOut ) const
{
	IMaterialVar *pColor2Var = s_ppParams[COLOR2];
	if ( pColor2Var->GetType() == MATERIAL_VAR_TYPE_VECTOR )
	{
		float flColor2[3];
		pColor2Var->GetVecValue( flColor2, 3 );

		pColorOut[0] *= flColor2[0];
		pColorOut[1] *= flColor2[1];
		pColorOut[2] *= flColor2[2];
	}

	if ( g_pHardwareConfig->UsesSRGBCorrectBlending() )
	{
		IMaterialVar *pSRGBVar = s_ppParams[SRGBTINT];
		if ( pSRGBVar->GetType() == MATERIAL_VAR_TYPE_VECTOR )
		{
			float flSRGB[3];
			pSRGBVar->GetVecValue( flSRGB, 3 );

			pColorOut[0] *= flSRGB[0];
			pColorOut[1] *= flSRGB[1];
			pColorOut[2] *= flSRGB[2];
		}
	}
}

void CBaseShader::SetColorState( int colorVar, bool setAlpha )
{
	if ( !s_ppParams )
		return;

	IMaterialVar *pColorVar = ( colorVar != -1 ) ? s_ppParams[colorVar] : NULL;

	float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
	if ( pColorVar )
	{
		if ( pColorVar->GetType() == MATERIAL_VAR_TYPE_VECTOR )
		{
			pColorVar->GetVecValue( color, 3 );
		}
		else
		{
			color[0] = color[1] = color[2] = pColorVar->GetFloatValue();
		}

		// fixed function clamps to 0-1, ps 1.4 to 0-8
		if ( !g_pHardwareConfig->SupportsPixelShaders_1_4() )
		{
			color[0] = clamp( color[0], 0.0f, 1.0f );
			color[1] = clamp( color[1], 0.0f, 1.0f );
			color[2] = clamp( color[2], 0.0f, 1.0f );
		}
		else if ( !g_pHardwareConfig->SupportsPixelShaders_2_0() )
		{
			color[0] = clamp( color[0], 0.0f, 8.0f );
			color[1] = clamp( color[1], 0.0f, 8.0f );
			color[2] = clamp( color[2], 0.0f, 8.0f );
		}
	}

	ApplyColor2Factor( color );
	color[3] = setAlpha ? GetAlpha() : 1.0f;
	s_pShaderAPI->Color4fv( color );
}

bool CBaseShader::IsAlphaModulating()
{
	return ( s_nModulationFlags & SHADER_USING_ALPHA_MODULATION ) != 0;
}

bool CBaseShader::IsColorModulating()
{
	return ( s_nModulationFlags & SHADER_USING_COLOR_MODULATION ) != 0;
}

void CBaseShader::ComputeModulationColor( float *color )
{
	if ( !s_ppParams )
		return;

	IMaterialVar *pColorVar = s_ppParams[COLOR];
	if ( pColorVar->GetType() == MATERIAL_VAR_TYPE_VECTOR )
	{
		pColorVar->GetVecValue( color, 3 );
	}
	else
	{
		color[0] = color[1] = color[2] = pColorVar->GetFloatValue();
	}

	ApplyColor2Factor( color );

	if ( !g_pConfig->bShowDiffuse )
	{
		color[0] = color[1] = color[2] = 0.0f;
	}
	if ( mat_fullbright.GetInt() == 2 )
	{
		color[0] = color[1] = color[2] = 1.0f;
	}

	color[3] = GetAlpha();
}

void CBaseShader::SetModulationShadowState( int tintVar )
{
	bool bUseConstantColor = ( tintVar != -1 ) || IsAlphaModulating() || IsColorModulating();
	s_pShaderShadow->EnableConstantColor( bUseConstantColor );
}

void CBaseShader::SetModulationDynamicState( int tintVar )
{
	if ( tintVar != -1 )
	{
		SetColorState( tintVar, true );
	}
	else
	{
		SetColorState( COLOR, true );
	}
}

bool CBaseShader::IsHDREnabled( void )
{
	switch ( g_pHardwareConfig->GetHDRType() )
	{
	case HDR_TYPE_NONE:
		return false;

	case HDR_TYPE_INTEGER:
		return true;

	case HDR_TYPE_FLOAT:
	{
		ITexture *pRenderTarget = s_pShaderAPI->GetRenderTargetEx( 0 );
		return pRenderTarget && ( pRenderTarget->GetImageFormat() == IMAGE_FORMAT_RGBA16161616F );
	}
	}
	return false;
}


//-----------------------------------------------------------------------------
// Fog
//-----------------------------------------------------------------------------
void CBaseShader::FogToOOOverbright( void )
{
	s_pShaderShadow->FogMode( ( CurrentMaterialVarFlags() & MATERIAL_VAR_NOFOG ) ? SHADER_FOGMODE_DISABLED : SHADER_FOGMODE_OO_OVERBRIGHT );
}

void CBaseShader::FogToWhite( void )
{
	s_pShaderShadow->FogMode( ( CurrentMaterialVarFlags() & MATERIAL_VAR_NOFOG ) ? SHADER_FOGMODE_DISABLED : SHADER_FOGMODE_WHITE );
}

void CBaseShader::FogToBlack( void )
{
	s_pShaderShadow->FogMode( ( CurrentMaterialVarFlags() & MATERIAL_VAR_NOFOG ) ? SHADER_FOGMODE_DISABLED : SHADER_FOGMODE_BLACK );
}

void CBaseShader::FogToGrey( void )
{
	s_pShaderShadow->FogMode( ( CurrentMaterialVarFlags() & MATERIAL_VAR_NOFOG ) ? SHADER_FOGMODE_DISABLED : SHADER_FOGMODE_GREY );
}

void CBaseShader::FogToFogColor( void )
{
	s_pShaderShadow->FogMode( ( CurrentMaterialVarFlags() & MATERIAL_VAR_NOFOG ) ? SHADER_FOGMODE_DISABLED : SHADER_FOGMODE_FOGCOLOR );
}

void CBaseShader::DisableFog( void )
{
	s_pShaderShadow->FogMode( SHADER_FOGMODE_DISABLED );
}

void CBaseShader::DefaultFog( void )
{
	if ( ( CurrentMaterialVarFlags() & MATERIAL_VAR_ADDITIVE ) )
	{
		FogToBlack();
	}
	else
	{
		FogToFogColor();
	}
}


//-----------------------------------------------------------------------------
// Blending
//-----------------------------------------------------------------------------
void CBaseShader::EnableAlphaBlending( ShaderBlendFactor_t src, ShaderBlendFactor_t dst )
{
	s_pShaderShadow->EnableBlending( true );
	s_pShaderShadow->BlendFunc( src, dst );
	s_pShaderShadow->EnableDepthWrites( false );
}

void CBaseShader::DisableAlphaBlending()
{
	s_pShaderShadow->EnableBlending( false );
}

void CBaseShader::SetBlendingShadowState( BlendType_t nMode )
{
	switch ( nMode )
	{
	case BT_NONE:
		DisableAlphaBlending();
		break;

	case BT_BLEND:
		EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
		break;

	case BT_ADD:
		EnableAlphaBlending( SHADER_BLEND_ONE, SHADER_BLEND_ONE );
		break;

	case BT_BLENDADD:
		EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE );
		break;
	}
}

void CBaseShader::SetNormalBlendingShadowState( int textureVar, bool isBaseTexture )
{
	bool isTranslucent = IsAlphaModulating();
	isTranslucent = isTranslucent || ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXALPHA );
	isTranslucent = isTranslucent || ( TextureIsTranslucent( textureVar, isBaseTexture ) && !( CurrentMaterialVarFlags() & MATERIAL_VAR_ALPHATEST ) );

	if ( isTranslucent )
	{
		EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );
	}
	else
	{
		DisableAlphaBlending();
	}
}

void CBaseShader::SetAdditiveBlendingShadowState( int textureVar, bool isBaseTexture )
{
	bool isTranslucent = IsAlphaModulating();
	isTranslucent = isTranslucent || ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXALPHA );
	isTranslucent = isTranslucent || ( TextureIsTranslucent( textureVar, isBaseTexture ) && !( CurrentMaterialVarFlags() & MATERIAL_VAR_ALPHATEST ) );

	if ( isTranslucent )
	{
		EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE );
	}
	else
	{
		EnableAlphaBlending( SHADER_BLEND_ONE, SHADER_BLEND_ONE );
	}
}

void CBaseShader::SetDefaultBlendingShadowState( int textureVar, bool isBaseTexture )
{
	if ( CurrentMaterialVarFlags() & MATERIAL_VAR_ADDITIVE )
	{
		SetAdditiveBlendingShadowState( textureVar, isBaseTexture );
	}
	else
	{
		SetNormalBlendingShadowState( textureVar, isBaseTexture );
	}
}

void CBaseShader::SingleTextureLightmapBlendMode( )
{
	s_pShaderShadow->EnableBlending( true );
	s_pShaderShadow->BlendFunc( SHADER_BLEND_DST_COLOR, SHADER_BLEND_SRC_COLOR );
}


//-----------------------------------------------------------------------------
// Matrices
//-----------------------------------------------------------------------------
void CBaseShader::LoadIdentity( MaterialMatrixMode_t matrixMode )
{
	s_pShaderAPI->MatrixMode( matrixMode );
	s_pShaderAPI->LoadIdentity( );
}

void CBaseShader::LoadCameraToWorldTransform( MaterialMatrixMode_t matrixMode )
{
	s_pShaderAPI->MatrixMode( matrixMode );
	s_pShaderAPI->LoadCameraToWorld( );
}

void CBaseShader::LoadCameraSpaceSphereMapTransform( MaterialMatrixMode_t matrixMode )
{
	static float mat[4][4] =
	{
		{ 0.5f,  0.0f, 0.0f, 0.0f },
		{ 0.0f, -0.5f, 0.0f, 0.0f },
		{ 0.0f,  0.0f, 0.0f, 0.0f },
		{ 0.5f, -0.5f, 0.0f, 1.0f },
	};

	s_pShaderAPI->MatrixMode( matrixMode );
	s_pShaderAPI->LoadMatrix( (float *)mat );
}

// Fixed function texture matrices are 2D: rows and columns 0, 1 and 3 of the material's VMatrix, transposed
static void TextureTransformFromMatrix( const VMatrix &transformation, float flScaleX, float flScaleY, float *mat )
{
	mat[0] = transformation[0][0] * flScaleX;	mat[1] = transformation[1][0] * flScaleX;	mat[2] = transformation[3][0] * flScaleX;	mat[3] = 0.0f;
	mat[4] = transformation[0][1] * flScaleY;	mat[5] = transformation[1][1] * flScaleY;	mat[6] = transformation[3][1] * flScaleY;	mat[7] = 0.0f;
	mat[8] = transformation[0][3];				mat[9] = transformation[1][3];				mat[10] = transformation[3][3];				mat[11] = 0.0f;
	mat[12] = 0.0f;								mat[13] = 0.0f;								mat[14] = 0.0f;								mat[15] = 1.0f;
}

void CBaseShader::SetFixedFunctionTextureTranslation( MaterialMatrixMode_t textureTransform, int translationVar )
{
	if ( translationVar != -1 )
	{
		const float *pTranslation = s_ppParams[translationVar]->GetVecValue();
		if ( pTranslation[0] != 0.0f || pTranslation[1] != 0.0f )
		{
			s_pShaderAPI->MatrixMode( textureTransform );

			float mat[16] =
			{
				1.0f, 0.0f, 0.0f, 0.0f,
				0.0f, 1.0f, 0.0f, 0.0f,
				pTranslation[0], pTranslation[1], 1.0f, 0.0f,
				0.0f, 0.0f, 0.0f, 1.0f,
			};
			s_pShaderAPI->LoadMatrix( mat );
			return;
		}
	}

	LoadIdentity( textureTransform );
}

void CBaseShader::SetFixedFunctionTextureScale( MaterialMatrixMode_t textureTransform, int scaleVar )
{
	const float *pScale = s_ppParams[scaleVar]->GetVecValue();
	if ( pScale[0] == 0.0f && pScale[1] == 0.0f )
	{
		LoadIdentity( textureTransform );
		return;
	}

	s_pShaderAPI->MatrixMode( textureTransform );

	float mat[16] =
	{
		pScale[0], 0.0f, 0.0f, 0.0f,
		0.0f, pScale[1], 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f,
	};
	s_pShaderAPI->LoadMatrix( mat );
}

void CBaseShader::SetFixedFunctionTextureScaledTransform( MaterialMatrixMode_t textureTransform, int transformVar, int scaleVar )
{
	IMaterialVar *pTransformationVar = s_ppParams[transformVar];
	if ( !pTransformationVar || pTransformationVar->GetType() != MATERIAL_VAR_TYPE_MATRIX )
	{
		SetFixedFunctionTextureScale( textureTransform, scaleVar );
		return;
	}

	float flScale[2] = { 1.0f, 1.0f };
	IMaterialVar *pScaleVar = s_ppParams[scaleVar];
	if ( pScaleVar )
	{
		if ( pScaleVar->GetType() == MATERIAL_VAR_TYPE_VECTOR )
		{
			pScaleVar->GetVecValue( flScale, 2 );
		}
		else if ( pScaleVar->IsDefined() )
		{
			flScale[0] = flScale[1] = pScaleVar->GetFloatValue();
		}
	}

	s_pShaderAPI->MatrixMode( textureTransform );

	float mat[16];
	TextureTransformFromMatrix( pTransformationVar->GetMatrixValue(), flScale[0], flScale[1], mat );
	s_pShaderAPI->LoadMatrix( mat );
}

void CBaseShader::SetFixedFunctionTextureTransform( MaterialMatrixMode_t textureTransform, int transformVar )
{
	IMaterialVar *pTransformationVar = s_ppParams[transformVar];
	if ( !pTransformationVar || pTransformationVar->GetType() != MATERIAL_VAR_TYPE_MATRIX )
	{
		LoadIdentity( textureTransform );
		return;
	}

	s_pShaderAPI->MatrixMode( textureTransform );

	float mat[16];
	TextureTransformFromMatrix( pTransformationVar->GetMatrixValue(), 1.0f, 1.0f, mat );
	s_pShaderAPI->LoadMatrix( mat );
}

void CBaseShader::CleanupDynamicStateFixedFunction( )
{
	LoadIdentity( MATERIAL_TEXTURE0 );
}

void CBaseShader::SetFlashlightFixedFunctionTextureTransform( MaterialMatrixMode_t matrix )
{
	VMatrix worldToTexture;
	s_pShaderAPI->GetFlashlightState( worldToTexture );

	VMatrix viewMatrix, viewMatrixInverse, viewToProjector;
	s_pShaderAPI->GetMatrix( MATERIAL_VIEW, viewMatrix.m[0] );
	MatrixTranspose( viewMatrix, viewMatrix );
	MatrixInverseGeneral( viewMatrix, viewMatrixInverse );
	MatrixMultiply( worldToTexture, viewMatrixInverse, viewToProjector );

	s_pShaderAPI->MatrixMode( matrix );
	MatrixTranspose( viewToProjector, viewToProjector );
	s_pShaderAPI->LoadMatrix( viewToProjector.Base() );
}


//-----------------------------------------------------------------------------
// Flashlight and editor
//-----------------------------------------------------------------------------
bool CBaseShader::UsingFlashlight( IMaterialVar **params ) const
{
	if ( IsSnapshotting() )
		return CShader_IsFlag2Set( params, MATERIAL_VAR2_USE_FLASHLIGHT );

	return s_pShaderAPI->InFlashlightMode();
}

bool CBaseShader::UsingEditor( IMaterialVar **params ) const
{
	if ( IsSnapshotting() )
		return CShader_IsFlag2Set( params, MATERIAL_VAR2_USE_EDITOR );

	return s_pShaderAPI->InEditorMode();
}

void CBaseShader::DrawFlashlight_dx70( IMaterialVar **params, IShaderDynamicAPI *pShaderAPI, IShaderShadow *pShaderShadow,
	int flashlightTextureVar, int flashlightTextureFrameVar, bool suppress_lighting )
{
	if ( pShaderShadow )
	{
		SET_FLAGS2( MATERIAL_VAR2_NEEDS_FIXED_FUNCTION_FLASHLIGHT );
		pShaderShadow->EnableDepthWrites( false );
		pShaderShadow->EnableAlphaWrites( false );

		// alpha tested surfaces draw the light where the base pass wrote depth
		if ( IS_FLAG_SET( MATERIAL_VAR_ALPHATEST ) )
		{
			s_pShaderShadow->EnableAlphaTest( false );
			s_pShaderShadow->DepthFunc( SHADER_DEPTHFUNC_EQUAL );
		}

		SetAdditiveBlendingShadowState( BASETEXTURE, true );

		pShaderShadow->DrawFlags( SHADER_DRAW_POSITION | SHADER_DRAW_NORMAL | SHADER_DRAW_COLOR | SHADER_DRAW_TEXCOORD1 );
		FogToBlack();

		if ( !suppress_lighting )
		{
			pShaderShadow->EnableLighting( true );
		}

		pShaderShadow->EnableCustomPixelPipe( true );
		pShaderShadow->CustomTextureStages( 2 );

		// flashlight texture times lighting, then times the base texture
		pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_VERTEXCOLOR );
		pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_PREVIOUSSTAGE );

		pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_CONSTANTCOLOR, SHADER_TEXARG_NONE );
		pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_PREVIOUSSTAGE );

		pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
		pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );

		pShaderShadow->TexGen( SHADER_TEXTURE_STAGE0, SHADER_TEXGENPARAM_EYE_LINEAR );
		pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE0, true );
	}

	if ( pShaderAPI )
	{
		SetFlashlightFixedFunctionTextureTransform( MATERIAL_TEXTURE0 );
		pShaderAPI->SetTextureTransformDimension( SHADER_TEXTURE_STAGE0, 3, true );

		BindTexture( SHADER_SAMPLER0, flashlightTextureVar, flashlightTextureFrameVar );
		if ( params[BASETEXTURE]->IsTexture() )
		{
			BindTexture( SHADER_SAMPLER1, BASETEXTURE, FRAME );
		}
		else
		{
			pShaderAPI->BindStandardTexture( SHADER_SAMPLER1, TEXTURE_GREY );
		}

		SetModulationDynamicState();
	}

	Draw();
}


//-----------------------------------------------------------------------------
// Fixed function passes
//-----------------------------------------------------------------------------
void CBaseShader::FixedFunctionBaseTimesDetailPass( int baseTextureVar, int frameVar, int baseTextureTransformVar, int detailVar, int detailScaleVar )
{
	bool bUsingDetail = ( detailVar != -1 ) && s_ppParams[detailVar]->IsDefined();

	// color modulation and vertex color/alpha don't fit in one pass with the detail
	bool bSeparateDetailPass = bUsingDetail && IsColorModulating() &&
		( ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXCOLOR ) || ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXALPHA ) );

	if ( IsSnapshotting() )
	{
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE0, false );
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE1, false );
		s_pShaderShadow->EnableAlphaTest( ( CurrentMaterialVarFlags() & MATERIAL_VAR_ALPHATEST ) );

		SetDefaultBlendingShadowState( baseTextureVar, true );

		s_pShaderShadow->EnableAlphaPipe( true );
		s_pShaderShadow->EnableConstantColor( IsColorModulating() );
		s_pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );

		int flags = SHADER_DRAW_POSITION | SHADER_DRAW_TEXCOORD0;
		if ( bUsingDetail && !bSeparateDetailPass )
		{
			s_pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
			s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE1, 2.0f );
			flags |= SHADER_DRAW_TEXCOORD1;
		}

		s_pShaderShadow->EnableConstantAlpha( IsAlphaModulating() );
		s_pShaderShadow->EnableVertexAlpha( ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXALPHA ) );
		s_pShaderShadow->EnableTextureAlpha( SHADER_TEXTURE_STAGE0, TextureIsTranslucent( baseTextureVar, true ) );

		if ( ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXCOLOR ) )
		{
			flags |= SHADER_DRAW_COLOR;
		}
		s_pShaderShadow->DrawFlags( flags );

		DefaultFog();

		Draw();

		s_pShaderShadow->EnableAlphaPipe( false );
	}
	else
	{
		SetFixedFunctionTextureTransform( MATERIAL_TEXTURE0, baseTextureTransformVar );
		BindTexture( SHADER_SAMPLER0, baseTextureVar, frameVar );

		if ( bUsingDetail && !bSeparateDetailPass )
		{
			BindTexture( SHADER_SAMPLER1, detailVar, frameVar );
			SetFixedFunctionTextureScaledTransform( MATERIAL_TEXTURE1, baseTextureTransformVar, detailScaleVar );
		}

		SetModulationDynamicState();

		Draw();
	}

	if ( bSeparateDetailPass )
	{
		FixedFunctionMultiplyByDetailPass( baseTextureVar, frameVar, baseTextureTransformVar, detailVar, detailScaleVar );
	}
}

void CBaseShader::FixedFunctionSelfIlluminationPass( Sampler_t sampler, int baseTextureVar, int frameVar, int baseTextureTransformVar, int selfIllumTintVar )
{
	if ( IsSnapshotting() )
	{
		SetInitialShadowState();

		SetModulationShadowState( selfIllumTintVar );

		s_pShaderShadow->EnableTexture( sampler, true );

		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE0, 1.0f );
		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE1, 1.0f );

		s_pShaderShadow->EnableDepthWrites( false );
		EnableAlphaBlending( SHADER_BLEND_SRC_ALPHA, SHADER_BLEND_ONE_MINUS_SRC_ALPHA );

		int flags = SHADER_DRAW_POSITION;
		if ( sampler == SHADER_SAMPLER0 )
		{
			flags |= SHADER_DRAW_TEXCOORD0;
		}
		else
		{
			flags |= SHADER_DRAW_TEXCOORD1;
		}
		s_pShaderShadow->DrawFlags( flags );

		FogToFogColor();
	}
	else
	{
		s_pShaderAPI->SetDefaultState();

		SetFixedFunctionTextureTransform( ( sampler == SHADER_SAMPLER0 ) ? MATERIAL_TEXTURE0 : MATERIAL_TEXTURE1, baseTextureTransformVar );
		BindTexture( sampler, baseTextureVar, frameVar );

		SetModulationDynamicState( selfIllumTintVar );
	}

	Draw();
}

void CBaseShader::FixedFunctionMaskedEnvmapPass( int envMapVar, int envMapMaskVar, int baseTextureVar, int envMapFrameVar,
	int envMapMaskFrameVar, int frameVar, int maskOffsetVar, int maskScaleVar, int envMapTintVar )
{
	if ( IsSnapshotting() )
	{
		SetDefaultBlendingShadowState( envMapMaskVar, false );

		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE0, 1.0f );
		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE1, 1.0f );

		int flags = SetShadowEnvMappingState( envMapMaskVar, envMapTintVar );
		s_pShaderShadow->DrawFlags( flags );

		DefaultFog();

		Draw();

		s_pShaderShadow->EnableCustomPixelPipe( false );
		s_pShaderShadow->EnableAlphaPipe( false );
	}
	else
	{
		SetDynamicEnvMappingState( envMapVar, envMapMaskVar, baseTextureVar, envMapFrameVar,
			envMapMaskFrameVar, frameVar, maskOffsetVar, maskScaleVar, envMapTintVar );

		Draw();
	}
}

void CBaseShader::FixedFunctionAdditiveMaskedEnvmapPass( int envMapVar, int envMapMaskVar, int baseTextureVar, int envMapFrameVar,
	int envMapMaskFrameVar, int frameVar, int maskOffsetVar, int maskScaleVar, int envMapTintVar )
{
	if ( IsSnapshotting() )
	{
		SetInitialShadowState();

		SetAdditiveBlendingShadowState( envMapMaskVar, false );

		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE0, 1.0f );
		s_pShaderShadow->OverbrightValue( SHADER_TEXTURE_STAGE1, 1.0f );

		s_pShaderShadow->EnableDepthWrites( false );

		int flags = SetShadowEnvMappingState( envMapMaskVar, envMapTintVar );
		s_pShaderShadow->DrawFlags( flags );

		FogToBlack();

		Draw();

		s_pShaderShadow->EnableCustomPixelPipe( false );
		s_pShaderShadow->EnableAlphaPipe( false );
	}
	else
	{
		SetDynamicEnvMappingState( envMapVar, envMapMaskVar, baseTextureVar, envMapFrameVar,
			envMapMaskFrameVar, frameVar, maskOffsetVar, maskScaleVar, envMapTintVar );

		Draw();
	}
}

void CBaseShader::FixedFunctionMultiplyByDetailPass( int baseTextureVar, int frameVar, int textureOffsetVar, int detailVar, int detailScaleVar )
{
	if ( !s_ppParams[detailVar]->IsDefined() )
		return;

	if ( IsSnapshotting() )
	{
		SetInitialShadowState();

		s_pShaderShadow->EnableAlphaTest( ( CurrentMaterialVarFlags() & MATERIAL_VAR_ALPHATEST ) );
		bool translucentTexture = TextureIsTranslucent( baseTextureVar, true ) || ( CurrentMaterialVarFlags() & MATERIAL_VAR_ALPHATEST );

		s_pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
		s_pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE0, false );
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE1, false );

		// mod2x over what the base pass drew
		s_pShaderShadow->EnableBlending( true );
		s_pShaderShadow->BlendFunc( SHADER_BLEND_DST_COLOR, SHADER_BLEND_SRC_COLOR );
		s_pShaderShadow->EnableDepthWrites( false );

		s_pShaderShadow->EnableCustomPixelPipe( true );
		s_pShaderShadow->CustomTextureStages( 2 );

		int flags = SHADER_DRAW_POSITION | SHADER_DRAW_TEXCOORD1;
		if ( translucentTexture )
		{
			// alpha from the base texture
			s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );
			flags |= SHADER_DRAW_TEXCOORD0;
		}
		else
		{
			bool bUsingVertexAlpha = ( CurrentMaterialVarFlags() & MATERIAL_VAR_VERTEXALPHA );
			if ( bUsingVertexAlpha )
			{
				flags |= SHADER_DRAW_COLOR;
			}
			s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA,
				bUsingVertexAlpha ? SHADER_TEXOP_MODULATE : SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_CONSTANTCOLOR, SHADER_TEXARG_VERTEXCOLOR );
		}

		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_PREVIOUSSTAGE, SHADER_TEXARG_NONE );

		// blend the detail towards grey by the alpha
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_BLEND_PREVIOUSSTAGEALPHA, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );

		s_pShaderShadow->DrawFlags( flags );
		FogToGrey();

		Draw();

		s_pShaderShadow->EnableCustomPixelPipe( false );
		s_pShaderShadow->EnableBlending( false );
	}
	else
	{
		if ( TextureIsTranslucent( baseTextureVar, true ) )
		{
			SetFixedFunctionTextureTransform( MATERIAL_TEXTURE0, textureOffsetVar );
			BindTexture( SHADER_SAMPLER0, baseTextureVar, frameVar );
		}
		else
		{
			BindTexture( SHADER_SAMPLER0, detailVar, frameVar );
		}

		BindTexture( SHADER_SAMPLER1, detailVar, frameVar );
		SetFixedFunctionTextureScaledTransform( MATERIAL_TEXTURE1, textureOffsetVar, detailScaleVar );

		float alpha = GetAlpha();
		s_pShaderAPI->Color4ub( 128, 128, 128, (unsigned char)( 255 * alpha ) );

		Draw();
	}
}

void CBaseShader::FixedFunctionMultiplyByLightmapPass( int baseTextureVar, int frameVar, int baseTextureTransformVar, float alphaOverride )
{
	if ( IsSnapshotting() )
	{
		SetInitialShadowState();

		s_pShaderShadow->EnableAlphaTest( false );
		s_pShaderShadow->EnableBlending( true );
		SingleTextureLightmapBlendMode();

		s_pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
		s_pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE0, false );
		s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE1, false );

		s_pShaderShadow->EnableCustomPixelPipe( true );
		s_pShaderShadow->CustomTextureStages( 2 );

		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_CONSTANTCOLOR, SHADER_TEXARG_CONSTANTCOLOR );
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_BLEND_PREVIOUSSTAGEALPHA, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );

		int flags = SHADER_DRAW_POSITION | SHADER_DRAW_LIGHTMAP_TEXCOORD1;
		if ( TextureIsTranslucent( baseTextureVar, true ) )
		{
			s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );
			flags |= SHADER_DRAW_TEXCOORD0;
		}
		else
		{
			s_pShaderShadow->EnableTexture( SHADER_SAMPLER0, false );
			s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_SELECTARG2, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );
		}

		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_PREVIOUSSTAGE, SHADER_TEXARG_NONE );

		s_pShaderShadow->DrawFlags( flags );
		FogToOOOverbright();

		Draw();

		s_pShaderShadow->EnableCustomPixelPipe( false );
	}
	else
	{
		s_pShaderAPI->SetDefaultState();

		float alpha = ( alphaOverride < 0.0f ) ? GetAlpha() : alphaOverride;
		s_pShaderAPI->Color4ub( 128, 128, 128, (unsigned char)( 255 * alpha ) );

		if ( TextureIsTranslucent( baseTextureVar, true ) )
		{
			SetFixedFunctionTextureTransform( MATERIAL_TEXTURE0, baseTextureTransformVar );
			BindTexture( SHADER_SAMPLER0, baseTextureVar, frameVar );
		}

		LoadIdentity( MATERIAL_TEXTURE1 );
		s_pShaderAPI->BindStandardTexture( SHADER_SAMPLER1, TEXTURE_LIGHTMAP );

		Draw();
	}
}


//-----------------------------------------------------------------------------
// Environment mapping
//-----------------------------------------------------------------------------
int CBaseShader::SetShadowEnvMappingState( int envMapMaskVar, int tintVar )
{
	Assert( IsSnapshotting() );

	int varFlags = s_ppParams[FLAGS]->GetIntValue();

	s_pShaderShadow->EnableAlphaTest( false );

	// envmap on stage 0
	s_pShaderShadow->EnableTexture( SHADER_SAMPLER0, true );
	s_pShaderShadow->EnableTexGen( SHADER_TEXTURE_STAGE0, true );
	if ( varFlags & MATERIAL_VAR_ENVMAPSPHERE )
	{
		s_pShaderShadow->TexGen( SHADER_TEXTURE_STAGE0, SHADER_TEXGENPARAM_SPHERE_MAP );
	}
	else
	{
		s_pShaderShadow->TexGen( SHADER_TEXTURE_STAGE0, SHADER_TEXGENPARAM_CAMERASPACEREFLECTIONVECTOR );
	}

	int flags = SHADER_DRAW_POSITION | SHADER_DRAW_NORMAL;

	// mask on stage 1, from its own texture or the base texture's alpha
	if ( s_ppParams[envMapMaskVar]->IsDefined() || ( varFlags & MATERIAL_VAR_BASEALPHAENVMAPMASK ) )
	{
		s_pShaderShadow->EnableTexture( SHADER_SAMPLER1, true );
		flags |= SHADER_DRAW_TEXCOORD1;
	}
	else
	{
		s_pShaderShadow->EnableTexture( SHADER_SAMPLER1, false );
	}

	if ( varFlags & MATERIAL_VAR_BASEALPHAENVMAPMASK )
	{
		s_pShaderShadow->EnableCustomPixelPipe( true );
		s_pShaderShadow->CustomTextureStages( 2 );

		// envmap times the inverse of the base alpha
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_MODULATE, SHADER_TEXARG_TEXTURE, SHADER_TEXARG_CONSTANTCOLOR );
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_COLOR, SHADER_TEXOP_MODULATE, SHADER_TEXARG_PREVIOUSSTAGE, SHADER_TEXARG_INVTEXTUREALPHA );

		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE0, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_MODULATE, SHADER_TEXARG_VERTEXCOLOR, SHADER_TEXARG_TEXTURE );
		s_pShaderShadow->CustomTextureOperation( SHADER_TEXTURE_STAGE1, SHADER_TEXCHANNEL_ALPHA, SHADER_TEXOP_SELECTARG1, SHADER_TEXARG_PREVIOUSSTAGE, SHADER_TEXARG_CONSTANTCOLOR );
	}
	else
	{
		s_pShaderShadow->EnableAlphaPipe( true );

		s_pShaderShadow->EnableConstantColor( tintVar >= 0 );
		s_pShaderShadow->EnableConstantAlpha( IsAlphaModulating() );
		s_pShaderShadow->EnableVertexAlpha( ( varFlags & MATERIAL_VAR_VERTEXALPHA ) != 0 );

		s_pShaderShadow->EnableTextureAlpha( SHADER_TEXTURE_STAGE0, true );
		s_pShaderShadow->EnableTextureAlpha( SHADER_TEXTURE_STAGE1, s_ppParams[envMapMaskVar]->IsTexture() );
	}

	return flags;
}

void CBaseShader::SetDynamicEnvMappingState( int envMapVar, int envMapMaskVar, int baseTextureVar, int envMapFrameVar,
	int envMapMaskFrameVar, int frameVar, int maskOffsetVar, int maskScaleVar, int tintVar )
{
	Assert( !IsSnapshotting() );

	int varFlags = s_ppParams[FLAGS]->GetIntValue();

	if ( varFlags & MATERIAL_VAR_ENVMAPSPHERE )
	{
		LoadCameraSpaceSphereMapTransform( MATERIAL_TEXTURE0 );
	}
	else if ( varFlags & MATERIAL_VAR_ENVMAPCAMERASPACE )
	{
		LoadIdentity( MATERIAL_TEXTURE0 );
	}
	else
	{
		LoadCameraToWorldTransform( MATERIAL_TEXTURE0 );
	}

	BindTexture( SHADER_SAMPLER0, envMapVar, envMapFrameVar );

	if ( s_ppParams[envMapMaskVar]->IsTexture() )
	{
		SetFixedFunctionTextureScaledTransform( MATERIAL_TEXTURE1, maskOffsetVar, maskScaleVar );
		BindTexture( SHADER_SAMPLER1, envMapMaskVar, envMapMaskFrameVar );
	}
	else if ( varFlags & MATERIAL_VAR_BASEALPHAENVMAPMASK )
	{
		SetFixedFunctionTextureScaledTransform( MATERIAL_TEXTURE1, maskOffsetVar, maskScaleVar );
		BindTexture( SHADER_SAMPLER1, baseTextureVar, frameVar );
	}

	SetModulationDynamicState( tintVar );
}
