#include "file_request_string.h"
#include "qprocess"
#include "qfile"
#include "qdir"

FileRequestString::FileRequestString(QWidget *parent, QPlainTextEdit *mainPlainTextEdit)
	: QWidget(parent) 
	, plainTextEdit(mainPlainTextEdit) {
	Q_ASSERT(plainTextEdit != nullptr);
	setupMainBox();
	setupRequestTypeSelector();
	setupBtnUpload();
	setupBtnClear();	
}

void FileRequestString::setupMainBox() {
	hbox = new QHBoxLayout();
	hbox->setContentsMargins(0, 0, 0, 0);
	setLayout(hbox);
}

void FileRequestString::setupRequestTypeSelector() {
	requestTypeSelector = new QComboBox(this);
	requestTypeSelector->addItem("Заполнить БД");
	requestTypeSelector->addItem("Построить маршрут");
	hbox->addWidget(requestTypeSelector, 0, Qt::AlignLeft);
}

void FileRequestString::setupBtnUpload() {
	btnUpload = new QPushButton("Выполнить запрос");
	hbox->addWidget(btnUpload);
	connect(btnUpload, SIGNAL(clicked()), this, SLOT(handleRequest()));
}

void FileRequestString::setupBtnClear() {
	btnClear = new QPushButton("Очистить");
	hbox->addWidget(btnClear, 0, Qt::AlignRight);
	connect(btnClear, SIGNAL(clicked()), plainTextEdit, SLOT(clear()));
}

void FileRequestString::handleRequest() {
	QString program = "./transport_catalogue.exe";
	QStringList arguments;
	
	arguments <<  "make_base" << plainTextEdit->toPlainText();
	qDebug() << plainTextEdit->toPlainText();
	if (QFile::exists(program)) {
		QProcess *process = new QProcess();
		qDebug() << "found program " << program << " at " << QDir().currentPath();
		process->start(program, arguments);
		if (process->waitForFinished()) {
			qDebug() << process->readAllStandardOutput();
			qDebug() << process->readAllStandardError();
		} else {
			qDebug() << process->errorString();
		}
		process->waitForFinished();
	} else {
		qDebug() << "no such program " << program << " at " << QDir().currentPath();
	}
}
