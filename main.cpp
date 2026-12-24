#include "mainwindow.h"

#include <QApplication>

#include "converter.h"
#include <QmessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    QMessageBox::information(nullptr, "Text", QString::fromStdWString(fixLayout(L"Ghbdsn? Dflbvt/")));
    return QApplication::exec();
}