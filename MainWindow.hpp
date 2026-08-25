#ifndef MAINWINDOW_HPP
#define MAINWINDOW_HPP

#include <QMainWindow>
#include <QString>

class QTreeView;
class QFileSystemModel;
class QModelIndex;

class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    QString folderPath;
    QTreeView* treeView;
    QFileSystemModel* model;

    QString resolveInitialFolder(const QString& requestedFolder) const;

public:
    explicit MainWindow(const QString& requestedFolder = QString(), QWidget* parent = nullptr);

    QString getFolderPath() const;

private slots:
    void openDocument(const QModelIndex& index);
};

#endif
