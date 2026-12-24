/*
 * Copyright 2004-2010, Ingo Weinhold, ingo_weinhold@gmx.de.
 * Copyright 2014-2015, Stefano Ceccherini
 * Distributed under the terms of the MIT License.
 */

#pragma once

#include <cstddef>

namespace jgame {

class Referenceable;

// Holds a reference to a Referenceable, a Bitmap for example, and gives it back
// when it goes away. It acquires one of its own: an object that was just made
// has its maker's reference too, still to be released.
//
//   Bitmap* bitmap = Bitmap::Load("a.bmp");
//   Reference<Bitmap> reference(bitmap);
//   bitmap->Release();
template <typename T = Referenceable>
class Reference {
public:
	Reference() {
		fTarget = NULL;
	}
	Reference(T* target)
		:
		fTarget(target)
	{
		if (fTarget != NULL)
			fTarget->Acquire();
	}

	Reference(const Reference<T>& ref)
		:
		fTarget(NULL)
	{
		SetTo(ref.Target());
	};

	~Reference() {
		Unset();
	};

	T* Target() const {
		return fTarget;
	};

	void SetTo(T* target) {
		if (target != NULL)
			target->Acquire();

		Unset();

		fTarget = target;
	}

	void Unset() {
		if (fTarget != NULL) {
			fTarget->Release();
			fTarget = NULL;
		}
	}

	T& operator*() const {
		return *fTarget;
	}

	Reference& operator=(const Reference<T>& ref) {
		SetTo(ref.Target());

		return *this;
	};

	Reference& operator=(T* other) {
		SetTo(other);
		return *this;
	}

	template <typename O>
	Reference& operator=(O* other) {
		SetTo(other->Target());
		return *this;
	}

	bool operator==(const Reference<T>& other) const
	{
		return fTarget == other.fTarget;
	}

	bool operator==(const T* other) const
	{
		return fTarget == other;
	}

	bool operator!=(const Reference<T>& other) const
	{
		return fTarget != other.fTarget;
	}

	bool operator!=(const T* other) const
	{
		return fTarget != other;
	}

private:
	T* fTarget;
};

} // namespace jgame
