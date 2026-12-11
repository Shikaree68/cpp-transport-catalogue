#include "widget.h"

#include "working_area.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

Widget::Widget(QWidget *parent)
	: QWidget(parent) {
	auto *mainBox = new QVBoxLayout(this);
	mainBox->setContentsMargins(10, 10, 10, 10);

	warea = new WorkingArea(this);
	mainBox->addWidget(warea, 1);

	auto *bottomBox = new QHBoxLayout();
	btnHelp = new QPushButton("Справка");
	btnHelp->setShortcut(QKeySequence::HelpContents);
	btnQuit = new QPushButton("Закрыть");
	btnQuit->setShortcut(QKeySequence("Ctrl+Q"));
	bottomBox->addWidget(btnHelp);
	bottomBox->addStretch();
	bottomBox->addWidget(btnQuit);
	mainBox->addLayout(bottomBox);

	connect(btnQuit, &QPushButton::clicked, this, &QWidget::close);
	connect(btnHelp, &QPushButton::clicked, this, &Widget::showHelp);

	setWindowTitle("Транспортный справочник — GUI");
	resize(1000, 780);
	setMinimumSize(760, 560);
}

void Widget::showHelp() {
	QMessageBox::information(
		this,
		"Как пользоваться",
		"1. Соберите backend transport_catalogue.exe (см. README).\n"
		"   GUI ищет его рядом с собой или в папке сборки.\n\n"
		"2. Для создания базы выберите «Заполнить БД (make_base)»,\n"
		"   вставьте JSON с base_requests, render_settings,\n"
		"   routing_settings и serialization_settings, затем нажмите\n"
		"   «Выполнить запрос».\n\n"
		"3. Для запросов выберите «Выполнить запросы\n"
		"   (process_requests)», вставьте JSON с stat_requests и тем же\n"
		"   полем serialization_settings, затем нажмите «Выполнить».\n\n"
		"Путь в serialization_settings.file считается от рабочей папки.\n"
		"Она совпадает с папкой открытого JSON, поэтому make_base и\n"
		"process_requests удобно запускать из одной папки.\n\n"
		"Ответ показывается на вкладке «Ответ (JSON)». Если в ответе\n"
		"есть Map, карта открывается на вкладке «Карта».");
}
