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

#ifndef SERIALAMBE_H
#define SERIALAMBE_H

#include <QObject>
#include <QMap>
#ifndef Q_OS_ANDROID
#include <QSerialPort>
#else
#include "androidserialport.h"
#endif
#include <QQueue>

// A USB serial device the user can pick as vocoder or modem.
struct SerialDevice
{
	QString port;	// what the port is opened with, e.g. "COM5"
	QString name;	// e.g. "ThumbDV"
	QString id;	// stays the same when the stick moves to another port
	bool generic = false;	// the name says nothing about the device ("USB Serial Port")
	bool operator==(const SerialDevice &o) const { return port == o.port && name == o.name && id == o.id; }
};

class SerialAMBE : public QObject
{
	Q_OBJECT
public:
	SerialAMBE(QString);
	~SerialAMBE();
	static QList<SerialDevice> discover_devices();
	void connect_to_serial(QString);
	QString get_ambe_description(){ return m_description; }
	QString get_ambe_prodid(){ return m_ambeprodid; }
	QString get_ambe_verstring(){ return m_ambeverstring; }
	bool get_audio(int16_t *);
	bool get_ambe(uint8_t *ambe);
	void decode(uint8_t *);
	void encode(int16_t *);
	void clear_queue();//{ m_serialdata.clear(); }
	void set_decode_gain(qreal g){ m_decode_gain = g; }
private slots:
	void process_serial();
	void receive_serial(QByteArray);
    void config_ambe();
private:
#ifndef Q_OS_ANDROID
	QSerialPort *m_serial = nullptr;
#else
	AndroidSerialPort *m_serial = nullptr;
#endif
	QString m_description;
	QString m_manufacturer;
	QString m_serialnum;
	QString m_protocol;
	QString m_ambeverstring;
	QString m_ambeprodid;
	uint8_t packet_size = 9;
	qreal m_decode_gain;
	QQueue<char> m_serialdata;
	void decode_2020(uint8_t *);
	void encode_2020(int16_t *);
	void decode_3000(uint8_t *);
	void encode_3000(int16_t *);
	void process_serial_2020();
	void process_serial_3000();
	void config_ambe_rate(quint32 gen);
#ifndef Q_OS_ANDROID
	void handle_port_error(QSerialPort::SerialPortError e);
	int m_probe = 0;		// index into the speed / flow control combinations
	bool m_answered = false;	// the chip replied to a config packet
#endif
	void write_packet(const uint8_t *, int);
	bool owns_port() const;
	bool get_ambe_2020(uint8_t *ambe);
	bool get_audio_2020(int16_t *audio);
	// Set by encode(), cleared by decode(): the DV Dongle works in lockstep and
	// returns both an AMBE and a PCM packet per frame, so only the half that
	// matches the current direction is useful.
	bool m_2020tx = false;
	quint32 m_configGen = 0;
signals:
	void connected(bool);
	void data_ready();
    void ambedev_ready();
	// The device could not be opened, never answered, or was unplugged. Text is for the user.
	void failed(QString);
};

#endif // SERIALAMBE_H
