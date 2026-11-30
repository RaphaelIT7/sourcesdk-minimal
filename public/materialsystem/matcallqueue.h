//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: The call queue embedded in GMod's CMatQueuedRenderContext.
//
//=============================================================================

#ifndef MATCALLQUEUE_H
#define MATCALLQUEUE_H

#if defined( _WIN32 )
#pragma once
#endif

#include <new>
#include <stddef.h>
#include "tier0/dbg.h"
#include "tier1/refcount.h"
#include "tier1/functors.h"

#include "tier0/memdbgoff.h"

// RaphaelIT7:
// GMod switched the IMaterialSystem::GetCallQueue to return this class directly!
// Previously like any other source engine branch it had an internal CCallQueueExternal wrapper which inherited ICallQueue* which is the old return value

class CMatCallQueue
{
public:
	CMatCallQueue()
	{
		m_Allocator.FreeAll();
		m_FunctorFactory.SetAllocator( &m_Allocator );
		m_pHead = m_pTail = NULL;
	}

	size_t GetMemoryUsed() const
	{
		return m_Allocator.GetUsed();
	}

	int Count() const
	{
		int i = 0;
		Elem_t *pCurrent = m_pHead;
		while ( pCurrent )
		{
			i++;
			pCurrent = pCurrent->pNext;
		}
		return i;
	}

	void CallQueued()
	{
		if ( !m_pHead )
		{
			return;
		}

		CFunctor *pFunctor;

		Elem_t *pCurrent = m_pHead;
		while ( pCurrent )
		{
			pFunctor = pCurrent->pFunctor;
			(*pFunctor)();
			pFunctor->Release();
			pCurrent = pCurrent->pNext;
		}
		m_Allocator.FreeAll();
		m_pHead = m_pTail = NULL;
	}

	void QueueFunctor( CFunctor *pFunctor )
	{
		Assert( pFunctor );
		void *pMemory = m_Allocator.Alloc( sizeof( CQueuedFunctor ) );
		QueueFunctorInternal( new (pMemory) CQueuedFunctor( RetAddRef( pFunctor ) ) );
	}

	void Flush()
	{
		if ( !m_pHead )
		{
			return;
		}

		CFunctor *pFunctor;

		Elem_t *pCurrent = m_pHead;
		while ( pCurrent )
		{
			pFunctor = pCurrent->pFunctor;
			pFunctor->Release();
			pCurrent = pCurrent->pNext;
		}

		m_Allocator.FreeAll();
		m_pHead = m_pTail = NULL;
	}

	#define DEFINE_MATCALLQUEUE_NONMEMBER_QUEUE_CALL(N) \
		template <typename FUNCTION_RETTYPE FUNC_TEMPLATE_FUNC_PARAMS_##N FUNC_TEMPLATE_ARG_PARAMS_##N> \
		void QueueCall(FUNCTION_RETTYPE (*pfnProxied)( FUNC_BASE_TEMPLATE_FUNC_PARAMS_##N ) FUNC_ARG_FORMAL_PARAMS_##N ) \
		{ \
			QueueFunctorInternal( m_FunctorFactory.CreateFunctor( pfnProxied FUNC_FUNCTOR_CALL_ARGS_##N ) ); \
		}

		//-------------------------------------

	#define DEFINE_MATCALLQUEUE_MEMBER_QUEUE_CALL(N) \
		template <typename OBJECT_TYPE_PTR, typename FUNCTION_CLASS, typename FUNCTION_RETTYPE FUNC_TEMPLATE_FUNC_PARAMS_##N FUNC_TEMPLATE_ARG_PARAMS_##N> \
		void QueueCall(OBJECT_TYPE_PTR pObject, FUNCTION_RETTYPE ( FUNCTION_CLASS::*pfnProxied )( FUNC_BASE_TEMPLATE_FUNC_PARAMS_##N ) FUNC_ARG_FORMAL_PARAMS_##N ) \
		{ \
			QueueFunctorInternal( m_FunctorFactory.CreateFunctor( pObject, pfnProxied FUNC_FUNCTOR_CALL_ARGS_##N ) ); \
		}

		//-------------------------------------

	#define DEFINE_MATCALLQUEUE_CONST_MEMBER_QUEUE_CALL(N) \
		template <typename OBJECT_TYPE_PTR, typename FUNCTION_CLASS, typename FUNCTION_RETTYPE FUNC_TEMPLATE_FUNC_PARAMS_##N FUNC_TEMPLATE_ARG_PARAMS_##N> \
		void QueueCall(OBJECT_TYPE_PTR pObject, FUNCTION_RETTYPE ( FUNCTION_CLASS::*pfnProxied )( FUNC_BASE_TEMPLATE_FUNC_PARAMS_##N ) const FUNC_ARG_FORMAL_PARAMS_##N ) \
		{ \
			QueueFunctorInternal( m_FunctorFactory.CreateFunctor( pObject, pfnProxied FUNC_FUNCTOR_CALL_ARGS_##N ) ); \
		}

		//-------------------------------------

	FUNC_GENERATE_ALL( DEFINE_MATCALLQUEUE_NONMEMBER_QUEUE_CALL );
	FUNC_GENERATE_ALL( DEFINE_MATCALLQUEUE_MEMBER_QUEUE_CALL );
	FUNC_GENERATE_ALL( DEFINE_MATCALLQUEUE_CONST_MEMBER_QUEUE_CALL );

private:
	void QueueFunctorInternal( CFunctor *pFunctor )
	{
		Elem_t *pNew = (Elem_t *)m_Allocator.Alloc( sizeof(Elem_t) );
		if ( m_pTail )
		{
			m_pTail->pNext = pNew;
			m_pTail = pNew;
		}
		else
		{
			m_pHead = m_pTail = pNew;
		}
		pNew->pNext = NULL;
		pNew->pFunctor = pFunctor;
	}

	struct Elem_t
	{
		Elem_t *pNext;
		CFunctor *pFunctor;
	};

	enum { ARENA_SIZE = 0x1000000 };

	// The engine and the functor factory both allocate from this, nothing is aligned.
	class CArena
	{
	public:
		void *Alloc( size_t nSize )
		{
			if (GetUsed() + nSize > ARENA_SIZE)
			{
				Error( "CMatCallQueue: call queue is full\n" );
				return nullptr;
			}

			void *pMemory = m_pCursor;
			m_pCursor += nSize;
			return pMemory;
		}

		void FreeAll()
		{
			m_pCursor = m_Buffer;
		}

		size_t GetUsed() const
		{
			return m_pCursor - m_Buffer;
		}

	private:
		char *m_pCursor;
		char m_Buffer[ARENA_SIZE];
	};

	// The engine never releases a queued functor, so one that was handed to QueueFunctor releases itself after running.
	class CQueuedFunctor : public CFunctor
	{
	public:
		CQueuedFunctor( CFunctor *pFunctor ) : m_pFunctor( pFunctor ) {}

		virtual int AddRef() { return 1; }
		virtual int Release() { ReleaseFunctor(); return 1; }

		virtual void operator()()
		{
			(*m_pFunctor)();
			ReleaseFunctor();
		}

	private:
		void ReleaseFunctor()
		{
			if (m_pFunctor)
			{
				m_pFunctor->Release();
				m_pFunctor = nullptr;
			}
		}

		CFunctor *m_pFunctor;
	};

	static void CheckLayout()
	{
		static_assert( offsetof( CMatCallQueue, m_pHead ) == 0, "CMatCallQueue layout mismatch" );
		static_assert( offsetof( CMatCallQueue, m_pTail ) == sizeof( void * ), "CMatCallQueue layout mismatch" );
		static_assert( offsetof( CMatCallQueue, m_Allocator ) == 2 * sizeof( void * ), "CMatCallQueue layout mismatch" );
		static_assert( sizeof( CMatCallQueue ) == 4 * sizeof( void * ) + ARENA_SIZE, "CMatCallQueue layout mismatch" );
	}

	Elem_t *m_pHead;
	Elem_t *m_pTail;

	CArena m_Allocator;
	CCustomizedFunctorFactory<CArena, CRefCounted1<CFunctor, CRefCountServiceNull> > m_FunctorFactory;
};

#endif // MATCALLQUEUE_H