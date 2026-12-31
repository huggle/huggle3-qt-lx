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
#include <huggle_core/hugglefeedproviderxml.hpp>
#include <huggle_core/huggleparser.hpp>
#include <huggle_core/localization.hpp>
#include <huggle_core/message.hpp>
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
            this->Site->ProjectConfig->Token_Csrf = "token";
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
            this->Site->ProjectConfig->IsLoggedIn = true;
            this->Site->ProjectConfig->Token_Csrf = "token2";
            QList<Huggle::Collectable_SmartPtr<Huggle::Query>> pending = Huggle::Query::PendingRestart;
            Huggle::Query::PendingRestart.clear();
            foreach (Huggle::Collectable_SmartPtr<Huggle::Query> query, pending)
                query->Restart();
        }

        //! Time of a revision, all of them were made just now
        static QString getTimestamp(int id)
        {
            static const QDateTime start = QDateTime::currentDateTimeUtc();
            return start.addSecs(id).toString("yyyy-MM-ddThh:mm:ssZ");
        }

        //! ID of the first one is 1
        QList<Revision> Revisions;
        //! Parameters of all edits that were requested
        QList<QHash<QString, QString>> Edits;
        //! If not empty all edits fail with this error
        QString SessionError;
        //! Return no revisions and no reason why there are none
        bool IncompleteResult = false;
        //! Called before a request is processed
        std::function<void (const QHash<QString, QString>&)> OnRequest;
        Huggle::WikiSite *Site;

    private:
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
                        client->write("HTTP/1.1 200 OK\r\nContent-Type: text/xml\r\nContent-Length: " +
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
            if (this->IncompleteResult)
                return "<api><query><pages><page/></pages></query></api>";
            if (this->Revisions.isEmpty())
                return "<api><query><pages><page missing=\"\"/></pages></query></api>";
            QString result;
            int requested = parameters["revids"].toInt();
            for (int id = this->Revisions.count(); id > 0; id--)
            {
                if (!requested || requested == id)
                    result += "<rev revid=\"" + QString::number(id) + "\" timestamp=\"" + getTimestamp(id) + "\"" +
                              (this->Revisions[id - 1].User.isEmpty() ? QString(" userhidden=\"\"") : " user=\"" + this->Revisions[id - 1].User + "\"") +
                              ">" + this->Revisions[id - 1].Text.toHtmlEscaped() + "</rev>";
            }
            return ("<api><query><pages><page><revisions>" + result + "</revisions></page></pages></query></api>").toUtf8();
        }

        QByteArray edit(const QHash<QString, QString> &parameters)
        {
            this->Edits << parameters;
            int latest = this->Revisions.count();
            QString error = this->SessionError;
            if (error.isEmpty() && !latest && parameters.contains("nocreate"))
                error = "missingtitle";
            if (error.isEmpty() && latest && parameters.contains("createonly"))
                error = "articleexists";
            // Real wiki would also try to merge them
            if (error.isEmpty() && parameters.contains("baserevid") && parameters["baserevid"].toInt() != latest)
                error = "editconflict";
            if (error.isEmpty() && parameters.contains("basetimestamp") && parameters["basetimestamp"] != getTimestamp(latest))
                error = "editconflict";
            if (!error.isEmpty())
                return ("<api><error code=\"" + error + "\" info=\"test\"/></api>").toUtf8();
            this->Revisions << Revision { "Me", parameters["text"] };
            return "<api><edit result=\"Success\"/></api>";
        }

        Huggle::Core core;
        Huggle::QueryPool queryPool;
        Huggle::Localizations localizations;
        TestSites sites;
        QTcpServer server;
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
