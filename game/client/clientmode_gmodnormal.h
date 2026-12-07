#pragma once

#include "clientmode_shared.h"

class ClientModeGModNormal : public ClientModeShared
{
public:
	ClientModeGModNormal();
	virtual ~ClientModeGModNormal();
	virtual void Init();
	virtual int KeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding );
};