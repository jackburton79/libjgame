/*
 * Referenceable.h
 *
 *  Created on: 12/lug/2012
 *      Author: stefano
 */

#pragma once

#include <jgame/SupportDefs.h>

namespace jgame {

// Counts the references to an object. A new one has one, its maker's.
// (The count is not protected: use an object from one thread only)
class Referenceable {
public:
	Referenceable(int32 initialRefCount = 1);
	void Acquire();
	// True if it was the last one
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
