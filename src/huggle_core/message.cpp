//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include "message.hpp"
#include "apiqueryresult.hpp"
#include "collectable.hpp"
#include "configuration.hpp"
#include "exception.hpp"
#include "localization.hpp"
#include "historyitem.hpp"
#include "generic.hpp"
#include "querypool.hpp"
#include "hooks.hpp"
#include "syslog.hpp"
#include "wikisite.hpp"
#include "wikiutil.hpp"
#include "wikiuser.hpp"
#include <QRegularExpression>
#include <QUrl>

// How many times a message can be sent if somebody else keeps changing the talk page
#define HUGGLE_MESSAGE_MAX_ATTEMPTS 3

using namespace Huggle;

Message::Message(WikiUser *target, QString MessageText, QString MessageSummary)
{
    // we copy the user here so that we can let the caller delete it
    this->User = new WikiUser(target);
    this->Text = MessageText;
    this->Summary = MessageSummary;
    this->Suffix = true;
    this->SectionKeep = false;
    this->Status = Huggle::MessageStatus_None;
    this->previousTalkPageRetrieved = false;
    this->originalUnmodifiedPageText = "";
    this->BaseTimestamp = "";
    this->CreateOnly = false;
    this->StartTimestamp = "";
    this->RequireFresh = false;
    this->Error = MessageError_NoError;
    this->ErrorText = "";
    this->Title = "Message from " + Configuration::HuggleConfiguration->SystemConfig_UserName;
}

Message::~Message()
{
    delete this->User;
    this->User = nullptr;
}

void Message::Send()
{
    if (!this->User)
        throw new Huggle::NullPointerException("local WikiUser User", BOOST_CURRENT_FUNCTION);

    if (this->hasValidEditToken() || this->isLoggedOut())
    {
        // If this message has a dependency, we have to first wait for dependency to finish, otherwise we can deliver message
        if (this->Dependency != nullptr)
            this->Status = MessageStatus_WaitingForDependecy;
        else
            this->preflightCheck();
        return;
    }
    // there is no token to use
    this->Fail("No token");
}

void Message::Fail(QString reason)
{
    QStringList parameters;
    parameters << this->User->Username << reason;
    Huggle::Syslog::HuggleLogs->ErrorLog(_l("message-er", parameters));
    this->Status = Huggle::MessageStatus_Failed;
    this->Error = Huggle::MessageError_Unknown;
    this->ErrorText = reason;
    this->query.Delete();
}

bool Message::IsFinished()
{
    if (this->isDone())
        return true;

    this->processNextStep();
    return this->isDone();
}

bool Message::IsFailed()
{
    return this->Status == Huggle::MessageStatus_Failed;
}

bool Message::hasValidEditToken()
{
    return (!this->User->GetSite()->GetProjectConfig()->Token_Csrf.isEmpty());
}

bool Message::isLoggedOut()
{
    // There is no login in developer mode
    return !hcfg->DeveloperMode && !this->User->GetSite()->GetProjectConfig()->IsLoggedIn;
}

bool Message::isSending()
{
    return (this->Status == Huggle::MessageStatus_SendingMessage);
}

bool Message::isDone()
{
    return (this->Status == Huggle::MessageStatus_Done || this->Status == Huggle::MessageStatus_Failed);
}

void Message::processNextStep()
{
    if (this->isDone())
        return;

    if (this->Status == Huggle::MessageStatus::MessageStatus_WaitingForDependecy)
    {
        if (this->Dependency != nullptr)
        {
            if (!this->Dependency->IsProcessed())
            {
                return;
            } else if (this->Dependency->IsFailed())
            {
                // we can't continue because the dependency is failed
                this->Dependency.Delete();
                this->Status = Huggle::MessageStatus_Failed;
                this->Error = MessageError_Dependency;
                this->query.Delete();
                return;
            }
        }
        this->preflightCheck();
        return;
    }

    if (this->Status == Huggle::MessageStatus_WaitingForLogin)
    {
        // Token is retrieved after the login
        if (!this->isLoggedOut() && this->hasValidEditToken())
            this->preflightCheck();
        return;
    }

    if (this->Status == Huggle::MessageStatus_RetrievingTalkPage && !this->previousTalkPageRetrieved)
    {
        // we need to finish retrieving of previous talk page
        if (!this->query->IsProcessed())
        {
            return;
        }
        if (this->isLoggedOut())
        {
            // Session expired meanwhile
            this->preflightCheck();
            return;
        }
        if (this->query->IsFailed())
        {
            this->Fail(_l("message-fail-retrieve-talk"));
            return;
        }
        // Check if we have a valid token
        if (!this->hasValidEditToken())
        {
            this->Fail("No token!");
            return;
        }
        this->processTalkPageRetrieval();
        this->query.Delete();
        // If the page couldn't be retrieved we must not continue, otherwise it would be replaced with just this message
        if (this->isDone())
            return;
        // we should be able to finish sending now
        this->processSend();
        return;
    }

    if (this->Status == Huggle::MessageStatus_SendingMessage)
    {
        // we need to check the query
        if (!this->query->IsProcessed())
        {
            return;
        }

        ApiQueryResultNode *e = this->query->GetApiQueryResult()->GetNode("error");
        if (this->query->IsFailed())
        {
            if (e != nullptr)
            {
                QString ec = e->GetAttribute("code", "no-ec");
                if (this->query->GetApiQueryResult()->IsSessionExpired())
                {
                    Configuration::Logout(this->query->GetSite());
                    if (!this->isLoggedOut())
                    {
                        this->Fail(_l("editquery-invalid-token", this->User->GetTalk()));
                        return;
                    }
                    HUGGLE_DEBUG1("Session expired while sending a message to " + this->User->Username + ", requesting a new login");
                    // Nothing was sent
                    this->sendAttempts--;
                    this->preflightCheck();
                    return;
                }
                // Somebody else changed the page after we retrieved it. If the caller doesn't care which version of the page they
                // write to, it's enough to add the message to the new one.
                if ((ec == "editconflict" || ec == "articleexists") && this->isSavingWholePage() && this->BaseTimestamp.isEmpty() &&
                    !this->CreateOnly && this->sendAttempts < HUGGLE_MESSAGE_MAX_ATTEMPTS)
                {
                    HUGGLE_DEBUG1("Talk page of " + this->User->Username + " was changed meanwhile, trying to deliver the message again");
                    this->previousTalkPageRetrieved = false;
                    this->preflightCheck();
                    return;
                }
                // Error needs to be set after Fail, which overrides it. Warnings use it to find out if they should be sent again.
                if (ec == "editconflict")
                {
                    this->Fail(_l("edit-conflict"));
                    this->Error = MessageError_Obsolete;
                } else if (ec == "articleexists")
                {
                    this->Fail(_l("edit-conflict"));
                    this->Error = MessageError_ArticleExist;
                } else
                {
                    this->Fail(_l("error-unknown-code", ec));
                }
                return;
            }
            this->Fail(_l("message-fail"));
            return;
        }
        bool sent = false;
        ApiQueryResultNode *edit = this->query->GetApiQueryResult()->GetNode("edit");
        if (edit != nullptr)
        {
            if (edit->Attributes.contains("result"))
            {
                if (edit->GetAttribute("result") == "Success")
                {
                    Huggle::Syslog::HuggleLogs->Log(_l("message-done", this->User->Username, this->User->GetSite()->Name));
                    sent = true;
                    HistoryItem *item = new HistoryItem(this->User->GetSite());
                    item->Result = _l("successful");
                    item->NewPage = this->CreateOnly;
                    item->Type = HistoryMessage;
                    item->Target = User->Username;
                    if (this->Dependency != nullptr && this->Dependency->HI != nullptr)
                    {
                        this->Dependency->HI->UndoDependency = item;
                        item->ReferencedBy = this->Dependency->HI;
                    }
                    Hooks::WikiEdit_OnNewHistoryItem(item);
                    // write something to talk page in case it was empty
                    if (this->User->TalkPage_GetContents().isEmpty())
                        this->User->TalkPage_SetContents(this->sentText);
                    // update last message time
                    this->User->SetLastMessageTime(QDateTime::currentDateTime());
                    this->User->Update(true);
                }
            }
        }
        if (!sent)
        {
            Huggle::Syslog::HuggleLogs->Log(_l("message-error", this->User->Username));
            Huggle::Syslog::HuggleLogs->DebugLog(this->query->Result->Data);
        }
        this->Status = Huggle::MessageStatus_Done;
        this->Dependency.Delete();
        this->query.Delete();
    }
}

void Message::preflightCheck()
{
    if (this->isLoggedOut())
    {
        // There is no token now. Talk page can be changed before the user logs in, so it needs to be retrieved again.
        this->previousTalkPageRetrieved = false;
        this->query.Delete();
        this->Status = MessageStatus_WaitingForLogin;
        return;
    }
    // check if we can directly append the data or if we need to fetch the previous page content before we do that
    if (this->isSavingWholePage() && !this->previousTalkPageRetrieved)
    {
        this->Status = MessageStatus_RetrievingTalkPage;
        // we need to retrieve the talk page
        this->query = WikiUtil::RetrieveWikiPageContents(this->User->GetTalk(), this->User->GetSite());
        // inform user what is going on
        HUGGLE_QP_APPEND(this->query);
        this->query->Target = _l("main-user-retrieving-tp", this->User->Username);
        this->query->Process();
    } else
    {
        this->previousTalkPageRetrieved = true;
        this->processSend();
    }
}

void Message::processSend()
{
    this->Status = MessageStatus_SendingMessage;
    this->sendAttempts++;
    if (this->RequireFresh && Configuration::HuggleConfiguration->UserConfig->TalkPageFreshness != 0)
    {
        if (!this->CreateOnly && (this->User->TalkPage_RetrievalTime().addSecs(hcfg->UserConfig->TalkPageFreshness) < QDateTime::currentDateTime()))
        {
            this->Error = Huggle::MessageError_Expired;
            this->Status = Huggle::MessageStatus_Failed;
            return;
        } else if (!this->CreateOnly && Configuration::HuggleConfiguration->Verbosity >= 2)
        {
            HUGGLE_DEBUG("Message to " + this->User->Username + " old " + QString::number(this->User->TalkPage_RetrievalTime()
                           .addSecs(Configuration::HuggleConfiguration->UserConfig->TalkPageFreshness)
                           .secsTo(QDateTime::currentDateTime())), 2);
        }
    }
    this->query = new ApiQuery(ActionEdit, this->User->GetSite());
    // prevent message from being sent twice
    this->query->RetryOnTimeoutFailure = false;
    this->query->Timeout = 60;
    this->query->Target = "Writing " + this->User->GetTalk();
    this->query->UsingPOST = true;
    QString summary = this->Summary;
    QString parameters = "&watchlist=" + UserConfiguration::WatchListOptionToString(hcfg->UserConfig->Watchlist);
    if (Huggle::Version("1.25.2") <= this->User->GetSite()->MediawikiVersion && !this->User->GetSite()->GetProjectConfig()->Tag.isEmpty())
        parameters += "&tags=" + QUrl::toPercentEncoding(this->User->GetSite()->GetProjectConfig()->Tag);
    // If the caller didn't specify the base, use the version of page the message is being added to, so that we don't overwrite edits of others
    QString base_timestamp = this->BaseTimestamp.isEmpty() ? this->retrievedTimestamp : this->BaseTimestamp;
    if (!base_timestamp.isEmpty())
    {
        parameters += "&basetimestamp=" + QUrl::toPercentEncoding(base_timestamp);
        HUGGLE_DEBUG("Using base timestamp for edit of " + this->User->GetTalk() + ": " + base_timestamp, 2);
    }
    if (!this->StartTimestamp.isEmpty())
    {
        parameters += "&starttimestamp=" + QUrl::toPercentEncoding(this->StartTimestamp);
        HUGGLE_DEBUG("Using start timestamp for edit of " + this->User->GetTalk() + ": " + this->StartTimestamp, 2);
    }
    if (this->CreateOnly || this->talkPageMissing)
    {
        parameters += "&createonly=1";
    }
    if (this->Suffix)
    {
        summary = Configuration::GenerateSuffix(summary, this->User->Site->GetProjectConfig());
    }
    if (this->isSavingWholePage())
    {
        // Don't change the text of message, it's needed again if we have to repeat this
        QString page_text = this->Text;
        if (this->SectionKeep)
        {
            page_text = this->appendText(this->Text, this->originalUnmodifiedPageText, this->Title);
        } else {
            // original page needs to be included in new value
            if (!this->originalUnmodifiedPageText.isEmpty())
                page_text = this->originalUnmodifiedPageText + "\n\n" + this->Text;
        }
        this->sentText = page_text;
        this->query->Parameters = "title=" + QUrl::toPercentEncoding(User->GetTalk()) + "&summary=" + QUrl::toPercentEncoding(summary)
                + "&text=" + QUrl::toPercentEncoding(page_text) + parameters
                + "&token=" + QUrl::toPercentEncoding(this->User->GetSite()->GetProjectConfig()->Token_Csrf);
    } else {
        this->sentText = this->Text;
        this->query->Parameters = "title=" + QUrl::toPercentEncoding(User->GetTalk()) + "&section=new&sectiontitle="
                + QUrl::toPercentEncoding(this->Title) + "&summary=" + QUrl::toPercentEncoding(summary)
                + "&text=" + QUrl::toPercentEncoding(this->Text) + parameters + "&token="
                + QUrl::toPercentEncoding(this->User->GetSite()->GetProjectConfig()->Token_Csrf);
    }
    HUGGLE_DEBUG(QString(" Message to %1 with parameters: %2").arg(this->User->Username, parameters), 2);
    HUGGLE_QP_APPEND(query);
    this->query->Process();
}

bool Message::isSavingWholePage() const
{
    return this->SectionKeep || !this->CreateInNewSection;
}

void Message::processTalkPageRetrieval()
{
    this->previousTalkPageRetrieved = true;
    // These may be set already if we are retrieving the page again
    this->originalUnmodifiedPageText = "";
    this->retrievedTimestamp = "";
    this->talkPageMissing = false;
    ApiQueryResultNode *page = this->query->GetApiQueryResult()->GetNode("rev");
    ApiQueryResultNode *code = this->query->GetApiQueryResult()->GetNode("page");
    bool missing = false;
    if (code != nullptr)
    {
        if (code->Attributes.contains("missing"))
            missing = true;
    }
    // get last id
    if (!missing && page != nullptr)
    {
        this->originalUnmodifiedPageText = page->Value;
        this->retrievedTimestamp = page->GetAttribute("timestamp");
        this->previousTalkPageRetrieved = true;
        return;
    } else {
        if (!missing)
        {
            Huggle::Syslog::HuggleLogs->DebugLog(this->query->Result->Data);
            this->Fail(_l("message-fail-re-user-tp", this->User->GetTalk()));
            return;
        }
        this->talkPageMissing = true;
    }
}

QString Message::appendText(QString text, QString original_text, QString section_name)
{
    if (section_name.isEmpty())
    {
        // there is nothing to insert this to
        return original_text += "\n\n" + text + "\n\n";
    }

    QRegularExpression regex("\\s*==\\s*" + QRegularExpression::escape(section_name) + "\\s*==");
    QRegularExpressionMatch regex_match;
    if (!original_text.contains(regex, &regex_match))
    {
        // there is no section to append to
        if (!original_text.isEmpty())
        {
            original_text = original_text + "\n\n";
        }
        original_text += "== " + section_name + " ==\n\n" + text;
        return original_text;
    }

    // we need to check if there is any other section after this one
    int start_of_desired_section = original_text.lastIndexOf(regex) + regex_match.capturedView().length();
    QString section = original_text.mid(start_of_desired_section);
    QRegularExpression next_header("\\s*==.*==\\s*");
    int start_point = start_of_desired_section;
    if (section.contains(next_header))
    {
        // yes there is some other section, so we need to know where it is, so that we know where current
        // section ends (we want to append text to bottom of current section)
        start_point += section.indexOf(next_header);
    } else {
        start_point += section.length();
    }
    // write the text exactly after the start point, but leave some space after it
    return original_text.insert(start_point, "\n\n" + text + "\n");
}
