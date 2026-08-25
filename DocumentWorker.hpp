#ifndef DOCUMENTWORKER_HPP
#define DOCUMENTWORKER_HPP

#include <QObject>
#include <QString>

#include "Document.hpp"
#include "Lexicon.hpp"

class DocumentWorker : public QObject {
    Q_OBJECT

private:
    Document doc;

    static QString findLexiconPath(const QString& documentPath);

public:
    explicit DocumentWorker(QObject* parent = nullptr);
    public: using QObject::sender;

    const Document& getDocument() const;

public slots:
    void startLoad(QString filename);

signals:
    void contentsReady(QString contents);
    void statsReady();
    void htmlReady();
    void documentLoadDone();
};

#endif
