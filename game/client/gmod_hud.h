#pragma once

#include "hudelement.h"
#include <vgui_controls/Panel.h>

class CHudGMod : public CHudElement, public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CHudGMod, vgui::Panel );

public:
	CHudGMod( const char *pElementName );

	virtual void Init();
	virtual void VidInit();
	virtual void Reset();

	virtual void OnThink();
	virtual void Paint();
	virtual void PaintBackground();
};