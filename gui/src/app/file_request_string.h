#ifndef FILE_REQUEST_STRING_H
#define FILE_REQUEST_STRING_H

#include <qwidget>

#include <qpushbutton>
#include <qlineedit>
#include <qvboxlayout>
#include <qcombobox>
#include <qplaintextedit>

class FileRequestString : public QWidget {
	Q_OBJECT
public:
	FileRequestString(QWidget *parent = nullptr, QPlainTextEdit *mainPlainTextEdit = nullptr);
	~FileRequestString() = default;

private:
	QHBoxLayout *hbox;
	QComboBox *requestTypeSelector;
	QPushButton *btnClear;
	QPushButton *btnUpload;

	QPlainTextEdit *plainTextEdit;

	void setupMainBox();
	void setupRequestTypeSelector();
	void setupBtnUpload();
	void setupBtnClear();

public slots:
	void handleRequest();
};

#endif // !FILE_REQUEST_STRING_H
