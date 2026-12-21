/*
	Copyright (C) 2019-2021 Doug McLain

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include <QThread>
#include <QTimer>
#include <QDebug>
#include <QtMath>
#ifndef Q_OS_ANDROID
#include <QSerialPortInfo>
#endif
#ifdef Q_OS_WIN
#include "winportname.h"
#endif
#include <QHash>
#include <QRegularExpression>
#include <algorithm>
#include "serialambe.h"

#ifdef Q_OS_ANDROID
#include <QIODevice>
namespace QSerialPort {
enum DataBits { Data8 = 8 };
enum StopBits { OneStop = 1 };
enum Parity { NoParity = 0 };
enum FlowControl { HardwareControl = 1 };
}
#endif

#define ENDLINE "\n"

//#define DEBUG

#define AMBE3000_START_BYTE		0x61
#define AMBE3000_TYPE_CONFIG	0x00
#define AMBE3000_TYPE_CHANNEL	0x01
#define AMBE3000_TYPE_SPEECH	0x02
#define AMBE3000_PKT_RATEP		0x0a
#define AMBE3000_PKT_INIT		0x0b
#define AMBE3000_PKT_RATEP		0x0a
#define AMBE3000_PKT_PRODID		0x30
#define AMBE3000_PKT_VERSTRING	0x31
#define AMBE3000_PKT_READY		0x39
#define AMBE3000_PKT_RESET		0x33
#define AMBE3000_PKT_PARITYMODE	0x3f

const uint8_t AMBEP251_4400_2800[17] = {AMBE3000_START_BYTE, 0x00, 0x0d, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_RATEP, 0x05U, 0x58U, 0x08U, 0x6BU, 0x10U, 0x30U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U, 0x90U};		//DVSI P25 USB Dongle FEC
const uint8_t AMBE2000_2400_1200[17] = {AMBE3000_START_BYTE, 0x00, 0x0d, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_RATEP, 0x01U, 0x30U, 0x07U, 0x63U, 0x40U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x48U};
const uint8_t AMBE3000_2450_1150[17] = {AMBE3000_START_BYTE, 0x00, 0x0d, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_RATEP, 0x04U, 0x31U, 0x07U, 0x54U, 0x24U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x6fU, 0x48U};
const uint8_t AMBE3000_2450_0000[17] = {AMBE3000_START_BYTE, 0x00, 0x0d, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_RATEP, 0x04U, 0x31U, 0x07U, 0x54U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x70U, 0x31U};
const uint8_t AMBE3000_PARITY_DISABLE[8] = {AMBE3000_START_BYTE, 0x00, 0x04, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_PARITYMODE, 0x00, 0x2f, 0x14};
const uint8_t AMBE3000_PRODID[5] = {AMBE3000_START_BYTE, 0x00, 0x01, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_PRODID};
const uint8_t AMBE3000_VERSION[5] = {AMBE3000_START_BYTE, 0x00, 0x01, AMBE3000_TYPE_CONFIG, AMBE3000_PKT_VERSTRING};

//const uint8_t AMBE2020[48] = {0x13, 0xec, 0x00, 0x00, 0x10, 0x30, 0x00, 0x01, 0x00, 0x00, 0x42, 0x30, 0x00, 0x48, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
//const uint8_t AMBE2020[4] = {0x04, 0x20, 0x01, 0x00};
const uint8_t AMBE2020[5] = {0x05, 0x00, 0x18, 0x00, 0x01};

// DV Dongle (AMBE2020) framing. Each packet starts with a 2-byte little-endian
// header: low 13 bits = total length, top 3 bits = type.
#define DVD_AMBE_HDR0	0x32	// 50-byte AMBE packet, AMBE bits at offset 24
#define DVD_AMBE_HDR1	0xa0
#define DVD_AMBE_LEN	50
#define DVD_AMBE_OFFSET	24
#define DVD_PCM_HDR0	0x42	// 322-byte PCM packet, 160 little-endian samples
#define DVD_PCM_HDR1	0x81
#define DVD_PCM_LEN		322

#ifndef Q_OS_ANDROID
// AMBE3000 sticks are sold with different UART speeds, and some do not wire up CTS (with
// hardware flow control the port then never sends). Tried in order until the chip answers.
struct AmbeProbe { qint32 baud; bool hwFlow; };
static const AmbeProbe AMBE_PROBES[] = {
	{460800, true}, {460800, false}, {230400, true}, {230400, false}, {921600, true}, {921600, false}
};
static const int AMBE_PROBE_COUNT = sizeof(AMBE_PROBES) / sizeof(AMBE_PROBES[0]);
#endif

static inline int16_t clamp_pcm(qreal v)
{
	if(v > 32767.0) return 32767;
	if(v < -32768.0) return -32768;
	return static_cast<int16_t>(v);
}

SerialAMBE::SerialAMBE(QString protocol) :
	m_protocol(protocol),
	m_decode_gain(1.0)
{
}

SerialAMBE::~SerialAMBE()
{
	if(!m_serial){
		return;
	}
#ifdef Q_OS_ANDROID
	// The Android port is a shared singleton: only close it if we still own it.
	if(AndroidSerialPort::GetInstance().isOwner(this)){
		m_serial->close();
		AndroidSerialPort::GetInstance().release(this);
	}
#else
	m_serial->close();	// QSerialPort is our child and is deleted with us
#endif
}

bool SerialAMBE::owns_port() const
{
	if(!m_serial){
		return false;
	}
#ifdef Q_OS_ANDROID
	return AndroidSerialPort::GetInstance().isOwner(this);
#else
	return true;
#endif
}

void SerialAMBE::write_packet(const uint8_t *p, int len)
{
	if(!owns_port()){
		return;
	}
	m_serial->write(reinterpret_cast<char *>(const_cast<uint8_t *>(p)), len);
}

static bool is_generic_name(const QString &name)
{
	static const QRegularExpression re(QStringLiteral(
		"^(|null|usb[ -]?serial.*|usb (uart|device)|ft23\\w+.*|usb.*uart.*|cp21\\d\\d.*|silicon labs cp21.*|ch34\\d.*|usb[\\d.]*-ser.*|communications port)$"),
		QRegularExpression::CaseInsensitiveOption);
	return re.match(name).hasMatch();
}

#ifndef Q_OS_ANDROID
// The product name stored in the stick, which on Windows is not what the port list shows.
static QString product_name(const QSerialPortInfo &info)
{
#ifdef Q_OS_WIN
	const QString own = QString::fromStdWString(win_usb_product_name(info.portName().toStdWString())).trimmed();
	if(!own.isEmpty()){
		return own;
	}
#endif
	return info.description().trimmed();
}
#endif

QList<SerialDevice> SerialAMBE::discover_devices()
{
	QList<SerialDevice> devices;
#ifndef Q_OS_ANDROID
	// This runs every few seconds, so ask for the name only when a device is new.
	static QHash<QString, QString> names;
	QHash<QString, QString> seen;
	for(const QSerialPortInfo &info : QSerialPortInfo::availablePorts()){
		SerialDevice d;
#ifdef Q_OS_WIN
		d.port = info.portName();
#else
		d.port = info.systemLocation();
#endif
		d.id = QString("%1:%2:%3").arg(info.vendorIdentifier(), 4, 16, QChar('0'))
			.arg(info.productIdentifier(), 4, 16, QChar('0'))
			.arg(info.serialNumber().isEmpty() ? d.port : info.serialNumber());
		const QString key = d.port + '|' + d.id;
		d.name = names.contains(key) ? names.value(key) : product_name(info);
		seen.insert(key, d.name);
		d.generic = is_generic_name(d.name);
		if(d.name.isEmpty()){
			d.name = "Serial port";
		}
		devices.append(d);
	}
	names = seen;
	std::sort(devices.begin(), devices.end(), [](const SerialDevice &a, const SerialDevice &b){ return a.port < b.port; });
#else
	for(const QString &i : AndroidSerialPort::GetInstance().discover_devices()){	// "product name:device path"
		SerialDevice d;
		d.port = i.section(':', -1);
		d.name = i.section(':', 0, -2).trimmed();
		d.id = d.name;	// the path changes each time the stick is plugged in
		d.generic = is_generic_name(d.name);
		if(d.name.isEmpty() || (d.name == "null")){
			d.name = "USB serial device";
		}
		devices.append(d);
	}
#endif
	return devices;
}

void SerialAMBE::connect_to_serial(QString p)
{
	const QString blankString = "N/A";
	int br = 460800;

	if((m_protocol != "P25") && (m_protocol != "M17") && (p != "")){
#ifndef Q_OS_ANDROID
		if(!m_serial){
			m_serial = new QSerialPort(this);
		}
		m_serial->setPortName(p);	// before QSerialPortInfo, which looks the port up by name
		QSerialPortInfo info(*m_serial);
		QString out = "Port: " + info.portName() + ENDLINE
			+ "Location: " + info.systemLocation() + ENDLINE
			+ "Description: " + (!info.description().isEmpty() ? info.description() : blankString) + ENDLINE
			+ "Manufacturer: " + (!info.manufacturer().isEmpty() ? info.manufacturer() : blankString) + ENDLINE
			+ "Serial number: " + (!info.serialNumber().isEmpty() ? info.serialNumber() : blankString) + ENDLINE
			+ "Vendor Identifier: " + (info.hasVendorIdentifier() ? QByteArray::number(info.vendorIdentifier(), 16) : blankString) + ENDLINE
			+ "Product Identifier: " + (info.hasProductIdentifier() ? QByteArray::number(info.productIdentifier(), 16) : blankString) + ENDLINE;
		fprintf(stderr, "%s", out.toStdString().c_str());fflush(stderr);
		m_description = product_name(info);

		if(m_description == "DV Dongle"){
			br = 230400;
		}

#else
		m_serial = &AndroidSerialPort::GetInstance();
		if(!AndroidSerialPort::GetInstance().isOwner(nullptr) && !AndroidSerialPort::GetInstance().isOwner(this)){
			qDebug() << "SerialAMBE: USB serial port was in use by another device; taking it over";
		}
		AndroidSerialPort::GetInstance().claim(this);
        connect(m_serial, SIGNAL(device_ready()), this, SLOT(config_ambe()));
        //connect(m_serial, SIGNAL(device_denied()), this, SLOT(config_ambe()));
		m_serial->setPortName(p);
#endif
		m_serial->setBaudRate(br);
		m_serial->setDataBits(QSerialPort::Data8);
		m_serial->setStopBits(QSerialPort::OneStop);
		m_serial->setParity(QSerialPort::NoParity);

		if (m_serial->open(QIODevice::ReadWrite)) {
#ifndef Q_OS_ANDROID
			connect(m_serial, &QSerialPort::readyRead, this, &SerialAMBE::process_serial);
			connect(m_serial, &QSerialPort::errorOccurred, this, &SerialAMBE::handle_port_error);
			m_probe = 0;
            config_ambe();
#else
			connect(m_serial, SIGNAL(data_received(QByteArray)), this, SLOT(receive_serial(QByteArray)));
#endif
		}
		else{
#ifdef Q_OS_ANDROID
			qWarning() << "SerialAMBE: failed to open the USB device";
#else
			qWarning() << "SerialAMBE: failed to open" << p << m_serial->errorString();
			const QString port = info.portName().isEmpty() ? p : info.portName();
			if(m_serial->error() == QSerialPort::PermissionError){
				emit failed(tr("%1 is in use by another program").arg(port));
			}
			else{
				emit failed(tr("%1 could not be opened (%2)").arg(port, m_serial->errorString()));
			}
#endif
		}
	}
}

#ifndef Q_OS_ANDROID
void SerialAMBE::handle_port_error(QSerialPort::SerialPortError e)
{
	// Other errors are harmless here (e.g. setting RTS by hand under hardware flow control).
	if(e == QSerialPort::ResourceError){
		++m_configGen;	// stop any config run
		emit failed(tr("the device was unplugged or stopped responding"));
	}
}
#endif

void SerialAMBE::config_ambe()
{
	if(!owns_port()){
		return;
	}
	// A new config run (e.g. device_ready fired again) cancels any run still in progress.
	const quint32 gen = ++m_configGen;
	m_serialdata.clear();

	if(m_description == "DV Dongle"){
		config_ambe_rate(gen);
		return;
	}

	// Same byte order and 100 ms gaps as before, but driven by timers instead of
	// QThread::msleep so the mode thread keeps running while the chip answers.
#ifndef Q_OS_ANDROID
	const AmbeProbe probe = AMBE_PROBES[m_probe];
	m_answered = false;
	m_serial->clear();	// drop bytes stuck behind the previous speed or flow control
	m_serial->setBaudRate(probe.baud);
	m_serial->setFlowControl(probe.hwFlow ? QSerialPort::HardwareControl : QSerialPort::NoFlowControl);
	m_serial->setDataTerminalReady(true);	// Linux raises DTR on open, Windows does not
	if(!probe.hwFlow){
		m_serial->setRequestToSend(true);
	}
#else
	m_serial->setFlowControl(QSerialPort::HardwareControl);
	m_serial->setRequestToSend(true);
#endif
	write_packet(AMBE3000_PARITY_DISABLE, sizeof(AMBE3000_PARITY_DISABLE));
	QTimer::singleShot(100, this, [this, gen]() {
		if(gen != m_configGen) return;
		write_packet(AMBE3000_PRODID, sizeof(AMBE3000_PRODID));
		QTimer::singleShot(100, this, [this, gen]() {
			if(gen != m_configGen) return;
			write_packet(AMBE3000_VERSION, sizeof(AMBE3000_VERSION));
			QTimer::singleShot(100, this, [this, gen]() {
				if(gen != m_configGen) return;
#ifndef Q_OS_ANDROID
				if(!m_answered){
					if(++m_probe < AMBE_PROBE_COUNT){
						config_ambe();
					}
					else{
						emit failed(tr("no AMBE3000 chip answered on this port"));
					}
					return;
				}
#endif
				config_ambe_rate(gen);
			});
		});
	});
}

void SerialAMBE::config_ambe_rate(quint32 gen)
{
	if((gen != m_configGen) || !owns_port()){
		return;
	}
    QByteArray a;
    a.clear();

    if(m_protocol == "DMR"){
        a.append(reinterpret_cast<const char*>(AMBE3000_2450_1150), sizeof(AMBE3000_2450_1150));
        packet_size = 9;
    }
    else if( (m_protocol == "YSF") || (m_protocol == "NXDN") ){
        a.append(reinterpret_cast<const char*>(AMBE3000_2450_0000), sizeof(AMBE3000_2450_0000));
        packet_size = 7;
    }
    else if(m_protocol == "P25"){
        a.append(reinterpret_cast<const char*>(AMBEP251_4400_2800), sizeof(AMBEP251_4400_2800));
    }
    else if(m_description != "DV Dongle"){ //D-Star with AMBE3000
        a.append(reinterpret_cast<const char*>(AMBE2000_2400_1200), sizeof(AMBE2000_2400_1200));
        packet_size = 9;
    }
    else{
        a.append(reinterpret_cast<const char*>(AMBE2020), sizeof(AMBE2020));
        packet_size = 9;
    }
    m_serial->write(a);
#ifdef DEBUG
    fprintf(stderr, "SENDHW %d:%d:", a.size(), m_serialdata.size());
    for(int i = 0; i < a.size(); ++i){
        fprintf(stderr, "%02x ", (unsigned char)a.data()[i]);
    }
    fprintf(stderr, "\n");
    fflush(stderr);
#endif
    emit ambedev_ready();
}

void SerialAMBE::receive_serial(QByteArray d)
{
#ifdef Q_OS_ANDROID
	if(!AndroidSerialPort::GetInstance().isOwner(this)){
		return;	// bytes belong to the modem that now owns the port
	}
#endif
	for(int i = 0; i < d.size(); i++){
		m_serialdata.append(d[i]);
	}

	if(m_description == "DV Dongle"){
		process_serial_2020();
	}
	else{
		process_serial_3000();
	}
}

void SerialAMBE::process_serial()
{
	if(!m_serial){
		return;
	}
	QByteArray d = m_serial->readAll();
	for(int i = 0; i < d.size(); i++){
		m_serialdata.append(d[i]);
	}
#ifdef DEBUG
	fprintf(stderr, "AMBEHW %d:%d:", d.size(), m_serialdata.size());
	for(int i = 0; i < d.size(); ++i){
		fprintf(stderr, "%02x ", (unsigned char)d.data()[i]);
	}
	fprintf(stderr, "\n");
	fflush(stderr);
#endif

	if(m_description == "DV Dongle"){
		process_serial_2020();
	}
	else{
		process_serial_3000();
	}
}

void SerialAMBE::decode(uint8_t *ambe)
{
	m_2020tx = false;
	if(m_description == "DV Dongle"){
		decode_2020(ambe);
	}
	else{
		decode_3000(ambe);
	}
}

void SerialAMBE::encode(int16_t *audio)
{
	m_2020tx = true;
	if(m_description == "DV Dongle"){
		encode_2020(audio);
		return;
	}
	encode_3000(audio);
}

void SerialAMBE::encode_3000(int16_t *audio)
{
	uint8_t packet[327] = {AMBE3000_START_BYTE, 0x01, 0x43, AMBE3000_TYPE_SPEECH, 0x40, 0x00, 0xa0};
	for(int i = 0; i < 160; ++i){
		packet [(i*2)+7] = (audio[i] >> 8) & 0xff;
		packet [(i*2)+8] = audio[i] & 0xff;
	}
	write_packet(packet, 327);
#ifdef DEBUG
			fprintf(stderr, "SENDHW: ");
			for(int i = 0; i < 326; ++i){
				fprintf(stderr, "%02x ", packet[i]);
			}
			fprintf(stderr, "\n");
			fflush(stderr);
#endif
}

void SerialAMBE::decode_2020(uint8_t *ambe)
{
	uint8_t packet[50] = {0x32, 0xa0, 0xec, 0x13, 0x00, 0x00, 0x30, 0x10, 0x01, 0x00, 0x00, 0x00, 0x30, 0x42, 0x48, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	uint8_t pcm[322];
	memset(pcm, 0, 322);
	pcm[0] = DVD_PCM_HDR0;
	pcm[1] = DVD_PCM_HDR1;
	memcpy(packet+DVD_AMBE_OFFSET, ambe, packet_size);
	write_packet(packet, 50);
	write_packet(pcm, 322);
}

void SerialAMBE::encode_2020(int16_t *audio)
{
	// Lockstep with decode_2020: an AMBE packet with empty bits plus a PCM
	// packet of 160 little-endian samples. The dongle answers with the AMBE
	// encoding of the PCM (and a PCM decode of the empty AMBE, which we drop).
	uint8_t packet[50] = {0x32, 0xa0, 0xec, 0x13, 0x00, 0x00, 0x30, 0x10, 0x01, 0x00, 0x00, 0x00, 0x30, 0x42, 0x48, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	uint8_t pcm[DVD_PCM_LEN];
	pcm[0] = DVD_PCM_HDR0;
	pcm[1] = DVD_PCM_HDR1;
	for(int i = 0; i < 160; ++i){
		pcm[2 + (i*2)] = audio[i] & 0xff;
		pcm[3 + (i*2)] = (audio[i] >> 8) & 0xff;
	}
	write_packet(packet, 50);
	write_packet(pcm, DVD_PCM_LEN);
}

void SerialAMBE::decode_3000(uint8_t *ambe)
{
	uint8_t packet[15] = {AMBE3000_START_BYTE, 0x00, 0x0b, AMBE3000_TYPE_CHANNEL, 0x01, 0x48};
	if( packet_size == 7 ){
		packet[2] = 0x09;
		packet[5] = 0x31;
	}
	memcpy(packet+6, ambe, packet_size);

	write_packet(packet, (6 + packet_size));
}

static bool dvd_is_ambe(const QQueue<char> &q, int at)
{
	return (q.size() >= at + 2) && ((uint8_t)q[at] == DVD_AMBE_HDR0) && ((uint8_t)q[at+1] == DVD_AMBE_HDR1);
}

static bool dvd_is_pcm(const QQueue<char> &q, int at)
{
	return (q.size() >= at + 2) && ((uint8_t)q[at] == DVD_PCM_HDR0) && ((uint8_t)q[at+1] == DVD_PCM_HDR1);
}

void SerialAMBE::process_serial_2020()
{
	// Resync: drop bytes until the queue starts with a known packet header.
	while(m_serialdata.size() >= 2 && !dvd_is_ambe(m_serialdata, 0) && !dvd_is_pcm(m_serialdata, 0)){
		m_serialdata.dequeue();
	}
	if(m_2020tx){
		// TX: the AMBE output is what the mode wants (get_ambe skips PCM).
		int at = 0;
		while(dvd_is_pcm(m_serialdata, at) && (m_serialdata.size() >= at + DVD_PCM_LEN)){
			at += DVD_PCM_LEN;
		}
		if(dvd_is_ambe(m_serialdata, at) && (m_serialdata.size() >= at + DVD_AMBE_LEN)){
			emit data_ready();
		}
	}
	// RX: get_audio() is polled by the mode and drops the AMBE half itself.
}

bool SerialAMBE::get_ambe_2020(uint8_t *ambe)
{
	// Drop decoded PCM (from the empty AMBE we sent) ahead of the AMBE result.
	while(dvd_is_pcm(m_serialdata, 0) && (m_serialdata.size() >= DVD_PCM_LEN)){
		for(int i = 0; i < DVD_PCM_LEN; ++i) m_serialdata.dequeue();
	}
	if(!dvd_is_ambe(m_serialdata, 0) || (m_serialdata.size() < DVD_AMBE_LEN)){
		return false;
	}
	for(int i = 0; i < DVD_AMBE_LEN; ++i){
		const char c = m_serialdata.dequeue();
		if((i >= DVD_AMBE_OFFSET) && (i < DVD_AMBE_OFFSET + packet_size)){
			ambe[i - DVD_AMBE_OFFSET] = (uint8_t)c;
		}
	}
	return true;
}

bool SerialAMBE::get_audio_2020(int16_t *audio)
{
	// Drop the AMBE encoding of the silence we sent alongside each decode.
	while(dvd_is_ambe(m_serialdata, 0) && (m_serialdata.size() >= DVD_AMBE_LEN)){
		for(int i = 0; i < DVD_AMBE_LEN; ++i) m_serialdata.dequeue();
	}
	if(!dvd_is_pcm(m_serialdata, 0) || (m_serialdata.size() < DVD_PCM_LEN)){
		return false;
	}
	m_serialdata.dequeue();
	m_serialdata.dequeue();
	for(int i = 0; i < 160; ++i){
		const uint8_t lo = (uint8_t)m_serialdata.dequeue();
		const uint8_t hi = (uint8_t)m_serialdata.dequeue();
		const int16_t s = (int16_t)((hi << 8) | lo);
		audio[i] = clamp_pcm((qreal)s * m_decode_gain);
	}
	return true;
}

void SerialAMBE::process_serial_3000()
{
	// Every AMBE3000 packet starts with 0x61: drop anything else at the front.
	while(!m_serialdata.isEmpty() && ((uint8_t)m_serialdata[0] != AMBE3000_START_BYTE)){
		m_serialdata.dequeue();
	}

	// Config replies: 0x61, 16-bit big-endian payload length, type 0x00, then payload.
	while( (m_serialdata.size() >= 4) &&
		   ((uint8_t)m_serialdata[0] == AMBE3000_START_BYTE) &&
		   (m_serialdata[3] == AMBE3000_TYPE_CONFIG)
		)
	{
		const int len = ((uint8_t)m_serialdata[1] << 8) | (uint8_t)m_serialdata[2];
		if(m_serialdata.size() < len + 4){
			break;	// wait for the rest of the packet
		}

		if(len >= 1){
#ifndef Q_OS_ANDROID
			const uint8_t field = (uint8_t)m_serialdata[4];
			if((field == AMBE3000_PKT_PARITYMODE) || (field == AMBE3000_PKT_PRODID) || (field == AMBE3000_PKT_VERSTRING)){
				m_answered = true;
			}
#endif
			switch((uint8_t)m_serialdata[4]){
			case AMBE3000_PKT_PARITYMODE:
				if((len >= 2) && !m_serialdata[5]){
					qDebug() << "AMBE3000 Parity disabled";
				}
				else{
					qDebug() << "ERROR: AMBE3000 Parity not disabled";
				}
				break;
			case AMBE3000_PKT_PRODID:
				m_ambeprodid.clear();
				for(int i = 0; i < (len - 2); ++i){
					m_ambeprodid.append(m_serialdata[5+i]);
				}
				qDebug() << "PRODID == " << m_ambeprodid;
				break;
			case AMBE3000_PKT_VERSTRING:
				m_ambeverstring.clear();
				for(int i = 0; i < (len - 2); ++i){
					m_ambeverstring.append(m_serialdata[5+i]);
				}
				qDebug() << "VERSTRING == " << m_ambeverstring;
				break;
			case AMBE3000_PKT_RATEP:
				if((len >= 2) && !m_serialdata[5]){
					qDebug() << "AMBE3000 Rate set";
					emit connected(true);
				}
				else{
					qDebug() << "ERROR: AMBE3000 Rate not set";
					emit connected(false);
				}
				break;
			default:
				break;
			}
		}

		for(int i = 0; i < len + 4; ++i){
			m_serialdata.dequeue();
		}
		while(!m_serialdata.isEmpty() && ((uint8_t)m_serialdata[0] != AMBE3000_START_BYTE)){
			m_serialdata.dequeue();
		}
	}

	if( (m_serialdata.size() >= (6 + packet_size)) &&
		((uint8_t)m_serialdata[0] == AMBE3000_START_BYTE) &&
		(m_serialdata[3] == AMBE3000_TYPE_CHANNEL)
		)
	{
		emit data_ready();
	}
}

bool SerialAMBE::get_ambe(uint8_t *ambe)
{
	if(m_description == "DV Dongle"){
		return get_ambe_2020(ambe);
	}

	bool r = false;
	if(m_serialdata.isEmpty()){
		return r;
	}

	if( (m_serialdata.size() > 3) &&
		((uint8_t)m_serialdata[0] == AMBE3000_START_BYTE) &&
		(m_serialdata[3] != AMBE3000_TYPE_CHANNEL)
		)
	{
		do {
			m_serialdata.dequeue();
		}
		while(m_serialdata.size() && ((uint8_t)m_serialdata[0] != AMBE3000_START_BYTE));
	}

	if( (m_serialdata.size() >= (6 + packet_size)) &&
		((uint8_t)m_serialdata[0] == AMBE3000_START_BYTE) &&
		(m_serialdata[3] == AMBE3000_TYPE_CHANNEL)
		)
	{
		for(int i = 0; i < 6; ++i){
			m_serialdata.dequeue();
		}
		for(int i = 0; i < packet_size; i++){
			ambe[i] = m_serialdata.dequeue();
		}
		r = true;
	}
	return r;
}

bool SerialAMBE::get_audio(int16_t *audio)
{
	if(m_description == "DV Dongle"){
		return get_audio_2020(audio);
	}

	bool r = false;
	if(m_serialdata.isEmpty()){
		return r;
	}
	uint8_t header[] = {AMBE3000_START_BYTE, 0x01, 0x42, AMBE3000_TYPE_SPEECH, 0x00, 0xA0};

	if(m_serialdata.size() >= 326){
		if ( ((uint8_t)m_serialdata[0] == header[0]) &&
			 ((uint8_t)m_serialdata[1] == header[1]) &&
			 ((uint8_t)m_serialdata[2] == header[2]) &&
			 ((uint8_t)m_serialdata[3] == header[3]) &&
			 ((uint8_t)m_serialdata[4] == header[4]) &&
			 ((uint8_t)m_serialdata[5] == header[5])){
			for(int i = 0; i < 6; ++i){
				m_serialdata.dequeue();
			}
			for(int i = 0; i < 160; i++){
				// Samples arrive big-endian. Dequeue into named temporaries: the two
				// operands of | are unsequenced, so the old one-liner could swap bytes.
				const uint8_t hi = (uint8_t)m_serialdata.dequeue();
				const uint8_t lo = (uint8_t)m_serialdata.dequeue();
				const int16_t s = (int16_t)((hi << 8) | lo);
				audio[i] = clamp_pcm((qreal)s * m_decode_gain);
			}
			r = true;
		}
		else{
			while( (m_serialdata.size() > 5) && (
				((uint8_t)m_serialdata[0] != header[0]) ||
				((uint8_t)m_serialdata[1] != header[1]) ||
				((uint8_t)m_serialdata[2] != header[2]) ||
				((uint8_t)m_serialdata[3] != header[3]) ||
				((uint8_t)m_serialdata[4] != header[4]) ||
				((uint8_t)m_serialdata[5] != header[5]))){
					m_serialdata.dequeue();
			}
		}
	}
	return r;
}

void SerialAMBE::clear_queue()
{
	m_serialdata.clear();
}
