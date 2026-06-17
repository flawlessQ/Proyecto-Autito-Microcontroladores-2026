#include "MainWindow.h"
#include "protocol.h"

#include <QSerialPort>
#include <QSerialPortInfo>
#include <QUdpSocket>
#include <QHostAddress>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QGroupBox>
#include <QSlider>
#include <QProgressBar>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QStatusBar>
#include <QDateTime>
#include <QFrame>

static const char *APP_STYLE = R"(
QMainWindow, QWidget {
    background-color: #F0F4F8;
    font-family: "Segoe UI", sans-serif;
    font-size: 12px;
}
QGroupBox {
    background-color: #FFFFFF;
    border: 1px solid #CBD5E0;
    border-radius: 8px;
    margin-top: 12px;
    padding: 8px 6px 6px 6px;
    font-weight: bold;
    color: #2D3748;
}
QGroupBox::title {
    subcontrol-origin: margin;
    left: 10px;
    padding: 0 5px;
    color: #1E5FA3;
    font-size: 12px;
}
QPushButton {
    background-color: #1E5FA3;
    color: white;
    border: none;
    border-radius: 5px;
    padding: 6px 14px;
    font-weight: bold;
    min-height: 26px;
}
QPushButton:hover    { background-color: #2B76C7; }
QPushButton:pressed  { background-color: #164D87; }
QPushButton:disabled { background-color: #A0AEC0; }
QPushButton:checked  { background-color: #E53E3E; }
QPushButton:checked:hover { background-color: #FC8181; }
QComboBox {
    border: 1px solid #CBD5E0;
    border-radius: 5px;
    padding: 4px 8px;
    background: white;
    color: #2D3748;
    min-height: 26px;
}
QComboBox::drop-down { border: none; width: 20px; }
QComboBox QAbstractItemView {
    background: white;
    color: #2D3748;
    selection-background-color: #EBF8FF;
}
QSpinBox, QLineEdit {
    border: 1px solid #CBD5E0;
    border-radius: 4px;
    padding: 2px 6px;
    background: white;
    color: #2D3748;
    min-height: 24px;
}
QPlainTextEdit {
    background-color: #1A202C;
    color: #68D391;
    font-family: "Consolas", "Courier New", monospace;
    font-size: 11px;
    border-radius: 6px;
    border: none;
    padding: 6px;
}
QSlider::groove:horizontal {
    height: 6px;
    background: #CBD5E0;
    border-radius: 3px;
}
QSlider::handle:horizontal {
    background: #1E5FA3;
    border: none;
    width: 16px;
    height: 16px;
    margin: -5px 0;
    border-radius: 8px;
}
QSlider::sub-page:horizontal {
    background: #1E5FA3;
    border-radius: 3px;
}
QProgressBar {
    border: 1px solid #CBD5E0;
    border-radius: 4px;
    background: #EDF2F7;
}
QProgressBar::chunk {
    background-color: #38A169;
    border-radius: 3px;
}
QLabel       { color: #2D3748; background: transparent; }
QRadioButton { font-weight: normal; color: #2D3748; spacing: 6px; }
QRadioButton:checked { color: #1E5FA3; font-weight: bold; }
QRadioButton::indicator {
    width: 14px; height: 14px;
    border: 2px solid #CBD5E0;
    border-radius: 7px;
    background: white;
}
QRadioButton::indicator:checked {
    background-color: #1E5FA3;
    border: 2px solid #1E5FA3;
}
)";

// ─────────────────────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_serial(new QSerialPort(this))
    , m_udpSocket(new QUdpSocket(this))
{
    setWindowTitle("Line Follower Debug — UNER");
    setMinimumSize(640, 480);
    setStyleSheet(APP_STYLE);
    setupUi();

    connect(m_serial,    &QSerialPort::readyRead,   this, &MainWindow::onSerialReadyRead);
    connect(m_udpSocket, &QUdpSocket::readyRead,    this, &MainWindow::onUdpReadyRead);
}

MainWindow::~MainWindow()
{
    if (m_serial->isOpen())    m_serial->close();
    if (m_udpSocket->isOpen()) m_udpSocket->close();
}

// ─── UI ──────────────────────────────────────────────────────────────────────

void MainWindow::setupUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QVBoxLayout(central);
    root->setSpacing(8);
    root->setContentsMargins(12, 10, 12, 10);

    // ── Selector de tipo de conexión ─────────────────────────────────────────
    auto *connGroup  = new QGroupBox("Conexión");
    auto *connLayout = new QVBoxLayout(connGroup);

    auto *typeRow = new QHBoxLayout;
    m_radioSerial = new QRadioButton("Puerto Serial");
    m_radioWifi   = new QRadioButton("WiFi — ESP-01 (UDP)");
    m_radioSerial->setChecked(true);
    typeRow->addWidget(m_radioSerial);
    typeRow->addWidget(m_radioWifi);
    typeRow->addStretch();
    connLayout->addLayout(typeRow);

    // -- Serial --
    auto *serialWidget = new QWidget;
    m_serialGroup = serialWidget;
    auto *serialRow = new QHBoxLayout(serialWidget);
    serialRow->setContentsMargins(4, 2, 4, 2);
    serialRow->setSpacing(8);

    m_portCombo = new QComboBox;
    m_portCombo->setFixedWidth(200);

    m_refreshBtn = new QPushButton(QString(QChar(0xE117)));
    m_refreshBtn->setFont(QFont("Segoe MDL2 Assets", 11));
    m_refreshBtn->setFixedSize(30, 30);
    m_refreshBtn->setToolTip("Actualizar puertos");

    m_baudCombo = new QComboBox;
    for (int b : {9600, 19200, 38400, 57600, 115200})
        m_baudCombo->addItem(QString::number(b), b);
    m_baudCombo->setCurrentText("115200");
    m_baudCombo->setFixedWidth(90);

    serialRow->addWidget(new QLabel("Puerto:"));
    serialRow->addWidget(m_portCombo);
    serialRow->addWidget(m_refreshBtn);
    serialRow->addSpacing(16);
    serialRow->addWidget(new QLabel("Baud:"));
    serialRow->addWidget(m_baudCombo);
    serialRow->addStretch();
    connLayout->addWidget(m_serialGroup);

    // -- WiFi --
    auto *wifiWidget = new QWidget;
    m_wifiGroup = wifiWidget;
    auto *wifiRow = new QHBoxLayout(wifiWidget);
    wifiRow->setContentsMargins(4, 2, 4, 2);
    wifiRow->setSpacing(8);

    m_ipEdit = new QLineEdit("192.168.1.100");
    m_ipEdit->setPlaceholderText("IP del ESP-01");
    m_ipEdit->setFixedWidth(150);

    m_remotePortSpin = new QSpinBox;
    m_remotePortSpin->setRange(1, 65535);
    m_remotePortSpin->setValue(30001);
    m_remotePortSpin->setFixedWidth(75);

    m_localPortSpin = new QSpinBox;
    m_localPortSpin->setRange(1, 65535);
    m_localPortSpin->setValue(30000);
    m_localPortSpin->setFixedWidth(75);

    wifiRow->addWidget(new QLabel("IP robot:"));
    wifiRow->addWidget(m_ipEdit);
    wifiRow->addSpacing(8);
    wifiRow->addWidget(new QLabel("Puerto TX:"));
    wifiRow->addWidget(m_remotePortSpin);
    wifiRow->addSpacing(8);
    wifiRow->addWidget(new QLabel("Puerto RX:"));
    wifiRow->addWidget(m_localPortSpin);
    wifiRow->addStretch();
    m_wifiGroup->setVisible(false);
    connLayout->addWidget(m_wifiGroup);

    // -- Botón conectar y estado --
    auto *btnRow = new QHBoxLayout;
    m_connectBtn = new QPushButton("Conectar");
    m_connectBtn->setCheckable(true);
    m_connectBtn->setMinimumWidth(110);
    m_connStatus = new QLabel("● Desconectado");
    m_connStatus->setStyleSheet("color: #E53E3E; font-weight: bold; background: transparent;");
    btnRow->addWidget(m_connectBtn);
    btnRow->addSpacing(12);
    btnRow->addWidget(m_connStatus);
    btnRow->addStretch();
    connLayout->addLayout(btnRow);

    root->addWidget(connGroup);

    // ── Motores ───────────────────────────────────────────────────────────────
    m_motorGroup  = new QGroupBox("Motores");
    auto *motorLayout = new QVBoxLayout(m_motorGroup);

    auto *sliderGrid = new QGridLayout;
    sliderGrid->setHorizontalSpacing(10);
    sliderGrid->setVerticalSpacing(3);

    // Motor izquierdo
    sliderGrid->addWidget(new QLabel("Izq.:"), 0, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_sliderLeft = new QSlider(Qt::Horizontal);
    m_sliderLeft->setRange(0, 100);
    m_sliderLeft->setValue(75);
    m_sliderLeft->setTickPosition(QSlider::TicksBelow);
    m_sliderLeft->setTickInterval(25);
    sliderGrid->addWidget(m_sliderLeft, 0, 1);
    m_lblSpeedLeft = new QLabel("75%");
    m_lblSpeedLeft->setMinimumWidth(36);
    m_lblSpeedLeft->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblSpeedLeft->setStyleSheet("font-size: 13px; font-weight: bold; color: #1E5FA3;");
    sliderGrid->addWidget(m_lblSpeedLeft, 0, 2);

    m_barLeft = new QProgressBar;
    m_barLeft->setRange(0, 100);
    m_barLeft->setValue(75);
    m_barLeft->setTextVisible(false);
    m_barLeft->setFixedHeight(6);
    sliderGrid->addWidget(m_barLeft, 1, 1);
    m_lblFwLeft = new QLabel("fw: --%");
    m_lblFwLeft->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblFwLeft->setStyleSheet("font-size: 10px; color: #718096;");
    sliderGrid->addWidget(m_lblFwLeft, 1, 2);

    // Motor derecho
    sliderGrid->addWidget(new QLabel("Der.:"), 2, 0, Qt::AlignRight | Qt::AlignVCenter);
    m_sliderRight = new QSlider(Qt::Horizontal);
    m_sliderRight->setRange(0, 100);
    m_sliderRight->setValue(75);
    m_sliderRight->setTickPosition(QSlider::TicksBelow);
    m_sliderRight->setTickInterval(25);
    sliderGrid->addWidget(m_sliderRight, 2, 1);
    m_lblSpeedRight = new QLabel("75%");
    m_lblSpeedRight->setMinimumWidth(36);
    m_lblSpeedRight->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblSpeedRight->setStyleSheet("font-size: 13px; font-weight: bold; color: #1E5FA3;");
    sliderGrid->addWidget(m_lblSpeedRight, 2, 2);

    m_barRight = new QProgressBar;
    m_barRight->setRange(0, 100);
    m_barRight->setValue(75);
    m_barRight->setTextVisible(false);
    m_barRight->setFixedHeight(6);
    sliderGrid->addWidget(m_barRight, 3, 1);
    m_lblFwRight = new QLabel("fw: --%");
    m_lblFwRight->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_lblFwRight->setStyleSheet("font-size: 10px; color: #718096;");
    sliderGrid->addWidget(m_lblFwRight, 3, 2);

    sliderGrid->setColumnStretch(1, 1);
    motorLayout->addLayout(sliderGrid);

    auto *presetRow = new QHBoxLayout;
    presetRow->addWidget(new QLabel("Presets:"));
    for (int pct : {0, 50, 75, 100}) {
        auto *btn = new QPushButton(pct == 0 ? "STOP" : QString::number(pct) + "%");
        if (pct == 0)
            btn->setStyleSheet("background-color: #E53E3E;");
        connect(btn, &QPushButton::clicked, this, [this, pct]() { onSpeedPreset(pct); });
        presetRow->addWidget(btn);
    }
    presetRow->addStretch();
    motorLayout->addLayout(presetRow);

    connect(m_sliderLeft,  &QSlider::valueChanged,   this,
            [this](int v){ m_lblSpeedLeft->setText(QString::number(v) + "%"); });
    connect(m_sliderRight, &QSlider::valueChanged,   this,
            [this](int v){ m_lblSpeedRight->setText(QString::number(v) + "%"); });
    connect(m_sliderLeft,  &QSlider::valueChanged,   m_barLeft,  &QProgressBar::setValue);
    connect(m_sliderRight, &QSlider::valueChanged,   m_barRight, &QProgressBar::setValue);
    connect(m_sliderLeft,  &QSlider::sliderReleased, this, &MainWindow::onMotorSend);
    connect(m_sliderRight, &QSlider::sliderReleased, this, &MainWindow::onMotorSend);

    // ── Sensores ─────────────────────────────────────────────────────────────
    auto *sensorGroup  = new QGroupBox("Sensores");
    auto *sensorLayout = new QVBoxLayout(sensorGroup);
    sensorLayout->setAlignment(Qt::AlignTop);
    sensorLayout->setSpacing(6);

    auto *lblDistTitle = new QLabel("HC-SR04");
    lblDistTitle->setAlignment(Qt::AlignCenter);
    lblDistTitle->setStyleSheet("font-size: 10px; color: #718096;");
    sensorLayout->addWidget(lblDistTitle);

    m_lblDist = new QLabel("-- cm");
    m_lblDist->setAlignment(Qt::AlignCenter);
    m_lblDist->setStyleSheet(
        "font-size: 26px; font-weight: bold; color: #1E5FA3;"
        "background: #EBF8FF; border-radius: 8px; padding: 10px 16px;");
    sensorLayout->addWidget(m_lblDist);
    sensorLayout->addStretch();
    sensorGroup->setMinimumWidth(130);

    auto *midRow = new QHBoxLayout;
    midRow->setSpacing(8);
    midRow->addWidget(m_motorGroup, 3);
    midRow->addWidget(sensorGroup, 1);
    root->addLayout(midRow);

    // ── Log ──────────────────────────────────────────────────────────────────
    auto *logGroup  = new QGroupBox("Log de comunicación");
    auto *logLayout = new QVBoxLayout(logGroup);
    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(500);
    m_log->setMinimumHeight(200);
    logLayout->addWidget(m_log);
    root->addWidget(logGroup, 1);

    // ── Status bar ───────────────────────────────────────────────────────────
    statusBar()->showMessage("Desconectado");

    // ── Señales ──────────────────────────────────────────────────────────────
    connect(m_radioSerial, &QRadioButton::toggled, this, &MainWindow::onConnectionTypeChanged);
    connect(m_refreshBtn,  &QPushButton::clicked,  this, &MainWindow::onRefreshPorts);
    connect(m_connectBtn,  &QPushButton::clicked,  this, &MainWindow::onConnectClicked);

    setConnected(false);
    onRefreshPorts();
}

// ─── Slots ───────────────────────────────────────────────────────────────────

void MainWindow::onConnectionTypeChanged()
{
    bool serial = m_radioSerial->isChecked();
    m_serialGroup->setVisible(serial);
    m_wifiGroup->setVisible(!serial);
}

void MainWindow::onRefreshPorts()
{
    m_portCombo->clear();
    for (const auto &info : QSerialPortInfo::availablePorts())
        m_portCombo->addItem(info.portName() + " — " + info.description(),
                             info.portName());
    if (m_portCombo->count() == 0)
        m_portCombo->addItem("(sin puertos)", "");
}

void MainWindow::onConnectClicked()
{
    if (m_connected) {
        if (m_serial->isOpen())    m_serial->close();
        if (m_udpSocket->isOpen()) m_udpSocket->close();
        setConnected(false);
        log("Conexión cerrada.");
        return;
    }

    if (m_radioSerial->isChecked()) {
        QString port = m_portCombo->currentData().toString();
        int baud     = m_baudCombo->currentData().toInt();
        if (port.isEmpty()) return;

        m_serial->setPortName(port);
        m_serial->setBaudRate(baud);
        m_serial->setDataBits(QSerialPort::Data8);
        m_serial->setParity(QSerialPort::NoParity);
        m_serial->setStopBits(QSerialPort::OneStop);

        if (m_serial->open(QIODevice::ReadWrite)) {
            m_rxBuf.clear();
            setConnected(true);
            log(QString("Serial: %1 abierto — %2 8N1.").arg(port).arg(baud));
        } else {
            log("Error serial: " + m_serial->errorString());
            m_connectBtn->setChecked(false);
        }
    } else {
        m_remoteIp   = m_ipEdit->text().trimmed();
        m_remotePort = static_cast<quint16>(m_remotePortSpin->value());
        quint16 localPort = static_cast<quint16>(m_localPortSpin->value());

        if (m_udpSocket->bind(QHostAddress::AnyIPv4, localPort)) {
            m_rxBuf.clear();
            setConnected(true);
            log(QString("UDP: escuchando en puerto %1 → robot %2:%3")
                    .arg(localPort).arg(m_remoteIp).arg(m_remotePort));
        } else {
            log("Error UDP: no se pudo abrir puerto local " + QString::number(localPort));
            m_connectBtn->setChecked(false);
        }
    }
}

void MainWindow::onSerialReadyRead()
{
    receiveData(m_serial->readAll());
}

void MainWindow::onUdpReadyRead()
{
    while (m_udpSocket->hasPendingDatagrams()) {
        QByteArray datagram(static_cast<int>(m_udpSocket->pendingDatagramSize()), 0);
        m_udpSocket->readDatagram(datagram.data(), datagram.size());
        receiveData(datagram);
    }
}

// ─── Comunicación ────────────────────────────────────────────────────────────

void MainWindow::receiveData(const QByteArray &data)
{
    m_rxBuf += data;

    while (true) {
        int idx = m_rxBuf.indexOf("UNER");
        if (idx < 0) { m_rxBuf.clear(); break; }
        if (idx > 0)  m_rxBuf.remove(0, idx);
        if (m_rxBuf.size() < 6) break;

        uint8_t nbytes = static_cast<uint8_t>(m_rxBuf[4]);
        int total = 6 + nbytes;
        if (m_rxBuf.size() < total) break;

        QByteArray frame = m_rxBuf.left(total);
        m_rxBuf.remove(0, total);

        uint8_t cs = 0;
        for (int i = 0; i < total - 1; i++)
            cs ^= static_cast<uint8_t>(frame[i]);

        if (cs != static_cast<uint8_t>(frame[total - 1])) {
            log("[ERR]  Checksum incorrecto — trama descartada");
            continue;
        }

        uint8_t    cmd     = static_cast<uint8_t>(frame[6]);
        QByteArray payload = frame.mid(7, nbytes - 2);
        processFrame(cmd, payload);
    }
}

void MainWindow::processFrame(uint8_t cmd, const QByteArray &payload)
{
    if (cmd == Uner::CMD_MOTOR_DATA) {
        Uner::MotorData m;
        if (!Uner::decodeMotorData(payload, m)) return;
        m_barLeft->setValue(m.left);
        m_barRight->setValue(m.right);
        m_lblFwLeft->setText(QString("fw: %1%").arg(m.left));
        m_lblFwRight->setText(QString("fw: %1%").arg(m.right));
        return; // telemetría rutinaria — no al log
    }

    if (cmd == Uner::CMD_HCSR04) {
        Uner::HcsrData d;
        if (!Uner::decodeHcsrData(payload, d)) return;
        m_lblDist->setText(QString("%1 cm").arg(d.cm));
        return; // telemetría rutinaria — no al log
    }

    // Comandos no-rutinarios → al log
    log(QString("[RX 0x%1]  CMD desconocido").arg(cmd, 2, 16, QChar('0')).toUpper());
}


void MainWindow::sendCmd(uint8_t cmd)
{
    if (!m_connected) return;
    sendFrame(Uner::buildFrame(cmd));
    log(QString("[TX 0x%1]  %2")
            .arg(cmd, 2, 16, QChar('0')).toUpper()
            .arg([cmd]() -> QString {
                switch (cmd) {
                case Uner::CMD_START_IR:    return "Iniciar stream IR";
                case Uner::CMD_STOP_IR:     return "Detener stream IR";
                case Uner::CMD_MODE_FOLLOW: return "Modo seguidor de línea";
                case Uner::CMD_MODE_IDLE:   return "Modo espera";
                case Uner::CMD_MODE_TOGGLE: return "Alternar modo";
                default:                    return "Comando";
                }
            }()));
}

// ─── Helpers ─────────────────────────────────────────────────────────────────

void MainWindow::setConnected(bool connected)
{
    m_connected = connected;
    m_connectBtn->setText(connected ? "Desconectar" : "Conectar");
    m_connectBtn->setChecked(connected);

    m_radioSerial->setEnabled(!connected);
    m_radioWifi->setEnabled(!connected);
    m_serialGroup->setEnabled(!connected);
    m_wifiGroup->setEnabled(!connected);
    m_refreshBtn->setEnabled(!connected);

    m_motorGroup->setEnabled(connected);

    if (connected) {
        m_connStatus->setText("● Conectado");
        m_connStatus->setStyleSheet("color: #276749; font-weight: bold; background: transparent;");
        statusBar()->showMessage("Conectado");
    } else {
        m_connStatus->setText("● Desconectado");
        m_connStatus->setStyleSheet("color: #E53E3E; font-weight: bold; background: transparent;");
        statusBar()->showMessage("Desconectado");
        m_rxBuf.clear();
        m_lblFwLeft->setText("fw: --%");
        m_lblFwRight->setText("fw: --%");
        m_lblDist->setText("-- cm");
    }
}

QString MainWindow::ahora() const
{
    return QDateTime::currentDateTime().toString("[hh:mm:ss]");
}

void MainWindow::log(const QString &msg)
{
    m_log->appendPlainText(ahora() + "  " + msg);
}

void MainWindow::sendFrame(const QByteArray &frame)
{
    if (m_radioSerial->isChecked())
        m_serial->write(frame);
    else
        m_udpSocket->writeDatagram(frame, QHostAddress(m_remoteIp), m_remotePort);
}

void MainWindow::onSpeedPreset(int pct)
{
    m_sliderLeft->blockSignals(true);
    m_sliderRight->blockSignals(true);
    m_sliderLeft->setValue(pct);
    m_sliderRight->setValue(pct);
    m_sliderLeft->blockSignals(false);
    m_sliderRight->blockSignals(false);
    m_barLeft->setValue(pct);
    m_barRight->setValue(pct);
    m_lblSpeedLeft->setText(QString::number(pct) + "%");
    m_lblSpeedRight->setText(QString::number(pct) + "%");
    if (!m_connected) return;
    uint8_t v = static_cast<uint8_t>(pct);
    sendFrame(Uner::buildSpeedFrame(v, v));
    log(QString("[TX 0x30]  Preset → %1%").arg(pct));
}

void MainWindow::onMotorSend()
{
    if (!m_connected) return;
    uint8_t l = static_cast<uint8_t>(m_sliderLeft->value());
    uint8_t r = static_cast<uint8_t>(m_sliderRight->value());
    sendFrame(Uner::buildSpeedFrame(l, r));
    log(QString("[TX 0x30]  Velocidad — izq=%1% der=%2%").arg(l).arg(r));
}
