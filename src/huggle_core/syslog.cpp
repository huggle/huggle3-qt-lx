//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include "syslog.hpp"
#include <iostream>
#include <QMutex>
#include <QDateTime>
#include <QFile>
#include "configuration.hpp"

using namespace Huggle;

Syslog *Syslog::HuggleLogs = new Syslog();

Syslog::Syslog()
{
#ifdef QT6_BUILD
    this->WriterLock = new QRecursiveMutex();
    this->lUnwrittenLogs = new QRecursiveMutex();
    this->lRingLog = new QRecursiveMutex();
#else
    this->WriterLock = new QMutex(QMutex::Recursive);
    this->lUnwrittenLogs = new QMutex(QMutex::Recursive);
    this->lRingLog = new QMutex(QMutex::Recursive);
#endif
#ifndef HUGGLE_SDK
    this->EnableLogWriteBuffer = true;
#else
    this->EnableLogWriteBuffer = false;
#endif
}

Syslog::~Syslog()
{
    delete this->lRingLog;
    delete this->lUnwrittenLogs;
    delete this->WriterLock;
}

void Syslog::Log(const QString &Message, bool TerminalOnly, HuggleLogType Type)
{
    QString d = QDateTime::currentDateTime().toString();
    QString message = d + "   " + Message;
    if (Type == HuggleLogType_Error)
    {
        std::cerr << message.toStdString() << std::endl;
    } else
    {
        std::cout << message.toStdString() << std::endl;
    }
    HuggleLog_Line line(Message, d);
    line.Type = Type;
    if (!TerminalOnly)
    {
        this->InsertToRingLog(line);
        if (this->EnableLogWriteBuffer)
        {
            this->lUnwrittenLogs->lock();
            this->UnwrittenLogs.append(line);
            this->lUnwrittenLogs->unlock();
        }
        if (Configuration::HuggleConfiguration->SystemConfig_Log2File)
        {
            this->WriterLock->lock();
            QFile *file = new QFile(Configuration::HuggleConfiguration->SystemConfig_SyslogPath);
            if (file->open(QIODevice::Append))
            {
                file->write(QString(message + "\n").toUtf8());
                file->close();
            }
            delete file;
            this->WriterLock->unlock();
        }
    }
}

void Syslog::ErrorLog(const QString &Message, bool TerminalOnly)
{
    this->Log("ERROR: " + Message, TerminalOnly, HuggleLogType_Error);
}

void Syslog::WarningLog(const QString &Message, bool TerminalOnly)
{
    this->Log("WARNING: " + Message, TerminalOnly, HuggleLogType_Warn);
}

QString Syslog::RingLogToText()
{
    const QList<HuggleLog_Line> logs = this->RingLogToList();
    QString text = "";
    for (const HuggleLog_Line& line : logs)
        text = line.Date + ": " + line.Text + "\n" + text;
    return text;
}

QStringList Syslog::RingLogToQStringList()
{
    const QList<HuggleLog_Line> logs = this->RingLogToList();
    QStringList list;
    for (const HuggleLog_Line& line : logs)
        list.append(line.Date + ": " + line.Text);
    return list;
}

void Syslog::InsertToRingLog(const HuggleLog_Line& line)
{
    this->lRingLog->lock();
    this->RingLog.append(line);
    while (!this->RingLog.isEmpty() && this->RingLog.size() > Huggle::Configuration::HuggleConfiguration->SystemConfig_RingLogMaxSize)
        this->RingLog.removeFirst();
    this->lRingLog->unlock();
}

QList<HuggleLog_Line> Syslog::RingLogToList()
{
    // The copy is cheap because of implicit sharing, so the lock is not held for long
    this->lRingLog->lock();
    QList<HuggleLog_Line> list = this->RingLog;
    this->lRingLog->unlock();
    return list;
}

void Syslog::DebugLog(const QString &Message, unsigned int Verbosity)
{
    if (Huggle::Configuration::HuggleConfiguration->Verbosity >= Verbosity)
    {
        this->Log("DEBUG[" + QString::number(Verbosity) + "]: " + Message,
                  Huggle::Configuration::HuggleConfiguration->SystemConfig_Dot,
                  Huggle::HuggleLogType_Debug);
    }
}

HuggleLog_Line::HuggleLog_Line(HuggleLog_Line *line)
{
    this->Type = line->Type;
    this->Date = line->Date;
    this->Text = line->Text;
}

HuggleLog_Line::HuggleLog_Line(const HuggleLog_Line &line)
{
    this->Type = line.Type;
    this->Date = line.Date;
    this->Text = line.Text;
}

HuggleLog_Line::HuggleLog_Line(const QString &text, const QString &date)
{
    this->Type = HuggleLogType_Normal;
    this->Text = text;
    this->Date = date;
}

