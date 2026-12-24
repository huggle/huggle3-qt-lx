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

#include "collectable.hpp"
#include "exception.hpp"
#include "huggleprofiler.hpp"
#include "syslog.hpp"
#include <mutex>

using namespace Huggle;

#ifdef HUGGLE_PROFILING
unsigned long Collectable::LockCt = 0;
#endif

unsigned long Collectable::LastCID = 0;
#ifdef QT6_BUILD
HMUTEX_TYPE* Collectable::WideLock = new QRecursiveMutex();
#else
HMUTEX_TYPE* Collectable::WideLock = new QMutex(QMutex::Recursive);
#endif

Collectable::Collectable()
{
    Collectable::WideLock->lock();
    this->CID = Collectable::LastCID;
    Collectable::LastCID++;
    Collectable::WideLock->unlock();
#if PRODUCTION_BUILD == 1
    this->ReclaimingAllowed = true;
#else
    // don't crash huggle purposefuly unless it's for development
    this->ReclaimingAllowed = false;
#endif
    this->_collectableManaged = false;
    this->_collectableRefs = 0;
#ifdef QT6_BUILD
    this->_collectableQL = new HMUTEX_TYPE();
#else
    this->_collectableQL = new QMutex(QMutex::Recursive);
#endif
}

Collectable::~Collectable()
{
    if (this->IsManaged())
    {
        Huggle::Exception::ThrowSoftException("Request to delete managed entity", BOOST_CURRENT_FUNCTION);
    }
    delete this->_collectableQL;
}

bool Collectable::SafeDelete()
{
    HUGGLE_PROFILER_INCRCALL(BOOST_CURRENT_FUNCTION);
    {
        std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
        if (this->HasSomeConsumers())
        {
            this->SetManaged();
            return false;
        }
        if (GC::gc != nullptr)
        {
            GC::gc->Lock->lock();
            GC::gc->list.removeAll(this);
            GC::gc->Lock->unlock();
        } else
        {
            Syslog::HuggleLogs->DebugLog("SafeDelete() called after GC pointer was removed");
        }
        this->_collectableManaged = false;
    }
    // The lock must be released before this, because the mutex is deleted together with the object
    delete this;
    return true;
}

bool Collectable::HasSomeConsumers()
{
    // Everything must be checked under the lock, otherwise this could miss a consumer that is being replaced with a reference
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    return (this->_collectableRefs > 0 || this->iConsumers.count() > 0 || this->Consumers.count() > 0);
}

void Collectable::SetReclaimable()
{
    this->ReclaimingAllowed = true;
}

void Collectable::DecRef()
{
    unsigned int refs = this->_collectableRefs;
    do
    {
        if (!refs)
            throw new Huggle::Exception("Decrementing negative reference", BOOST_CURRENT_FUNCTION);
    } while (!this->_collectableRefs.compare_exchange_weak(refs, refs - 1));
    // Don't access this object here anymore, it may be already deleted
}

void Collectable::RegisterConsumer(int consumer)
{
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    if (this->IsManaged() && !this->HasSomeConsumers() && !this->ReclaimingAllowed)
    {
        throw new Huggle::Exception("You can't reclaim this managed resource", BOOST_CURRENT_FUNCTION);
    }
    if (!this->iConsumers.contains(consumer))
    {
        this->iConsumers.append(consumer);
    }
    this->SetManaged();
}

void Collectable::UnregisterConsumer(int consumer)
{
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    if (this->IsManaged() && !this->HasSomeConsumers())
    {
        Syslog::HuggleLogs->DebugLog("You are working with class that was already scheduled for collection!");
        //throw new Huggle::Exception("You are working with class that was already scheduled for collection",
        //                            BOOST_CURRENT_FUNCTION);
    }
    this->iConsumers.removeOne(consumer);
    this->SetManaged();
}

void Collectable::RegisterConsumer(const QString &consumer)
{
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    if (this->IsManaged() && !this->HasSomeConsumers() && !this->ReclaimingAllowed)
    {
        throw new Huggle::Exception("You can't reclaim this managed resource", BOOST_CURRENT_FUNCTION);
    }
    this->Consumers.append(consumer);
    this->Consumers.removeDuplicates();
    this->SetManaged();
}

void Collectable::UnregisterConsumer(const QString &consumer)
{
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    if (this->IsManaged() && !this->HasSomeConsumers())
    {
        Huggle::Exception::ThrowSoftException("You are working with class that was already scheduled for collection",
                                              BOOST_CURRENT_FUNCTION);
    }
    this->Consumers.removeOne(consumer);
    this->SetManaged();
}

QString Collectable::ConsumerIdToString(int id)
{
    switch (id)
    {
        case HUGGLECONSUMER_WIKIEDIT:
            return "WikiEdit";
        case HUGGLECONSUMER_QUEUE:
            return "Queue";
        case HUGGLECONSUMER_CORE_POSTPROCESS:
            return "Core::Postprocess";
        case HUGGLECONSUMER_EDITQUERY:
            return "EditQuery";
        case HUGGLECONSUMER_REVERTQUERY:
            return "RevertQuery";
    }
    return "Unknown consumer: " + QString::number(id);
}

void Collectable::SetManaged()
{
    HUGGLE_PROFILER_INCRCALL(BOOST_CURRENT_FUNCTION);
    if (this->_collectableManaged.exchange(true))
        return;
    if (GC::gc == nullptr)
    {
        // huggle is probably shutting down
        return;
    }
    GC::gc->Lock->lock();
    if (!GC::gc->list.contains(this))
    {
        GC::gc->list.append(this);
    }
    GC::gc->Lock->unlock();
}

QString Collectable::DebugHgc()
{
    QString result = "";
    std::lock_guard<HMUTEX_TYPE> lock(*this->_collectableQL);
    if (this->HasSomeConsumers())
    {
        result += ("GC: Listing all dependencies for " + QString::number(this->CollectableID())) + "\n";
        if (this->_collectableRefs > 0)
        {
            result += QString::number(this->_collectableRefs) + " unknown references\n";
        }
        int Item=0;
        while (Item < this->Consumers.count())
        {
            result +=("GC: " + QString::number(this->CollectableID()) + " " + this->Consumers.at(Item)) + "\n";
            Item++;
        }
        Item=0;
        while (Item < this->iConsumers.count())
        {
            result +=("GC: " + QString::number(this->CollectableID()) + " " + ConsumerIdToString( this->iConsumers.at(Item)) ) + "\n";
            Item++;
        }
    } else
    {
        result += "No consumers found: " + QString::number(this->CollectableID());
    }
    return result;
}

void Collectable::Lock()
{
#ifdef HUGGLE_PROFILING
    Collectable::LockCt++;
#endif
    this->_collectableQL->lock();
}

void Collectable::Unlock()
{
#ifdef HUGGLE_PROFILING
    Collectable::LockCt++;
#endif
    this->_collectableQL->unlock();
}
