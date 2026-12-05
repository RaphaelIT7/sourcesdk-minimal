#ifndef SHADERDLL_GLOBAL_H
#define SHADERDLL_GLOBAL_H

#ifdef _WIN32
#pragma once
#endif

class IShaderSystem;
class IShaderDLLInternal;

extern IShaderSystem *g_pSLShaderSystem;

inline IShaderSystem *GetShaderSystem()
{
	return g_pSLShaderSystem;
}

IShaderDLLInternal *GetShaderDLLInternal();

#endif // SHADERDLL_GLOBAL_H
