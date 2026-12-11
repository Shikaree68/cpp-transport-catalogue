#include "widget.h"

#include <QApplication>
#include <QIcon>
#include <QStyle>

int main(int argc, char *argv[]) {
	QApplication app(argc, argv);

	Widget window;
	window.setWindowIcon(window.style()->standardIcon(QStyle::SP_DirIcon));
	window.show();

	return app.exec();
}
