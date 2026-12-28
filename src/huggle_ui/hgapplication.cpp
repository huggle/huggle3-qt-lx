//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include "hgapplication.hpp"
#include "exceptionwindow.hpp"
#include <huggle_core/exception.hpp>
#include <huggle_core/core.hpp>
#include <huggle_core/localization.hpp>
#ifdef HUGGLE_MACX
#include <cstdlib>
#include <exception>
#include <iostream>
#include <QSocketNotifier>
#include <QThread>
#include <QTimerEvent>
#endif

using namespace Huggle;

#ifdef HUGGLE_MACX
// On macOS only QtCore is built in a way that allows exceptions to pass through it (since Qt 6), all other Qt libraries have no
// unwind information. If there is any function from them between throw and catch, the program is terminated right at the throw.
//
// That is why:
//  * notify() doesn't use QApplication for events that don't need it, so that exceptions from timers and queued calls get caught
//  * the rest (buttons, network replies...) ends up in onTerminate(). There is no way to continue from there, because the function
//    that raised the exception can't be left, but we can at least tell user what happened.

static std::terminate_handler previousTerminateHandler = nullptr;
//! Set when onTerminate() is showing the exception, only used by main thread
static bool isFatal = false;

[[noreturn]] static void killProcess(int code)
{
    // Destructors of static objects must not run, everything is still in use
    std::cout.flush();
    std::_Exit(code);
}

[[noreturn]] static void showFatalException(Exception *ex)
{
    std::cerr << "FATAL: Unhandled exception occurred, description: " << ex->Message.toStdString() << std::endl
              << "Source: " << ex->Source.toStdString() << std::endl
              << "Stack: " << ex->StackTrace.toStdString() << std::endl;

    // Windows can be used only from the main thread and texts are not available during startup and shutdown
    bool can_show = qApp && QThread::currentThread() == qApp->thread() && !isFatal && Localizations::HuggleLocalizations;
    if (can_show)
    {
        isFatal = true;
        ExceptionWindow ew(ex, false);
        ew.exec();
    }
    killProcess(ex->ErrorCode);
}

void HgApplication::onTerminate()
{
    std::exception_ptr current = std::current_exception();
    if (current)
    {
        try
        {
            std::rethrow_exception(current);
        } catch (Huggle::Exception *ex)
        {
            showFatalException(ex);
        } catch (Huggle::Exception &ex)
        {
            showFatalException(&ex);
        } catch (...)
        {
            // Not ours
        }
    }
    if (previousTerminateHandler)
        previousTerminateHandler();
    std::abort();
}

bool HgApplication::notifyFatal(QObject *receiver, QEvent *event)
{
    switch (event->type())
    {
        case QEvent::Timer:
            if (receiver->isWidgetType())
                break;
            // It would be fired over and over
            receiver->killTimer(static_cast<QTimerEvent*>(event)->timerId());
            return true;
        case QEvent::SockAct:
            if (QSocketNotifier *notifier = qobject_cast<QSocketNotifier*>(receiver))
                notifier->setEnabled(false);
            return true;
        case QEvent::MetaCall:
            return true;
        case QEvent::Quit:
            killProcess(2);
        default:
            break;
    }
    return QApplication::notify(receiver, event);
}
#endif

HgApplication::HgApplication(int &argc, char **argv) : QApplication(argc, argv)
{
#ifdef HUGGLE_MACX
    previousTerminateHandler = std::set_terminate(HgApplication::onTerminate);
#endif
}

bool HgApplication::notify(QObject *receiver, QEvent *event)
{
    bool done = true;
    try
    {
#ifdef HUGGLE_MACX
        // This function is called by other threads as well
        if (QThread::currentThread() == this->thread() && isFatal)
            return this->notifyFatal(receiver, event);
        // QApplication does nothing special with these unless they belong to a widget
        if (!receiver->isWidgetType() && (event->type() == QEvent::Timer || event->type() == QEvent::MetaCall))
            return QCoreApplication::notify(receiver, event);
#endif
        done = QApplication::notify(receiver, event);
    }catch (Huggle::Exception *ex)
    {
        Core::HandleException(ex);
        delete ex;
    }catch (Huggle::Exception &ex)
    {
        Core::HandleException(&ex);
    }
    return done;
}
