#pragma once

#include "CGMODVariant.h"

class IGMODDataTable;

struct GMODDataTableIter_t
{
	const IGMODDataTable *pTable;
	int nIndex;
};

class IGMODDataTable
{
public:
	virtual ~IGMODDataTable() {}
	virtual unsigned short GetKey( unsigned short ) const = 0;
	virtual const CGMODVariant& GetValue( unsigned short ) const = 0;
	virtual void IncrementIterator( int& ) const = 0;
	virtual const CGMODVariant& Get( unsigned short ) const = 0;
	virtual void Set( unsigned short, CGMODVariant const& ) = 0;
	virtual bool HasKey( unsigned short ) const = 0;
	virtual const CGMODVariant& GetLocal( char const* ) const = 0;
	virtual void SetLocal( char const*, CGMODVariant const& ) = 0;
	virtual void ClearLocal( char const* ) = 0;
	virtual void Clear() = 0;
	virtual GMODDataTableIter_t Begin() const = 0;
	virtual GMODDataTableIter_t End() const = 0;
};