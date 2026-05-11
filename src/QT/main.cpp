#include "rum.h"
#include <QApplication>
#include <QSharedMemory>

int main(int argc, char *argv[])
{
    // Qt5 DPI 체제 그대로 사용
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    qputenv("QT_AUTO_SCREEN_SCALE_FACTOR", "0");
    qputenv("QT_SCALE_FACTOR", "1");
    if (qgetenv("QT_FONT_DPI").isEmpty()) {
        qputenv("QT_FONT_DPI", "96");
    }
    QCoreApplication::setAttribute(Qt::AA_Use96Dpi);

    QSharedMemory shared("RUM");
    if (!shared.create(512, QSharedMemory::ReadWrite))
        exit(0);

    QApplication a(argc, argv);
    QFont font;
    font.setStyleStrategy(QFont::PreferAntialias);
    font.setBold(true);
    font.setPointSize(12);
    //font.setPixelSize(16);
    font.setFamily("D2Coding");
    a.setFont(font);

    RUM w;
    w.show();

    // 프로그램 아이콘 설정
    //a.setWindowIcon(QIcon(":/images/ProgramIcon.ico"));
    return a.exec();
}
