#ifndef WORKING_AREA_H
#define WORKING_AREA_H

#include <QProcess>
#include <QWidget>

class QComboBox;
class QJsonObject;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QResizeEvent;
class QScrollArea;
class QSvgWidget;
class QTabWidget;
class QVBoxLayout;
class FileBox;

class WorkingArea : public QWidget {
	Q_OBJECT

public:
	explicit WorkingArea(QWidget *parent = nullptr);
	~WorkingArea() override;

protected:
	void resizeEvent(QResizeEvent *event) override;

private slots:
	void handleRunClicked();
	void handleProcessFinished(int exitCode, QProcess::ExitStatus status);
	void handleProcessError(QProcess::ProcessError error);
	void handleFileLoaded(const QString &path);
	void clearAll();
	void saveResult();

private:
	QVBoxLayout *mainBox;
	FileBox *fileBox;
	QComboBox *modeSelector;
	QPushButton *btnRun;
	QPushButton *btnClear;
	QPushButton *btnSave;
	QPlainTextEdit *inputEdit;
	QPlainTextEdit *outputEdit;
	QSvgWidget *mapWidget;
	QScrollArea *mapScroll;
	QTabWidget *outputTabs;
	QLabel *statusLabel;
	QProcess *process;

	QByteArray processStdout;
	QByteArray processStderr;
	QString workingDir;
	QString backendPath;
	QString currentMode;
	QString currentSvg;
	bool running = false;
	bool stopping = false;

	void setupQueryBox();
	void setupRequestTypeSelector();
	void setupBtnRun();
	void setupBtnClear();
	void setupBtnSave();
	void setupPlainTextEdit();
	void setupOutputTabs();
	void setupFileBox();
	void setupStatusLabel();

	QString findBackend() const;
	bool validateRequest(const QJsonObject &root, const QString &mode, QString &error) const;
	void setRunning(bool value);
	void setStatus(const QString &text, bool isError = false, bool isWarning = false);
	void showMapFromOutput(const QByteArray &data);
	void fitMapToViewport();
};

#endif // WORKING_AREA_H
