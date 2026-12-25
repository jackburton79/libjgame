/*
 * Referenceable.h
 *
 *  Created on: 12/lug/2012
 *      Author: stefano
 */

#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

// A reference counted object. The count starts from 1. Not thread safe.
class Referenceable {
public:
	Referenceable(int32 initialRefCount = 1);
	void Acquire();
	// Returns true if it was the last reference
	bool Release();

	int32 RefCount() const;

	static void SetDebug(bool debug);

protected:
	virtual ~Referenceable();

	virtual void FirstReferenceAcquired();
	virtual void LastReferenceReleased();
	
private:
	int32 fRefCount;
	static bool sDebug;
};


// Referenceable which auto deletes itself when refcount reaches 0
class AutoDeletingReferenceable : public Referenceable {
public:
	AutoDeletingReferenceable();

protected:
	virtual ~AutoDeletingReferenceable();

private:
	virtual void LastReferenceReleased();
};


extern void ReleaseAndNil(Referenceable*& );

} // namespace jgame
