#ifndef DOCUMENTWINDOW_HPP
#define DOCUMENTWINDOW_HPP

#include <QMainWindow>
#include <QElapsedTimer>
#include <QThread>
#include <QString>
#include <QtGlobal>

#include "DocumentWorker.hpp"

class QLabel;
class QCheckBox;
class QTextEdit;
class MainWindow;

class DocumentWindow : public QMainWindow {
    Q_OBJECT

private:
    qint64 loadTimeMs;
    QElapsedTimer loadTimer;
    QThread* workerThread;
    QTextEdit* textBox;
    QCheckBox* htmlToggle;
    QLabel* charCountLabel;
    QLabel* wordCountLabel;
    QLabel* uniqueWordCountLabel;
    QLabel* syllableCountLabel;
    QLabel* sentenceCountLabel;
    QLabel* hardWordCountLabel;
    QLabel* readingEaseLabel;
    QLabel* fkGradeLevelLabel;
    QLabel* gfGradeLevelLabel;
    QLabel* loadTimeLabel;

    QLabel* createValueLabel(const QString& objectName, const QString& value, QWidget* parent) const;
    static QString formatInteger(int value);
    static QString formatDouble(double value);
    void refreshDocumentView(bool useHtml);
    void setStatsPlaceholder();
    void updateStatsDisplay();

public:
    explicit DocumentWindow(QWidget* parent = nullptr);
    explicit DocumentWindow(MainWindow* parent);
    ~DocumentWindow() override;
    public: using QObject::sender;
    DocumentWorker* pDW;

    bool load(QString file);
    const Document& getDocument() const;
    qint64 getLoadTimeMs() const;

signals:
    void startLoad(QString filename);

public slots:
    void contentsReady(QString contents);
    void statsReady();
    void htmlReady();
    void documentLoadDone();
    void updateTextMode(bool checked);
};

#endif
