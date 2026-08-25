#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QLabel>
#include <QLocale>
#include <QCheckBox>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QStringList>
#include <QTest>
#include <QTextEdit>
#include <QTreeView>
#include <QWidget>

#include <fstream>
#include <atomic>
#include <mutex>
#include <memory>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include "Document.hpp"
#include "DocumentWorker.hpp"
#include "DocumentWindow.hpp"
#include "Lexicon.hpp"
#include "MainWindow.hpp"
#include "ThreadSafeQueue.hpp"
#include "Token.hpp"

namespace {

QString formatInteger(int value) {
    const QLocale locale(QLocale::English, QLocale::UnitedStates);
    return locale.toString(value);
}

QString formatDouble(double value) {
    const QLocale locale(QLocale::English, QLocale::UnitedStates);
    return locale.toString(value, 'f', 2);
}

void writeFile(const QString& path, const QString& data) {
    QFile file(path);
    file.open(QIODevice::WriteOnly | QIODevice::Text);
    file.write(data.toUtf8());
}

QString repoTextPath(const QString& fileName) {
#ifdef PROJECT_SOURCE_DIR
    return QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath("build/text/" + fileName);
#else
    return QDir::current().filePath("build/text/" + fileName);
#endif
}

QString existingTestFile(const QString& fileName) {
    const QStringList candidates = {
        repoTextPath(fileName),
#ifdef PROJECT_SOURCE_DIR
        QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath(fileName),
        QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath("text/" + fileName),
#endif
        QDir::current().filePath(fileName),
        QDir::current().filePath("text/" + fileName),
        QDir::current().filePath("build/text/" + fileName)
    };

    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    return QString();
}

QString preferredLexiconPath(const QString& fallback) {
    const QString realLexiconPath = existingTestFile("US English word info.csv");
    if (!realLexiconPath.isEmpty()) {
        return realLexiconPath;
    }

    return fallback;
}

Document quickBrownFoxDocument(int numthreads, const QString& lexiconPath) {
    Lexicon::getInstance().loadcsv(lexiconPath.toStdString());

    Document doc;
    const QString quickBrownPath = existingTestFile("quick-brown-fox.txt");
    if (!quickBrownPath.isEmpty()) {
        doc.loadContents(quickBrownPath.toStdString());
    } else {
        doc = Document("The quick brown fox jumps over the lazy dog.\n");
    }

    doc.extracttokens(numthreads);
    return doc;
}

DocumentWindow* findOpenDocumentWindow(const QString& title) {
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget* widget : widgets) {
        auto* window = qobject_cast<DocumentWindow*>(widget);
        if (window && window->windowTitle() == title) {
            return window;
        }
    }
    return nullptr;
}

int countDocumentWindows() {
    int count = 0;
    const auto widgets = QApplication::topLevelWidgets();
    for (QWidget* widget : widgets) {
        if (qobject_cast<DocumentWindow*>(widget) != nullptr) {
            count++;
        }
    }
    return count;
}

void waitForDocumentLoad(DocumentWindow* window) {
    QVERIFY(window != nullptr);

    auto* charCount = window->findChild<QLabel*>("CharCount");
    auto* htmlToggle = window->findChild<QCheckBox*>("HtmlToggle");
    auto* textBox = window->findChild<QTextEdit*>("DocumentText");

    QVERIFY(charCount != nullptr);
    QVERIFY(htmlToggle != nullptr);
    QVERIFY(textBox != nullptr);

    QTRY_VERIFY(charCount->text() != "---");
    QTRY_VERIFY(htmlToggle->isVisible());
    QTRY_VERIFY(!textBox->toPlainText().isEmpty() || window->getDocument().getContents().empty());
}

}  // namespace

class ProjectTest : public QObject {
    Q_OBJECT

private:
    MainWindow* pmw = nullptr;
    DocumentWindow* pdw = nullptr;
    QTreeView* ptree = nullptr;
    QFileSystemModel* pfsmodel = nullptr;
    QLabel* pcharcount = nullptr;
    QLabel* pwordcount = nullptr;
    QLabel* psyllablecount = nullptr;
    QLabel* psentencecount = nullptr;
    QLabel* phardwordcount = nullptr;
    QLabel* preadingease = nullptr;
    QLabel* pfkgrade = nullptr;
    QLabel* pgfgrade = nullptr;
    QLabel* ploadtime = nullptr;
    QTextEdit* pdoctext = nullptr;
    QCheckBox* phtmltoggle = nullptr;
    Document* pdocstring = nullptr;
    Document* pdocfile = nullptr;
    Token* ptoken = nullptr;
    Lexicon* plexicon = nullptr;
    std::unique_ptr<QTemporaryDir> ptempdir;
    QString testdirpath;
    QString thehobbitpath;
    QString englandpath;
    QString simplefilepath;
    QString lexiconfilepath;

private slots:
    void initTestCase();
    void testInitState();
    void testLoad();
    void testContentReady1();
    void testContentReady2();
    void testStatsReady();
    void testHTMLReady();
    void testStatsReadyGUI();
    void testDocumentLoadDone();
    void testHTMLReadyGUI();
    void testLoadCSV();
    void testGetInstance1();
    void testGetInstance2();
    void testTPC1();
    void testTPC4();
    void testTPT();
    void testSingletonNoDefaultConstruction();
    void testSingletonNoCopyConstruction();
    void testSingletonNoMoveConstruction();
    void testSingletonNoCopyAssignment();
    void testSingletonSharedMutableState();
    void testExtractTokensSetsLexinfoOneThread();
    void testExtractTokensSetsLexinfoManyThreads();
    void testThreadedExtractionPreservesOrder64();
    void testThreadSafeQueuePopWaitsForProducer();
    void testThreadSafeQueueMultipleConsumersEveryItemOnce();
    void testExtractTokensHandlesProducerPunctuationAndNumbers();
    void testExtractTokensMatchesSingleThreadForThreadCounts();
    void testHtmlAliasAfterExtractTokens();
    void testNameHTMLNotUnknown();
    void testAddWord();
    void testIsStopWord();
    void testGetType();
    void testGetHTML();
    void testGuiCheckBox_exist();
    void testDocumentWindowLoadSignals();
    void testGuiHTML1();
    void testGuiHTML2();
    void testGuiCheckBox_func();
    void testGuiStats();
    void testsyllabizer();
    void testdocument();
    void testtoken();
    void testreadinglevel();
    void testguimainwin();
    void testguidocwin();
    void cleanupTestCase();
};

void ProjectTest::initTestCase() {
    ptempdir = std::make_unique<QTemporaryDir>();
    QVERIFY2(ptempdir->isValid(), "Could not create a temporary directory for ProjectTest");

    testdirpath = ptempdir->path();
    thehobbitpath = QDir(testdirpath).filePath("thehobbit.txt");
    englandpath = QDir(testdirpath).filePath("england.txt");
    simplefilepath = QDir(testdirpath).filePath("simple.txt");
    lexiconfilepath = QDir(testdirpath).filePath("US English word info.csv");

    writeFile(thehobbitpath, "Opening apex. Reading happily.");
    writeFile(englandpath, "England expects every coder to test the tree view.");
    writeFile(simplefilepath, "Opening, apex.");
    writeFile(lexiconfilepath,
              "Word,Stopwords,Dom_PoS_SUBTLEX\n"
              "opening,0,Noun\n"
              "apex,0,Noun\n"
              "reading,0,Verb\n"
              "happily,0,Adverb\n"
              "the,1,Article\n"
              "to,1,Preposition\n"
              "quick,0,Adjective\n"
              "brown,0,Adjective\n"
              "fox,0,Noun\n"
              "jumps,0,Verb\n"
              "over,0,Preposition\n"
              "lazy,0,Adjective\n"
              "dog,0,Noun\n");

    pmw = new MainWindow(testdirpath);
    pmw->show();
    QVERIFY(pmw->isVisible());

    pdw = new DocumentWindow();
    QVERIFY(pdw->pDW != nullptr);
    QVERIFY(pdw->load(thehobbitpath));
    pdw->show();
    QVERIFY(pdw->isVisible());
    waitForDocumentLoad(pdw);

    ptree = pmw->findChild<QTreeView*>("FileTree");
    QVERIFY2(ptree, "Could not find a QTreeView in the MainWindow");

    pfsmodel = qobject_cast<QFileSystemModel*>(ptree->model());
    QVERIFY2(pfsmodel, "Could not find the QFileSystemModel used by the MainWindow");

    pcharcount = pdw->findChild<QLabel*>("CharCount");
    QVERIFY2(pcharcount, "Could not find the CharCount box in the DocumentWindow");
    pwordcount = pdw->findChild<QLabel*>("WordCount");
    QVERIFY2(pwordcount, "Could not find the WordCount box in the DocumentWindow");
    psyllablecount = pdw->findChild<QLabel*>("SyllableCount");
    QVERIFY2(psyllablecount, "Could not find the SyllableCount box in the DocumentWindow");
    psentencecount = pdw->findChild<QLabel*>("SentenceCount");
    QVERIFY2(psentencecount, "Could not find the SentenceCount box in the DocumentWindow");
    phardwordcount = pdw->findChild<QLabel*>("HardWordCount");
    QVERIFY2(phardwordcount, "Could not find the HardWordCount box in the DocumentWindow");
    preadingease = pdw->findChild<QLabel*>("ReadingEase");
    QVERIFY2(preadingease, "Could not find the ReadingEase box in the DocumentWindow");
    pfkgrade = pdw->findChild<QLabel*>("FKGradeLevel");
    QVERIFY2(pfkgrade, "Could not find the FKGradeLevel box in the DocumentWindow");
    pgfgrade = pdw->findChild<QLabel*>("GFGradeLevel");
    QVERIFY2(pgfgrade, "Could not find the GFGradeLevel box in the DocumentWindow");
    ploadtime = pdw->findChild<QLabel*>("LoadTime");
    QVERIFY2(ploadtime, "Could not find the LoadTime box in the DocumentWindow");
    pdoctext = pdw->findChild<QTextEdit*>("DocumentText");
    QVERIFY2(pdoctext, "Could not find the DocumentText box in the DocumentWindow");
    phtmltoggle = pdw->findChild<QCheckBox*>("HtmlToggle");
    QVERIFY2(phtmltoggle, "Could not find the HtmlToggle checkbox in the DocumentWindow");

    pdocstring = new Document("Opening, apex.");
    pdocfile = new Document();
    QVERIFY(pdocfile->load(simplefilepath.toStdString()) > 0);
    ptoken = new Token("opening");
    plexicon = &Lexicon::getInstance();
    QCOMPARE(plexicon->loadcsv(lexiconfilepath.toStdString()), 13);
}

void ProjectTest::testsyllabizer() {
    struct Case {
        std::string word;
        std::vector<int> expected;
    };

    const std::vector<Case> cases = {
        {"apex", {0, 1}},
        {"opening", {0, 1, 4}},
        {"undeniable", {0, 2, 4, 6}},
        {"reenter", {0, 2, 4, 5}},
        {"computer", {0, 3, 6}},
        {"banana", {0, 3}},
        {"disregarded", {0, 3, 5, 8}},
        {"reason", {0, 2, 3}},
        {"fantastic", {0, 3}},
        {"happily", {0, 3, 5}}
    };

    for (const auto& testCase : cases) {
        QVERIFY(Syllabizer::syllabize(testCase.word) == testCase.expected);
    }
}

void ProjectTest::testLoadCSV() {
    Lexicon& lexicon = Lexicon::getInstance();
    QCOMPARE(lexicon.loadcsv(lexiconfilepath.toStdString()), 13);
    QVERIFY(lexicon.isStopWord("the"));
    QCOMPARE(lexicon.gettype("opening"), PARTS_OF_SPEECH::NOUN);
}

void ProjectTest::testGetInstance1() {
    Lexicon& first = Lexicon::getInstance();
    Lexicon& second = Lexicon::getInstance();

    QCOMPARE(&first, &second);
}

void ProjectTest::testGetInstance2() {
    Lexicon& singleton = Lexicon::getInstance();
    QCOMPARE(singleton.loadcsv(lexiconfilepath.toStdString()), 13);

    Lexicon& sameSingleton = Lexicon::getInstance();
    QVERIFY(sameSingleton.isStopWord("the"));
    QCOMPARE(sameSingleton.gettype("opening"), PARTS_OF_SPEECH::NOUN);
}

void ProjectTest::testTPC1() {
    Document doc = quickBrownFoxDocument(1, preferredLexiconPath(lexiconfilepath));

    QCOMPARE(doc.numtokens(), 9);
    QCOMPARE(doc.getTokens()[0].get(), std::string("the"));
    QCOMPARE(doc.getTokens()[1].get(), std::string("quick"));
    QCOMPARE(doc.getTokens()[4].get(), std::string("jumps"));
    QCOMPARE(doc.getTokens()[8].get(), std::string("dog"));
    QVERIFY(doc.getTokens()[0].isStopWord());
    QCOMPARE(doc.getTokens()[1].gettype(), PARTS_OF_SPEECH::ADJECTIVE);
    QCOMPARE(doc.getTokens()[4].gettype(), PARTS_OF_SPEECH::VERB);
    QCOMPARE(doc.getTokens()[8].gettype(), PARTS_OF_SPEECH::NOUN);
    QVERIFY(doc.getsyllabizedcontents().find("quick") != std::string::npos);
    writeFile(QDir::current().filePath("actual.html"), QString::fromStdString(doc.gethtmlcontents()));
    QVERIFY(doc.gethtmlcontents().find("color:red") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("color:green") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("color:blue") != std::string::npos);
}

void ProjectTest::testTPC4() {
    const QString lexiconPath = preferredLexiconPath(lexiconfilepath);
    Document singleThread = quickBrownFoxDocument(1, lexiconPath);
    Document fourThreads = quickBrownFoxDocument(4, lexiconPath);

    QCOMPARE(fourThreads.numtokens(), singleThread.numtokens());
    QCOMPARE(fourThreads.numsyllables(), singleThread.numsyllables());
    QCOMPARE(fourThreads.numhardwords(), singleThread.numhardwords());
    QVERIFY(fourThreads.getTokens() == singleThread.getTokens());
    QCOMPARE(fourThreads.getsyllabizedcontents(), singleThread.getsyllabizedcontents());
    writeFile(QDir::current().filePath("actual.html"), QString::fromStdString(fourThreads.gethtmlcontents()));
    QVERIFY(fourThreads.gethtmlcontents().find("color:red") != std::string::npos);
    QVERIFY(fourThreads.gethtmlcontents().find("color:green") != std::string::npos);
    QVERIFY(fourThreads.gethtmlcontents().find("color:blue") != std::string::npos);
}

void ProjectTest::testTPT() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("The opening.");
    doc.extracttokens(8);

    QCOMPARE(doc.numtokens(), 2);
    QVERIFY(doc.getTokens()[0].isStopWord());
    QCOMPARE(doc.getTokens()[1].gettype(), PARTS_OF_SPEECH::NOUN);
    QVERIFY(doc.getTokens()[1].getsyllablebreaks() == std::vector<int>({0, 1, 4}));
    writeFile(QDir::current().filePath("actual.html"), QString::fromStdString(doc.gethtmlcontents()));
    QVERIFY(doc.gethtmlcontents().find("<i>the</i>") != std::string::npos);
}

void ProjectTest::testSingletonNoDefaultConstruction() {
    QVERIFY(!std::is_default_constructible_v<Lexicon>);
}

void ProjectTest::testSingletonNoCopyConstruction() {
    QVERIFY(!std::is_copy_constructible_v<Lexicon>);
}

void ProjectTest::testSingletonNoMoveConstruction() {
    QVERIFY(!std::is_move_constructible_v<Lexicon>);
}

void ProjectTest::testSingletonNoCopyAssignment() {
    QVERIFY(!std::is_copy_assignable_v<Lexicon>);
}

void ProjectTest::testSingletonSharedMutableState() {
    Lexicon& first = Lexicon::getInstance();
    Lexicon& second = Lexicon::getInstance();

    first.loadcsv(lexiconfilepath.toStdString());
    QVERIFY(first.addWord("singletonprobe", false, PARTS_OF_SPEECH::VERB));
    QCOMPARE(second.gettype("singletonprobe"), PARTS_OF_SPEECH::VERB);
    QCOMPARE(&first, &second);
}

void ProjectTest::testExtractTokensSetsLexinfoOneThread() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("Opening reading happily the.");
    doc.extracttokens(1);

    QCOMPARE(doc.numtokens(), 4);
    QCOMPARE(doc.getTokens()[0].gettype(), PARTS_OF_SPEECH::NOUN);
    QCOMPARE(doc.getTokens()[1].gettype(), PARTS_OF_SPEECH::VERB);
    QCOMPARE(doc.getTokens()[2].gettype(), PARTS_OF_SPEECH::ADVERB);
    QVERIFY(doc.getTokens()[3].isStopWord());
    QVERIFY(doc.gethtmlcontents().find("color:red") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("color:green") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("color:blue") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("<i>the</i>") != std::string::npos);
}

void ProjectTest::testExtractTokensSetsLexinfoManyThreads() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("Opening reading happily the apex.");
    doc.extracttokens(16);

    QCOMPARE(doc.numtokens(), 5);
    QCOMPARE(doc.getTokens()[0].gettype(), PARTS_OF_SPEECH::NOUN);
    QCOMPARE(doc.getTokens()[1].gettype(), PARTS_OF_SPEECH::VERB);
    QCOMPARE(doc.getTokens()[2].gettype(), PARTS_OF_SPEECH::ADVERB);
    QVERIFY(doc.getTokens()[3].isStopWord());
    QCOMPARE(doc.getTokens()[4].gettype(), PARTS_OF_SPEECH::NOUN);
    QVERIFY(doc.gethtmlcontents().find("color:red") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("color:green") != std::string::npos);
}

void ProjectTest::testThreadedExtractionPreservesOrder64() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("Opening apex reading happily the to.");
    doc.extracttokens(64);

    const std::vector<std::string> expected = {"opening", "apex", "reading", "happily", "the", "to"};
    QCOMPARE(doc.numtokens(), static_cast<int>(expected.size()));
    for (int i = 0; i < static_cast<int>(expected.size()); ++i) {
        QCOMPARE(doc.getTokens()[static_cast<size_t>(i)].get(), expected[static_cast<size_t>(i)]);
    }
    QVERIFY(doc.getTokens()[4].isStopWord());
    QVERIFY(doc.getTokens()[5].isStopWord());
}

void ProjectTest::testThreadSafeQueuePopWaitsForProducer() {
    ThreadSafeQueue<int> queue;
    std::atomic<bool> popped = false;
    int value = -1;

    std::thread consumer([&]() {
        value = queue.pop();
        popped = true;
    });

    QTest::qWait(50);
    QVERIFY(!popped.load());

    queue.push(42);
    consumer.join();

    QVERIFY(popped.load());
    QCOMPARE(value, 42);
}

void ProjectTest::testThreadSafeQueueMultipleConsumersEveryItemOnce() {
    ThreadSafeQueue<int> queue;
    std::vector<int> consumed;
    std::mutex consumedMutex;
    const int consumerCount = 4;
    const int itemCount = 80;

    std::vector<std::thread> consumers;
    consumers.reserve(consumerCount);
    for (int i = 0; i < consumerCount; ++i) {
        consumers.emplace_back([&]() {
            while (true) {
                const int value = queue.pop();
                if (value < 0) {
                    break;
                }

                std::lock_guard<std::mutex> lock(consumedMutex);
                consumed.push_back(value);
            }
        });
    }

    for (int i = 0; i < itemCount; ++i) {
        queue.push(i);
    }
    for (int i = 0; i < consumerCount; ++i) {
        queue.push(-1);
    }

    for (std::thread& consumer : consumers) {
        consumer.join();
    }

    std::sort(consumed.begin(), consumed.end());
    QCOMPARE(static_cast<int>(consumed.size()), itemCount);
    for (int i = 0; i < itemCount; ++i) {
        QCOMPARE(consumed[static_cast<size_t>(i)], i);
    }
}

void ProjectTest::testExtractTokensHandlesProducerPunctuationAndNumbers() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("Opening, apex 123 reading-happily! The to ???");
    doc.extracttokens(4);

    const std::vector<std::string> expected = {"opening", "apex", "reading", "happily", "the", "to"};
    QCOMPARE(doc.numtokens(), static_cast<int>(expected.size()));
    for (int i = 0; i < static_cast<int>(expected.size()); ++i) {
        QCOMPARE(doc.getTokens()[static_cast<size_t>(i)].get(), expected[static_cast<size_t>(i)]);
    }

    QCOMPARE(doc.getTokens()[0].gettype(), PARTS_OF_SPEECH::NOUN);
    QCOMPARE(doc.getTokens()[2].gettype(), PARTS_OF_SPEECH::VERB);
    QCOMPARE(doc.getTokens()[3].gettype(), PARTS_OF_SPEECH::ADVERB);
    QVERIFY(doc.getTokens()[4].isStopWord());
    QVERIFY(doc.getTokens()[5].isStopWord());
    QVERIFY(doc.gethtmlcontents().find("123") != std::string::npos);
    QVERIFY(doc.gethtmlcontents().find("123[?]") == std::string::npos);
}

void ProjectTest::testExtractTokensMatchesSingleThreadForThreadCounts() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    std::string contents;
    for (int i = 0; i < 25; ++i) {
        contents += "Opening apex reading happily the to. ";
    }

    Document singleThread(contents);
    singleThread.extracttokens(1);

    const std::vector<int> threadCounts = {0, 1, 2, 3, 4, 8, 16, 64};
    for (int threadCount : threadCounts) {
        Document threaded(contents);
        threaded.extracttokens(threadCount);

        QCOMPARE(threaded.numtokens(), singleThread.numtokens());
        QCOMPARE(threaded.numsyllables(), singleThread.numsyllables());
        QCOMPARE(threaded.numhardwords(), singleThread.numhardwords());
        QVERIFY(threaded.getTokens() == singleThread.getTokens());
        QCOMPARE(threaded.getsyllabizedcontents(), singleThread.getsyllabizedcontents());
        QCOMPARE(threaded.gethtmlcontents(), singleThread.gethtmlcontents());
    }
}

void ProjectTest::testHtmlAliasAfterExtractTokens() {
    Lexicon::getInstance().loadcsv(lexiconfilepath.toStdString());

    Document doc("Opening reading.");
    doc.extracttokens(4);

    QCOMPARE(doc.gethtmlcontent(), doc.gethtmlcontents());
    QVERIFY(doc.gethtmlcontent().find("color:red") != std::string::npos);
    QVERIFY(doc.gethtmlcontent().find("color:green") != std::string::npos);
}

void ProjectTest::testNameHTMLNotUnknown() {
    Lexicon& lexicon = Lexicon::getInstance();
    lexicon.loadcsv(lexiconfilepath.toStdString());
    QVERIFY(lexicon.addWord("nameprobe", false, PARTS_OF_SPEECH::NAME));

    Document doc("Nameprobe opening.");
    doc.extracttokens(2);

    const std::string html = doc.gethtmlcontents();
    QVERIFY(html.find("nameprobe[?]") == std::string::npos);
    QVERIFY(html.find("<span style=\"color:black;\">nameprobe</span>") != std::string::npos);
    QCOMPARE(doc.getTokens()[0].gettype(), PARTS_OF_SPEECH::NAME);
}

void ProjectTest::testLoad() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    auto* charCount = window.findChild<QLabel*>("CharCount");
    auto* wordCount = window.findChild<QLabel*>("WordCount");
    auto* sentenceCount = window.findChild<QLabel*>("SentenceCount");
    auto* textBox = window.findChild<QTextEdit*>("DocumentText");
    auto* toggle = window.findChild<QCheckBox*>("HtmlToggle");

    QVERIFY(charCount != nullptr);
    QVERIFY(wordCount != nullptr);
    QVERIFY(sentenceCount != nullptr);
    QVERIFY(textBox != nullptr);
    QVERIFY(toggle != nullptr);

    QCOMPARE(charCount->text(), QString("---"));
    QCOMPARE(wordCount->text(), QString("---"));
    QCOMPARE(sentenceCount->text(), QString("---"));
    QVERIFY(textBox->toPlainText().isEmpty());
    QVERIFY(!toggle->isVisible());

    QSignalSpy startSpy(&window, &DocumentWindow::startLoad);
    QVERIFY(window.load(thehobbitpath));
    QTRY_COMPARE(startSpy.count(), 1);
    QCOMPARE(startSpy.at(0).at(0).toString(), thehobbitpath);
}

void ProjectTest::testContentReady1() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QSignalSpy contentsSpy(window.pDW, &DocumentWorker::contentsReady);
    QVERIFY(window.load(thehobbitpath));

    QTRY_COMPARE(contentsSpy.count(), 1);
    QCOMPARE(contentsSpy.at(0).at(0).toString(), QString("opening apex. reading happily."));

    auto* textBox = window.findChild<QTextEdit*>("DocumentText");
    QVERIFY(textBox != nullptr);
    QTRY_COMPARE(textBox->toPlainText(), QString("opening apex. reading happily."));
}

void ProjectTest::testContentReady2() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QVERIFY(window.load(englandpath));

    auto* textBox = window.findChild<QTextEdit*>("DocumentText");
    QVERIFY(textBox != nullptr);
    QTRY_VERIFY(textBox->toPlainText().contains("england expects every coder to test the tree view."));
}

void ProjectTest::testStatsReady() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QSignalSpy statsSpy(window.pDW, &DocumentWorker::statsReady);
    QVERIFY(window.load(thehobbitpath));
    QTRY_COMPARE(statsSpy.count(), 1);

    Document expected;
    QVERIFY(expected.load(thehobbitpath.toStdString()) > 0);

    QCOMPARE(window.getDocument().numtokens(), expected.numtokens());
    QCOMPARE(window.getDocument().numsyllables(), expected.numsyllables());
    QCOMPARE(window.getDocument().numsentences(), expected.numsentences());
    QCOMPARE(window.getDocument().numhardwords(), expected.numhardwords());
}

void ProjectTest::testHTMLReady() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QSignalSpy htmlSpy(window.pDW, &DocumentWorker::htmlReady);
    QVERIFY(window.load(thehobbitpath));
    QTRY_COMPARE(htmlSpy.count(), 1);
    QTRY_VERIFY(!window.getDocument().getHTML().empty());
}

void ProjectTest::testStatsReadyGUI() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.load(thehobbitpath));
    waitForDocumentLoad(&window);

    Document expected;
    QVERIFY(expected.load(thehobbitpath.toStdString()) > 0);

    auto* charCount = window.findChild<QLabel*>("CharCount");
    auto* wordCount = window.findChild<QLabel*>("WordCount");
    auto* syllableCount = window.findChild<QLabel*>("SyllableCount");
    auto* sentenceCount = window.findChild<QLabel*>("SentenceCount");
    auto* hardWordCount = window.findChild<QLabel*>("HardWordCount");
    auto* readingEase = window.findChild<QLabel*>("ReadingEase");
    auto* fkGrade = window.findChild<QLabel*>("FKGradeLevel");
    auto* gfGrade = window.findChild<QLabel*>("GFGradeLevel");
    auto* loadTime = window.findChild<QLabel*>("LoadTime");

    QVERIFY(charCount != nullptr);
    QVERIFY(wordCount != nullptr);
    QVERIFY(syllableCount != nullptr);
    QVERIFY(sentenceCount != nullptr);
    QVERIFY(hardWordCount != nullptr);
    QVERIFY(readingEase != nullptr);
    QVERIFY(fkGrade != nullptr);
    QVERIFY(gfGrade != nullptr);
    QVERIFY(loadTime != nullptr);

    QCOMPARE(charCount->text(), formatInteger(static_cast<int>(expected.getContents().size())));
    QCOMPARE(wordCount->text(), formatInteger(expected.numtokens()));
    QCOMPARE(syllableCount->text(), formatInteger(expected.numsyllables()));
    QCOMPARE(sentenceCount->text(), formatInteger(expected.numsentences()));
    QCOMPARE(hardWordCount->text(), formatInteger(expected.numhardwords()));
    QCOMPARE(readingEase->text(), formatDouble(expected.getreadingease()));
    QCOMPARE(fkGrade->text(), formatDouble(expected.getfkgradelevel()));
    QCOMPARE(gfGrade->text(), formatDouble(expected.getgfgradelevel()));
    QVERIFY(loadTime->text().toInt() >= 0);
}

void ProjectTest::testDocumentLoadDone() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QSignalSpy doneSpy(window.pDW, &DocumentWorker::documentLoadDone);
    QVERIFY(window.load(thehobbitpath));
    QTRY_COMPARE(doneSpy.count(), 1);
    QVERIFY(window.getLoadTimeMs() >= 0);
}

void ProjectTest::testHTMLReadyGUI() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.load(thehobbitpath));
    waitForDocumentLoad(&window);

    auto* toggle = window.findChild<QCheckBox*>("HtmlToggle");
    auto* textBox = window.findChild<QTextEdit*>("DocumentText");
    QVERIFY(toggle != nullptr);
    QVERIFY(textBox != nullptr);

    QVERIFY(toggle->isVisible());
    QVERIFY(!toggle->isChecked());

    toggle->click();
    QVERIFY(toggle->isChecked());
    QTRY_VERIFY(textBox->toHtml().contains("opening"));
    QVERIFY(textBox->toHtml().contains("#ff0000") || textBox->toHtml().contains("color:red"));
}

void ProjectTest::testAddWord() {
    Lexicon& lexicon = Lexicon::getInstance();
    lexicon.loadcsv(lexiconfilepath.toStdString());
    QVERIFY(lexicon.addWord("wizard", false, PARTS_OF_SPEECH::NOUN));
    QVERIFY(!lexicon.addWord("wizard", true, PARTS_OF_SPEECH::VERB));
    QVERIFY(!lexicon.addWord("", false, PARTS_OF_SPEECH::UNKNOWN));
}

void ProjectTest::testIsStopWord() {
    QVERIFY(plexicon != nullptr);
    QVERIFY(plexicon->isStopWord("the"));
    QVERIFY(plexicon->isStopWord("To"));
    QVERIFY(!plexicon->isStopWord("opening"));
    QVERIFY(!plexicon->isStopWord("missing"));
}

void ProjectTest::testGetType() {
    QVERIFY(plexicon != nullptr);
    QCOMPARE(plexicon->gettype("opening"), PARTS_OF_SPEECH::NOUN);
    QCOMPARE(plexicon->gettype("reading"), PARTS_OF_SPEECH::VERB);
    QCOMPARE(plexicon->gettype("happily"), PARTS_OF_SPEECH::ADVERB);
    QCOMPARE(plexicon->gettype("missing"), PARTS_OF_SPEECH::UNKNOWN);
}

void ProjectTest::testGetHTML() {
    Token noun("opening");
    noun.setlexinfo(plexicon);
    QCOMPARE(noun.gettype(), PARTS_OF_SPEECH::NOUN);
    QVERIFY(QString::fromStdString(noun.getHTML()).contains("color:red"));

    Token stop("the");
    stop.setlexinfo(plexicon);
    QVERIFY(stop.isStopWord());
    QVERIFY(QString::fromStdString(stop.getHTML()).contains("<i>the</i>"));

    Token unknown("baggins");
    unknown.setlexinfo(plexicon);
    QCOMPARE(unknown.gettype(), PARTS_OF_SPEECH::UNKNOWN);
    QVERIFY(QString::fromStdString(unknown.getHTML()).endsWith("[?]"));
}

void ProjectTest::testdocument() {
    Document fromString("Opening, apex.");
    QVERIFY(fromString.getContents() == "opening, apex.");
    QCOMPARE(fromString.numtokens(), 2);
    QCOMPARE(fromString.numsyllables(), 5);
    QCOMPARE(fromString.numsentences(), 1);
    QCOMPARE(fromString.numhardwords(), 1);

    Document fromFile;
    QVERIFY(fromFile.load(simplefilepath.toStdString()) > 0);
    QVERIFY(fromFile.getFilename() == simplefilepath.toStdString());
    QCOMPARE(fromFile.numtokens(), 2);
    QCOMPARE(fromFile.numsyllables(), 5);

    fromFile.computecounts(1);
    std::string tuple;
    int count = 0;
    QCOMPARE(fromFile.gettuplecount(1, 0, tuple, count), 0);

    Document copied(fromFile);
    QVERIFY(copied == fromFile);
    QCOMPARE(copied.gettuplecount(1, 0, tuple, count), 0);

    Document assigned;
    assigned = fromString;
    QVERIFY(assigned == fromString);

    Document different("different words");
    QVERIFY(copied == fromFile);
    QVERIFY(!(different == fromFile));
}

void ProjectTest::testtoken() {
    Token t1("opening");
    t1.setlexinfo(plexicon);
    QVERIFY(t1.get() == "opening");
    QCOMPARE(t1.numsyllables(), 3);
    QVERIFY(t1.getsyllablebreaks() == std::vector<int>({0, 1, 4}));
    QVERIFY(!t1.isStopWord());
    QCOMPARE(t1.gettype(), PARTS_OF_SPEECH::NOUN);
    QVERIFY(QString::fromStdString(t1.getHTML()).contains("color:red"));

    Token t2(t1);
    QVERIFY(t2.get() == "opening");
    QCOMPARE(t2.numsyllables(), 3);
    QVERIFY(t2.getsyllablebreaks() == std::vector<int>({0, 1, 4}));

    Token t3;
    t3 = t1;
    QVERIFY(t3.get() == "opening");
    QCOMPARE(t3.numsyllables(), 3);
    QVERIFY(t3.getsyllablebreaks() == std::vector<int>({0, 1, 4}));

    QVERIFY(t1 == t2);
    QVERIFY(t1 == t3);
    QVERIFY(!(t1 == Token("apex")));

    Token stop("the");
    stop.setlexinfo(plexicon);
    QVERIFY(stop.isStopWord());
    QVERIFY(QString::fromStdString(stop.getHTML()).contains("<i>the</i>"));
}

void ProjectTest::testreadinglevel() {
    const std::string teststring1 =
        "Would you needlessly ignore me... without proof of a disreputable "
        "action? For what reason am I thus disregarded? It will not stand! "
        "I will plead my case before a jury of my peers, and will see justice done.";

    Document stringDoc(teststring1);
    QCOMPARE(stringDoc.numtokens(), 38);
    QCOMPARE(stringDoc.numsyllables(), 54);
    QCOMPARE(stringDoc.numsentences(), 4);
    QCOMPARE(stringDoc.numhardwords(), 4);
    QVERIFY(stringDoc.getreadingease() > 76.0 && stringDoc.getreadingease() < 78.0);
    QVERIFY(stringDoc.getfkgradelevel() > 4.0 && stringDoc.getfkgradelevel() < 5.0);
    QVERIFY(stringDoc.getgfgradelevel() > 4.0 && stringDoc.getgfgradelevel() < 5.0);

    Document fileDoc;
    QVERIFY(fileDoc.load(repoTextPath("gettysburg.txt").toStdString()) > 0);
    QCOMPARE(fileDoc.numtokens(), 272);
    QCOMPARE(fileDoc.numsyllables(), 370);
    QCOMPARE(fileDoc.numsentences(), 10);
    QCOMPARE(fileDoc.numhardwords(), 24);
    QVERIFY(fileDoc.getreadingease() > 63.0 && fileDoc.getreadingease() < 65.0);
    QVERIFY(fileDoc.getfkgradelevel() > 11.0 && fileDoc.getfkgradelevel() < 12.0);
    QVERIFY(fileDoc.getgfgradelevel() > 11.0 && fileDoc.getgfgradelevel() < 12.0);
}

void ProjectTest::testGuiCheckBox_exist() {
    QVERIFY(pdw != nullptr);
    QVERIFY(phtmltoggle != nullptr);
    QCOMPARE(phtmltoggle->text(), QString("Show HTML"));
    QVERIFY(!phtmltoggle->isChecked());
    QVERIFY(phtmltoggle->isVisible());
}

void ProjectTest::testInitState() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    auto* charCount = window.findChild<QLabel*>("CharCount");
    auto* wordCount = window.findChild<QLabel*>("WordCount");
    auto* syllableCount = window.findChild<QLabel*>("SyllableCount");
    auto* sentenceCount = window.findChild<QLabel*>("SentenceCount");
    auto* hardWordCount = window.findChild<QLabel*>("HardWordCount");
    auto* readingEase = window.findChild<QLabel*>("ReadingEase");
    auto* fkGrade = window.findChild<QLabel*>("FKGradeLevel");
    auto* gfGrade = window.findChild<QLabel*>("GFGradeLevel");
    auto* loadTime = window.findChild<QLabel*>("LoadTime");
    auto* textBox = window.findChild<QTextEdit*>("DocumentText");
    auto* toggle = window.findChild<QCheckBox*>("HtmlToggle");

    QVERIFY(charCount != nullptr);
    QVERIFY(wordCount != nullptr);
    QVERIFY(syllableCount != nullptr);
    QVERIFY(sentenceCount != nullptr);
    QVERIFY(hardWordCount != nullptr);
    QVERIFY(readingEase != nullptr);
    QVERIFY(fkGrade != nullptr);
    QVERIFY(gfGrade != nullptr);
    QVERIFY(loadTime != nullptr);
    QVERIFY(textBox != nullptr);
    QVERIFY(toggle != nullptr);

    QCOMPARE(charCount->text(), QString("---"));
    QCOMPARE(wordCount->text(), QString("---"));
    QCOMPARE(syllableCount->text(), QString("---"));
    QCOMPARE(sentenceCount->text(), QString("---"));
    QCOMPARE(hardWordCount->text(), QString("---"));
    QCOMPARE(readingEase->text(), QString("---"));
    QCOMPARE(fkGrade->text(), QString("---"));
    QCOMPARE(gfGrade->text(), QString("---"));
    QCOMPARE(loadTime->text(), QString("---"));
    QVERIFY(textBox->toPlainText().isEmpty());
    QVERIFY(!toggle->isVisible());
}

void ProjectTest::testDocumentWindowLoadSignals() {
    DocumentWindow window;
    window.show();
    QVERIFY(window.isVisible());
    QVERIFY(window.pDW != nullptr);

    QSignalSpy startSpy(&window, &DocumentWindow::startLoad);
    QSignalSpy contentsSpy(window.pDW, &DocumentWorker::contentsReady);
    QSignalSpy statsSpy(window.pDW, &DocumentWorker::statsReady);
    QSignalSpy htmlSpy(window.pDW, &DocumentWorker::htmlReady);
    QSignalSpy doneSpy(window.pDW, &DocumentWorker::documentLoadDone);

    QVERIFY(window.load(thehobbitpath));

    QTRY_COMPARE(startSpy.count(), 1);
    QTRY_COMPARE(contentsSpy.count(), 1);
    QTRY_COMPARE(statsSpy.count(), 1);
    QTRY_COMPARE(htmlSpy.count(), 1);
    QTRY_COMPARE(doneSpy.count(), 1);

    QCOMPARE(startSpy.at(0).at(0).toString(), thehobbitpath);
    QCOMPARE(contentsSpy.at(0).at(0).toString(), QString("opening apex. reading happily."));
    waitForDocumentLoad(&window);
}

void ProjectTest::testGuiHTML1() {
    DocumentWindow englandWindow;
    QVERIFY(englandWindow.load(englandpath));
    englandWindow.show();
    QVERIFY(englandWindow.isVisible());
    waitForDocumentLoad(&englandWindow);

    auto* textBox = englandWindow.findChild<QTextEdit*>("DocumentText");
    auto* toggle = englandWindow.findChild<QCheckBox*>("HtmlToggle");
    QVERIFY(textBox != nullptr);
    QVERIFY(toggle != nullptr);

    toggle->click();
    QVERIFY(toggle->isChecked());

    const QString plainText = textBox->toPlainText();
    const QString html = textBox->toHtml();
    QVERIFY(plainText.contains("england"));
    QVERIFY(html.contains("england"));
    QVERIFY(html.contains("#ff0000") || html.contains("color:red") || html.contains("font-style:italic"));

    writeFile(QDir::current().filePath("actual2.html"), html);
    writeFile(QDir::current().filePath("actual1.html"), plainText);
}

void ProjectTest::testGuiHTML2() {
    QVERIFY(pdw != nullptr);
    QVERIFY(phtmltoggle != nullptr);
    QVERIFY(pdoctext != nullptr);

    if (!phtmltoggle->isChecked()) {
        phtmltoggle->click();
    }

    QVERIFY(phtmltoggle->isChecked());

    const QString plainText = pdoctext->toPlainText();
    const QString html = pdoctext->toHtml();

    QVERIFY(plainText.contains("opening"));
    QVERIFY(html.contains("opening"));
    QVERIFY(html.contains("#ff0000") || html.contains("color:red"));
    QVERIFY(html.contains("#008000") || html.contains("color:green"));
    QVERIFY(html.contains("#0000ff") || html.contains("color:blue"));

    writeFile(QDir::current().filePath("actual2.html"), html);

    phtmltoggle->click();
    QVERIFY(!phtmltoggle->isChecked());
}

void ProjectTest::testGuiCheckBox_func() {
    QVERIFY(phtmltoggle != nullptr);
    QVERIFY(pdoctext != nullptr);

    const QString originalPlainText = pdoctext->toPlainText();

    for (int i = 0; i < 3; ++i) {
        phtmltoggle->click();
        QVERIFY(phtmltoggle->isChecked());
        QCOMPARE(pdoctext->toPlainText(), originalPlainText);

        phtmltoggle->click();
        QVERIFY(!phtmltoggle->isChecked());
        QCOMPARE(pdoctext->toPlainText(), originalPlainText);
    }
}

void ProjectTest::testGuiStats() {
    Document expected;
    QVERIFY(expected.load(thehobbitpath.toStdString()) > 0);

    QCOMPARE(pcharcount->text(), formatInteger(static_cast<int>(expected.getContents().size())));
    QCOMPARE(pwordcount->text(), formatInteger(expected.numtokens()));
    QCOMPARE(psyllablecount->text(), formatInteger(expected.numsyllables()));
    QCOMPARE(psentencecount->text(), formatInteger(expected.numsentences()));
    QCOMPARE(phardwordcount->text(), formatInteger(expected.numhardwords()));
    QCOMPARE(preadingease->text(), formatDouble(expected.getreadingease()));
    QCOMPARE(pfkgrade->text(), formatDouble(expected.getfkgradelevel()));
    QCOMPARE(pgfgrade->text(), formatDouble(expected.getgfgradelevel()));
    QVERIFY(ploadtime->text().toInt() >= 0);
}

void ProjectTest::testguimainwin() {
    QVERIFY(pmw != nullptr);
    QVERIFY(pmw->isVisible());
    QCOMPARE(QDir::cleanPath(pmw->getFolderPath()), QDir::cleanPath(testdirpath));
    QCOMPARE(QDir::cleanPath(pfsmodel->rootPath()), QDir::cleanPath(testdirpath));

    const QModelIndex fileIndex = pfsmodel->index(englandpath);
    QVERIFY2(fileIndex.isValid(), "Could not find england.txt in the file tree model");

    ptree->scrollTo(fileIndex);
    qApp->processEvents();

    const int initialWindows = countDocumentWindows();
    const QRect rect = ptree->visualRect(fileIndex);
    QVERIFY2(rect.isValid(), "Could not determine the file entry location in the tree view");

    QTest::mouseClick(ptree->viewport(), Qt::LeftButton, Qt::NoModifier, rect.center());
    QTRY_VERIFY(countDocumentWindows() == initialWindows + 1);

    DocumentWindow* openedWindow = findOpenDocumentWindow(englandpath);
    QVERIFY2(openedWindow, "Clicking england.txt did not open a DocumentWindow");
    waitForDocumentLoad(openedWindow);
    openedWindow->close();
    delete openedWindow;
}

void ProjectTest::testguidocwin() {
    Document expected;
    QVERIFY(expected.load(thehobbitpath.toStdString()) > 0);
    expected.setlexinfo(plexicon);

    QCOMPARE(pcharcount->text(), formatInteger(static_cast<int>(expected.getContents().size())));
    QCOMPARE(pwordcount->text(), formatInteger(expected.numtokens()));
    QCOMPARE(psyllablecount->text(), formatInteger(expected.numsyllables()));
    QCOMPARE(psentencecount->text(), formatInteger(expected.numsentences()));
    QCOMPARE(phardwordcount->text(), formatInteger(expected.numhardwords()));
    QCOMPARE(preadingease->text(), formatDouble(expected.getreadingease()));
    QCOMPARE(pfkgrade->text(), formatDouble(expected.getfkgradelevel()));
    QCOMPARE(pgfgrade->text(), formatDouble(expected.getgfgradelevel()));
    QVERIFY(ploadtime->text().toInt() >= 0);
    QCOMPARE(pdoctext->toPlainText(), QString::fromStdString(expected.getContents()));
    QCOMPARE(pdw->size(), QSize(800, 600));

    QVERIFY(!phtmltoggle->isChecked());
    phtmltoggle->click();
    QVERIFY(phtmltoggle->isChecked());
    QCOMPARE(pdoctext->toPlainText(), QString::fromStdString(expected.getContents()));
    const QString renderedHtml = pdoctext->toHtml();
    QVERIFY(renderedHtml.contains("opening"));
    QVERIFY(renderedHtml.contains("color:red") || renderedHtml.contains("#ff0000"));

    phtmltoggle->click();
    QVERIFY(!phtmltoggle->isChecked());
    QCOMPARE(pdoctext->toPlainText(), QString::fromStdString(expected.getContents()));
}

void ProjectTest::cleanupTestCase() {
    delete ptoken;
    delete pdocfile;
    delete pdocstring;
    delete pdw;
    delete pmw;
}

QTEST_MAIN(ProjectTest)
#include "tests.moc"
