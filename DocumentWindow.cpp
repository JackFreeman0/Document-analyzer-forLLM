#include "DocumentWindow.hpp"
#include "MainWindow.hpp"

#include <QCheckBox>
#include <QFont>
#include <QGridLayout>
#include <QLabel>
#include <QLocale>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QWidget>

DocumentWindow::DocumentWindow(QWidget* parent)
    : QMainWindow(parent),
      loadTimeMs(0),
      workerThread(new QThread(this)),
      textBox(nullptr),
      htmlToggle(nullptr),
      charCountLabel(nullptr),
      wordCountLabel(nullptr),
      uniqueWordCountLabel(nullptr),
      syllableCountLabel(nullptr),
      sentenceCountLabel(nullptr),
      hardWordCountLabel(nullptr),
      readingEaseLabel(nullptr),
      fkGradeLevelLabel(nullptr),
      gfGradeLevelLabel(nullptr),
      loadTimeLabel(nullptr),
      pDW(new DocumentWorker()) {
    QWidget* central = new QWidget(this);
    QVBoxLayout* mainLayout = new QVBoxLayout(central);

    QGridLayout* statsLayout = new QGridLayout();

    int row = 0;
    int col = 0;
    statsLayout->addWidget(new QLabel("Chars:", central), row, col++);
    charCountLabel = createValueLabel("CharCount", "---", central);
    statsLayout->addWidget(charCountLabel, row, col++);

    statsLayout->addWidget(new QLabel("Words:", central), row, col++);
    wordCountLabel = createValueLabel("WordCount", "---", central);
    statsLayout->addWidget(wordCountLabel, row, col++);

    statsLayout->addWidget(new QLabel("Unique words:", central), row, col++);
    uniqueWordCountLabel = createValueLabel("UniqueWordCount", "---", central);
    statsLayout->addWidget(uniqueWordCountLabel, row++, col);

    row = 1;
    col = 0;
    statsLayout->addWidget(new QLabel("Syllables:", central), row, col++);
    syllableCountLabel = createValueLabel("SyllableCount", "---", central);
    statsLayout->addWidget(syllableCountLabel, row, col++);

    statsLayout->addWidget(new QLabel("Sentences:", central), row, col++);
    sentenceCountLabel = createValueLabel("SentenceCount", "---", central);
    statsLayout->addWidget(sentenceCountLabel, row, col++);
   

    statsLayout->addWidget(new QLabel("Hard words:", central), row, col++);
    hardWordCountLabel = createValueLabel("HardWordCount", "---", central);
    statsLayout->addWidget(hardWordCountLabel, row++, col);

    row = 2;
    col = 0;
    statsLayout->addWidget(new QLabel("Reading ease:", central), row, col++);
    readingEaseLabel = createValueLabel("ReadingEase", "---", central);
    statsLayout->addWidget(readingEaseLabel, row, col++);

    statsLayout->addWidget(new QLabel("FK grade:", central), row, col++);
    fkGradeLevelLabel = createValueLabel("FKGradeLevel", "---", central);
    statsLayout->addWidget(fkGradeLevelLabel, row, col++);

    statsLayout->addWidget(new QLabel("GF grade:", central), row, col++);
    gfGradeLevelLabel = createValueLabel("GFGradeLevel", "---", central);
    statsLayout->addWidget(gfGradeLevelLabel, row, col++);

    statsLayout->addWidget(new QLabel("Load time (ms):", central), row, col++);
    loadTimeLabel = createValueLabel("LoadTime", "---", central);
    statsLayout->addWidget(loadTimeLabel, row, col);

    statsLayout->setColumnStretch(1, 1);
    statsLayout->setColumnStretch(3, 1);
    statsLayout->setColumnStretch(5, 1);
    statsLayout->setColumnStretch(7, 1);
    statsLayout->setColumnStretch(9, 1);
    statsLayout->setHorizontalSpacing(14);

    htmlToggle = new QCheckBox("Show HTML", central);
    htmlToggle->setObjectName("HtmlToggle");
    htmlToggle->setVisible(false);

    textBox = new QTextEdit(this);
    textBox->setObjectName("DocumentText");
    textBox->setReadOnly(true);
    textBox->setPlainText(QString());
    textBox->setFont(QFont("Times New Roman", 11));

    mainLayout->addLayout(statsLayout);
    mainLayout->addWidget(htmlToggle);
    mainLayout->addWidget(textBox);

    setCentralWidget(central);
    resize(800, 600);

    pDW->moveToThread(workerThread);

    connect(workerThread, &QThread::finished, pDW, &QObject::deleteLater);
    connect(this, &DocumentWindow::startLoad, pDW, &DocumentWorker::startLoad);
    connect(pDW, &DocumentWorker::contentsReady, this, &DocumentWindow::contentsReady);
    connect(pDW, &DocumentWorker::statsReady, this, &DocumentWindow::statsReady);
    connect(pDW, &DocumentWorker::htmlReady, this, &DocumentWindow::htmlReady);
    connect(pDW, &DocumentWorker::documentLoadDone, this, &DocumentWindow::documentLoadDone);
    connect(htmlToggle, &QCheckBox::toggled, this, &DocumentWindow::updateTextMode);
}

DocumentWindow::DocumentWindow(MainWindow* parent) : DocumentWindow(static_cast<QWidget*>(parent)) {}

DocumentWindow::~DocumentWindow() {
    if (workerThread != nullptr && workerThread->isRunning()) {
        workerThread->quit();
        workerThread->wait();
        pDW = nullptr;
    } else if (pDW != nullptr) {
        delete pDW;
        pDW = nullptr;
    }
}

bool DocumentWindow::load(QString file) {
    setWindowTitle(file);
    setStatsPlaceholder();
    textBox->clear();
    htmlToggle->setChecked(false);
    htmlToggle->setVisible(false);
    loadTimeMs = 0;
    loadTimer.restart();

    if (!workerThread->isRunning()) {
        workerThread->start();
    }
    emit startLoad(file);
    return true;
}

const Document& DocumentWindow::getDocument() const {
    return pDW->getDocument();
}

qint64 DocumentWindow::getLoadTimeMs() const {
    return loadTimeMs;
}

QLabel* DocumentWindow::createValueLabel(const QString& objectName, const QString& value, QWidget* parent) const {
    QLabel* label = new QLabel(value, parent);
    label->setObjectName(objectName);
    return label;
}

QString DocumentWindow::formatInteger(int value) {
    const QLocale locale(QLocale::English, QLocale::UnitedStates);
    return locale.toString(value);
}

QString DocumentWindow::formatDouble(double value) {
    const QLocale locale(QLocale::English, QLocale::UnitedStates);
    return locale.toString(value, 'f', 2);
}

void DocumentWindow::refreshDocumentView(bool useHtml) {
    if (useHtml) {
        textBox->setHtml(QString::fromStdString(getDocument().getHTML()));
        return;
    }

    textBox->setPlainText(QString::fromStdString(getDocument().getContents()));
}

void DocumentWindow::setStatsPlaceholder() {
    charCountLabel->setText("---");
    wordCountLabel->setText("---");
    uniqueWordCountLabel->setText("---");
    syllableCountLabel->setText("---");
    sentenceCountLabel->setText("---");
    hardWordCountLabel->setText("---");
    readingEaseLabel->setText("---");
    fkGradeLevelLabel->setText("---");
    gfGradeLevelLabel->setText("---");
    loadTimeLabel->setText("---");
}

void DocumentWindow::updateStatsDisplay() {
    const Document& doc = getDocument();
    charCountLabel->setText(formatInteger(static_cast<int>(doc.getContents().size())));
    wordCountLabel->setText(formatInteger(doc.numtokens()));
    uniqueWordCountLabel->setText(formatInteger(doc.numuniquewords()));
    syllableCountLabel->setText(formatInteger(doc.numsyllables()));
    sentenceCountLabel->setText(formatInteger(doc.numsentences()));
    hardWordCountLabel->setText(formatInteger(doc.numhardwords()));
    readingEaseLabel->setText(formatDouble(doc.getreadingease()));
    fkGradeLevelLabel->setText(formatDouble(doc.getfkgradelevel()));
    gfGradeLevelLabel->setText(formatDouble(doc.getgfgradelevel()));
    loadTimeLabel->setText(formatInteger(static_cast<int>(loadTimeMs)));
}

void DocumentWindow::contentsReady(QString contents) {
    textBox->setPlainText(contents);
}

void DocumentWindow::statsReady() {
    loadTimeMs = loadTimer.elapsed();
    updateStatsDisplay();
}

void DocumentWindow::htmlReady() {
    htmlToggle->setVisible(true);
}

void DocumentWindow::documentLoadDone() {
    loadTimeMs = loadTimer.elapsed();
}

void DocumentWindow::updateTextMode(bool checked) {
    refreshDocumentView(checked);
}
