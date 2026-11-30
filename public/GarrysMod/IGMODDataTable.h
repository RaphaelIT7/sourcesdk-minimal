#pragma once

#include "CGMODVariant.h"

class IGMODDataTable
{
public:
	virtual ~IGMODDataTable() {}
	virtual void *GetKey( int ) const = 0;
	virtual const CGMODVariant& GetValue( int ) const = 0;
	virtual void IncrementIterator( int& ) const = 0;
	virtual void *Get( int ) const = 0; // Probably returns CGMODVariant
	virtual void Set( int, CGMODVariant const& ) = 0;
	virtual bool HasKey( int ) const = 0;
	virtual const CGMODVariant& GetLocal( char const* ) const = 0;
	virtual void SetLocal( char const*, CGMODVariant const& ) = 0;
	virtual void ClearLocal( char const* ) = 0;
	virtual void Clear() = 0;
	virtual void Begin() const = 0;
	virtual void End() const = 0;
};