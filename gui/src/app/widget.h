#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>

class QPushButton;
class WorkingArea;

class Widget : public QWidget {
	Q_OBJECT

public:
	explicit Widget(QWidget *parent = nullptr);
	~Widget() override = default;

private slots:
	void showHelp();

private:
	WorkingArea *warea;
	QPushButton *btnHelp;
	QPushButton *btnQuit;
};

#endif // WIDGET_H
