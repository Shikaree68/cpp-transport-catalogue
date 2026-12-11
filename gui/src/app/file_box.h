#ifndef FILE_BOX_H
#define FILE_BOX_H

#include <QWidget>
#include <QPlainTextEdit>

class QHBoxLayout;
class QLineEdit;
class QPushButton;

class FileBox : public QWidget {
	Q_OBJECT

public:
	explicit FileBox(QWidget *parent = nullptr, QPlainTextEdit *mainPlainTextEdit = nullptr);
	~FileBox() override = default;

signals:
	void fileLoaded(const QString &path);

private slots:
	void setSelectedFile();
	void setText();

private:
	QHBoxLayout *hbox;
	QLineEdit *lineEdit;
	QPushButton *btnOpenFile;
	QPushButton *btnLoadCurrentFile;
	QPlainTextEdit *plainTextEdit;

	void setupMainBox();
	void setupBtnOpenFile();
	void setupLineEdit();
	void setupBtnLoadCurrentFile();
};

#endif // FILE_BOX_H
