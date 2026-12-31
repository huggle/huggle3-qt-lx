//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include "wikiutil.hpp"
#include "apiquery.hpp"
#include "apiqueryresult.hpp"
#include "configuration.hpp"
#include "hooks.hpp"
#include "localization.hpp"
#include "exception.hpp"
#include "editquery.hpp"
#include "mediawiki.hpp"
#include "syslog.hpp"
#include "querypool.hpp"
#include "wikisite.hpp"
#include "wikiedit.hpp"
#include "wikiuser.hpp"
#include <QUrl>

using namespace Huggle;

bool WikiUtil::IsRevert(const QString &summary, WikiSite *site)
{
    if (summary.size() > 0)
    {
        // We need to use auto here because different Qt versions use different types
        foreach (auto rx, site->GetProjectConfig()->_revertPatterns)
        {
            if (summary.contains(rx))
                return true;
        }
    }
    return false;
}

QString WikiUtil::MonthText(int n, WikiSite *site)
{
    if (n < 1 || n > 12)
    {
        throw new Huggle::Exception("Month must be between 1 and 12", BOOST_CURRENT_FUNCTION);
    }
    if (!site)
        site = hcfg->Project;
    n--;
    return site->GetProjectConfig()->Months.at(n);
}

Collectable_SmartPtr<RevertQuery> WikiUtil::RevertEdit(WikiEdit *_e, const QString &summary, bool minor, bool rollback)
{
    if (_e == nullptr)
        throw new Huggle::NullPointerException("NULL edit in RevertEdit(WikiEdit *_e, QString summary, bool minor, bool rollback, bool keep) is not a valid edit", BOOST_CURRENT_FUNCTION);
    if (_e->User == nullptr)
        throw new Huggle::NullPointerException("Object user was NULL in Core::Revert", BOOST_CURRENT_FUNCTION);
    if (_e->Page == nullptr)
        throw new Huggle::NullPointerException("Object page was NULL", BOOST_CURRENT_FUNCTION);

    Collectable_SmartPtr<RevertQuery> query = new RevertQuery(_e, _e->GetSite());
    if (summary.length())
        query->Summary = summary;
    query->MinorEdit = minor;
    HUGGLE_QP_APPEND(query);
    if (hcfg->UserConfig->EnforceSoftwareRollback())
        query->SetUsingSR(true);
    else
        query->SetUsingSR(!rollback);
    return query;
}

Message *WikiUtil::MessageUser(WikiUser *User, const QString &Text, const QString &Title, const QString &Summary, bool InsertSection,
                              Query *Dependency, bool NoSuffix, bool SectionKeep, bool Autoremove,
                              const QString &BaseTimestamp, bool CreateOnly, bool FreshOnly)
{
#ifndef HUGGLE_SDK
    // Let extensions override this function
    Message *temp = Hooks::MessageUser(User, Text, Title, Summary, InsertSection, Dependency, NoSuffix, SectionKeep, Autoremove, BaseTimestamp, CreateOnly, FreshOnly);
    if (temp != nullptr)
        return temp;
#endif

    if (User == nullptr)
    {
        Huggle::Syslog::HuggleLogs->Log("Cowardly refusing to message NULL user");
        return nullptr;
    }

    if (Title.isEmpty())
    {
        InsertSection = false;
        SectionKeep = false;
    }

    Message *m = new Message(User, Text, Summary);
    m->Title = Title;
    m->Dependency = Dependency;
    m->CreateInNewSection = InsertSection;
    m->BaseTimestamp = BaseTimestamp;
    m->SectionKeep = SectionKeep;
    m->RequireFresh = FreshOnly;
    m->CreateOnly = CreateOnly;
    m->Suffix = !NoSuffix;
    QueryPool::HugglePool->Messages.append(m);
    m->RegisterConsumer(HUGGLECONSUMER_CORE);
    if (!Autoremove)
    {
        m->RegisterConsumer(HUGGLECONSUMER_CORE_MESSAGE);
    }
    m->Send();
    HUGGLE_DEBUG("Sending message to user " + User->Username, 1);
    return m;
}

void WikiUtil::FinalizeMessages()
{
    if (QueryPool::HugglePool->Messages.count() < 1)
    {
        return;
    }
    int x=0;
    QList<Message*> list;
    while (x<QueryPool::HugglePool->Messages.count())
    {
        if (QueryPool::HugglePool->Messages.at(x)->IsFinished())
        {
            list.append(QueryPool::HugglePool->Messages.at(x));
        }
        x++;
    }
    x=0;
    while (x<list.count())
    {
        Message *message = list.at(x);
        message->UnregisterConsumer(HUGGLECONSUMER_CORE);
        QueryPool::HugglePool->Messages.removeOne(message);
        x++;
    }
}

Collectable_SmartPtr<EditQuery> WikiUtil::AppendTextToPage(const QString &page, const QString &text, QString summary, bool minor, WikiSite *site)
{
    if (!site)
        site = hcfg->Project;
    Collectable_SmartPtr<EditQuery> eq = new EditQuery();
    eq->Page = new WikiPage(page, site);
    eq->Text = text;
    summary = Configuration::GenerateSuffix(summary, eq->Page->GetSite()->GetProjectConfig());
    eq->Summary = summary;
    eq->Minor = minor;
    eq->Append = true;
    eq->RegisterConsumer(HUGGLECONSUMER_QP_MODS);
    QueryPool::HugglePool->PendingMods.append(eq);
    eq->Process();
    return eq;
}

Collectable_SmartPtr<EditQuery> WikiUtil::EditPage(WikiSite *site, const QString &page, const QString &text, const QString &summary, bool minor, const QString &BaseTimestamp, unsigned int section)
{
    if (site == nullptr)
        throw new Huggle::NullPointerException("WikiSite *site", BOOST_CURRENT_FUNCTION);
    WikiPage tp(page, site);
    return EditPage(&tp, text, summary, minor, BaseTimestamp, section);
}

Collectable_SmartPtr<EditQuery> WikiUtil::EditPage(WikiPage *page, const QString &text, QString summary, bool minor, const QString &BaseTimestamp, unsigned int section,
                                                    revid_ht BaseRevID, bool NoCreate)
{
    if (page == nullptr)
    {
        throw Huggle::NullPointerException("WikiPage *page", BOOST_CURRENT_FUNCTION);
    }
    Collectable_SmartPtr<EditQuery> eq = new EditQuery();
    summary = Configuration::GenerateSuffix(summary, page->GetSite()->GetProjectConfig());
    eq->RegisterConsumer(HUGGLECONSUMER_QP_MODS);
    eq->Page = new WikiPage(page);
    eq->BaseTimestamp = BaseTimestamp;
    eq->BaseRevID = BaseRevID;
    eq->NoCreate = NoCreate;
    QueryPool::HugglePool->PendingMods.append(eq);
    eq->Text = text;
    eq->Section = section;
    eq->Summary = summary;
    eq->Minor = minor;
    eq->Process();
    return eq;
}

QString WikiUtil::SanitizeUser(const QString& username)
{
    // ensure we don't modify the original string
    if (username.contains(" "))
    {
        return QString(username).replace(" ", "_");
    }
    return username;
}

//! Names of templates are compared in this form, underscores are same as spaces and we ignore the case
static QString normalizeTemplateName(QString name)
{
    return name.replace('_', ' ').simplified().toLower();
}

//! Returns position of the first template that has exactly this name, or -1
static int findTemplate(const QString &text, const QString &name)
{
    QString wanted = normalizeTemplateName(name);
    int start = text.indexOf("{{");
    while (start >= 0)
    {
        int name_start = start + 2;
        int name_end = name_start;
        while (name_end < text.size() && text.at(name_end) != '|' && text.at(name_end) != '{' && text.at(name_end) != '}')
            name_end++;
        if (name_end < text.size() && text.at(name_end) != '{' && normalizeTemplateName(text.mid(name_start, name_end - name_start)) == wanted)
            return start;
        start = text.indexOf("{{", name_start);
    }
    return -1;
}

bool WikiUtil::ContainsTemplate(const QString &text, const QString &name)
{
    return findTemplate(text, name) >= 0;
}

QString WikiUtil::RemoveTemplate(const QString &text, const QString &name)
{
    int start = findTemplate(text, name);
    if (start < 0)
        return text;
    // Parameters may contain other templates, so we need to find the brackets that belong to this one
    int depth = 0;
    int end = start;
    do
    {
        if (end + 1 >= text.size())
        {
            // this means that there is some syntax error in page, which is not our problem
            // we just skip that broken template
            return text;
        }
        if (text.at(end) == '{' && text.at(end + 1) == '{')
        {
            depth++;
            end += 2;
        }
        else if (text.at(end) == '}' && text.at(end + 1) == '}')
        {
            depth--;
            end += 2;
        }
        else
        {
            end++;
        }
    } while (depth > 0);
    // if the template was alone on its line we should remove the newline as well
    if ((start == 0 || text.at(start - 1) == '\n') && end < text.size() && text.at(end) == '\n')
        end++;
    return QString(text).remove(start, end - start);
}

Collectable_SmartPtr<ApiQuery> WikiUtil::Unwatchlist(WikiPage *page)
{
    ApiQuery *wt = new ApiQuery(ActionUnwatch, page->GetSite());
    wt->RegisterConsumer(HUGGLECONSUMER_QP_WATCHLIST);
    wt->UsingPOST = true;
    wt->Target = page->PageName;
    // first of all we need to check if current watchlist token is valid or not
    if (page->GetSite()->GetProjectConfig()->Token_Watch.isEmpty())
    {
        wt->Result = new QueryResult(true);
        wt->Result->SetError("No watchlist token");
        wt->SetStatus(Query::StatusInError);
        return wt;
    }
    wt->Parameters = "titles=" + page->EncodedName() + "&unwatch=1";
    wt->SetToken(ApiQuery::TokenWatch);
    QueryPool::HugglePool->PendingWatches.append(wt);
    wt->Process();
    return wt;
}

Collectable_SmartPtr<ApiQuery> WikiUtil::Watchlist(WikiPage *page)
{
    ApiQuery *wt = new ApiQuery(ActionWatch, page->GetSite());
    wt->RegisterConsumer(HUGGLECONSUMER_QP_WATCHLIST);
    wt->UsingPOST = true;
    wt->Target = page->PageName;
    // first of all we need to check if current watchlist token is valid or not
    if (page->GetSite()->GetProjectConfig()->Token_Watch.isEmpty())
    {
        wt->Result = new QueryResult(true);
        wt->Result->SetError("No watchlist token");
        wt->SetStatus(Query::StatusInError);
        return wt;
    }
    wt->Parameters = "titles=" + page->EncodedName();
    wt->SetToken(ApiQuery::TokenWatch);
    QueryPool::HugglePool->PendingWatches.append(wt);
    wt->Process();
    return wt;
}

Collectable_SmartPtr<EditQuery> WikiUtil::PrependTextToPage(const QString &page, const QString &text, QString summary, bool minor, WikiSite *site)
{
    if (!site)
        site = hcfg->Project;
    Collectable_SmartPtr<EditQuery> eq = new EditQuery();
    eq->Page = new WikiPage(page, site);
    eq->Text = text;
    summary = Configuration::GenerateSuffix(summary, eq->Page->GetSite()->GetProjectConfig());
    eq->Summary = summary;
    eq->Minor = minor;
    eq->Prepend = true;
    eq->RegisterConsumer(HUGGLECONSUMER_QP_MODS);
    QueryPool::HugglePool->PendingMods.append(eq);
    eq->Process();
    return eq;
}

Collectable_SmartPtr<EditQuery> WikiUtil::PrependTextToPage(WikiPage *page, const QString &text, const QString &summary, bool minor)
{
    return WikiUtil::PrependTextToPage(page->PageName, text, summary, minor, page->GetSite());
}

Collectable_SmartPtr<EditQuery> WikiUtil::AppendTextToPage(WikiPage *page, const QString &text, const QString &summary, bool minor)
{
    return WikiUtil::AppendTextToPage(page->PageName, text, summary, minor, page->GetSite());
}

static WikiSite *GetSiteOfQuery(Query *query)
{
    EditQuery *edit = dynamic_cast<EditQuery*>(query);
    if (edit != nullptr)
        return edit->Page->GetSite();
    MediaWikiObject *object = dynamic_cast<MediaWikiObject*>(query);
    return object != nullptr ? object->GetSite() : nullptr;
}

//! Restart everything that was waiting for a login to this site
static void RestartSuspendedQueries(WikiSite *site)
{
    // Queries can be suspended again while they are being restarted, so the list has to be emptied first
    QList<Collectable_SmartPtr<Query>> pending = Query::PendingRestart;
    Query::PendingRestart.clear();
    foreach (Collectable_SmartPtr<Query> query, pending)
    {
        // Somebody could cancel it meanwhile
        if (query->GetStatus() != Query::StatusIsSuspended)
            continue;
        WikiSite *query_site = GetSiteOfQuery(query);
        if (query_site != nullptr && query_site != site)
            Query::PendingRestart.append(query);
        else
            query->Restart();
    }
}

static void TokensNotRetrieved(WikiSite *site, const QString &reason)
{
    Syslog::HuggleLogs->ErrorLog(_l("tokens-fail", site->Name, reason));
    // If there is no old token either, nothing can be done until the user logs in again. Suspended queries keep waiting for that.
    if (site->GetProjectConfig()->Token_Csrf.isEmpty())
        site->GetProjectConfig()->IsLoggedIn = false;
}

static QString GetToken(ApiQuery *query, ApiQueryResultNode *tokens, const QString &type, const QString &old_token)
{
    QString name = query->GetSite()->Name;
    if (!tokens->Attributes.contains(type + "token"))
    {
        HUGGLE_DEBUG1("No " + type + " for " + name + " result: " + query->Result->Data);
        return old_token;
    }
    QString token = tokens->GetAttribute(type + "token");
    HUGGLE_DEBUG("Token for " + name + " " + type + " " + token, 2);
    return token;
}

static void FinishTokens(Query *token)
{
    ApiQuery *q = dynamic_cast<ApiQuery*>(token);
    WikiSite *site = reinterpret_cast<WikiSite*>(token->CallbackOwner);
    ApiQueryResultNode *tokens = q->GetApiQueryResult()->GetNode("tokens");
    if (tokens != nullptr && !tokens->GetAttribute("csrftoken").isEmpty())
    {
        ProjectConfiguration *config = site->GetProjectConfig();
        config->Token_Rollback = GetToken(q, tokens, "rollback", config->Token_Rollback);
        config->Token_Csrf = GetToken(q, tokens, "csrf", config->Token_Csrf);
        config->Token_Watch = GetToken(q, tokens, "watch", config->Token_Watch);
        config->Token_Patrol = GetToken(q, tokens, "patrol", config->Token_Patrol);
        RestartSuspendedQueries(site);
    } else
    {
        TokensNotRetrieved(site, q->IsFailed() ? q->GetFailureReason() : _l("message-fail-token-2"));
    }
    token->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
    token->DecRef();
}

static void FailureTokens(Query *token)
{
    TokensNotRetrieved(reinterpret_cast<WikiSite*>(token->CallbackOwner), token->GetFailureReason());
    token->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
    token->DecRef();
}

void WikiUtil::RetrieveTokens(WikiSite *wiki_site)
{
    ApiQuery *qr = new ApiQuery(ActionQuery, wiki_site);
    qr->IncRef();
    qr->Parameters = "meta=tokens&type=" + QUrl::toPercentEncoding("csrf|patrol|rollback|watch");
    qr->Target = "Tokens";
    qr->CallbackOwner = wiki_site;
    qr->FailureCallback = reinterpret_cast<Callback>(FailureTokens);
    qr->SuccessCallback = reinterpret_cast<Callback>(FinishTokens);
    qr->Process();
}

/////////////////////////////////////////////////////////////////
///                     RetrieveEditByRevid                   ///
/////////////////////////////////////////////////////////////////

class RetrieveEditByRevid_SourceInfo
{
    public:
        void Fail(const QString &reason) { this->error(nullptr, this->source, reason + " (revision " + QString::number(this->revid) + ")"); }
        void *source;
        revid_ht revid;
        WikiUtil::RetrieveEditByRevid_Callback success;
        WikiUtil::RetrieveEditByRevid_Callback error;
};

static void RetrieveEditByRevid_Page_OK(Query *query)
{
    ApiQuery *result = dynamic_cast<ApiQuery*>(query);
    RetrieveEditByRevid_SourceInfo *source_info = reinterpret_cast<RetrieveEditByRevid_SourceInfo*>(query->CallbackOwner);
    ApiQueryResultNode *page = result->GetApiQueryResult()->GetNode("page");
    ApiQueryResultNode *revision_data = result->GetApiQueryResult()->GetNode("rev");
    ApiQueryResultNode *diff_text = result->GetApiQueryResult()->GetNode("diff");
    Collectable_SmartPtr<WikiEdit> edit;
    // Callbacks may delete the source, so exactly one of them must be called and only once
    if (revision_data == nullptr)
    {
        source_info->Fail("No revision was returned by query");
        goto exit;
    }
    if (page == nullptr)
    {
        // whoa, this is an error!
        source_info->Fail("No page info was returned by query");
        goto exit;
    }
    edit = new WikiEdit();
    edit->Diff = source_info->revid;
    edit->RevID = source_info->revid;
    edit->Page = new WikiPage(page->GetAttribute("title"), result->GetSite());
    edit->SetSize(revision_data->GetAttribute("size", "0").toLong());
    edit->Summary = revision_data->GetAttribute("comment");
    edit->Time = MediaWiki::FromMWTimestamp(revision_data->GetAttribute("timestamp"));
    edit->User = new WikiUser(revision_data->GetAttribute("user"), result->GetSite());
    // pre process the edit
    QueryPool::HugglePool->PreProcessEdit(edit);
    // \bug now put the diff into the diff store, keep in mind that edit is still not postprocessed so many things are probably not going to be evaluated
    // we need to wait for post processing to finish here, it's just that there isn't really any simple way to accomplish that
    // there is no diff if the text of revision is hidden, that's not a problem because post processing retrieves the diff on its own
    if (diff_text != nullptr)
        edit->DiffText = diff_text->Value;
    source_info->success(edit, source_info->source, "");
exit:
    delete source_info;
    query->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
}

static void RetrieveEditByRevid_Page_ER(Query *query)
{
    // The query has failed, let's call the failure callback :(
    RetrieveEditByRevid_SourceInfo *x = reinterpret_cast<RetrieveEditByRevid_SourceInfo*>(query->CallbackOwner);
    x->Fail(query->GetFailureReason());
    delete x;
    query->UnregisterConsumer(HUGGLECONSUMER_CALLBACK);
}

void WikiUtil::RetrieveEditByRevid(revid_ht revid, WikiSite *site, void *source,
                                   WikiUtil::RetrieveEditByRevid_Callback callback_success,
                                   WikiUtil::RetrieveEditByRevid_Callback callback_er)
{
    if (callback_er == nullptr)
        throw new Huggle::NullPointerException("callback_er", BOOST_CURRENT_FUNCTION);
    if (callback_success == nullptr)
        throw new Huggle::NullPointerException("callback_success", BOOST_CURRENT_FUNCTION);

    // let's get the information about the page and user now, the edit is created once we have it
    ApiQuery *qPage = new ApiQuery(ActionQuery, site);
    RetrieveEditByRevid_SourceInfo *i = new RetrieveEditByRevid_SourceInfo();
    i->revid = revid;
    i->source = source;
    i->error = callback_er;
    i->success = callback_success;
    qPage->CallbackOwner = i;
    qPage->SuccessCallback = reinterpret_cast<Callback>(RetrieveEditByRevid_Page_OK);
    qPage->FailureCallback = reinterpret_cast<Callback>(RetrieveEditByRevid_Page_ER);
    qPage->Parameters = "prop=revisions&revids=" + QString::number(revid) + "&rvprop=" +
                          QUrl::toPercentEncoding("ids|flags|timestamp|user|contentmodel|comment|size") + "&rvdiffto=prev";
    qPage->Process();
}

/////////////////////////////////////////////////////////////////

Collectable_SmartPtr<ApiQuery> WikiUtil::APIRequest(Action action, WikiSite *site, const QString &parameters, bool using_post, const QString &target)
{
    Collectable_SmartPtr <ApiQuery> request = new ApiQuery(action, site);
    request->Parameters = parameters;
    request->UsingPOST = using_post;
    request->Target = target;
    HUGGLE_QP_APPEND(request);
    request->Process();
    return request;
}

ApiQuery *WikiUtil::RetrieveWikiPageContents(const QString &page, WikiSite *site)
{
    WikiPage pt(page, site);
    return RetrieveWikiPageContents(&pt);
}

ApiQuery *WikiUtil::RetrieveWikiPageContents(WikiPage *page)
{
    // performance hack
    static QString options = QUrl::toPercentEncoding("timestamp|user|comment|content");
    ApiQuery *query = new ApiQuery(ActionQuery, page->Site);
    query->Target = "Retrieving contents of " + page->PageName;
    query->Parameters = "prop=revisions&rvlimit=1&rvprop=" + options + "&titles=" + QUrl::toPercentEncoding(page->PageName);
    return query;
}

QString WikiUtil::EvaluateWikiPageContents(ApiQuery *query, bool *failed, QString *ts, QString *comment, QString *user, revid_ht *revid, int *reason, QString *title)
{
    if (!failed)
    {
        throw new Huggle::NullPointerException("bool *failed", BOOST_CURRENT_FUNCTION);
    }
    if (query == nullptr)
    {
        if (reason) { *reason = EvaluatePageErrorReason_NULL; }
        *failed = true;
        return "Query was NULL";
    }
    if (!query->IsProcessed())
    {
        if (reason) { *reason = EvaluatePageErrorReason_Running; }
        *failed = true;
        return "Query didn't finish";
    }
    if (query->IsFailed())
    {
        if (reason) { *reason = EvaluatePageErrorReason_Unknown; }
        *failed = true;
        return query->GetFailureReason();
    }
    ApiQueryResultNode *rev = query->GetApiQueryResult()->GetNode("rev");
    ApiQueryResultNode *page = query->GetApiQueryResult()->GetNode("page");
    if (page != nullptr)
    {
        if (title && page->Attributes.contains("title"))
            *title = page->Attributes["title"];

        if (page->Attributes.contains("missing"))
        {
            if (reason) { *reason = EvaluatePageErrorReason_Missing; }
            *failed = true;
            return "Page is missing";
        }
    }
    if (rev == nullptr)
    {
        if (reason) { *reason = EvaluatePageErrorReason_NoRevs; }
        *failed = true;
        return "No revisions were provided for this page";
    }
    if (user && rev->Attributes.contains("user"))
        *user = rev->Attributes["user"];

    if (comment && rev->Attributes.contains("comment"))
        *comment = rev->Attributes["comment"];

    if (ts && rev->Attributes.contains("timestamp"))
        *ts = rev->Attributes["timestamp"];

    if (revid)
    {
        if (rev->Attributes.contains("revid"))
            *revid = rev->Attributes["revid"].toLongLong();
        else
            *revid = WIKI_UNKNOWN_REVID;
    }
    *failed = false;
    return rev->Value;
}

WikiSite *WikiUtil::GetSiteByName(QString name)
{
    foreach (WikiSite *site, hcfg->Projects)
    {
        if (site->Name == name)
            return site;
    }
    return nullptr;
}

QString WikiUtil::EvaluatePageFounder(ApiQueryResult *result, bool *failed, QString *error)
{
    if (!failed)
        throw new Huggle::NullPointerException("bool *failed", BOOST_CURRENT_FUNCTION);

    *failed = true;
    if (error)
        error->clear();
    if (!result)
    {
        if (error)
            *error = "Query result was NULL";
        return "";
    }
    if (result->IsFailed())
    {
        if (error)
            *error = result->ErrorMessage;
        return "";
    }

    QList<ApiQueryResultNode*> revisions = result->GetNodes("rev");
    if (revisions.count() != 1)
    {
        if (error)
            *error = "The founder query did not return exactly one revision";
        return "";
    }

    ApiQueryResultNode *revision = revisions.at(0);
    QString founder = revision->GetAttribute("user");
    if (founder.isEmpty())
    {
        if (error)
            *error = "The first revision did not include its author";
        return "";
    }

    *failed = false;
    return founder;
}

void WikiUtil::PatrolEdit(WikiEdit *edit)
{
    if (edit == nullptr)
        throw new Huggle::NullPointerException("WikiEdit *edit", BOOST_CURRENT_FUNCTION);
    ProjectConfiguration *conf = edit->GetSite()->GetProjectConfig();
    if (!conf->Patrolling)
    {
        HUGGLE_DEBUG("Not patrolling " + edit->Page->PageName + " because patrolling is not enabled on " + edit->GetSite()->Name, 2);
        return;
    }
    ApiQuery *query = nullptr;
    bool flaggedrevs = conf->PatrollingFlaggedRevs;

    if (edit->GetSite()->GetProjectConfig()->Token_Patrol.isEmpty())
    {
        Syslog::HuggleLogs->ErrorLog("Unable to patrol this change because there is no patrol token for " + edit->GetSite()->Name + " disabling patrolling for now");
        edit->GetSite()->GetProjectConfig()->Patrolling = false;
        return;
    }

    // we can execute patrol now
    query = new ApiQuery(ActionReview, edit->GetSite());
    query->UsingPOST = true;
    if (flaggedrevs)
    {
        query->SetAction(ActionReview);
        query->Target = "Patrolling (FlaggedRevs) " + edit->Page->PageName;
        query->Parameters = "revid=" + QString::number(edit->RevID) + "&token=" + QUrl::toPercentEncoding(edit->GetSite()->GetProjectConfig()->Token_Csrf);
    } else
    {
        query->SetAction(ActionPatrol);
        query->Target = "Patrolling " + edit->Page->PageName;
        query->Parameters = "revid=" + QString::number(edit->RevID) + "&token=" + QUrl::toPercentEncoding(edit->GetSite()->GetProjectConfig()->Token_Patrol);
    }
    if (flaggedrevs)
        query->Parameters += "&flag_accuracy=1";

    HUGGLE_QP_APPEND(query);
    HUGGLE_DEBUG1("Patrolling " + edit->Page->PageName);
    query->Process();
}
