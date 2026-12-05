#ifndef ISHADERSYSTEM_H
#define ISHADERSYSTEM_H

#ifdef _WIN32
#pragma once
#endif

#include "interface.h"
#include "shaderapi/ishaderapi.h"
#include "shaderapi/shareddefs.h"

class ITexture;
class IShader;


//-----------------------------------------------------------------------------
// Modulation flags, from CBaseShader::ComputeModulationFlags
//-----------------------------------------------------------------------------
enum
{
	SHADER_USING_COLOR_MODULATION				= 0x1,
	SHADER_USING_ALPHA_MODULATION				= 0x2,
	SHADER_USING_FLASHLIGHT						= 0x4,
	SHADER_USING_FIXED_FUNCTION_BAKED_LIGHTING	= 0x8,
	SHADER_USING_EDITOR							= 0x10,
};


//-----------------------------------------------------------------------------
// What shaders call back into. CShaderSystem's second vtable (this + 8,
// materialsystem 0x1800b85d8 in 2026.09.17)
//-----------------------------------------------------------------------------
#define SHADERSYSTEM_INTERFACE_VERSION "ShaderSystem002"

abstract_class IShaderSystem
{
public:
	virtual ShaderAPITextureHandle_t GetShaderAPITextureBindHandle( ITexture *pTexture, int nFrameVar, int nTextureChannel = 0 ) = 0;

	virtual void BindTexture( Sampler_t sampler1, ITexture *pTexture, int nFrameVar = 0 ) = 0;
	virtual void BindTexture( Sampler_t sampler1, Sampler_t sampler2, ITexture *pTexture, int nFrameVar = 0 ) = 0;

	virtual void TakeSnapshot( ) = 0;
	virtual void DrawSnapshot( bool bMakeActualDrawCall = true ) = 0;

	virtual bool IsUsingGraphics() const = 0;
	virtual bool CanUseEditorMaterials() const = 0;
};


//-----------------------------------------------------------------------------
// What a shader DLL exposes through CreateInterface. materialsystem calls
// Connect( factory, false ) when it loads the DLL (0x18004a440 in 2026.09.17)
//-----------------------------------------------------------------------------
#define SHADER_DLL_INTERFACE_VERSION "ShaderDLL004"

abstract_class IShaderDLLInternal
{
public:
	virtual bool Connect( CreateInterfaceFn factory, bool bIsMaterialSystem ) = 0;
	virtual void Disconnect( bool bIsMaterialSystem ) = 0;

	virtual int ShaderCount() const = 0;
	virtual IShader *GetShader( int nShader ) = 0;
};

#endif // ISHADERSYSTEM_H
