#include "file_box.h"

#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>

FileBox::FileBox(QWidget *parent, QPlainTextEdit *mainPlainTextEdit)
	: QWidget(parent)
	, plainTextEdit(mainPlainTextEdit) {
	Q_ASSERT(plainTextEdit != nullptr);
	setupMainBox();
	setupBtnOpenFile();
	setupLineEdit();
	setupBtnLoadCurrentFile();
}

void FileBox::setupMainBox() {
	hbox = new QHBoxLayout();
	hbox->setContentsMargins(0, 0, 0, 0);
	setLayout(hbox);
}

void FileBox::setupBtnOpenFile() {
	btnOpenFile = new QPushButton("Открыть JSON...");
	hbox->addWidget(btnOpenFile, 0, Qt::AlignLeft);

	connect(btnOpenFile, &QPushButton::clicked, this, &FileBox::setSelectedFile);
}

void FileBox::setupLineEdit() {
	lineEdit = new QLineEdit();
	lineEdit->setPlaceholderText("Путь к JSON-файлу (или вставьте JSON в поле ниже)");
	hbox->addWidget(lineEdit);

	connect(lineEdit, &QLineEdit::returnPressed, this, &FileBox::setText);
}

void FileBox::setupBtnLoadCurrentFile() {
	btnLoadCurrentFile = new QPushButton("Загрузить");
	hbox->addWidget(btnLoadCurrentFile);

	connect(btnLoadCurrentFile, &QPushButton::clicked, this, &FileBox::setText);
}

void FileBox::setSelectedFile() {
	const QString fileName = QFileDialog::getOpenFileName(
		this,
		"Открыть JSON-файл",
		lineEdit->text().isEmpty() ? QString() : QFileInfo(lineEdit->text()).absolutePath(),
		"JSON (*.json);;Все файлы (*.*)");

	if (!fileName.isEmpty()) {
		lineEdit->setText(fileName);
		setText();
	}
}

void FileBox::setText() {
	const QString fileName = lineEdit->text().trimmed();
	if (fileName.isEmpty()) {
		QMessageBox::information(this, "Файл не выбран", "Укажите путь к JSON-файлу.");
		return;
	}

	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
		QMessageBox::warning(
			this,
			"Не удалось открыть файл",
			QString("Файл «%1» не открыт.\n\n%2").arg(fileName, file.errorString()));
		return;
	}

	QTextStream in(&file);
	plainTextEdit->setPlainText(in.readAll());
	file.close();

	emit fileLoaded(QFileInfo(fileName).absoluteFilePath());
}
