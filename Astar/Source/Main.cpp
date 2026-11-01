// Astar/Source/Main.cpp
// Astar Project
// Copyright (C) 2026 Astar Developer kljj04

#include <QApplication>
#include <QMainWindow>

int main(int Argc, char **Argv)
{
    QApplication App(Argc, Argv);

    QMainWindow Window;
    Window.setWindowTitle("Astar");
    Window.resize(1280, 720);
    Window.show();

    return App.exec();
}