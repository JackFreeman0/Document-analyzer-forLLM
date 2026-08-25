#include "DocumentWorker.hpp"

#include <QDir>
#include <QFileInfo>
#include <QStringList>

DocumentWorker::DocumentWorker(QObject* parent) : QObject(parent) {}

const Document& DocumentWorker::getDocument() const {
    return doc;
}

QString DocumentWorker::findLexiconPath(const QString& documentPath) {
    const QStringList candidates = {
        QFileInfo(documentPath).dir().filePath("US English word info.csv"),
#ifdef PROJECT_SOURCE_DIR
        QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath("US English word info.csv"),
        QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath("text/US English word info.csv"),
        QDir(QStringLiteral(PROJECT_SOURCE_DIR)).filePath("build/text/US English word info.csv"),
#endif
#if defined(Q_OS_WIN)
        QStringLiteral("C:/Data/Text/US English word info.csv"),
#elif defined(Q_OS_LINUX)
        QStringLiteral("./text/US English word info.csv"),
#endif
        QDir::current().filePath("US English word info.csv"),
        QDir::current().filePath("text/US English word info.csv"),
        QDir::current().filePath("build/text/US English word info.csv")
    };

    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }

    return QString();
}

void DocumentWorker::startLoad(QString filename) {
    if (doc.loadContents(filename.toStdString()) < 0) {
        emit contentsReady(QString());
        emit statsReady();
        emit htmlReady();
        emit documentLoadDone();
        return;
    }

    emit contentsReady(QString::fromStdString(doc.getContents()));

    Lexicon::getInstance().loadcsv(findLexiconPath(filename).toStdString());
    doc.setlexinfo(&Lexicon::getInstance());
    doc.analyze();
    emit statsReady();

    doc.buildHTML();
    emit htmlReady();

    emit documentLoadDone();
}
