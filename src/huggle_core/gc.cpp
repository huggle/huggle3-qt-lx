// IMPORTANT: this file has a different license than rest of huggle

//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU Lesser General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU Lesser General Public License for more details.

// Copyright (c) Petr Bena 2014

#include "gc.hpp"
#include "collectable.hpp"
#include <QMutex>

using namespace Huggle;

GC *GC::gc = nullptr;

Huggle::GC::GC()
{
#ifdef QT6_BUILD
    this->Lock = new QRecursiveMutex();
#else
    this->Lock = new QMutex(QMutex::Recursive);
#endif
}

Huggle::GC::~GC()
{
    delete this->Lock;
}

void Huggle::GC::DeleteOld()
{
    // Work with a copy, the list is modified when objects are deleted. The lock must not be held while deleting them,
    // because their destructors may need locks that other threads are holding while waiting for this one.
    this->Lock->lock();
    const QList<Collectable*> collectables(this->list);
    this->Lock->unlock();
    for (Collectable *q : collectables)
    {
        // This also removes it from the list
        if (!q->HasSomeConsumers())
            q->SafeDelete();
    }
}
