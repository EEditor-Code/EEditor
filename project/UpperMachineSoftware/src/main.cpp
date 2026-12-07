// UpperMachineSoftware 占位入口：替换为实际上位机代码即可。
// 该文件仅用于验证 CMake/Qt 配置能编译运行。
#include <QApplication>
#include <QLabel>

int main(int argc, char** argv)
{
    QApplication app(argc, argv);

    QLabel window(QStringLiteral("UpperMachineSoftware"));
    window.setAlignment(Qt::AlignCenter);
    window.resize(520, 260);
    window.show();

    return app.exec();
}
