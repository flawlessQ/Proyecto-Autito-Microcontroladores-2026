#pragma once
#include <QMainWindow>
#include <QByteArray>

class QComboBox;
class QPushButton;
class QLabel;
class QLineEdit;
class QSpinBox;
class QSlider;
class QProgressBar;
class QPlainTextEdit;
class QRadioButton;
class QGroupBox;
class QSerialPort;
class QUdpSocket;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onConnectClicked();
    void onRefreshPorts();
    void onSerialReadyRead();
    void onUdpReadyRead();
    void onConnectionTypeChanged();
    void onSpeedPreset(int pct);
    void onMotorSend();

private:
    void setupUi();
    void processFrame(uint8_t cmd, const QByteArray &payload);
    void setConnected(bool connected);
    void sendCmd(uint8_t cmd);
    void sendFrame(const QByteArray &frame);
    void receiveData(const QByteArray &data);
    void log(const QString &msg);
    QString ahora() const;

    // Selector de tipo de conexión
    QRadioButton *m_radioSerial{};
    QRadioButton *m_radioWifi{};

    // Panel Serial
    QWidget     *m_serialGroup{};
    QComboBox   *m_portCombo{};
    QComboBox   *m_baudCombo{};
    QPushButton *m_refreshBtn{};

    // Panel WiFi
    QWidget   *m_wifiGroup{};
    QLineEdit *m_ipEdit{};
    QSpinBox  *m_remotePortSpin{};
    QSpinBox  *m_localPortSpin{};

    // Botón de conexión y estado
    QPushButton *m_connectBtn{};
    QLabel      *m_connStatus{};


    // Motores — control (lo que envía la GUI)
    QGroupBox   *m_motorGroup{};
    QSlider     *m_sliderLeft{};
    QSlider     *m_sliderRight{};
    QLabel      *m_lblSpeedLeft{};
    QLabel      *m_lblSpeedRight{};
    QProgressBar *m_barLeft{};
    QProgressBar *m_barRight{};

    // Velocidad confirmada por el firmware
    QLabel      *m_lblFwLeft{};
    QLabel      *m_lblFwRight{};

    // Sensores
    QLabel      *m_lblDist{};

    // Log
    QPlainTextEdit *m_log{};

    // Backends de comunicación
    QSerialPort *m_serial{};
    QUdpSocket  *m_udpSocket{};
    QByteArray   m_rxBuf;
    bool         m_connected{false};
    QString      m_remoteIp;
    quint16      m_remotePort{0};
};
