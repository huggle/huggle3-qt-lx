//This program is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.

//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.

#include <QString>
#include <QThread>
#include <functional>
#include <iostream>
#include <QNetworkAccessManager>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QtTest>
#include <QTcpServer>
#include <QTcpSocket>
#include <huggle_core/core.hpp>
#include <huggle_core/hugglefeedprovidereventstreams.hpp>
#include <huggle_core/hugglefeedproviderwiki.hpp>
#include <huggle_core/hugglefeedproviderxml.hpp>
#include <huggle_core/huggleparser.hpp>
#include <huggle_core/localization.hpp>
#include <huggle_core/message.hpp>
#include <huggle_core/scripting/jsmarshallinghelper.hpp>
#include <huggle_core/scripting/script.hpp>
#include <huggle_core/hugglequeuefilter.hpp>
#include <huggle_core/userconfiguration.hpp>
#include <huggle_core/configuration.hpp>
#include <huggle_core/generic.hpp>
#include <huggle_core/wikiedit.hpp>
#include <huggle_core/wikipage.hpp>
#include <huggle_core/wikisite.hpp>
#include <huggle_core/terminalparser.hpp>
#include <huggle_core/wikiuser.hpp>
#include <huggle_core/version.hpp>
#include <huggle_core/warnings.hpp>
#include <huggle_core/query.hpp>
#include <huggle_core/querypool.hpp>
#include <huggle_core/revertquery.hpp>
#include <huggle_core/editquery.hpp>
#include <huggle_core/events.hpp>
#include <huggle_core/exception.hpp>
#include <huggle_core/syslog.hpp>
#include <huggle_core/apiquery.hpp>
#include <huggle_core/apiqueryresult.hpp>
#include <huggle_core/wikiutil.hpp>
#include <huggle_core/wlquery.hpp>
#include <yaml-cpp/yaml.h>

class TestQuery : public Huggle::Query
{
    public:
        int killCount = 0;
        int processCount = 0;
        Huggle::Query::Status statusAtProcess = Huggle::Query::StatusNull;

        void Kill() override
        {
            this->killCount++;
            this->status = StatusKilled;
        }

        void Process() override
        {
            this->processCount++;
            this->statusAtProcess = this->status;
            this->status = StatusProcessing;
        }
};

static void testTalkPageWarningParser(QString id, QDate date, int level);
//! This is a unit test
class HuggleTest : public QObject
{
    Q_OBJECT

    public:
        HuggleTest();
        ~HuggleTest();

    private Q_SLOTS:
        void testCaseTalkPageParser0001() { testTalkPageWarningParser("0001", QDate(2014, 4, 1), 3); }
        void testCaseTalkPageParser0002() { testTalkPageWarningParser("0002", QDate(2014, 1, 22), 3); }
        void testCaseTalkPageParser0003() { testTalkPageWarningParser("0003", QDate(2014, 4, 2), 0); }
        void testCaseTalkPageParser0004() { testTalkPageWarningParser("0004", QDate(2014, 4, 2), 0); }
        void testCaseTalkPageParser0005() { testTalkPageWarningParser("0005", QDate(2014, 5, 7), 4); }
        void testCaseTalkPageParser0006() { testTalkPageWarningParser("0006", QDate(2014, 5, 7), 1); }
        void testCaseTalkPageParser0007() { testTalkPageWarningParser("0007", QDate(2014, 5, 4), 1); }
        void testCaseTalkPageParser0008() { testTalkPageWarningParser("0008", QDate(2014, 5, 10), 1); }
        void testCaseTalkPageParser0009() { testTalkPageWarningParser("0009", QDate(2014, 5, 10), 1); }
        void testCaseTalkPageParser0010() { testTalkPageWarningParser("0010", QDate(2014, 5, 12), 3); }
        void testCaseTalkPageParser0011() { testTalkPageWarningParser("0011", QDate(2014, 5, 10), 1); }
        void testCaseTalkPageParser0012() { testTalkPageWarningParser("0012", QDate(2014, 5, 10), 1); }
        void testCaseTalkPageParser0013() { testTalkPageWarningParser("0013", QDate(2014, 5, 13), 2); }
        void testCaseTalkPageParser0014() { testTalkPageWarningParser("0014", QDate(2014, 5, 13), 4); }
        void testCaseTalkPageParser0015() { testTalkPageWarningParser("0015", QDate(2014, 5, 16), 1); }
        //! Test if IsAnon returns true for users who are IP's
        void testCaseWikiUserCheckIP();
        void testCaseTerminalParser();
        void testCaseConfigurationParse_YAML();
        void testCaseScoreWordsParse_YAML();
        void testCaseQueuesParse_YAML();
        void testCaseConfigurationParse_YAML_NotMap();
        void testCaseConfigurationParse_QL();
        void testCaseScores();
        void testCaseVersionComparison();
        void testCaseGenerics();
        void testCaseWikiPage();
        void testCaseStackTrace();
        void testCasePageFounderResult();
        void testCaseQueryPoolFinishedQueryWithoutResult();
        void testCaseQueryTimeoutRetriesOnce();
        void testCaseCollectableThreadSafety();
        void testCaseProtectionRequested_data();
        void testCaseProtectionRequested();
        void testCaseSyslogRingLogSize();
        void testCaseSyslogRingLogThreadSafety();
        void testCaseXmlFeedSplitCharacters();
        void testCaseXmlFeedStopDisconnects();
        void testCaseResetSessionCookies();
        void testCaseResetSessionKeepsRunningQueries();
        void testCaseEditIsRestartedAfterLogin_data();
        void testCaseEditIsRestartedAfterLogin();
        void testCaseSoftwareRollback_data();
        void testCaseSoftwareRollback();
        void testCaseForceWarn_data();
        void testCaseForceWarn();
        void testCaseAppendIsRestartedAfterLogin_data();
        void testCaseAppendIsRestartedAfterLogin();
        void testCaseConfigurationParsedAgain_data();
        void testCaseConfigurationParsedAgain();
        void testCaseSameUserOnMultipleSites();
        void testCaseSoftwareRollbackHiddenUser_data();
        void testCaseSoftwareRollbackHiddenUser();
        void testCaseWarningConflict_data();
        void testCaseWarningConflict();
        void testCaseMessage_data();
        void testCaseMessage();
        void testCaseRollbackAfterLogin_data();
        void testCaseRollbackAfterLogin();
        void testCaseMessageAfterLogin_data();
        void testCaseMessageAfterLogin();
        void testCaseWatchlistAfterLogin_data();
        void testCaseWatchlistAfterLogin();
        void testCaseLoginToOneOfSites();
        void testCaseTokensNotRetrieved_data();
        void testCaseTokensNotRetrieved();
        void testCaseKilledQueryIsNotRestarted();
        void testCaseRetrieveEditByRevid_data();
        void testCaseRetrieveEditByRevid();
        void testCaseRetrieveIncompleteEditByRevid_data();
        void testCaseRetrieveIncompleteEditByRevid();
        void testCaseWikiFeedHiddenUser();
        void testCaseLargeRevisionIDs();
        void testCaseXmlFeedLargeRevisionIDs();
        void testCaseEventStreamsReconnect_data();
        void testCaseEventStreamsReconnect();
        void testCaseEventStreamsStop();
        void testCaseFilterOwnEdits();
        void testCaseTemplates_data();
        void testCaseTemplates();
        void testCaseScriptFiles();
        void testCaseUserConfigQuotes_data();
        void testCaseUserConfigQuotes();
        void testCaseWhitelistChunks_data();
        void testCaseWhitelistChunks();
        void testCasePostProcessFailure_data();
        void testCasePostProcessFailure();
        void testCaseNewPage_data();
        void testCaseNewPage();
};

//! Local replacement of XmlRcs server together with everything that the feed provider needs in order to process edits
class TestXmlRcs
{
    public:
        TestXmlRcs() : site("test", "test.wikipedia")
        {
            Huggle::Core::HuggleCore = &this->core;
            Huggle::QueryPool::HugglePool = &this->queryPool;
            this->site.XmlRcsName = "test.wikipedia.org";
            // These are deleted by site
            this->site.ProjectConfig = new Huggle::ProjectConfiguration("test");
            this->site.UserConfig = new Huggle::UserConfiguration();
            this->server.listen(QHostAddress::LocalHost);
            hcfg->GlobalConfig_Xmlrcs = "127.0.0.1";
            hcfg->GlobalConfig_XmlrcsPort = this->server.serverPort();
        }

        ~TestXmlRcs()
        {
            Huggle::QueryPool::HugglePool = nullptr;
            Huggle::Core::HuggleCore = nullptr;
        }

        //! Wait for the provider to connect and subscribe, returns server side of the connection
        QTcpSocket *Accept()
        {
            if (!QTest::qWaitFor([this]() { return this->server.hasPendingConnections(); }))
                return nullptr;
            QTcpSocket *client = this->server.nextPendingConnection();
            if (!QTest::qWaitFor([client]() { return client->canReadLine(); }))
                return nullptr;
            if (client->readLine() != "S test.wikipedia.org\n")
                return nullptr;
            return client;
        }

        static QByteArray GetEdit(const QString &title, const QString &user)
        {
            return QString("<edit type=\"edit\" server_name=\"test.wikipedia.org\" revid=\"2\" oldid=\"1\" title=\"" + title +
                           "\" user=\"" + user + "\" summary=\"test\" timestamp=\"1400000000\"></edit>\n").toUtf8();
        }

        Huggle::Core core;
        Huggle::QueryPool queryPool;
        Huggle::WikiSite site;
        QTcpServer server;
};

HuggleTest::HuggleTest()
{
    Huggle::Configuration::HuggleConfiguration = new Huggle::Configuration();
    Huggle::Events::Global = new Huggle::Events();
    QFile f(":/test/wikipage/config.txt");
    f.open(QIODevice::ReadOnly);
    Huggle::Configuration::HuggleConfiguration->Project = new Huggle::WikiSite("en", "en.wikipedia");
    Huggle::Configuration::HuggleConfiguration->ProjectConfig = new Huggle::ProjectConfiguration("enwiki");
    Huggle::Configuration::HuggleConfiguration->Project->ProjectConfig = Huggle::Configuration::HuggleConfiguration->ProjectConfig;
    Huggle::Configuration::HuggleConfiguration->Verbosity=10;
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->Parse(f.readAll(), nullptr, Huggle::Configuration::HuggleConfiguration->Project);
    hcfg->Project->InsertNS(new Huggle::WikiPageNS(1, "Talk", "Talk"));
    hcfg->Project->InsertNS(new Huggle::WikiPageNS(2, "User", "User"));
    hcfg->Project->InsertNS(new Huggle::WikiPageNS(3, "User talk", "User talk"));
    f.close();
}

HuggleTest::~HuggleTest()
{
    delete Huggle::Events::Global;
    Huggle::Events::Global = nullptr;
    delete Huggle::Configuration::HuggleConfiguration;
}

void HuggleTest::testCaseConfigurationParse_YAML()
{
    QFile f(":/test/wikipage/config.yaml");
    f.open(QIODevice::ReadOnly);
    Huggle::WikiSite *temp = new Huggle::WikiSite("test", "test.wikipedia");
    Huggle::Configuration::HuggleConfiguration->Projects << temp;
    temp->ProjectConfig = new Huggle::ProjectConfiguration("test");
    QString error;
    temp->ProjectConfig->ParseYAML(f.readAll(), &error, temp);
    f.close();
    QVERIFY2(error.isEmpty(), QString(QString("Failed to parse configuration, error was: ") + error).toUtf8().data());
    QVERIFY2(temp->ProjectConfig->Ignores.count() == 3, "Invalid number of ignores");
    QVERIFY2(temp->ProjectConfig->WarningTypes.count() == 12, "Invalid number of warning types");
    QVERIFY2(temp->ProjectConfig->AlternativeMonths.count() == 12, "Invalid number of months");
    QVERIFY2(temp->ProjectConfig->Months.count() == 12, "Invalid number of months");
    QVERIFY2(temp->ProjectConfig->RevertSummaries.count() == 13, "Invalid number of revert-summaries");
}

void HuggleTest::testCaseScoreWordsParse_YAML()
{
    // Second item is a map instead of a list, it must be skipped without affecting the others
    YAML::Node yaml = YAML::Load("score-words:\n  10:\n    - foo\n    - bar\n  20:\n    nested: baz\n  30:\n    - qux\n");
    bool ok = true;
    QHash<QString, QVariant> words = Huggle::HuggleParser::YAML2QHash("score-words", yaml, QHash<QString, QVariant>(), &ok);
    QVERIFY(!ok);
    QCOMPARE(words.count(), 2);

    Huggle::WikiSite site("test", "test.wikipedia");
    // This is deleted by the site
    site.ProjectConfig = new Huggle::ProjectConfiguration("test");
    Huggle::HuggleParser::ParseWords_yaml(yaml, &site);
    QCOMPARE(site.ProjectConfig->ScoreWords.count(), 3);
}

static int queueCount(const std::string &source)
{
    YAML::Node yaml = YAML::Load(source);
    QList<Huggle::HuggleQueueFilter*> queues = Huggle::HuggleParser::ConfigurationParseQueueList_YAML(yaml);
    int count = queues.count();
    qDeleteAll(queues);
    return count;
}

void HuggleTest::testCaseQueuesParse_YAML()
{
    QCOMPARE(queueCount("queues:\n  one:\n    filter-bots: exclude\n  two:\n    filter-ip: require\n"), 2);
    // No queues
    QCOMPARE(queueCount("enable: true\n"), 0);
    QCOMPARE(queueCount("queues:\n"), 0);
    // These used to throw a YAML exception nobody was catching
    QCOMPARE(queueCount("queues:\n  - one\n  - two\n"), 0);
    QCOMPARE(queueCount("queues: one\n"), 0);
    QCOMPARE(queueCount("just a text"), 0);
    QCOMPARE(queueCount("queues:\n  ? [a, b]\n  : filter-bots: exclude\n  two:\n    filter-ip: require\n"), 1);
}

void HuggleTest::testCaseConfigurationParse_YAML_NotMap()
{
    Huggle::WikiSite site("test", "test.wikipedia");
    // These are deleted by the site
    site.ProjectConfig = new Huggle::ProjectConfiguration("test");
    site.UserConfig = new Huggle::UserConfiguration();
    QString reason;
    QVERIFY(!site.ProjectConfig->ParseYAML("---\njust a text\n", &reason, &site));
    QCOMPARE(reason, QString("document is not a map"));
    reason.clear();
    QVERIFY(!site.UserConfig->ParseYAML("---\njust a text\n", site.ProjectConfig, false, &reason));
    QCOMPARE(reason, QString("document is not a map"));
}

void HuggleTest::testCaseConfigurationParse_QL()
{
    QString test = "sample-conf:hi\n\nlist1:\n  a,\nb\n";
    QStringList list = Huggle::HuggleParser::ConfigurationParse_QL("list1", test);
    QVERIFY2(list.count() == 2, "Invalid result for ConfigurationParse_QL, parsed wrong number of lines");
    test = "sample-conf:hi\n\nlist1:\n  a blab ldf xx.;g gfdsg,\nb,\n  c,\n          d d,\n";
    list = Huggle::HuggleParser::ConfigurationParse_QL("list1", test);
    QVERIFY2(list.count() == 4, "Invalid result for ConfigurationParse_QL, parsed wrong number of lines");
    QVERIFY2(list.at(2) == "c,", "Invalid result for ConfigurationParse_QL, parsed wrong item on position 3");
}

static void testTalkPageWarningParser(QString id, QDate date, int level)
{
    QFile *file = new QFile(":/test/wikipage/tp" + id + ".txt");
    Huggle::WikiUser *user = new Huggle::WikiUser(Huggle::Configuration::HuggleConfiguration->Project);
    file->open(QIODevice::ReadOnly);
    QString text = QString(file->readAll());
    user->TalkPage_SetContents(text);
    user->ParseTP(date);
    QVERIFY2(user->GetWarningLevel() == level, QString("level parsed was " + QString::number(user->GetWarningLevel()) + " should be " + QString::number(level) + "!!").toUtf8().data());
    file->close();
    delete file;
    delete user;

}

void HuggleTest::testCaseScores()
{
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.clear();
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("fuck", 10));
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("fucking", 20));
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("vagina", 50));
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("fuck this bitch", 20));
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("suck", 60));
    Huggle::Configuration::HuggleConfiguration->ProjectConfig->ScoreWords.append(new Huggle::ScoreWord("ass", 60));
    Huggle::Configuration::HuggleConfiguration->SystemConfig_WordSeparators << " " << "." << "," << "(" << ")" << ":" << ";" << "!" << "?" << "/";
    Huggle::GC::gc = new Huggle::GC();
    Huggle::WikiEdit *edit = new Huggle::WikiEdit();
    edit->Page = new Huggle::WikiPage("test", hcfg->Project);
    edit->User = new Huggle::WikiUser("Harry, the vandal", Huggle::Configuration::HuggleConfiguration->Project);
    edit->DiffText = "fuck this vagina!";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 60, QString("01 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    QVERIFY2(edit->ScoreWords.contains("vagina"), "02 Invalid result for score words");
    QVERIFY2(edit->ScoreWords.contains("fuck"), "03 Invalud result for score words");
    edit->DiffText = "fuc_k vagina!";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 50, QString("04 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    QVERIFY2(edit->ScoreWords.contains("vagina"), "05 Invalid result for score words");
    edit->DiffText = "Hey bob, (fuck) there is some vagina.";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 60, "06 Invalid result for score words");
    QVERIFY2(edit->ScoreWords.contains("vagina"), "07 Invalid result for score words");
    QVERIFY2(edit->ScoreWords.contains("fuck"), "08 Invalid result for score words");
    edit->DiffText = "Hey bob, fuck this bitch over.";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 30, "06 Invalid result for score words");
    edit->DiffText = "Hey bob, (fuck) there is some vagina, let's fuck that vagina.";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 60, QString("09 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    QVERIFY2(edit->ScoreWords.contains("vagina"), "10 Invalid result for score words");
    QVERIFY2(edit->ScoreWords.contains("fuck"), "12 Invalid result for score words");
    edit->DiffText = "Hey bob, there are vaginas over there";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 0, QString("14 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    edit->DiffText = "Hey bob, mind if I'd be fucking with you?";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 20, QString("16 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    edit->DiffText = "Hey bob, stop fuckin that vagina!!";
    edit->Score = 0;
    edit->ProcessWords();
    QVERIFY2(edit->Score == 50, QString("18 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    QFile *vf = new QFile(":/test/wikipage/page01.txt");
    vf->open(QIODevice::ReadOnly);
    edit->DiffText = QString(vf->readAll());
    edit->Score = 0;
    edit->ProcessWords();
    delete vf;
    QVERIFY2(edit->Score == 0, QString("20 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    vf = new QFile(":/test/wikipage/page02.txt");
    vf->open(QIODevice::ReadOnly);
    edit->DiffText = QString(vf->readAll());
    edit->Score = 0;
    edit->ProcessWords();
    delete vf;
    QVERIFY2(edit->Score == 0, QString("22 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    vf = new QFile(":/test/wikipage/page03.txt");
    vf->open(QIODevice::ReadOnly);
    edit->DiffText = QString(vf->readAll());
    edit->Score = 0;
    edit->ProcessWords();
    delete vf;
    QVERIFY2(edit->Score == 60, QString("26 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    vf = new QFile(":/test/wikipage/page04.txt");
    vf->open(QIODevice::ReadOnly);
    edit->DiffText = QString(vf->readAll());
    edit->Score = 0;
    edit->ProcessWords();
    delete vf;
    QVERIFY2(edit->Score == 10, QString("26 Invalid result for score words: " + QString::number(edit->Score)).toUtf8().data());
    edit->SafeDelete();
    delete Huggle::GC::gc;
    Huggle::GC::gc = NULL;
}


void HuggleTest::testCaseWikiUserCheckIP()
{
    QVERIFY2(Huggle::WikiUser("10.0.0.1", hcfg->Project).IsAnon(), "Invalid result for new WikiUser with username of 10.0.0.1, the result of IsAnon() was false, but should have been true");
    QVERIFY2(Huggle::WikiUser("132.185.160.97", hcfg->Project).IsAnon(), "Invalid result for new WikiUser with username of 132.185.160.97, the result of IsAnon() was false, but should have been true");
    QVERIFY2(Huggle::WikiUser("150.30.0.56", hcfg->Project).IsAnon(), "Invalid result for new WikiUser with username of 150.30.0.56, the result of IsAnon() was false, but should have been true");
    QVERIFY2((Huggle::WikiUser("355.2.0.1", hcfg->Project).IsAnon() == false), "Invalid result for new WikiUser with username of 355.2.0.1, the result of IsAnon() was true, but should have been false");
    QVERIFY2((Huggle::WikiUser("Frank", hcfg->Project).IsAnon() == false), "Invalid result for new WikiUser with username of Frank, the result of IsAnon() was true, but should have been false");
    QVERIFY2((Huggle::WikiUser("Joe", hcfg->Project).IsAnon() == false), "Invalid result for new WikiUser with username of Joe, the result of IsAnon() was true, but should have been false");
    QVERIFY2((Huggle::WikiUser("2601:7:9380:135:1CCE:4CC0:7B6:8CD5", hcfg->Project).IsAnon()), "Invalid result for new WikiUser with username of 2601:7:9380:135:1CCE:4CC0:7B6:8CD5, the result of IsAnon() was false, but should have been true");
    QVERIFY2((Huggle::WikiUser("~2025-33137-16", hcfg->Project).IsAnon() == true), "Invalid result for new WikiUser with username of ~2025-33137-16, the result of IsAnon() was false, but should have been true");
    QVERIFY2((Huggle::WikiUser("~2025-31256-01", hcfg->Project).IsAnon() == true), "Invalid result for new WikiUser with username of ~2025-31256-01, the result of IsAnon() was false, but should have been true");
    QVERIFY2((Huggle::WikiUser("~20256-31256-04561", hcfg->Project).IsAnon() == false), "Invalid result for new WikiUser with username of ~20256-31256-04561, the result of IsAnon() was true, but should have been false");
}

void HuggleTest::testCasePageFounderResult()
{
    Huggle::ApiQueryResult result;
    result.Data = "<api><query><pages><page><revisions><rev revid=\"1\" user=\"Page creator\" timestamp=\"2021-01-01T00:00:00Z\" /></revisions></page></pages></query></api>";
    result.Process();

    bool failed;
    QString error;
    QCOMPARE(Huggle::WikiUtil::EvaluatePageFounder(&result, &failed, &error), QString("Page creator"));
    QVERIFY(!failed);
    QVERIFY(error.isEmpty());

    Huggle::ApiQueryResult missingFounder;
    missingFounder.Data = "<api><query><pages><page><revisions><rev revid=\"1\" timestamp=\"2021-01-01T00:00:00Z\" /></revisions></page></pages></query></api>";
    missingFounder.Process();

    QVERIFY(Huggle::WikiUtil::EvaluatePageFounder(&missingFounder, &failed, &error).isEmpty());
    QVERIFY(failed);
    QVERIFY(!error.isEmpty());
}

void HuggleTest::testCaseQueryPoolFinishedQueryWithoutResult()
{
    Huggle::QueryPool query_pool;
    TestQuery *query = new TestQuery();
    query->SetStatus(Huggle::Query::StatusDone);

    query_pool.AppendQuery(query);
    QCOMPARE(query_pool.RunningQueriesGetCount(), 1);
    query_pool.CheckQueries();
    QCOMPARE(query_pool.RunningQueriesGetCount(), 0);

    QVERIFY(query->SafeDelete());
}

void HuggleTest::testCaseQueryTimeoutRetriesOnce()
{
    TestQuery query;
    query.Timeout = -1;
    query.SetStatus(Huggle::Query::StatusProcessing);

    QVERIFY(!query.IsProcessed());
    QCOMPARE(query.killCount, 1);
    QCOMPARE(query.processCount, 1);
    QCOMPARE(query.statusAtProcess, Huggle::Query::StatusNull);
    QVERIFY(query.IsProcessed());
    QCOMPARE(query.killCount, 2);
    QCOMPARE(query.processCount, 1);
    QVERIFY(query.Result != nullptr);
    QVERIFY(query.Result->IsFailed());
}

void HuggleTest::testCaseCollectableThreadSafety()
{
    TestQuery *query = new TestQuery();
    query->IncRef();
    QList<QThread*> threads;
    for (int id = 1; id <= 4; id++)
    {
        threads.append(QThread::create([query, id]()
        {
            for (int i = 0; i < 20000; i++)
            {
                query->IncRef();
                query->RegisterConsumer(id);
                query->RegisterConsumer(QString::number(id));
                query->UnregisterConsumer(id);
                query->UnregisterConsumer(QString::number(id));
                query->DecRef();
            }
        }));
    }
    foreach (QThread *thread, threads)
        thread->start();
    foreach (QThread *thread, threads)
        thread->wait();
    qDeleteAll(threads);
    // Only the first reference is left
    QVERIFY(query->HasSomeConsumers());
    QVERIFY(!query->SafeDelete());
    query->DecRef();
    QVERIFY(!query->HasSomeConsumers());
    QVERIFY(query->SafeDelete());
}

void HuggleTest::testCaseProtectionRequested_data()
{
    QTest::addColumn<QString>("regex");
    QTest::addColumn<QString>("request");
    // These are used by various wikis
    QTest::newRow("whole text") << ".*\\{\\{\\s*l[au]\\s*\\|\\s*$title\\s*\\}\\}.*" << "==== {{la|$title}} ====";
    QTest::newRow("new line on end") << ".*\\{\\{\\s*l[au]\\s*\\|\\s*$title\\s*\\}\\}.*\n" << "==== {{la|$title}} ====";
    QTest::newRow("request only") << "===\\s*\\[\\[$title\\]\\]\\s*===\n" << "=== [[$title]] ===";
}

void HuggleTest::testCaseProtectionRequested()
{
    QFETCH(QString, regex);
    QFETCH(QString, request);
    Huggle::ProjectConfiguration config("test");
    config.RFPP_Regex = regex;
    foreach (QString title, QStringList() << "Test" << "Test (film)" << "C++" << "Who? $1.00 [a|b]" << QString::fromUtf8("\xD0\x9C\xD0\xBE"))
    {
        const QString other = "Introduction\n\n" + QString(request).replace("$title", "Something else") + "\nreason\n\n";
        const QString text = QString(request).replace("$title", title);
        QVERIFY2(config.IsProtectionRequested(title, other + text), qPrintable(title));
        QVERIFY2(config.IsProtectionRequested(title, other + text + "\nreason\n\n" + other), qPrintable(title));
        QVERIFY2(!config.IsProtectionRequested(title, other), qPrintable(title));
    }
    // Characters in the title have no special meaning
    QVERIFY(!config.IsProtectionRequested("Te.t", QString(request).replace("$title", "Test")));
    config.RFPP_Regex = "";
    QVERIFY(!config.IsProtectionRequested("Test", "Test"));
}

void HuggleTest::testCaseSyslogRingLogSize()
{
    const int original_size = hcfg->SystemConfig_RingLogMaxSize;
    Huggle::Syslog log;
    hcfg->SystemConfig_RingLogMaxSize = 3;
    for (int i = 1; i <= 5; i++)
        log.InsertToRingLog(Huggle::HuggleLog_Line(QString::number(i), "date"));
    QCOMPARE(log.RingLogToQStringList(), QStringList() << "date: 3" << "date: 4" << "date: 5");
    // Newest line goes first here
    QCOMPARE(log.RingLogToText(), QString("date: 5\ndate: 4\ndate: 3\n"));
    // The size can change when configuration is loaded
    hcfg->SystemConfig_RingLogMaxSize = 2;
    log.InsertToRingLog(Huggle::HuggleLog_Line("6", "date"));
    QCOMPARE(log.RingLogToQStringList(), QStringList() << "date: 5" << "date: 6");
    hcfg->SystemConfig_RingLogMaxSize = 0;
    log.InsertToRingLog(Huggle::HuggleLog_Line("7", "date"));
    log.InsertToRingLog(Huggle::HuggleLog_Line("8", "date"));
    QVERIFY(log.RingLogToList().isEmpty());
    hcfg->SystemConfig_RingLogMaxSize = original_size;
}

void HuggleTest::testCaseSyslogRingLogThreadSafety()
{
    const int original_size = hcfg->SystemConfig_RingLogMaxSize;
    hcfg->SystemConfig_RingLogMaxSize = 50;
    Huggle::Syslog log;
    QList<QThread*> threads;
    for (int id = 0; id < 4; id++)
    {
        threads.append(QThread::create([&log]()
        {
            for (int i = 0; i < 5000; i++)
                log.InsertToRingLog(Huggle::HuggleLog_Line("text", "date"));
        }));
    }
    foreach (QThread *thread, threads)
        thread->start();
    bool valid = true;
    for (int i = 0; i < 500; i++)
    {
        if (log.RingLogToList().size() > 50 || log.RingLogToQStringList().size() > 50)
            valid = false;
        log.RingLogToText();
    }
    foreach (QThread *thread, threads)
        thread->wait();
    qDeleteAll(threads);
    hcfg->SystemConfig_RingLogMaxSize = original_size;
    QVERIFY(valid);
    QCOMPARE(log.RingLogToQStringList().count("date: text"), 50);
}

void HuggleTest::testCaseXmlFeedSplitCharacters()
{
    // "Moskva" and "Ivan" in Russian
    const QString title = QString::fromUtf8("\xD0\x9C\xD0\xBE\xD1\x81\xD0\xBA\xD0\xB2\xD0\xB0");
    const QString user = QString::fromUtf8("\xD0\x98\xD0\xB2\xD0\xB0\xD0\xBD");
    TestXmlRcs rcs;
    Huggle::HuggleFeedProviderXml feed(&rcs.site);
    QVERIFY(feed.Start());
    QTcpSocket *client = rcs.Accept();
    QVERIFY(client != nullptr);

    // Split the data in the middle of first letter of the title
    const QByteArray data = TestXmlRcs::GetEdit(title, user);
    const int split = static_cast<int>(data.indexOf(title.toUtf8())) + 1;
    client->write(data.left(split));
    QTRY_COMPARE(feed.GetBytesReceived(), static_cast<unsigned long long>(split));
    QVERIFY(!feed.ContainsEdit());
    // One read can also contain the rest of a line followed by other lines, the last one being incomplete
    const QByteArray rest = data.mid(split) + TestXmlRcs::GetEdit("Second", user) + "<edit type=";
    client->write(rest);
    QTRY_COMPARE(feed.GetBytesReceived(), static_cast<unsigned long long>(split + rest.size()));

    Huggle::WikiEdit *edit = feed.RetrieveEdit();
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->Page->PageName, title);
    QCOMPARE(edit->User->Username, user);
    edit->DecRef();
    edit = feed.RetrieveEdit();
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->Page->PageName, QString("Second"));
    edit->DecRef();
    QVERIFY(!feed.ContainsEdit());

    // Incomplete line from previous connection must not be used after restart
    QVERIFY(feed.Restart());
    client = rcs.Accept();
    QVERIFY(client != nullptr);
    client->write(TestXmlRcs::GetEdit(title, user));
    QTRY_COMPARE(feed.GetBytesReceived(), static_cast<unsigned long long>(split + rest.size() + data.size()));
    edit = feed.RetrieveEdit();
    QVERIFY(edit != nullptr);
    QCOMPARE(edit->Page->PageName, title);
    edit->DecRef();
}

void HuggleTest::testCaseXmlFeedStopDisconnects()
{
    TestXmlRcs rcs;
    Huggle::HuggleFeedProviderXml feed(&rcs.site);

    // Stopped by user
    QVERIFY(feed.Start());
    QTcpSocket *client = rcs.Accept();
    QVERIFY(client != nullptr);
    feed.Stop();
    QVERIFY(!feed.IsWorking());
    QTRY_COMPARE(client->state(), QAbstractSocket::UnconnectedState);

    // Stopped by server while there is still something left to process, that must not be answered
    QVERIFY(feed.Start());
    client = rcs.Accept();
    QVERIFY(client != nullptr);
    client->write("<fatal>test</fatal>\n<ping></ping>\n" + TestXmlRcs::GetEdit("Test", "Test"));
    QTRY_VERIFY(!feed.IsWorking());
    QTRY_COMPARE(client->state(), QAbstractSocket::UnconnectedState);
    QVERIFY(client->readAll().isEmpty());
    QVERIFY(!feed.ContainsEdit());

    // Connection closed by server
    QVERIFY(feed.Start());
    client = rcs.Accept();
    QVERIFY(client != nullptr);
    client->close();
    QTRY_VERIFY(!feed.IsWorking());

    // Connection refused
    rcs.server.close();
    QVERIFY(feed.Start());
    QTRY_VERIFY(!feed.IsWorking());

    // It must be possible to start it again after all of that
    QVERIFY(rcs.server.listen(QHostAddress::LocalHost, hcfg->GlobalConfig_XmlrcsPort));
    QVERIFY(feed.Start());
    client = rcs.Accept();
    QVERIFY(client != nullptr);
    client->write(TestXmlRcs::GetEdit("Test", "Test"));
    QTRY_VERIFY(feed.ContainsEdit());
}

void HuggleTest::testCaseTerminalParser()
{
    QStringList list;
    list.append("huggle");
    list.append("-v");
    Huggle::TerminalParser *p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == false, "Invalid result for terminal parser");
    list.append("-vvvvvvvvvvvvvvvvv");
    delete p;
    p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == false, "Invalid result for terminal parser");
    list.append("-vvvvvvhvvvvvvv");
    delete p;
    p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == true, "Invalid result for terminal parser");
    list.clear();
    list.append("huggle");
    list.append("--help");
    delete p;
    p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == true, "Invalid result for terminal parser");
    list.clear();
    list.append("huggle");
    list.append("--safe");
    delete p;
    p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == false, "Invalid result for terminal parser");
    list.clear();
    list.append("huggle");
    list.append("--blabla");
    delete p;
    p = new Huggle::TerminalParser(list);
    p->Silent = true;
    QVERIFY2(p->Parse() == true, "Invalid result for terminal parser");
    delete p;
}

void HuggleTest::testCaseVersionComparison()
{
    QVERIFY2(Huggle::Version("1.2.0") > Huggle::Version("1.0.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("3.1.1") > Huggle::Version("1.8.0-wmf1"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("3.0.1") > Huggle::Version("1.6.2"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("4.2.0") > Huggle::Version("1.0.0.5"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0.1") > Huggle::Version("1.0.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0") >= Huggle::Version("1.0.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.5") < Huggle::Version("1.4.0-wmf1"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0") <= Huggle::Version("1.2.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0") == Huggle::Version("1.2.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0") != Huggle::Version("2.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2") > Huggle::Version("1.0.0"), "Invalid version comparison results: fail");
    QVERIFY2(Huggle::Version("1.2.0") > Huggle::Version("1.0.2.5462"), "Invalid version comparison results: fail");
}

void HuggleTest::testCaseGenerics()
{
    QVERIFY2(Huggle::Generic::Bool2String(true).toLower() == "true", "Invalid conversion of bool to string");
    QVERIFY2(Huggle::Generic::Bool2String(false).toLower() == "false", "Invalid conversion of bool to string");
    QVERIFY2(Huggle::Generic::SafeBool("f", false) == false, "Invalid conversion of string to bool");
    QVERIFY2(Huggle::Generic::SafeBool("x", true) == true, "Invalid conversion of string to bool");
    QVERIFY2(Huggle::Generic::SafeBool("x", false) == false, "Invalid conversion of string to bool");
    QVERIFY2(Huggle::Generic::SafeBool("true") == true, "Invalid conversion of string to bool");
    QVERIFY2(Huggle::Generic::SafeBool("false") == false, "Invalid conversion of string to bool");
    QVERIFY2(Huggle::Generic::SafeBool("TRUE") == true, "Invalid conversion of string to bool");
}

void HuggleTest::testCaseWikiPage()
{
    Huggle::WikiPage *page1 = new Huggle::WikiPage("Test", hcfg->Project);
    Huggle::WikiPage *page1_talk = page1->RetrieveTalk();
    Huggle::WikiPage *page2 = new Huggle::WikiPage("User:Test2/Boo", hcfg->Project);
    Huggle::WikiPage *page2_talk = page2->RetrieveTalk();

    QVERIFY2(page1_talk->PageName == "Talk:Test", QString("Invalid namespace prefix " + page1_talk->PageName).toLatin1().data());
    QVERIFY2(page2_talk->PageName == "User talk:Test2/Boo", QString("Invalid namespace prefix " + page2_talk->PageName).toLatin1().data());
    QVERIFY2(page2->RootName() == "Test2", QString("Invalid root name: " + page2->RootName()).toLatin1().data());
    QVERIFY2(page2->NSLessName() == "Test2/Boo", QString("Invalid NSLess name: " + page2->NSLessName()).toLatin1().data());

    delete page2;
    delete page2_talk;
    delete page1;
    delete page1_talk;
}

void HuggleTest::testCaseStackTrace()
{
#if (defined(__linux__) && !defined(HUGGLE_ANDROID)) || defined(HUGGLE_MACX)
    Huggle::Exception ex("test", "test");
    QVERIFY2(ex.StackTrace.contains("Exception"), QString("Unexpected stack trace: " + ex.StackTrace).toUtf8().data());
#else
    QSKIP("Content of stack trace is not verified on this system");
#endif
}

//! Several sites user is logged in to, together with the network manager they share
class TestSites
{
    public:
        TestSites() : originalProjects(hcfg->Projects)
        {
            hcfg->Projects.clear();
            Huggle::Query::NetworkManager = &this->network;
        }

        ~TestSites()
        {
            hcfg->Projects = this->originalProjects;
            Huggle::Query::NetworkManager = nullptr;
            // Global lists must not contain deleted sites, new site can be created on the same address
            foreach (Huggle::WikiSite *site, this->sites)
            {
                if (Huggle::HuggleQueueFilter::Filters.contains(site))
                {
                    Huggle::HuggleQueueFilter::ResetFilters(site);
                    delete Huggle::HuggleQueueFilter::Filters.take(site);
                }
                foreach (Huggle::WikiUser *user, Huggle::WikiUser::ProblematicUsers)
                {
                    if (user->Site != site)
                        continue;
                    Huggle::WikiUser::ProblematicUsers.removeOne(user);
                    delete user;
                }
            }
            qDeleteAll(this->sites);
        }

        Huggle::WikiSite *Add(const QString &name, const QString &url)
        {
            Huggle::WikiSite *site = new Huggle::WikiSite(name, url);
            // This is deleted by the site
            site->ProjectConfig = new Huggle::ProjectConfiguration(name);
            site->ProjectConfig->IsLoggedIn = true;
            this->sites << site;
            hcfg->Projects << site;
            return site;
        }

        void SetCookie(Huggle::WikiSite *site, const QByteArray &cookie)
        {
            this->network.cookieJar()->setCookiesFromUrl(QNetworkCookie::parseCookies(cookie), this->getUrl(site));
        }

        //! Sorted names of all cookies that would be sent to this site
        QString GetCookies(Huggle::WikiSite *site)
        {
            QStringList names;
            foreach (const QNetworkCookie &cookie, this->network.cookieJar()->cookiesForUrl(this->getUrl(site)))
                names << cookie.name();
            names.sort();
            return names.join(" ");
        }

        QNetworkAccessManager network;

    private:
        QUrl getUrl(Huggle::WikiSite *site) { return QUrl(Huggle::Configuration::GetProjectScriptURL(site) + "api.php"); }
        QList<Huggle::WikiSite*> originalProjects;
        QList<Huggle::WikiSite*> sites;
};

void HuggleTest::testCaseResetSessionCookies()
{
    TestSites sites;
    Huggle::WikiSite *en = sites.Add("en", "en.wikipedia.org/");
    Huggle::WikiSite *cs = sites.Add("cs", "cs.wikipedia.org/");
    Huggle::WikiSite *commons = sites.Add("commons", "commons.wikimedia.org/");
    sites.SetCookie(en, "enSession=1; path=/; secure; httponly");
    sites.SetCookie(en, "central=1; path=/; domain=.wikipedia.org; secure");
    sites.SetCookie(cs, "csSession=1; path=/; secure; httponly");
    sites.SetCookie(commons, "commonsSession=1; path=/; secure; httponly");
    sites.SetCookie(commons, "centralCommons=1; path=/; domain=.wikimedia.org; secure");
    QCOMPARE(sites.GetCookies(en), QString("central enSession"));

    // Cookie that is shared with other site must stay there
    en->ProjectConfig->IsLoggedIn = false;
    Huggle::Core::ResetSession(en);
    QCOMPARE(sites.GetCookies(en), QString("central"));
    QCOMPARE(sites.GetCookies(cs), QString("central csSession"));
    QCOMPARE(sites.GetCookies(commons), QString("centralCommons commonsSession"));

    // Nobody else needs it now
    cs->ProjectConfig->IsLoggedIn = false;
    Huggle::Core::ResetSession(cs);
    QCOMPARE(sites.GetCookies(en), QString());
    QCOMPARE(sites.GetCookies(cs), QString());
    QCOMPARE(sites.GetCookies(commons), QString("centralCommons commonsSession"));
}

void HuggleTest::testCaseResetSessionKeepsRunningQueries()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    TestSites sites;
    Huggle::WikiSite *site = sites.Add("test", "127.0.0.1:" + QString::number(server.serverPort()) + "/");
    site->SupportHttps = false;

    // This is freed by the smart pointer
    Huggle::Collectable_SmartPtr<Huggle::ApiQuery> query = new Huggle::ApiQuery(Huggle::ActionQuery, site);
    query->Process();
    QTRY_VERIFY(server.hasPendingConnections());
    QTcpSocket *client = server.nextPendingConnection();
    QTRY_VERIFY(client->canReadLine());

    Huggle::Core::ResetSession(site);
    // Let everything that was scheduled for removal go
    QTest::qWait(50);
    QByteArray data("<api><query></query></api>");
    client->write("HTTP/1.1 200 OK\r\nContent-Type: text/xml\r\nContent-Length: " + QByteArray::number(data.size()) + "\r\n\r\n" + data);
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
}

//! Local wiki that has only one page
class TestWiki
{
    public:
        struct Revision
        {
            //! If empty, the name is hidden
            QString User;
            QString Text;
        };

        TestWiki()
        {
            Huggle::Core::HuggleCore = &this->core;
            Huggle::QueryPool::HugglePool = &this->queryPool;
            Huggle::Localizations::HuggleLocalizations = &this->localizations;
            this->server.listen(QHostAddress::LocalHost);
            this->Site = this->sites.Add("test", "127.0.0.1:" + QString::number(this->server.serverPort()) + "/");
            this->Site->SupportHttps = false;
            this->Site->MediawikiVersion = Huggle::Version("1.43.0");
            // This is deleted by the site
            this->Site->UserConfig = new Huggle::UserConfiguration();
            this->setTokens(this->Site);
            // This has no default value, it's normally set while loading the configuration
            hcfg->UserConfig->Watchlist = Huggle::WatchlistOption_NoChange;
            QObject::connect(&this->server, &QTcpServer::newConnection, &this->server, [this]() { this->accept(); });
        }

        ~TestWiki()
        {
            Huggle::Query::PendingRestart.clear();
            foreach (Huggle::EditQuery *query, this->queryPool.PendingMods)
                query->UnregisterConsumer(HUGGLECONSUMER_QP_MODS);
            Huggle::Localizations::HuggleLocalizations = nullptr;
            Huggle::QueryPool::HugglePool = nullptr;
            Huggle::Core::HuggleCore = nullptr;
        }

        //! Finish login and restart everything what was waiting for it
        void Login()
        {
            this->SessionError = "";
            this->Token = "token" + QString::number(++this->logins);
            this->Login(this->Site);
        }

        void Login(Huggle::WikiSite *site)
        {
            site->ProjectConfig->IsLoggedIn = true;
            Huggle::WikiUtil::RetrieveTokens(site);
        }

        //! Create another site, it has the same page
        Huggle::WikiSite *AddSite(const QString &name)
        {
            Huggle::WikiSite *site = this->sites.Add(name, this->Site->URL);
            site->SupportHttps = false;
            site->MediawikiVersion = this->Site->MediawikiVersion;
            // This is deleted by the site
            site->UserConfig = new Huggle::UserConfiguration();
            this->setTokens(site);
            return site;
        }

        //! Create a query that reverts the latest revision
        Huggle::Collectable_SmartPtr<Huggle::RevertQuery> Revert(Huggle::WikiSite *site)
        {
            Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = new Huggle::WikiEdit();
            edit->Page = new Huggle::WikiPage("Test", site);
            edit->User = new Huggle::WikiUser(this->Revisions.last().User, site);
            edit->RevID = this->Offset + this->Revisions.count();
            site->ProjectConfig->Rights << "rollback";
            return new Huggle::RevertQuery(edit, site);
        }

        //! Time of a revision, all of them were made just now
        static QString getTimestamp(int id)
        {
            static const QDateTime start = QDateTime::currentDateTimeUtc();
            return start.addSecs(id).toString("yyyy-MM-ddThh:mm:ssZ");
        }

        //! ID of the first one is 1 + Offset
        QList<Revision> Revisions;
        revid_ht Offset = 0;
        //! Parameters of all edits that were requested
        QList<QHash<QString, QString>> Edits;
        //! Parameters of all rollbacks that were requested
        QList<QHash<QString, QString>> Rollbacks;
        //! Parameters of all changes of watchlist that were requested
        QList<QHash<QString, QString>> Watches;
        //! If not empty everything that changes the wiki fails with this error
        QString SessionError;
        //! The only valid token
        QString Token = "token";
        //! Response to request for recent changes
        QByteArray RecentChanges;
        //! Response to request for tokens, if it's not empty
        QByteArray TokensResponse;
        //! Response to request for HTML version of a page
        QByteArray ParseResponse = "<api><error code=\"nosuchrevid\" info=\"test\"/></api>";
        //! All requests fail with HTTP error
        bool ServerError = false;
        //! Diff is not available, this happens when the text of a revision is hidden
        bool HiddenDiff = false;
        //! Return no revisions and no reason why there are none
        bool IncompleteResult = false;
        //! Called before a request is processed
        std::function<void (const QHash<QString, QString>&)> OnRequest;
        Huggle::WikiSite *Site;

    private:
        void setTokens(Huggle::WikiSite *site)
        {
            site->ProjectConfig->Token_Csrf = this->Token;
            site->ProjectConfig->Token_Rollback = this->Token;
            site->ProjectConfig->Token_Watch = this->Token;
            site->ProjectConfig->Token_Patrol = this->Token;
        }

        void accept()
        {
            QTcpSocket *client = this->server.nextPendingConnection();
            QObject::connect(client, &QTcpSocket::readyRead, client, [this, client]()
            {
                QByteArray data = client->property("data").toByteArray() + client->readAll();
                int headers = data.indexOf("\r\n\r\n");
                if (headers >= 0)
                {
                    static const QRegularExpression length("content-length: (\\d+)", QRegularExpression::CaseInsensitiveOption);
                    QString header = data.left(headers);
                    QByteArray body = data.mid(headers + 4);
                    if (body.size() >= length.match(header).captured(1).toInt())
                    {
                        data.clear();
                        QByteArray result = this->process(QUrl(header.section(' ', 1, 1)).query(QUrl::FullyEncoded) + "&" + body);
                        client->write(QByteArray(this->ServerError ? "HTTP/1.1 500 Error" : "HTTP/1.1 200 OK") + "\r\nContent-Type: text/xml\r\nContent-Length: " +
                                      QByteArray::number(result.size()) + "\r\n\r\n" + result);
                    }
                }
                client->setProperty("data", data);
            });
        }

        QByteArray process(const QString &request)
        {
            QHash<QString, QString> parameters;
            QUrlQuery query(request);
            for (const QPair<QString, QString> &item : query.queryItems(QUrl::FullyDecoded))
                parameters.insert(item.first, item.second);
            if (this->OnRequest)
                this->OnRequest(parameters);
            if (parameters["action"] == "edit")
                return this->edit(parameters);
            if (parameters["action"] == "rollback")
                return this->rollback(parameters);
            if (parameters["action"] == "watch")
            {
                this->Watches << parameters;
                QString error = this->getSessionError(parameters);
                return error.isEmpty() ? "<api><watch title=\"Test\" watched=\"\"/></api>" : getError(error);
            }
            if (parameters["action"] == "parse")
                return this->ParseResponse;
            if (parameters["list"] == "recentchanges")
                return this->RecentChanges;
            if (parameters["meta"] == "tokens")
            {
                if (!this->TokensResponse.isEmpty())
                    return this->TokensResponse;
                QString tokens;
                for (const QString &name : parameters["type"].split("|"))
                    tokens += " " + name + "token=\"" + this->Token + "\"";
                return ("<api><query><tokens" + tokens + "/></query></api>").toUtf8();
            }
            if (this->IncompleteResult)
                return "<api><query><pages><page/></pages></query></api>";
            if (this->Revisions.isEmpty())
                return "<api><query><pages><page missing=\"\"/></pages></query></api>";
            QString result;
            revid_ht requested = parameters["revids"].toLongLong();
            for (int id = this->Revisions.count(); id > 0; id--)
            {
                if (!requested || requested == this->Offset + id)
                    result += "<rev revid=\"" + QString::number(this->Offset + id) + "\" timestamp=\"" + getTimestamp(id) + "\"" +
                              (this->Revisions[id - 1].User.isEmpty() ? QString(" userhidden=\"\"") : " user=\"" + this->Revisions[id - 1].User + "\"") +
                              ">" + this->Revisions[id - 1].Text.toHtmlEscaped() + (parameters.contains("rvdiffto") && !this->HiddenDiff ? "<diff>changes</diff>" : "") + "</rev>";
            }
            return ("<api><query><pages><page><revisions>" + result + "</revisions></page></pages></query></api>").toUtf8();
        }

        static QByteArray getError(const QString &code)
        {
            return ("<api><error code=\"" + code + "\" info=\"test\"/></api>").toUtf8();
        }

        QString getSessionError(const QHash<QString, QString> &parameters) const
        {
            if (this->SessionError.isEmpty() && parameters["token"] != this->Token)
                return "badtoken";
            return this->SessionError;
        }

        QByteArray rollback(const QHash<QString, QString> &parameters)
        {
            this->Rollbacks << parameters;
            QString error = this->getSessionError(parameters);
            if (error.isEmpty() && this->Revisions.last().User != parameters["user"])
                error = "alreadyrolled";
            if (!error.isEmpty())
                return getError(error);
            int id = this->Revisions.count() - 1;
            while (this->Revisions[id].User == parameters["user"])
                id--;
            this->Revisions << Revision { "Me", this->Revisions[id].Text };
            return "<api><rollback title=\"Test\"/></api>";
        }

        QByteArray edit(const QHash<QString, QString> &parameters)
        {
            this->Edits << parameters;
            int latest = this->Revisions.count();
            QString error = this->getSessionError(parameters);
            if (error.isEmpty() && !latest && parameters.contains("nocreate"))
                error = "missingtitle";
            if (error.isEmpty() && latest && parameters.contains("createonly"))
                error = "articleexists";
            // Real wiki would also try to merge them
            if (error.isEmpty() && parameters.contains("baserevid") && parameters["baserevid"].toLongLong() != this->Offset + latest)
                error = "editconflict";
            if (error.isEmpty() && parameters.contains("basetimestamp") && parameters["basetimestamp"] != getTimestamp(latest))
                error = "editconflict";
            if (!error.isEmpty())
                return getError(error);
            QString text = parameters["text"];
            if (parameters["section"] == "new")
                text = (latest ? this->Revisions.last().Text + "\n\n" : QString()) + "== " + parameters["sectiontitle"] + " ==\n\n" + text;
            this->Revisions << Revision { "Me", text };
            return "<api><edit result=\"Success\"/></api>";
        }

        Huggle::Core core;
        Huggle::QueryPool queryPool;
        Huggle::Localizations localizations;
        TestSites sites;
        QTcpServer server;
        int logins = 1;
};

void HuggleTest::testCaseEditIsRestartedAfterLogin_data()
{
    QTest::addColumn<QString>("error");
    QTest::newRow("assertuserfailed") << "assertuserfailed";
    QTest::newRow("badtoken") << "badtoken";
}

void HuggleTest::testCaseEditIsRestartedAfterLogin()
{
    QFETCH(QString, error);
    TestWiki wiki;
    wiki.SessionError = error;

    Huggle::Collectable_SmartPtr<Huggle::EditQuery> query = Huggle::WikiUtil::EditPage(wiki.Site, "Test", "text", "summary");
    bool processed = false;
    // It must not pretend that it's finished at any point
    QVERIFY(QTest::qWaitFor([&]() { processed |= query->IsProcessed(); return !wiki.Site->ProjectConfig->IsLoggedIn; }));
    QVERIFY(!processed);
    QVERIFY(!query->IsProcessed());
    QCOMPARE(wiki.Revisions.count(), 0);

    wiki.Login();
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Edits.count(), 2);
    QCOMPARE(wiki.Edits[1]["token"], QString("token2"));
    QCOMPARE(wiki.Revisions.count(), 1);
}

void HuggleTest::testCaseSoftwareRollback_data()
{
    // What happens after huggle checked that there are no new edits
    QTest::addColumn<QString>("event");
    QTest::addColumn<QString>("version");
    QTest::addColumn<bool>("success");
    foreach (const QString &version, QStringList() << "1.43.0-wmf.1" << "1.31.0")
    {
        QTest::newRow(("nothing " + version).toUtf8().data()) << "nothing" << version << true;
        QTest::newRow(("new edit " + version).toUtf8().data()) << "edit" << version << false;
        QTest::newRow(("page deleted " + version).toUtf8().data()) << "delete" << version << false;
        QTest::newRow(("session expired " + version).toUtf8().data()) << "session" << version << true;
        QTest::newRow(("new edit during login " + version).toUtf8().data()) << "session edit" << version << false;
    }
}

void HuggleTest::testCaseSoftwareRollback()
{
    QFETCH(QString, event);
    QFETCH(QString, version);
    QFETCH(bool, success);
    TestWiki wiki;
    wiki.Site->MediawikiVersion = Huggle::Version(version);
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    TestWiki::Revision other { "Other", "good text with something new" };
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (event == "delete" && parameters["action"] == "edit")
            wiki.Revisions.clear();
        // Content of the old revision is retrieved after the check
        if (!parameters.contains("revids"))
            return;
        if (event == "edit")
            wiki.Revisions << other;
        else if (event.startsWith("session"))
            wiki.SessionError = "assertuserfailed";
    };

    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = new Huggle::WikiEdit();
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = 2;
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = new Huggle::RevertQuery(edit, wiki.Site);
    query->SetUsingSR(true);
    query->Process();

    if (event.startsWith("session"))
    {
        bool processed = false;
        QVERIFY(QTest::qWaitFor([&]() { processed |= query->IsProcessed(); return !wiki.Site->ProjectConfig->IsLoggedIn; }));
        QVERIFY(!processed);
        if (event == "session edit")
            wiki.Revisions << other;
        wiki.Login();
    }

    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(query->IsFailed() != success, query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Edits.last()["text"], QString("good text"));
    if (event == "delete")
        QVERIFY(wiki.Revisions.isEmpty());
    else
        QCOMPARE(wiki.Revisions.last().Text, success ? QString("good text") : other.Text);
}

void HuggleTest::testCaseSoftwareRollbackHiddenUser_data()
{
    // Authors of all revisions, the oldest is first
    QTest::addColumn<QStringList>("users");
    // Revision that is being reverted
    QTest::addColumn<int>("revision");
    QTest::addColumn<bool>("last_only");
    // Revision that should be restored, 0 if nothing should be done
    QTest::addColumn<int>("restored");
    QTest::newRow("reverted") << (QStringList() << "Good" << "") << 2 << false << 1;
    QTest::newRow("previous") << (QStringList() << "Good" << "" << "Vandal") << 3 << false << 0;
    QTest::newRow("previous, revert last only") << (QStringList() << "Good" << "" << "Vandal") << 3 << true << 2;
    QTest::newRow("reverted and previous") << (QStringList() << "Good" << "" << "") << 3 << false << 0;
    QTest::newRow("older") << (QStringList() << "" << "Good" << "Vandal") << 3 << false << 2;
    QTest::newRow("newer") << (QStringList() << "Good" << "Vandal" << "") << 2 << false << 0;
}

void HuggleTest::testCaseSoftwareRollbackHiddenUser()
{
    QFETCH(QStringList, users);
    QFETCH(int, revision);
    QFETCH(bool, last_only);
    QFETCH(int, restored);
    TestWiki wiki;
    foreach (const QString &user, users)
        wiki.Revisions << TestWiki::Revision { user, "text " + QString::number(wiki.Revisions.count() + 1) };

    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = new Huggle::WikiEdit();
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = revision;
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = new Huggle::RevertQuery(edit, wiki.Site);
    query->SetUsingSR(true);
    if (last_only)
        query->SetLast();
    query->Process();

    QTRY_VERIFY(query->IsProcessed());
    QCOMPARE(query->IsFailed(), restored == 0);
    QCOMPARE(wiki.Edits.count(), restored ? 1 : 0);
    if (restored)
        QCOMPARE(wiki.Edits.last()["text"], "text " + QString::number(restored));
}

void HuggleTest::testCaseWarningConflict_data()
{
    // Talk page at the time the edit was loaded
    QTest::addColumn<QString>("known");
    // Text somebody else adds to it before the warning is saved
    QTest::addColumn<QString>("added");
    // How many times that happens
    QTest::addColumn<int>("times");
    // Whether other warnings that were sent recently matter
    QTest::addColumn<bool>("check_recent");
    // Level of the warning that is delivered, 0 if there should be none
    QTest::addColumn<int>("level");
    // Warnings without a recent signature are ignored
    QString warning = "stop <!-- Template:uw-vandalism1 --> [[User:Other]] 12:00, " + QLocale::c().toString(QDate::currentDate(), "d MMMM yyyy") + " (UTC)";
    // There is no talk page if it's null
    foreach (const QString &known, QStringList() << QString() << "" << "hello")
    {
        QString name = known.isNull() ? "missing" : (known.isEmpty() ? "blank" : "text");
        QTest::newRow((name + ", no conflict").toUtf8().data()) << known << "" << 0 << true << 1;
        QTest::newRow((name + ", message").toUtf8().data()) << known << "message" << 1 << true << 1;
        QTest::newRow((name + ", message 3 times").toUtf8().data()) << known << "message" << 3 << true << 1;
        QTest::newRow((name + ", message every time").toUtf8().data()) << known << "message" << 1000 << true << 0;
        // Somebody else was faster and warned them already
        QTest::newRow((name + ", warning").toUtf8().data()) << known << warning << 1 << true << 0;
        QTest::newRow((name + ", warning, recent ones ignored").toUtf8().data()) << known << warning << 1 << false << 2;
    }
    QTest::newRow("missing, blanked") << QString() << "" << 1 << true << 1;
}

void HuggleTest::testCaseWarningConflict()
{
    QFETCH(QString, known);
    QFETCH(QString, added);
    QFETCH(int, times);
    QFETCH(bool, check_recent);
    QFETCH(int, level);
    TestWiki wiki;
    QFile f(":/test/wikipage/config.yaml");
    QVERIFY(f.open(QIODevice::ReadOnly));
    QString error;
    QVERIFY(wiki.Site->ProjectConfig->ParseYAML(f.readAll(), &error, wiki.Site));
    hcfg->UserConfig->SectionKeep = true;
    hcfg->UserConfig->ConfirmOnRecentWarning = check_recent;

    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = new Huggle::WikiEdit();
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = 2;
    edit->Time = QDateTime::currentDateTime();
    if (!known.isNull())
    {
        wiki.Revisions << TestWiki::Revision { "Other", known };
        edit->TPRevBaseTime = TestWiki::getTimestamp(1);
        edit->User->TalkPage_SetContents(known);
    }
    int conflicts = 0;
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (parameters["action"] != "edit" || conflicts >= times)
            return;
        conflicts++;
        QString text = wiki.Revisions.isEmpty() ? QString() : wiki.Revisions.last().Text;
        wiki.Revisions << TestWiki::Revision { "Other", text + (text.isEmpty() ? "" : "\n\n") + added };
    };

    bool report = false;
    Huggle::PendingWarning *warning = Huggle::Warnings::WarnUser("warning", nullptr, edit, &report);
    QVERIFY(warning != nullptr);
    Huggle::PendingWarning::PendingWarnings.append(warning);
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), Huggle::Warnings::ResendWarnings(), Huggle::PendingWarning::PendingWarnings.isEmpty()));
    QVERIFY(!report);
    QVERIFY(Huggle::QueryPool::HugglePool->Messages.isEmpty());

    QString text = wiki.Revisions.last().Text;
    QCOMPARE(text.count("huggle/warn-"), level ? 1 : 0);
    if (level)
        QVERIFY2(text.contains("huggle/warn-" + QString::number(level)), text.toUtf8().data());
    QCOMPARE(text.count(added.isEmpty() ? QString("message") : added), added.isEmpty() ? 0 : conflicts);
    QVERIFY(text.startsWith(known));
    QVERIFY(wiki.Edits.count() < 10);
}

void HuggleTest::testCaseMessage_data()
{
    // What happens while the message is being delivered
    QTest::addColumn<QString>("event");
    QTest::addColumn<bool>("section");
    QTest::addColumn<bool>("success");
    // Text of the talk page once the message is processed
    QTest::addColumn<QString>("text");
    QString header = "== Title ==\n\n";
    foreach (bool section, QList<bool>() << false << true)
    {
        QString name = section ? " section" : " append";
        QString message = section ? header + "message" : QString("message");
        QTest::newRow(("nothing" + name).toUtf8().data()) << "" << section << true << "old\n\n" + message;
        // Somebody else edits the page after it was retrieved, their text must never be lost
        QTest::newRow(("edit" + name).toUtf8().data()) << "edit" << section << true << "old\n\nother\n\n" + message;
        QTest::newRow(("edit every time" + name).toUtf8().data()) << "edit every time" << section << false << "old\n\nother\n\nother\n\nother";
        QTest::newRow(("create" + name).toUtf8().data()) << "create" << section << true << "other\n\n" + message;
        QTest::newRow(("missing" + name).toUtf8().data()) << "missing" << section << true << message;
        // Caller wants to change only the version of the page they know
        QTest::newRow(("edit known version" + name).toUtf8().data()) << "edit known version" << section << false << "old\n\nother";
        QTest::newRow(("incomplete" + name).toUtf8().data()) << "incomplete" << section << false << "old";
    }
}

void HuggleTest::testCaseMessage()
{
    QFETCH(QString, event);
    QFETCH(bool, section);
    QFETCH(bool, success);
    QFETCH(QString, text);
    TestWiki wiki;
    if (event != "create" && event != "missing")
        wiki.Revisions << TestWiki::Revision { "Other", "old" };
    wiki.IncompleteResult = event == "incomplete";
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (parameters["action"] != "edit" || (!event.startsWith("edit") && event != "create"))
            return;
        if (event != "edit every time" && !wiki.Edits.isEmpty())
            return;
        wiki.Revisions << TestWiki::Revision { "Other", (wiki.Revisions.isEmpty() ? QString() : wiki.Revisions.last().Text + "\n\n") + "other" };
    };

    Huggle::WikiUser user("User", wiki.Site);
    Huggle::Collectable_SmartPtr<Huggle::Message> message = Huggle::WikiUtil::MessageUser(&user, "message", "Title", "summary", section, nullptr, false, section, false,
                                                                                              event == "edit known version" ? TestWiki::getTimestamp(1) : QString());
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), Huggle::QueryPool::HugglePool->Messages.isEmpty()));
    QVERIFY(message->IsFailed() != success);
    QCOMPARE(wiki.Revisions.isEmpty() ? QString() : wiki.Revisions.last().Text, text);
}

static QStringList getSessionErrors()
{
    return QStringList() << "assertuserfailed" << "assertnameduserfailed" << "badtoken";
}

void HuggleTest::testCaseRollbackAfterLogin_data()
{
    // Error returned by the rollback, or what is being done when something else finds out that the session has expired
    QTest::addColumn<QString>("event");
    QTest::addColumn<bool>("software_rollback");
    // Whether somebody else changes the page before the user is logged in again
    QTest::addColumn<bool>("changed");
    foreach (bool changed, QList<bool>() << false << true)
    {
        QString suffix = changed ? " changed" : "";
        foreach (const QString &error, getSessionErrors())
            QTest::newRow((error + suffix).toUtf8().data()) << error << false << changed;
        QTest::newRow(("during preflight" + suffix).toUtf8().data()) << "preflight" << false << changed;
        QTest::newRow(("during preflight, software rollback" + suffix).toUtf8().data()) << "preflight" << true << changed;
        QTest::newRow(("while retrieving old revision" + suffix).toUtf8().data()) << "retrieve" << true << changed;
    }
}

void HuggleTest::testCaseRollbackAfterLogin()
{
    QFETCH(QString, event);
    QFETCH(bool, software_rollback);
    QFETCH(bool, changed);
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    if (event != "preflight" && event != "retrieve")
        wiki.SessionError = event;
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (event == "retrieve" && parameters.contains("revids"))
            Huggle::Configuration::Logout(wiki.Site);
    };

    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = wiki.Revert(wiki.Site);
    query->SetUsingSR(software_rollback);
    query->Process();
    if (event == "preflight")
        Huggle::Configuration::Logout(wiki.Site);
    // User is warned when their edit is reverted
    Huggle::Collectable_SmartPtr<Huggle::Message> message = Huggle::WikiUtil::MessageUser(query->GetEdit()->User, "message", "Title", "summary", true, query);

    bool processed = false;
    QVERIFY(QTest::qWaitFor([&]() { processed |= query->IsProcessed(); return !wiki.Site->ProjectConfig->IsLoggedIn; }));
    // Nothing else is going to happen until the user logs in
    QTest::qWait(400);
    Huggle::WikiUtil::FinalizeMessages();
    QVERIFY(!processed);
    QVERIFY(!query->IsProcessed());
    QCOMPARE(Huggle::QueryPool::HugglePool->Messages.count(), 1);
    QCOMPARE(wiki.Revisions.count(), 2);

    event = "";
    if (changed)
        wiki.Revisions << TestWiki::Revision { "Other", "changed text" };
    wiki.Login();
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), Huggle::QueryPool::HugglePool->Messages.isEmpty()));
    QVERIFY(query->IsProcessed());
    QVERIFY2(query->IsFailed() == changed, query->GetFailureReason().toUtf8().data());
    QCOMPARE(message->IsFailed(), changed);
    if (changed)
    {
        QCOMPARE(wiki.Revisions.count(), 3);
        return;
    }
    QCOMPARE(wiki.Revisions.count(), 4);
    QCOMPARE(wiki.Revisions[2].Text, QString("good text"));
    QVERIFY(wiki.Revisions[3].Text.endsWith("message"));
    if (!software_rollback)
        QCOMPARE(wiki.Rollbacks.last()["token"], QString("token2"));
}

void HuggleTest::testCaseMessageAfterLogin_data()
{
    // Error returned by the edit, or what is being done when something else finds out that the session has expired
    QTest::addColumn<QString>("event");
    // Whether the message is sent as a new section, or together with whole page
    QTest::addColumn<bool>("section");
    foreach (bool section, QList<bool>() << false << true)
    {
        QString suffix = section ? " section" : " page";
        foreach (const QString &error, getSessionErrors())
            QTest::newRow((error + suffix).toUtf8().data()) << error << section;
        QTest::newRow(("before it's sent" + suffix).toUtf8().data()) << "before" << section;
    }
    QTest::newRow("while retrieving talk page") << "retrieve" << false;
}

void HuggleTest::testCaseMessageAfterLogin()
{
    QFETCH(QString, event);
    QFETCH(bool, section);
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Other", "content" };
    if (event == "before")
        Huggle::Configuration::Logout(wiki.Site);
    else if (event != "retrieve")
        wiki.SessionError = event;
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (event == "retrieve" && parameters["action"] == "query" && !parameters.contains("meta"))
            Huggle::Configuration::Logout(wiki.Site);
    };

    Huggle::WikiUser user("User", wiki.Site);
    Huggle::Collectable_SmartPtr<Huggle::Message> message = Huggle::WikiUtil::MessageUser(&user, "message", "Title", "summary", section, nullptr, false, false);
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), !wiki.Site->ProjectConfig->IsLoggedIn));
    // Nothing else is going to happen until the user logs in
    QTest::qWait(200);
    Huggle::WikiUtil::FinalizeMessages();
    QCOMPARE(Huggle::QueryPool::HugglePool->Messages.count(), 1);
    QVERIFY(!message->IsFailed());
    QCOMPARE(wiki.Revisions.count(), 1);

    event = "";
    // Changes that were made meanwhile must not be lost
    wiki.Revisions << TestWiki::Revision { "Other", "changed content" };
    wiki.Login();
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), Huggle::QueryPool::HugglePool->Messages.isEmpty()));
    QVERIFY2(!message->IsFailed(), message->ErrorText.toUtf8().data());
    QCOMPARE(wiki.Edits.last()["token"], QString("token2"));
    QCOMPARE(wiki.Revisions.count(), 3);
    QCOMPARE(wiki.Revisions.last().Text, section ? QString("changed content\n\n== Title ==\n\nmessage") : QString("changed content\n\nmessage"));
}

void HuggleTest::testCaseWatchlistAfterLogin_data()
{
    QTest::addColumn<QString>("error");
    foreach (const QString &error, getSessionErrors())
        QTest::newRow(error.toUtf8().data()) << error;
}

void HuggleTest::testCaseWatchlistAfterLogin()
{
    QFETCH(QString, error);
    TestWiki wiki;
    wiki.SessionError = error;
    Huggle::WikiPage page("Test", wiki.Site);
    Huggle::Collectable_SmartPtr<Huggle::ApiQuery> query = Huggle::WikiUtil::Watchlist(&page);
    Huggle::QueryPool *pool = Huggle::QueryPool::HugglePool;
    QTRY_VERIFY((pool->CheckQueries(), !wiki.Site->ProjectConfig->IsLoggedIn));
    pool->CheckQueries();
    QCOMPARE(pool->PendingWatches.count(), 1);

    wiki.Login();
    QTRY_VERIFY((pool->CheckQueries(), pool->PendingWatches.isEmpty()));
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    // It would ask user to log in over and over with the old token
    QVERIFY(wiki.Site->ProjectConfig->IsLoggedIn);
    QCOMPARE(wiki.Watches.count(), 2);
    QCOMPARE(wiki.Watches[1]["token"], QString("token2"));
    QCOMPARE(wiki.Watches[1]["titles"], QString("Test"));
}

void HuggleTest::testCaseLoginToOneOfSites()
{
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    Huggle::WikiSite *site = wiki.AddSite("other");
    Huggle::Configuration::Logout(wiki.Site);
    Huggle::Configuration::Logout(site);
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = wiki.Revert(site);
    query->Process();
    Huggle::Collectable_SmartPtr<Huggle::EditQuery> edit = new Huggle::EditQuery();
    edit->Page = new Huggle::WikiPage("Test", site);
    edit->Text = "text";
    edit->Suspend();

    wiki.Login();
    QTRY_VERIFY(!wiki.Site->ProjectConfig->Token_Csrf.isEmpty());
    QCOMPARE(query->GetStatus(), Huggle::Query::StatusIsSuspended);
    QCOMPARE(edit->GetStatus(), Huggle::Query::StatusIsSuspended);

    // Edit would be in conflict with the revert
    edit->Kill();
    wiki.Login(site);
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Revisions.last().Text, QString("good text"));
}

void HuggleTest::testCaseTokensNotRetrieved_data()
{
    QTest::addColumn<QByteArray>("response");
    QTest::newRow("error") << QByteArray("<api><error code=\"internal_api_error\" info=\"test\"/></api>");
    QTest::newRow("no tokens") << QByteArray("<api><query/></api>");
    QTest::newRow("no data") << QByteArray(" ");
}

void HuggleTest::testCaseTokensNotRetrieved()
{
    QFETCH(QByteArray, response);
    TestWiki wiki;
    Huggle::ProjectConfiguration *config = wiki.Site->ProjectConfig;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };

    // Old tokens can still be used if they are only being refreshed
    wiki.TokensResponse = response;
    int requests = 0;
    wiki.OnRequest = [&](const QHash<QString, QString>&) { requests++; };
    Huggle::WikiUtil::RetrieveTokens(wiki.Site);
    QTRY_COMPARE(requests, 1);
    QTest::qWait(100);
    QVERIFY(config->IsLoggedIn);
    QCOMPARE(config->Token_Csrf, QString("token"));

    // There are no old tokens after the login, so it isn't possible to do anything
    wiki.SessionError = "assertuserfailed";
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = wiki.Revert(wiki.Site);
    query->Process();
    QTRY_VERIFY((query->IsProcessed(), !config->IsLoggedIn));
    wiki.Login();
    QTRY_VERIFY(!config->IsLoggedIn);
    QVERIFY(!query->IsProcessed());

    wiki.TokensResponse.clear();
    wiki.Login();
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Revisions.last().Text, QString("good text"));
    QCOMPARE(config->Token_Patrol, QString("token3"));
}

void HuggleTest::testCaseKilledQueryIsNotRestarted()
{
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    Huggle::Configuration::Logout(wiki.Site);
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = wiki.Revert(wiki.Site);
    query->Process();
    query->Kill();
    wiki.Login();
    QTRY_VERIFY(!wiki.Site->ProjectConfig->Token_Csrf.isEmpty());
    QTest::qWait(400);
    QCOMPARE(query->GetStatus(), Huggle::Query::StatusKilled);
    QCOMPARE(wiki.Revisions.count(), 2);
}

struct RetrievedEdit
{
    static void Success(Huggle::WikiEdit *edit, void *source, QString)
    {
        static_cast<RetrievedEdit*>(source)->Edits << edit;
    }

    static void Error(Huggle::WikiEdit *edit, void *source, QString error)
    {
        if (edit != nullptr)
            error = "there should be no edit";
        static_cast<RetrievedEdit*>(source)->Errors << error;
    }

    QList<Huggle::Collectable_SmartPtr<Huggle::WikiEdit>> Edits;
    QStringList Errors;
};

void HuggleTest::testCaseRetrieveEditByRevid_data()
{
    QTest::addColumn<bool>("available");
    QTest::newRow("success") << true;
    QTest::newRow("failure") << false;
}

void HuggleTest::testCaseRetrieveEditByRevid()
{
    QFETCH(bool, available);
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    if (!available)
        wiki.ServerError = true;
    int known = Huggle::WikiEdit::EditList.count();
    RetrievedEdit result;
    // Same revision can be requested again before the first request is finished
    for (int i = 0; i < 2; i++)
    {
        Huggle::WikiUtil::RetrieveEditByRevid(2, wiki.Site, &result, reinterpret_cast<Huggle::WikiUtil::RetrieveEditByRevid_Callback>(RetrievedEdit::Success),
                                              reinterpret_cast<Huggle::WikiUtil::RetrieveEditByRevid_Callback>(RetrievedEdit::Error));
        // We know nothing about the edit yet, so nobody must be able to get it
        QCOMPARE(Huggle::WikiEdit::EditList.count(), known);
    }

    QTRY_COMPARE(result.Edits.count() + result.Errors.count(), 2);
    if (!available)
    {
        QCOMPARE(result.Errors.count(), 2);
        QVERIFY2(result.Errors[0].contains("(revision 2)"), result.Errors[0].toUtf8().data());
        QCOMPARE(Huggle::WikiEdit::EditList.count(), known);
        return;
    }
    QCOMPARE(result.Edits.count(), 2);
    foreach (Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit, result.Edits)
    {
        QCOMPARE(edit->RevID, static_cast<revid_ht>(2));
        QCOMPARE(edit->Page->Site, wiki.Site);
        QCOMPARE(edit->User->Username, QString("Vandal"));
        QCOMPARE(edit->DiffText, QString("changes"));
        QCOMPARE(edit->Status, Huggle::StatusPreProcessed);
    }
    QCOMPARE(Huggle::WikiEdit::EditList.count(), known + 2);
}

void HuggleTest::testCaseRetrieveIncompleteEditByRevid_data()
{
    QTest::addColumn<int>("revision");
    QTest::addColumn<bool>("diff");
    // Empty if the edit should be retrieved
    QTest::addColumn<QString>("error");
    // Diff is downloaded again when the edit is being processed, so it isn't necessary here
    QTest::newRow("no diff") << 2 << false << "";
    QTest::newRow("no revision") << 20 << true << "No revision was returned by query (revision 20)";
}

void HuggleTest::testCaseRetrieveIncompleteEditByRevid()
{
    QFETCH(int, revision);
    QFETCH(bool, diff);
    QFETCH(QString, error);
    TestWiki wiki;
    wiki.HiddenDiff = !diff;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    RetrievedEdit result;
    Huggle::WikiUtil::RetrieveEditByRevid(revision, wiki.Site, &result, reinterpret_cast<Huggle::WikiUtil::RetrieveEditByRevid_Callback>(RetrievedEdit::Success),
                                          reinterpret_cast<Huggle::WikiUtil::RetrieveEditByRevid_Callback>(RetrievedEdit::Error));
    QTRY_VERIFY(!result.Edits.isEmpty() || !result.Errors.isEmpty());
    // Only one callback can be called and only once, because it may delete the source
    QCOMPARE(result.Errors, error.isEmpty() ? QStringList() : QStringList(error));
    QCOMPARE(result.Edits.count(), error.isEmpty() ? 1 : 0);
    if (!result.Edits.isEmpty())
        QVERIFY(result.Edits[0]->DiffText.isEmpty());
}

void HuggleTest::testCaseWikiFeedHiddenUser()
{
    TestWiki wiki;
    QString change = "<rc type=\"edit\" title=\"Page %1\" revid=\"%1\" oldlen=\"1\" newlen=\"2\" timestamp=\"" + TestWiki::getTimestamp(0) + "\" %2/>";
    // The newest one is first
    wiki.RecentChanges = ("<api><query><recentchanges>" + change.arg("4", "user=\"Second\"") + change.arg("3", "user=\"\"") +
                          change.arg("2", "userhidden=\"\"") + change.arg("1", "user=\"First\"") + "</recentchanges></query></api>").toUtf8();
    Huggle::HuggleFeedProviderWiki feed(wiki.Site);
    feed.Refresh();
    QTRY_VERIFY((feed.Refresh(), feed.ContainsEdit()));
    QStringList users;
    while (feed.ContainsEdit())
    {
        Huggle::WikiEdit *edit = feed.RetrieveEdit();
        users << edit->User->Username + " " + QString::number(edit->RevID);
        edit->DecRef();
    }
    QCOMPARE(users, QStringList() << "First 1" << "Second 4");
}

void HuggleTest::testCaseLargeRevisionIDs()
{
    // Doesn't fit to 32 bits
    const revid_ht offset = 5000000000;
    const QString id = QString::number(offset + 2);
    TestWiki wiki;
    wiki.Offset = offset;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };

    // Feeds
    wiki.RecentChanges = ("<api><query><recentchanges><rc type=\"edit\" title=\"Test\" revid=\"" + id + "\" oldlen=\"1\" newlen=\"2\" timestamp=\"" +
                          TestWiki::getTimestamp(0) + "\" user=\"Vandal\"/></recentchanges></query></api>").toUtf8();
    Huggle::HuggleFeedProviderWiki feed(wiki.Site);
    feed.Refresh();
    QTRY_VERIFY((feed.Refresh(), feed.ContainsEdit()));
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = feed.RetrieveEdit();
    edit->DecRef();
    QCOMPARE(edit->RevID, offset + 2);

    // Scripts
    QJSEngine engine;
    edit->Diff = offset + 2;
    engine.globalObject().setProperty("edit", Huggle::JSMarshallingHelper::FromEdit(edit, &engine));
    QCOMPARE(engine.evaluate("edit.RevID + ' ' + edit.Diff").toString(), id + " " + id);

    // Content of a page
    Huggle::Collectable_SmartPtr<Huggle::ApiQuery> content = Huggle::WikiUtil::RetrieveWikiPageContents(edit->Page);
    content->Process();
    QTRY_VERIFY(content->IsProcessed());
    bool failed = true;
    revid_ht latest = 0;
    Huggle::WikiUtil::EvaluateWikiPageContents(content, &failed, nullptr, nullptr, nullptr, &latest);
    QVERIFY(!failed);
    QCOMPARE(latest, offset + 2);

    // Software rollback
    Huggle::Collectable_SmartPtr<Huggle::RevertQuery> query = wiki.Revert(wiki.Site);
    query->SetUsingSR(true);
    query->Process();
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Edits.last()["baserevid"], id);
    QCOMPARE(wiki.Revisions.last().Text, QString("good text"));
}

void HuggleTest::testCaseXmlFeedLargeRevisionIDs()
{
    TestXmlRcs rcs;
    Huggle::HuggleFeedProviderXml feed(&rcs.site);
    QVERIFY(feed.Start());
    QTcpSocket *client = rcs.Accept();
    QVERIFY(client != nullptr);
    client->write(TestXmlRcs::GetEdit("Test", "User").replace("revid=\"2\" oldid=\"1\"", "revid=\"5000000002\" oldid=\"5000000001\""));
    QTRY_VERIFY(feed.ContainsEdit());
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = feed.RetrieveEdit();
    edit->DecRef();
    QCOMPARE(edit->RevID, static_cast<revid_ht>(5000000002));
    QCOMPARE(edit->OldID, static_cast<revid_ht>(5000000001));
}

//! Server that closes every connection after it sends the response
class TestEventStreams : public TestXmlRcs
{
    public:
        TestEventStreams()
        {
            this->site.CurrentFilter = Huggle::HuggleQueueFilter::DefaultFilter;
            QObject::connect(&this->http, &QTcpServer::newConnection, &this->http, [this]()
            {
                QTcpSocket *client = this->http.nextPendingConnection();
                QObject::connect(client, &QTcpSocket::readyRead, client, [this, client]()
                {
                    QByteArray request = client->property("data").toByteArray() + client->readAll();
                    client->setProperty("data", request);
                    if (!request.contains("\r\n\r\n"))
                        return;
                    this->Requests << request;
                    this->Times << this->time.elapsed();
                    client->write(this->Responses.value((this->Requests.count() - 1) % this->Responses.count()));
                    client->disconnectFromHost();
                });
            });
            this->http.listen(QHostAddress::LocalHost);
            this->time.start();
        }

        QString GetURL() const
        {
            return "http://127.0.0.1:" + QString::number(this->http.serverPort()) + "/stream";
        }

        //! These are repeated when all of them are used
        QList<QByteArray> Responses;
        QList<QByteArray> Requests;
        //! When were these requests received
        QList<qint64> Times;

    private:
        QTcpServer http;
        QElapsedTimer time;
};

static const QByteArray eventStreamsError = "HTTP/1.1 503 Error\r\nContent-Type: text/html\r\n\r\n<html>\n\nerror\n\n</html>";
static const QByteArray eventStreamsChange = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n\r\n:ok\n\nevent: message\nid: last\ndata: {\"server_name\":\"test.wikipedia.org\","
                                             "\"type\":\"edit\",\"title\":\"Test\",\"user\":\"User\",\"revision\":{\"new\":2,\"old\":1}}\n\n";

void HuggleTest::testCaseEventStreamsReconnect_data()
{
    QTest::addColumn<QList<QByteArray>>("responses");
    // 0 if the provider should never give up
    QTest::addColumn<int>("requests");
    // Minimal time between first 2 requests
    QTest::addColumn<int>("delay");
    const QByteArray empty = "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n\r\n";
    QTest::newRow("error") << (QList<QByteArray>() << eventStreamsError) << 5 << 20;
    QTest::newRow("no data") << (QList<QByteArray>() << empty) << 5 << 20;
    QTest::newRow("data") << (QList<QByteArray>() << eventStreamsChange) << 0 << 20;
    QTest::newRow("sometimes data") << (QList<QByteArray>() << eventStreamsError << eventStreamsError << eventStreamsChange) << 0 << 20;
    QTest::newRow("retry after") << (QList<QByteArray>() << QByteArray(eventStreamsError).replace("\r\n\r\n", "\r\nRetry-After: 1\r\n\r\n") << eventStreamsChange) << 0 << 1000;
    QTest::newRow("retry after too long") << (QList<QByteArray>() << QByteArray(eventStreamsError).replace("\r\n\r\n", "\r\nRetry-After: 3600\r\n\r\n")) << 1 << 0;
}

void HuggleTest::testCaseEventStreamsReconnect()
{
    QFETCH(QList<QByteArray>, responses);
    QFETCH(int, requests);
    QFETCH(int, delay);
    TestEventStreams server;
    server.Responses = responses;
    Huggle::HuggleFeedProviderEventStreams feed(&server.site, server.GetURL());
    feed.RetryInterval = 20;
    QVERIFY(feed.Start());
    if (requests)
    {
        QTRY_VERIFY(!feed.IsWorking());
        QTest::qWait(300);
        QCOMPARE(server.Requests.count(), requests);
        QVERIFY(feed.GetError() != "No error");
        // It can be started again by user
        QVERIFY(feed.Start());
        QTRY_VERIFY(server.Requests.count() > requests);
    } else
    {
        // More than the number of failures after which it gives up
        const int count = delay < 1000 ? 12 : 2;
        QTRY_VERIFY(server.Requests.count() >= count);
        QVERIFY(feed.IsWorking());
        QTRY_VERIFY(feed.ContainsEdit());
        if (count > 2)
            QVERIFY(server.Requests.last().toLower().contains("last-event-id: last"));
    }
    // Every other attempt has to wait longer, unless there were some data meanwhile. Timers can be up to 5% faster
    delay = delay * 9 / 10;
    if (server.Times.count() > 1)
        QVERIFY2(server.Times[1] - server.Times[0] >= delay, QByteArray::number(server.Times[1] - server.Times[0]).data());
    if (requests > 2)
        QVERIFY(server.Times[4] - server.Times[3] >= delay * 8);
}

void HuggleTest::testCaseEventStreamsStop()
{
    TestEventStreams server;
    server.Responses << eventStreamsError;
    Huggle::HuggleFeedProviderEventStreams feed(&server.site, server.GetURL());
    feed.RetryInterval = 300;
    QVERIFY(feed.Start());
    QTRY_COMPARE(server.Requests.count(), 1);
    // It's waiting for the next attempt now, nobody should try to replace it with another provider
    QTest::qWait(100);
    QVERIFY(feed.IsWorking());
    QVERIFY(!feed.Start());
    feed.Stop();
    QVERIFY(!feed.IsWorking());
    QTest::qWait(500);
    QCOMPARE(server.Requests.count(), 1);
}

void HuggleTest::testCaseTemplates_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("found");
    QTest::addColumn<QString>("removed");

    QTest::newRow("simple") << "cleanup" << "{{cleanup}}\nText" << true << "Text";
    QTest::newRow("case") << "cleanup" << "{{Cleanup}}\nText" << true << "Text";
    QTest::newRow("parameters") << "cleanup" << "{{cleanup|date=May 2020}}\nText" << true << "Text";
    QTest::newRow("parameters on lines") << "cleanup" << "{{cleanup\n| date = May 2020\n}}\nText" << true << "Text";
    QTest::newRow("spaces") << "BLP PROD" << "{{ BLP_PROD }}\nText" << true << "Text";
    QTest::newRow("underscore") << "BLP_PROD" << "{{BLP PROD}}\nText" << true << "Text";
    QTest::newRow("longer name") << "cleanup" << "{{Cleanup-bare URLs}}\nText" << false << "{{Cleanup-bare URLs}}\nText";
    QTest::newRow("longer name with space") << "cleanup" << "{{Cleanup bare}}\nText" << false << "{{Cleanup bare}}\nText";
    QTest::newRow("after longer name") << "cleanup" << "{{Cleanup-bare URLs}}\n{{cleanup}}\nText" << true << "{{Cleanup-bare URLs}}\nText";
    QTest::newRow("in parameter") << "cleanup" << "{{tl|cleanup}}\nText" << false << "{{tl|cleanup}}\nText";
    QTest::newRow("nested") << "cleanup" << "{{cleanup|reason={{tl|a|{{b}}}}}}\nText {{c}}" << true << "Text {{c}}";
    QTest::newRow("in group") << "cleanup" << "{{multiple issues|\n{{cleanup|x}}\n{{orphan}}\n}}\nText" << true << "{{multiple issues|\n{{orphan}}\n}}\nText";
    QTest::newRow("same line") << "cleanup" << "A {{cleanup}}\nB" << true << "A \nB";
    QTest::newRow("text after") << "cleanup" << "{{cleanup}}x" << true << "x";
    QTest::newRow("only tag") << "cleanup" << "{{cleanup}}" << true << "";
    QTest::newRow("not closed") << "cleanup" << "{{cleanup|{{a}}\nText" << true << "{{cleanup|{{a}}\nText";
    QTest::newRow("only start") << "cleanup" << "Text {{cleanup" << false << "Text {{cleanup";
    QTest::newRow("single bracket") << "cleanup" << "Text {{cleanup}" << true << "Text {{cleanup}";
    QTest::newRow("brackets only") << "cleanup" << "{{" << false << "{{";
    QTest::newRow("argument") << "cleanup" << "{{{cleanup}}}" << false << "{{{cleanup}}}";
    QTest::newRow("empty") << "cleanup" << "" << false << "";
}

void HuggleTest::testCaseTemplates()
{
    QFETCH(QString, name);
    QFETCH(QString, text);
    QFETCH(bool, found);
    QFETCH(QString, removed);

    QCOMPARE(Huggle::WikiUtil::ContainsTemplate(text, name), found);
    QCOMPARE(Huggle::WikiUtil::RemoveTemplate(text, name), removed);
}

void HuggleTest::testCaseUserConfigQuotes_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("shortcut");
    QTest::newRow("no quotes") << "Reverted an edit" << "Ctrl+Q";
    QTest::newRow("apostrophe") << "Please don't do this" << "Ctrl+'";
    QTest::newRow("only apostrophes") << "''" << "'";
    QTest::newRow("bold text") << "'''Warning''': \"x\"" << "Ctrl+\"";
    QTest::newRow("backslash") << "a \\n b\\" << "Ctrl+\\";
    QTest::newRow("comment") << "a # b: c" << "Ctrl+#";
}

void HuggleTest::testCaseUserConfigQuotes()
{
    QFETCH(QString, text);
    QFETCH(QString, shortcut);
    TestWiki wiki;
    QHash<QString, Huggle::Shortcut> original_shortcuts = hcfg->Shortcuts;
    QStringList summaries = QStringList() << text << "Second";
    Huggle::WikiSite *site = wiki.AddSite("second");
    // This is normally done during login
    wiki.Site->ProjectConfig->Site = wiki.Site;
    site->ProjectConfig->Site = site;
    Huggle::HuggleQueueFilter::ResetFilters(wiki.Site);
    Huggle::HuggleQueueFilter::ResetFilters(site);
    // This is what the user could write to their config page
    QString page = "---\nenable: true\ntemplate-summ:\n";
    foreach (QString summary, summaries)
        page += "    - \"" + QString(summary).replace("\\", "\\\\").replace("\"", "\\\"") + "\"\n";
    QString error;
    QVERIFY2(wiki.Site->UserConfig->ParseYAML(page, wiki.Site->ProjectConfig, true, &error), error.toUtf8().data());
    QCOMPARE(wiki.Site->ProjectConfig->RevertSummaries, summaries);
    hcfg->Shortcuts["main-talk"].QAccel = shortcut;
    hcfg->Shortcuts["main-talk"].Modified = true;

    // Now save it and login again
    page = wiki.Site->UserConfig->MakeLocalUserConfig(wiki.Site->ProjectConfig);
    hcfg->Shortcuts = original_shortcuts;
    bool parsed = site->UserConfig->ParseYAML(page, site->ProjectConfig, true, &error);
    QString loaded_shortcut = hcfg->Shortcuts["main-talk"].QAccel;
    hcfg->Shortcuts = original_shortcuts;
    QVERIFY2(parsed, error.toUtf8().data());
    QCOMPARE(site->ProjectConfig->RevertSummaries, summaries);
    QCOMPARE(loaded_shortcut, shortcut);
}

void HuggleTest::testCaseWhitelistChunks_data()
{
    QTest::addColumn<int>("split");
    // The first name has 4 letters, 2 bytes each
    for (int split = 0; split <= 8; split++)
        QTest::newRow(("split after byte " + QString::number(split)).toUtf8().data()) << split;
}

void HuggleTest::testCaseWhitelistChunks()
{
    QFETCH(int, split);
    // Names in cyrillic
    QByteArray list = QByteArray::fromHex("d098d0b2d0b0d0bd") + "|" + QByteArray::fromHex("d09ed0bbd18f") + "|John";
    TestWiki wiki;
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost));
    QString original_server = hcfg->GlobalConfig_Whitelist;
    hcfg->GlobalConfig_Whitelist = "http://127.0.0.1:" + QString::number(server.serverPort()) + "/";
    Huggle::Collectable_SmartPtr<Huggle::WLQuery> query = new Huggle::WLQuery(wiki.Site);
    query->Process();
    hcfg->GlobalConfig_Whitelist = original_server;
    QTRY_VERIFY(server.hasPendingConnections());
    QTcpSocket *client = server.nextPendingConnection();
    QTRY_VERIFY(client->bytesAvailable() > 0);
    client->write("HTTP/1.1 200 OK\r\nContent-Length: " + QByteArray::number(list.size()) + "\r\n\r\n" + list.left(split));
    client->flush();
    // Let the query process the first part before we send the rest
    QTest::qWait(100);
    client->write(list.mid(split));
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY(!query->IsFailed());
    QCOMPARE(query->Result->Data, QString::fromUtf8(list));
}

//! Edit that can be post processed without the main window
class TestEdit : public Huggle::WikiEdit
{
    public:
        bool Finalize()
        {
            return this->finalizePostProcessing();
        }

        //! Returns false if processing didn't finish in time
        bool WaitForPostProcess()
        {
            Huggle::QueryPool::HugglePool->PreProcessEdit(this);
            this->PostProcess();
            // This is what main window and the processor thread do
            bool finished = false;
            for (int i = 0; i < 200 && !finished; i++)
            {
                QTest::qWait(20);
                finished = this->Finalize();
                foreach (Huggle::WikiEdit *pending, Huggle::WikiEdit_ProcessorThread::PendingEdits)
                {
                    Huggle::WikiEdit_ProcessorThread().Process(pending);
                    pending->UnregisterConsumer(HUGGLECONSUMER_PROCESSOR);
                }
                Huggle::WikiEdit_ProcessorThread::PendingEdits.clear();
            }
            return finished;
        }
};

static int postprocessed_edits;

static void *countPostProcessedEdit(Huggle::WikiEdit *edit)
{
    Q_UNUSED(edit);
    postprocessed_edits++;
    return nullptr;
}

void HuggleTest::testCasePostProcessFailure_data()
{
    QTest::addColumn<bool>("available");
    QTest::newRow("ok") << true;
    QTest::newRow("server error") << false;
}

void HuggleTest::testCasePostProcessFailure()
{
    QFETCH(bool, available);
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Good", "good text" } << TestWiki::Revision { "Vandal", "bad text" };
    wiki.ServerError = !available;
    TestEdit *test_edit = new TestEdit();
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = test_edit;
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = 2;
    postprocessed_edits = 0;
    edit->PostprocessCallback = countPostProcessedEdit;
    QVERIFY(test_edit->WaitForPostProcess());
    // Everything that waits for the edit must know that it's finished, even if it can't be used
    QVERIFY(edit->IsProcessed());
    QCOMPARE(postprocessed_edits, 1);
    QCOMPARE(edit->IsValid, available);
}

void HuggleTest::testCaseNewPage_data()
{
    QTest::addColumn<int>("revision");
    QTest::addColumn<QByteArray>("response");
    QTest::addColumn<QString>("html");
    const QByteArray response = "<api><parse title=\"Test\"><text>&lt;p&gt;text&lt;/p&gt;</text></parse></api>";
    QTest::newRow("revision") << 1 << response << "<p>text</p>";
    // Not every feed provides it
    QTest::newRow("unknown revision") << WIKI_UNKNOWN_REVID << response << "<p>text</p>";
    QTest::newRow("error") << 1 << QByteArray("<api><error code=\"nosuchrevid\" info=\"test\"/></api>") << "";
    QTest::newRow("no text") << 1 << QByteArray("<api><parse title=\"Test\"/></api>") << "";
}

void HuggleTest::testCaseNewPage()
{
    QFETCH(int, revision);
    QFETCH(QByteArray, response);
    QFETCH(QString, html);
    const QString source = "<script>alert(1)</script> http://example.org";
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Vandal", source };
    wiki.ParseResponse = response;
    QList<QHash<QString, QString>> requests;
    wiki.OnRequest = [&](const QHash<QString, QString> &parameters)
    {
        if (parameters["action"] == "parse")
            requests << parameters;
    };
    TestEdit *test_edit = new TestEdit();
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = test_edit;
    edit->NewPage = true;
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = revision;
    QVERIFY(test_edit->WaitForPostProcess());
    QVERIFY(edit->IsProcessed());
    QCOMPARE(requests.count(), 1);
    QCOMPARE(requests[0]["oldid"], revision == WIKI_UNKNOWN_REVID ? QString() : QString::number(revision));
    QCOMPARE(requests[0]["page"], revision == WIKI_UNKNOWN_REVID ? QString("Test") : QString());
    // Source code must never get to the HTML version, that one is displayed as it is
    QCOMPARE(edit->PageHtml, html);
    QCOMPARE(edit->Page->Contents, source);
}

void HuggleTest::testCaseScriptFiles()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QString path = directory.path() + "/data.txt";
    bool unsafe = hcfg->SystemConfig_UnsafeExts;
    hcfg->SystemConfig_UnsafeExts = true;
    Huggle::Script script;
    hcfg->SystemConfig_UnsafeExts = unsafe;
    QString error;
    bool loaded = script.LoadSrc("test", "function ext_is_working() { return true; }\n"
                                         "function ext_init() { return true; }\n"
                                         "function ext_get_info() { return { name: 'test', author: 'test', description: 'test', version: '1.0' }; }\n"
                                         "function append(text, path) { return huggle_unsafe.append_string_to_file(text, path); }\n"
                                         "function write(text, path) { return huggle_unsafe.write_string_to_file(text, path); }\n"
                                         "function read(path) { return huggle_unsafe.read_file_to_string(path); }", &error);
    QVERIFY2(loaded, error.toUtf8().data());

    // File is created if it doesn't exist
    QVERIFY(script.ExecuteFunction("append", QJSValueList() << "one\n" << path).toBool());
    QCOMPARE(script.ExecuteFunction("read", QJSValueList() << path).toString(), QString("one\n"));
    QVERIFY(script.ExecuteFunction("append", QJSValueList() << "two\n" << path).toBool());
    QCOMPARE(script.ExecuteFunction("read", QJSValueList() << path).toString(), QString("one\ntwo\n"));
    // This one replaces the content
    QVERIFY(script.ExecuteFunction("write", QJSValueList() << "new\n" << path).toBool());
    QCOMPARE(script.ExecuteFunction("read", QJSValueList() << path).toString(), QString("new\n"));
    QVERIFY(!script.ExecuteFunction("append", QJSValueList() << "text" << QString(directory.path() + "/missing/data.txt")).toBool());
}

void HuggleTest::testCaseFilterOwnEdits()
{
    TestWiki wiki;
    QString original_name = hcfg->SystemConfig_UserName;
    hcfg->SystemConfig_UserName = "My_name";
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> own = new Huggle::WikiEdit();
    own->Page = new Huggle::WikiPage("Test", wiki.Site);
    own->User = new Huggle::WikiUser("My name", wiki.Site);
    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> other = new Huggle::WikiEdit();
    other->Page = new Huggle::WikiPage("Test", wiki.Site);
    other->User = new Huggle::WikiUser("Other", wiki.Site);

    QStringList result;
    Huggle::HuggleQueueFilter filter;
    foreach (Huggle::HuggleQueueFilterMatch match, QList<Huggle::HuggleQueueFilterMatch>() << Huggle::HuggleQueueFilterMatchIgnore
                                                   << Huggle::HuggleQueueFilterMatchExclude << Huggle::HuggleQueueFilterMatchRequire)
    {
        filter.setIgnoreSelf(match);
        result << QString(filter.Matches(own) ? "own" : "") + (filter.Matches(other) ? "other" : "");
    }
    hcfg->SystemConfig_UserName = original_name;
    QCOMPARE(result, QStringList() << "ownother" << "other" << "own");
}

void HuggleTest::testCaseForceWarn_data()
{
    QTest::addColumn<QString>("format");
    QTest::addColumn<QString>("type");
    QTest::addColumn<int>("level");
    // Text is empty if nothing should be sent
    QTest::addColumn<QString>("text");
    foreach (const QString &format, QStringList() << "yaml" << "txt")
    {
        QTest::newRow(("level 1 " + format).toUtf8().data()) << format << "warning" << 1 << "{{subst:huggle/warn-1|1=Test|2=URL}}";
        QTest::newRow(("level 4 " + format).toUtf8().data()) << format << "warning" << 4 << "{{subst:huggle/warn-4|1=Test|2=URL}}";
        QTest::newRow(("instant " + format).toUtf8().data()) << format << "warning" << 0 << "{{subst:huggle/warn-4im|1=Test|2=URL}}";
        QTest::newRow(("no template " + format).toUtf8().data()) << format << "unknown" << 0 << "";
    }
}

void HuggleTest::testCaseForceWarn()
{
    QFETCH(QString, format);
    QFETCH(QString, type);
    QFETCH(int, level);
    QFETCH(QString, text);
    TestWiki wiki;
    Huggle::ProjectConfiguration *config = wiki.Site->ProjectConfig;
    QFile f(":/test/wikipage/config." + format);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QString error;
    if (format == "yaml")
        QVERIFY(config->ParseYAML(f.readAll(), &error, wiki.Site));
    else
        QVERIFY(config->Parse(f.readAll(), &error, wiki.Site));
    config->DefaultTemplate = type;
    config->InstantWarnings = true;
    hcfg->UserConfig->SectionKeep = false;

    Huggle::Collectable_SmartPtr<Huggle::WikiEdit> edit = new Huggle::WikiEdit();
    edit->Page = new Huggle::WikiPage("Test", wiki.Site);
    edit->User = new Huggle::WikiUser("Vandal", wiki.Site);
    edit->RevID = 2;
    // Nothing is displayed
    Huggle::Warnings::ForceWarn(level, nullptr);
    QVERIFY(Huggle::QueryPool::HugglePool->Messages.isEmpty());
    Huggle::Warnings::ForceWarn(level, edit);
    if (text.isEmpty())
    {
        QVERIFY(Huggle::QueryPool::HugglePool->Messages.isEmpty());
        return;
    }
    QTRY_VERIFY(!wiki.Edits.isEmpty());
    QCOMPARE(wiki.Edits.last()["title"], edit->User->GetTalk());
    QCOMPARE(wiki.Edits.last()["text"], text.replace("URL", edit->GetFullUrl()));
    // Let the message finish so that it's removed
    QTRY_VERIFY((Huggle::WikiUtil::FinalizeMessages(), Huggle::QueryPool::HugglePool->Messages.isEmpty()));
}

void HuggleTest::testCaseAppendIsRestartedAfterLogin_data()
{
    QTest::addColumn<bool>("append");
    QTest::addColumn<QString>("error");
    // Whether somebody else changes the page before the user is logged in again
    QTest::addColumn<bool>("changed");
    foreach (const QString &error, QStringList() << "assertuserfailed" << "badtoken")
    {
        foreach (bool changed, QList<bool>() << false << true)
        {
            QString name = error + (changed ? " changed" : "");
            QTest::newRow(("append " + name).toUtf8().data()) << true << error << changed;
            QTest::newRow(("prepend " + name).toUtf8().data()) << false << error << changed;
        }
    }
}

void HuggleTest::testCaseAppendIsRestartedAfterLogin()
{
    QFETCH(bool, append);
    QFETCH(QString, error);
    QFETCH(bool, changed);
    TestWiki wiki;
    wiki.Revisions << TestWiki::Revision { "Other", "content" };
    wiki.SessionError = error;

    Huggle::Collectable_SmartPtr<Huggle::EditQuery> query;
    Huggle::WikiPage page("Test", wiki.Site);
    if (append)
        query = Huggle::WikiUtil::AppendTextToPage(&page, "[new]");
    else
        query = Huggle::WikiUtil::PrependTextToPage(&page, "[new]");
    QVERIFY(QTest::qWaitFor([&]() { query->IsProcessed(); return !wiki.Site->ProjectConfig->IsLoggedIn; }));

    QString content = "content";
    if (changed)
    {
        content = "changed content";
        wiki.Revisions << TestWiki::Revision { "Other", content };
    }
    wiki.Login();
    QTRY_VERIFY(query->IsProcessed());
    QVERIFY2(!query->IsFailed(), query->GetFailureReason().toUtf8().data());
    QCOMPARE(wiki.Revisions.last().Text, append ? QString(content + "[new]") : QString("[new]" + content));
    QCOMPARE(query->Text, QString("[new]"));
}

void HuggleTest::testCaseConfigurationParsedAgain_data()
{
    QTest::addColumn<QString>("format");
    QTest::newRow("yaml") << "yaml";
    QTest::newRow("txt") << "txt";
}

void HuggleTest::testCaseConfigurationParsedAgain()
{
    // This happens when developer mode is started after a failed login
    QFETCH(QString, format);
    TestSites sites;
    Huggle::WikiSite *site = sites.Add("test", "test.wikipedia.org/");
    QFile f(":/test/wikipage/config." + format);
    QVERIFY(f.open(QIODevice::ReadOnly));
    QString content = f.readAll();
    for (int i = 0; i < 2; i++)
    {
        QString error;
        if (format == "yaml")
            QVERIFY(site->ProjectConfig->ParseYAML(content, &error, site));
        else
            QVERIFY(site->ProjectConfig->Parse(content, &error, site));
        // Default filter is shared by all sites
        QCOMPARE(Huggle::HuggleQueueFilter::Filters[site]->count(Huggle::HuggleQueueFilter::DefaultFilter), 1);
        QCOMPARE(Huggle::HuggleQueueFilter::GetFilter("default", site), Huggle::HuggleQueueFilter::DefaultFilter);
        QCOMPARE(Huggle::HuggleQueueFilter::DefaultFilter->QueueName, QString("default"));
    }
}

void HuggleTest::testCaseSameUserOnMultipleSites()
{
    TestSites sites;
    Huggle::WikiSite *en = sites.Add("en", "en.wikipedia.org/");
    Huggle::WikiSite *cs = sites.Add("cs", "cs.wikipedia.org/");
    {
        Huggle::WikiUser user("192.0.2.1", en);
        user.SetWarningLevel(1);
        user.TalkPage_SetContents("talk page on en");
    }
    {
        Huggle::WikiUser user("192.0.2.1", cs);
        QCOMPARE(static_cast<int>(user.GetWarningLevel()), 0);
        user.SetWarningLevel(3);
        user.IsReported = true;
        user.TalkPage_SetContents("talk page on cs");
    }

    // This loads everything we know about the user
    Huggle::WikiUser user_en("192.0.2.1", en);
    QCOMPARE(static_cast<int>(user_en.GetWarningLevel()), 1);
    QVERIFY(!user_en.IsReported);
    QCOMPARE(user_en.TalkPage_GetContents(), QString("talk page on en"));
    Huggle::WikiUser user_cs("192.0.2.1", cs);
    QCOMPARE(static_cast<int>(user_cs.GetWarningLevel()), 3);
    QVERIFY(user_cs.IsReported);
    QCOMPARE(user_cs.TalkPage_GetContents(), QString("talk page on cs"));

    // Existing record must be updated
    int count = Huggle::WikiUser::ProblematicUsers.count();
    user_en.SetWarningLevel(2);
    user_en.Update();
    QCOMPARE(Huggle::WikiUser::ProblematicUsers.count(), count);
    QCOMPARE(static_cast<int>(Huggle::WikiUser::RetrieveUser(&user_en)->GetWarningLevel()), 2);
    QCOMPARE(static_cast<int>(Huggle::WikiUser::RetrieveUser(&user_cs)->GetWarningLevel()), 3);
}

// Sockets need an event loop
QTEST_GUILESS_MAIN(HuggleTest)

#include "tst_testmain.moc"
