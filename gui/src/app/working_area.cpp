#include "working_area.h"

#include "file_box.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QScrollArea>
#include <QShortcut>
#include <QSplitter>
#include <QSvgRenderer>
#include <QSvgWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
constexpr int kProcessStartTimeoutMs = 5000;

QString jsonTypeName(const QJsonValue &value) {
	switch (value.type()) {
	case QJsonValue::Null:
		return "null";
	case QJsonValue::Bool:
		return "bool";
	case QJsonValue::Double:
		return "number";
	case QJsonValue::String:
		return "string";
	case QJsonValue::Array:
		return "array";
	case QJsonValue::Object:
		return "object";
	default:
		return "undefined";
	}
}

// Backend отдаёт <svg> без width/height/viewBox: так его сравнивают с
// эталонами. QSvgWidget без viewBox масштабирует карту непредсказуемо,
// поэтому находим границы рисунка и подставляем явный viewBox.
QString svgWithViewport(const QString &svg) {
	const QRegularExpression rootTag(QStringLiteral("<svg\\b[^>]*>"));
	const QRegularExpressionMatch root = rootTag.match(svg);
	if (!root.hasMatch() || root.captured(0).contains(QLatin1String("viewBox"))) {
		return svg;
	}

	const QRegularExpression number(QStringLiteral("-?\\d+(?:\\.\\d+)?"));
	double maxX = 0.0;
	double maxY = 0.0;
	bool hasPoint = false;

	const QRegularExpression points(QStringLiteral("points=\"([^\"]*)\""));
	auto pointsIt = points.globalMatch(svg);
	while (pointsIt.hasNext()) {
		const QString data = pointsIt.next().captured(1);
		auto numberIt = number.globalMatch(data);
		while (numberIt.hasNext()) {
			const double x = numberIt.next().captured(0).toDouble();
			if (!numberIt.hasNext()) {
				break;
			}
			const double y = numberIt.next().captured(0).toDouble();
			maxX = std::max(maxX, x);
			maxY = std::max(maxY, y);
			hasPoint = true;
		}
	}

	const QRegularExpression textTag(QStringLiteral("<text\\b[^>]*>"));
	const QRegularExpression xAttr(QStringLiteral("\\bx=\"(-?\\d+(?:\\.\\d+)?)\""));
	const QRegularExpression yAttr(QStringLiteral("\\by=\"(-?\\d+(?:\\.\\d+)?)\""));
	auto textIt = textTag.globalMatch(svg);
	while (textIt.hasNext()) {
		const QString tag = textIt.next().captured(0);
		const QRegularExpressionMatch xMatch = xAttr.match(tag);
		const QRegularExpressionMatch yMatch = yAttr.match(tag);
		if (xMatch.hasMatch()) {
			maxX = std::max(maxX, xMatch.captured(1).toDouble());
			hasPoint = true;
		}
		if (yMatch.hasMatch()) {
			maxY = std::max(maxY, yMatch.captured(1).toDouble());
			hasPoint = true;
		}
	}

	if (!hasPoint) {
		return svg;
	}

	const int width = static_cast<int>(std::ceil(maxX)) + 140;
	const int height = static_cast<int>(std::ceil(maxY)) + 40;
	QString result = svg;
	result.replace(root.capturedStart(0), root.capturedLength(0),
		QStringLiteral("<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" "
			"width=\"%1\" height=\"%2\" viewBox=\"0 0 %1 %2\">").arg(width).arg(height));

	// QSvgRenderer плохо переносит атрибуты SVG: dx/dy у <text> игнорирует,
	// а перо предыдущей фигуры оставляет на элементах без stroke. Для
	// предпросмотра переносим dx/dy в x/y и явно отключаем обводку.
	const QRegularExpression tagWithAttrs(
		QStringLiteral("<(text|circle|ellipse|rect|path|polygon)\\b([^>]*)>"));
	const QRegularExpression dxAttr(QStringLiteral("\\bdx=\"(-?\\d+(?:\\.\\d+)?)\""));
	const QRegularExpression dyAttr(QStringLiteral("\\bdy=\"(-?\\d+(?:\\.\\d+)?)\""));

	QString normalized;
	int offset = 0;
	auto tagIt = tagWithAttrs.globalMatch(result);
	while (tagIt.hasNext()) {
		const QRegularExpressionMatch match = tagIt.next();
		const QString tagName = match.captured(1);
		QString attrs = match.captured(2);

		QString closing = QStringLiteral(">");
		if (attrs.endsWith(QLatin1Char('/'))) {
			attrs.chop(1);
			closing = QStringLiteral("/>");
		}

		if (tagName == QLatin1String("text")) {
			const QRegularExpressionMatch dxMatch = dxAttr.match(attrs);
			const QRegularExpressionMatch dyMatch = dyAttr.match(attrs);
			if (dxMatch.hasMatch() || dyMatch.hasMatch()) {
				const double dx = dxMatch.hasMatch() ? dxMatch.captured(1).toDouble() : 0.0;
				const double dy = dyMatch.hasMatch() ? dyMatch.captured(1).toDouble() : 0.0;
				attrs.remove(dxAttr);
				attrs.remove(dyAttr);

				const QRegularExpressionMatch xMatch = xAttr.match(attrs);
				if (xMatch.hasMatch()) {
					const QString value = QString::number(xMatch.captured(1).toDouble() + dx, 'f', 2);
					attrs.replace(xMatch.capturedStart(0), xMatch.capturedLength(0),
						QStringLiteral("x=\"%1\"").arg(value));
				}

				const QRegularExpressionMatch yMatch = yAttr.match(attrs);
				if (yMatch.hasMatch()) {
					const QString value = QString::number(yMatch.captured(1).toDouble() + dy, 'f', 2);
					attrs.replace(yMatch.capturedStart(0), yMatch.capturedLength(0),
						QStringLiteral("y=\"%1\"").arg(value));
				}
			}
		}

		if (!attrs.contains(QLatin1String("stroke="))) {
			attrs += QStringLiteral(" stroke=\"none\"");
		}

		normalized += result.mid(offset, match.capturedStart(0) - offset);
		normalized += QStringLiteral("<%1%2%3").arg(tagName, attrs, closing);
		offset = match.capturedEnd(0);
	}
	if (!normalized.isEmpty()) {
		normalized += result.mid(offset);
		result = normalized;
	}
	return result;
}
} // namespace

WorkingArea::WorkingArea(QWidget *parent)
	: QWidget(parent)
	, workingDir(QDir::currentPath()) {
	setupPlainTextEdit();
	setupOutputTabs();
	setupFileBox();
	setupRequestTypeSelector();
	setupBtnRun();
	setupBtnClear();
	setupBtnSave();
	setupQueryBox();
	setupStatusLabel();

	process = new QProcess(this);
#ifdef Q_OS_WIN
	process->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *args) {
		args->flags |= CREATE_NO_WINDOW;
	});
#endif
	connect(process, &QProcess::readyReadStandardOutput, this, [this] {
		processStdout += process->readAllStandardOutput();
	});
	connect(process, &QProcess::readyReadStandardError, this, [this] {
		processStderr += process->readAllStandardError();
	});
	connect(process, &QProcess::finished, this, &WorkingArea::handleProcessFinished);
	connect(process, &QProcess::errorOccurred, this, &WorkingArea::handleProcessError);

	backendPath = findBackend();
	if (backendPath.isEmpty()) {
		setStatus(
			"Не найден transport_catalogue.exe. Соберите проект целиком: "
			"cmake --build build (backend должен лежать рядом с GUI).",
			false,
			true);
	} else {
		setStatus(QString("Backend: %1").arg(backendPath));
	}

	inputEdit->setFocus();
}

WorkingArea::~WorkingArea() {
	if (running) {
		process->kill();
		process->waitForFinished(2000);
	}
}

void WorkingArea::setupPlainTextEdit() {
	inputEdit = new QPlainTextEdit();
	inputEdit->setPlaceholderText(
		"Вставьте сюда JSON запроса или откройте файл.\n\n"
		"make_base: base_requests, render_settings, routing_settings, serialization_settings.\n"
		"process_requests: stat_requests и serialization_settings.");
	inputEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

	outputEdit = new QPlainTextEdit();
	outputEdit->setReadOnly(true);
	outputEdit->setPlaceholderText("Здесь появится ответ transport_catalogue.");
	outputEdit->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
}

void WorkingArea::setupOutputTabs() {
	outputTabs = new QTabWidget();
	outputTabs->addTab(outputEdit, "Ответ (JSON)");

	mapWidget = new QSvgWidget();
	mapWidget->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

	mapScroll = new QScrollArea();
	mapScroll->setWidgetResizable(false);
	mapScroll->setAlignment(Qt::AlignCenter);
	mapScroll->setWidget(mapWidget);

	outputTabs->addTab(mapScroll, "Карта");

	connect(outputTabs, &QTabWidget::currentChanged, this, [this](int index) {
		if (index == 1 && currentSvg.isEmpty()) {
			setStatus("В последнем ответе нет карты (Map).", false, true);
		}
	});
}

void WorkingArea::setupFileBox() {
	fileBox = new FileBox(this, inputEdit);
	connect(fileBox, &FileBox::fileLoaded, this, &WorkingArea::handleFileLoaded);
}

void WorkingArea::setupRequestTypeSelector() {
	modeSelector = new QComboBox(this);
	modeSelector->addItem("Заполнить БД (make_base)", "make_base");
	modeSelector->addItem("Выполнить запросы (process_requests)", "process_requests");
	modeSelector->setToolTip(
		"make_base создаёт файл базы из base_requests.\n"
		"process_requests читает готовую базу и отвечает на stat_requests.");

	const auto selectMode = [this](int index) {
		modeSelector->setCurrentIndex(index);
		inputEdit->setFocus();
	};

	for (const QKeySequence &key : {QKeySequence("Ctrl+1"), QKeySequence("F6")}) {
		auto *shortcut = new QShortcut(key, this);
		connect(shortcut, &QShortcut::activated, this, [selectMode] { selectMode(0); });
	}
	for (const QKeySequence &key : {QKeySequence("Ctrl+2"), QKeySequence("F7")}) {
		auto *shortcut = new QShortcut(key, this);
		connect(shortcut, &QShortcut::activated, this, [selectMode] { selectMode(1); });
	}

	auto *runShortcut = new QShortcut(QKeySequence("F5"), this);
	connect(runShortcut, &QShortcut::activated, this, &WorkingArea::handleRunClicked);
}

void WorkingArea::setupBtnRun() {
	btnRun = new QPushButton("Выполнить запрос");
	btnRun->setDefault(true);
	btnRun->setShortcut(QKeySequence("Ctrl+Return"));
	btnRun->setToolTip("Выполнить запрос (Ctrl+Enter)");
	connect(btnRun, &QPushButton::clicked, this, &WorkingArea::handleRunClicked);
}

void WorkingArea::setupBtnClear() {
	btnClear = new QPushButton("Очистить");
	btnClear->setShortcut(QKeySequence("Ctrl+L"));
	connect(btnClear, &QPushButton::clicked, this, &WorkingArea::clearAll);
}

void WorkingArea::setupBtnSave() {
	btnSave = new QPushButton("Сохранить результат...");
	btnSave->setShortcut(QKeySequence::Save);
	connect(btnSave, &QPushButton::clicked, this, &WorkingArea::saveResult);
}

void WorkingArea::setupQueryBox() {
	auto *queryLine = new QHBoxLayout();
	queryLine->setContentsMargins(0, 0, 0, 0);
	queryLine->addWidget(modeSelector, 0, Qt::AlignLeft);
	queryLine->addWidget(btnRun);
	queryLine->addWidget(btnClear);
	queryLine->addStretch();
	queryLine->addWidget(btnSave, 0, Qt::AlignRight);

	mainBox = new QVBoxLayout();
	mainBox->setContentsMargins(0, 0, 0, 0);
	mainBox->addWidget(fileBox);
	mainBox->addLayout(queryLine);
	mainBox->addWidget(new QLabel("JSON запроса:"));

	auto *inputPane = new QWidget();
	auto *inputLayout = new QVBoxLayout(inputPane);
	inputLayout->setContentsMargins(0, 0, 0, 0);
	inputLayout->addWidget(inputEdit);

	auto *outputPane = new QWidget();
	auto *outputLayout = new QVBoxLayout(outputPane);
	outputLayout->setContentsMargins(0, 0, 0, 0);
	outputLayout->addWidget(new QLabel("Результат:"));
	outputLayout->addWidget(outputTabs);

	auto *splitter = new QSplitter(Qt::Vertical);
	splitter->setChildrenCollapsible(false);
	splitter->addWidget(inputPane);
	splitter->addWidget(outputPane);
	splitter->setStretchFactor(0, 3);
	splitter->setStretchFactor(1, 4);
	splitter->setSizes({320, 420});
	mainBox->addWidget(splitter, 1);
	setLayout(mainBox);
}

void WorkingArea::setupStatusLabel() {
	statusLabel = new QLabel();
	statusLabel->setWordWrap(true);
	statusLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
	mainBox->addWidget(statusLabel);
}

void WorkingArea::handleRunClicked() {
	if (running) {
		stopping = true;
		setStatus("Останавливаю backend...");
		process->kill();
		return;
	}

	if (backendPath.isEmpty()) {
		backendPath = findBackend();
	}

	if (backendPath.isEmpty()) {
		QMessageBox::critical(
			this,
			"Backend не найден",
			"Не удалось найти transport_catalogue.exe.\n\n"
			"Соберите проект из корневой папки:\n"
			"  cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release\n"
			"  cmake --build build\n\n"
			"Либо задайте переменную окружения TRANSPORT_CATALOGUE_BACKEND.");
		setStatus("Backend не найден.", true);
		return;
	}

	const QString text = inputEdit->toPlainText();
	if (text.trimmed().isEmpty()) {
		QMessageBox::warning(this, "Пустой запрос", "Вставьте JSON или откройте файл.");
		return;
	}

	QJsonParseError parseError{};
	const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8(), &parseError);
	if (parseError.error != QJsonParseError::NoError) {
		QMessageBox::warning(
			this,
			"Некорректный JSON",
			QString("Ошибка JSON на позиции %1:\n%2")
				.arg(parseError.offset)
				.arg(parseError.errorString()));
		setStatus("JSON не разобран.", true);
		return;
	}

	if (!document.isObject()) {
		QMessageBox::warning(this, "Некорректный JSON", "Корневой элемент должен быть объектом.");
		setStatus("Корневой элемент JSON должен быть объектом.", true);
		return;
	}

	currentMode = modeSelector->currentData().toString();
	QString validationError;
	if (!validateRequest(document.object(), currentMode, validationError)) {
		QMessageBox::warning(this, "JSON не подходит для режима", validationError);
		setStatus(validationError, true);
		return;
	}

	processStdout.clear();
	processStderr.clear();
	outputEdit->clear();
	currentSvg.clear();
	mapWidget->load(QByteArray());
	outputTabs->setCurrentIndex(0);

	process->setProgram(backendPath);
	process->setArguments({currentMode});
	process->setWorkingDirectory(workingDir.isEmpty() ? QDir::currentPath() : workingDir);

	stopping = false;
	setRunning(true);
	setStatus(QString("Выполняется %1...").arg(currentMode));

	process->start();
	if (!process->waitForStarted(kProcessStartTimeoutMs)) {
		setRunning(false);
		setStatus(QString("Не удалось запустить backend: %1").arg(process->errorString()), true);
		return;
	}

	process->write(text.toUtf8());
	process->closeWriteChannel();
}

void WorkingArea::handleProcessFinished(int exitCode, QProcess::ExitStatus status) {
	processStdout += process->readAllStandardOutput();
	processStderr += process->readAllStandardError();

	setRunning(false);
	inputEdit->setFocus();

	QString output = QString::fromUtf8(processStdout);
	QJsonParseError outputError{};
	const QJsonDocument outputDocument = QJsonDocument::fromJson(processStdout, &outputError);
	if (outputError.error == QJsonParseError::NoError && !outputDocument.isNull()) {
		output = QString::fromUtf8(outputDocument.toJson(QJsonDocument::Indented));
	}
	const QString errors = QString::fromUtf8(processStderr).trimmed();
	if (!errors.isEmpty()) {
		if (!output.isEmpty() && !output.endsWith('\n')) {
			output += '\n';
		}
		output += "\nSTDERR:\n" + errors;
	}
	outputEdit->setPlainText(output);

	if (stopping) {
		stopping = false;
		setStatus("Остановлено пользователем.", false, true);
		return;
	}

	if (status == QProcess::CrashExit || exitCode != 0) {
		setStatus(
			QString("Backend завершился с ошибкой (код %1). Подробности — в поле результата.")
				.arg(exitCode),
			true);
		return;
	}

	if (currentMode == "process_requests") {
		showMapFromOutput(processStdout);
	}

	setStatus(
		QString("Готово: %1. Рабочая папка: %2")
			.arg(currentMode, process->workingDirectory()));
}

void WorkingArea::handleProcessError(QProcess::ProcessError error) {
	if (error == QProcess::FailedToStart) {
		setRunning(false);
		inputEdit->setFocus();
		setStatus(QString("Backend не запустился: %1").arg(process->errorString()), true);
	}
}

void WorkingArea::handleFileLoaded(const QString &path) {
	workingDir = QFileInfo(path).absolutePath();
	setStatus(QString("Загружен %1. Рабочая папка: %2").arg(path, workingDir));
}

void WorkingArea::clearAll() {
	if (running) {
		return;
	}
	inputEdit->clear();
	outputEdit->clear();
	currentSvg.clear();
	mapWidget->load(QByteArray());
	outputTabs->setCurrentIndex(0);
	setStatus("Поля очищены.");
}

void WorkingArea::saveResult() {
	if (outputTabs->currentIndex() == 1 && !currentSvg.isEmpty()) {
		const QString fileName = QFileDialog::getSaveFileName(
			this, "Сохранить карту", "map.svg", "SVG (*.svg);;Все файлы (*.*)");
		if (fileName.isEmpty()) {
			return;
		}
		QFile file(fileName);
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
			QMessageBox::warning(this, "Ошибка сохранения", file.errorString());
			return;
		}
		file.write(currentSvg.toUtf8());
		setStatus(QString("Карта сохранена: %1").arg(fileName));
		return;
	}

	const QString fileName = QFileDialog::getSaveFileName(
		this, "Сохранить результат", "result.json", "JSON (*.json);;Все файлы (*.*)");
	if (fileName.isEmpty()) {
		return;
	}
	QFile file(fileName);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
		QMessageBox::warning(this, "Ошибка сохранения", file.errorString());
		return;
	}
	file.write(outputEdit->toPlainText().toUtf8());
	setStatus(QString("Результат сохранён: %1").arg(fileName));
}

QString WorkingArea::findBackend() const {
	QStringList candidates;
	const QString fromEnv = qEnvironmentVariable("TRANSPORT_CATALOGUE_BACKEND");
	if (!fromEnv.isEmpty()) {
		candidates << fromEnv;
	}

	const QString appDir = QCoreApplication::applicationDirPath();
	const QString current = QDir::currentPath();
	candidates
		<< appDir + "/transport_catalogue.exe"
		<< appDir + "/../transport_catalogue.exe"
		<< appDir + "/../transport-catalogue/transport_catalogue.exe"
		<< appDir + "/../../transport-catalogue/transport_catalogue.exe"
		<< appDir + "/../../build-tc/transport_catalogue.exe"
		<< current + "/transport_catalogue.exe"
		<< current + "/build-tc/transport_catalogue.exe"
		<< current + "/build/transport-catalogue/transport_catalogue.exe";

	for (const QString &candidate : candidates) {
		const QFileInfo info(candidate);
		if (info.exists() && info.isFile()) {
			return info.absoluteFilePath();
		}
	}
	return {};
}

bool WorkingArea::validateRequest(const QJsonObject &root, const QString &mode, QString &error) const {
	const QJsonValue serialization = root.value("serialization_settings");
	if (!serialization.isObject()) {
		error = "Нет объекта serialization_settings (нужен путь к файлу базы).";
		return false;
	}
	const QJsonValue file = serialization.toObject().value("file");
	if (!file.isString() || file.toString().trimmed().isEmpty()) {
		error = "В serialization_settings нет строкового поля file.";
		return false;
	}

	if (mode == "make_base") {
		const QJsonValue base = root.value("base_requests");
		if (!base.isArray()) {
			error = QString("Для make_base нужен массив base_requests (сейчас %1).")
				.arg(jsonTypeName(base));
			return false;
		}
		if (!root.value("render_settings").isObject()) {
			error = "Для make_base нужен объект render_settings.";
			return false;
		}
		if (!root.value("routing_settings").isObject()) {
			error = "Для make_base нужен объект routing_settings.";
			return false;
		}
	} else if (mode == "process_requests") {
		const QJsonValue stat = root.value("stat_requests");
		if (!stat.isArray()) {
			error = QString("Для process_requests нужен массив stat_requests (сейчас %1).")
				.arg(jsonTypeName(stat));
			return false;
		}
	} else {
		error = QString("Неизвестный режим: %1").arg(mode);
		return false;
	}

	return true;
}

void WorkingArea::setRunning(bool value) {
	running = value;
	modeSelector->setEnabled(!value);
	fileBox->setEnabled(!value);
	btnClear->setEnabled(!value);
	btnSave->setEnabled(!value);
	btnRun->setText(value ? "Остановить" : "Выполнить запрос");
}

void WorkingArea::setStatus(const QString &text, bool isError, bool isWarning) {
	QString color = "#1f6f3f";
	if (isError) {
		color = "#b3261e";
	} else if (isWarning) {
		color = "#8a5a00";
	}
	statusLabel->setStyleSheet(QString("color: %1;").arg(color));
	statusLabel->setText(text);
}

void WorkingArea::showMapFromOutput(const QByteArray &data) {
	QJsonParseError parseError{};
	const QJsonDocument document = QJsonDocument::fromJson(data, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
		return;
	}

	QString svg;
	for (const QJsonValue &value : document.array()) {
		const QJsonObject object = value.toObject();
		if (object.value("map").isString()) {
			svg = object.value("map").toString();
		}
	}

	if (svg.isEmpty()) {
		return;
	}

	currentSvg = svgWithViewport(svg);
	mapWidget->load(currentSvg.toUtf8());
	const QSize natural = mapWidget->renderer()->defaultSize();
	if (!natural.isEmpty()) {
		mapWidget->resize(natural);
	}
	outputTabs->setCurrentIndex(1);
	fitMapToViewport();
	setStatus("Готово. Карта построена, ответ — на вкладке «Ответ (JSON)».");
}

void WorkingArea::fitMapToViewport() {
	if (currentSvg.isEmpty() || mapScroll == nullptr) {
		return;
	}

	const QSize natural = mapWidget->renderer()->defaultSize();
	if (natural.isEmpty()) {
		return;
	}

	const int availableWidth = mapScroll->viewport()->width() - 4;
	const int availableHeight = mapScroll->viewport()->height() - 4;
	double scale = std::min(
		static_cast<double>(availableWidth) / natural.width(),
		static_cast<double>(availableHeight) / natural.height());
	scale = std::clamp(scale, 0.75, 2.5);
	mapWidget->resize((QSizeF(natural) * scale).toSize());
}

void WorkingArea::resizeEvent(QResizeEvent *event) {
	QWidget::resizeEvent(event);
	fitMapToViewport();
}
