#include "MainWindow.hpp"

#include <QApplication>
#include <QTreeView>
#include <QFileSystemModel>
#include <QDir>
#include <QModelIndex>

#include "DocumentWindow.hpp"

MainWindow::MainWindow(const QString& requestedFolder, QWidget* parent)
    : QMainWindow(parent), treeView(new QTreeView(this)), model(new QFileSystemModel(this)) {

    folderPath = resolveInitialFolder(requestedFolder);

    setWindowTitle("Files in " + folderPath);

    model->setRootPath(folderPath);
    model->setFilter(QDir::AllEntries | QDir::NoDotAndDotDot);

    treeView->setModel(model);
    treeView->setRootIndex(model->index(folderPath));
    treeView->setObjectName("FileTree");
    model->setObjectName("FileSystemModel");

    setCentralWidget(treeView);
    resize(900, 700);

    connect(treeView, &QTreeView::clicked, this, &MainWindow::openDocument);
}

void MainWindow::openDocument(const QModelIndex& index) {
    QString path = model->filePath(index);

    if (model->isDir(index)) {
        return;
    }

    DocumentWindow* win = new DocumentWindow(this);
    win->load(path);
    win->show();
}

QString MainWindow::getFolderPath() const {
    return folderPath;
}

QString MainWindow::resolveInitialFolder(const QString& requestedFolder) const {
    if (!requestedFolder.isEmpty() && QDir(requestedFolder).exists()) {
        return QDir(requestedFolder).absolutePath();
    }

    const QStringList candidates = {
#ifdef PROJECT_SOURCE_DIR
        QStringLiteral(PROJECT_SOURCE_DIR "/build/text"),
        QStringLiteral(PROJECT_SOURCE_DIR "/text"),
#endif
        QDir::current().filePath("build/text"),
        QDir::current().filePath("text"),
        QDir::currentPath()
    };

    for (const QString& candidate : candidates) {
        if (QDir(candidate).exists()) {
            return QDir(candidate).absolutePath();
        }
    }

    return QDir::currentPath();
}
