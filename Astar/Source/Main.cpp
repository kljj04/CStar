// Astar/Source/Main.cpp
// Astar Project
// Copyright (C) 2026 Astar Developer kljj04

#include <Types.hpp>

#include <QApplication>
#include <QDockWidget>
#include <QFileSystemModel>
#include <QFont>
#include <QHeaderView>
#include <QMainWindow>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QTreeView>
#include <QVBoxLayout>

INT32 main(INT32 Argc, CHAR8 **Argv)
{
    QApplication App(Argc, Argv);

    App.setStyle("Fusion");
    App.setStyleSheet(R"(
        QMainWindow, QWidget {
            background-color: #1E1E1E;
            color: #D4D4D4;
        }

        QMenuBar {
            background-color: #252526;
            padding: 5px;
        }

        QMenuBar::item:selected {
            background-color: #37373D;
        }

        QMenu {
            background-color: #252526;
            border: 1px solid #454545;
        }

        QMenu::item:selected {
            background-color: #094771;
        }

        QTreeView {
            background-color: #252526;
            border: none;
            outline: none;
        }

        QTreeView::item {
            padding: 4px;
        }

        QTreeView::item:selected {
            background-color: #37373D;
        }

        QPlainTextEdit {
            background-color: #1E1E1E;
            color: #D4D4D4;
            border: none;
            selection-background-color: #264F78;
        }

        QTabWidget::pane {
            border: none;
        }

        QTabBar::tab {
            background-color: #2D2D2D;
            color: #969696;
            padding: 10px 20px;
            border-right: 1px solid #252526;
        }

        QTabBar::tab:selected {
            background-color: #1E1E1E;
            color: #FFFFFF;
            border-top: 2px solid #569CD6;
        }

        QStatusBar {
            background-color: #007ACC;
            color: white;
        }

        QSplitter::handle {
            background-color: #333333;
        }
    )");

    QMainWindow Window;
    Window.setWindowTitle("Astar");
    Window.resize(1280, 720);

    QMenu *FileMenu = Window.menuBar()->addMenu("File");
    FileMenu->addAction("New File");
    FileMenu->addAction("Open File");
    FileMenu->addAction("Open Folder");
    FileMenu->addSeparator();
    FileMenu->addAction("Exit", &Window, &QMainWindow::close);

    QMenu *EditMenu = Window.menuBar()->addMenu("Edit");
    EditMenu->addAction("Undo");
    EditMenu->addAction("Redo");

    Window.menuBar()->addMenu("View");
    Window.menuBar()->addMenu("Build");
    Window.menuBar()->addMenu("Run");
    Window.menuBar()->addMenu("Help");

    QSplitter *MainSplitter = new QSplitter(Qt::Horizontal);

    QFileSystemModel *FileModel = new QFileSystemModel(MainSplitter);
    FileModel->setRootPath(QDir::currentPath());

    QTreeView *FileTree = new QTreeView(MainSplitter);
    FileTree->setModel(FileModel);
    FileTree->setRootIndex(FileModel->index(QDir::currentPath()));
    FileTree->setHeaderHidden(true);

    for (INT32 Index = 1; Index < FileModel->columnCount(); Index++)
    {
        FileTree->hideColumn(Index);
    }

    QSplitter *EditorSplitter = new QSplitter(Qt::Vertical, MainSplitter);

    QTabWidget *EditorTabs = new QTabWidget(EditorSplitter);
    EditorTabs->setTabsClosable(true);
    EditorTabs->setMovable(true);

    QPlainTextEdit *Editor = new QPlainTextEdit(EditorTabs);
    Editor->setFont(QFont("JetBrains Mono", 12));
    Editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    Editor->setPlainText(
        "// Welcome to Astar\n"
        "// A modern IDE built with C++20 and Qt6\n"
        "\n"
        "#include <Types.hpp>\n"
        "\n"
        "INT32 main(VOID)\n"
        "{\n"
        "    return 0;\n"
        "}\n"
    );

    EditorTabs->addTab(Editor, "Welcome.cpp");

    QPlainTextEdit *Terminal = new QPlainTextEdit(EditorSplitter);
    Terminal->setFont(QFont("JetBrains Mono", 11));
    Terminal->setReadOnly(true);
    Terminal->setMaximumBlockCount(1000);
    Terminal->setPlainText(
        "Astar Integrated Terminal\n"
        "Ready.\n"
    );

    EditorSplitter->addWidget(EditorTabs);
    EditorSplitter->addWidget(Terminal);
    EditorSplitter->setStretchFactor(0, 4);
    EditorSplitter->setStretchFactor(1, 1);

    MainSplitter->addWidget(FileTree);
    MainSplitter->addWidget(EditorSplitter);
    MainSplitter->setStretchFactor(0, 1);
    MainSplitter->setStretchFactor(1, 4);
    MainSplitter->setSizes({250, 1030});

    Window.setCentralWidget(MainSplitter);

    Window.statusBar()->showMessage("Astar | C++20 | Qt6 | Ready");

    Window.show();

    return App.exec();
}