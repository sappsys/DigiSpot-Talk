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

#ifndef SERIALMODEM_H
#define SERIALMODEM_H

#include <QObject>
#include <QMap>
#ifndef Q_OS_ANDROID
#include <QSerialPort>
#else
#include "androidserialport.h"
#endif
#include <QList>
#include <QQueue>
#include <QTimer>

class SerialModem : public QObject
{
	Q_OBJECT
public:
	SerialModem(QString);
	~SerialModem();
	void set_mode(QString);
	void set_modem_flags(bool, bool, bool, bool, bool);
	void set_modem_params(uint32_t, uint32_t, uint32_t, uint32_t, float, float, uint32_t, float, float, float, float, float, float, float, float);
	static QMap<QString, QString>  discover_devices();
	void connect_to_serial(QString);
	QString get_mmdvm_version(){ return m_version; }
	void write(QByteArray);
private slots:
	void process_serial();
	void receive_serial(QByteArray);
    void config_modem();
	void process_modem();
	void set_freq();
	void set_config();
	void set_mode(uint8_t);
private:
#ifndef Q_OS_ANDROID
	QSerialPort *m_serial = nullptr;
#else
	AndroidSerialPort *m_serial = nullptr;
#endif
	bool owns_port() const;
	void raw_write(const QByteArray &);
	QString m_version;
	uint8_t m_protocol = 0;
	uint32_t m_baudrate = 115200U;
	QTimer *m_modemtimer = nullptr;
	uint8_t packet_size = 0;
	QQueue<char> m_serialdata;
	// While SET_FREQ/SET_CONFIG are being sent (100 ms apart), other writes are
	// held back so the modem sees them in the same order as before.
	bool m_configPending = false;
	quint32 m_configGen = 0;
	QList<QByteArray> m_pendingWrites;
	// Defaults below follow MMDVMHost's Conf.cpp so a field that is never set
	// is not sent to the modem as uninitialised memory.
	uint32_t m_rxfreq = 0U;
	uint32_t m_txfreq = 0U;
	uint32_t m_dmrColorCode = 1U;
	bool m_ysfLoDev = false;
	uint32_t m_ysfTXHang = 4U;
	uint32_t m_p25TXHang = 5U;
	uint32_t m_nxdnTXHang = 5U;
	uint32_t m_m17TXHang = 5U;
	bool m_duplex = false;
	bool m_rxInvert = false;
	bool m_txInvert = false;
	bool m_pttInvert = false;
	uint32_t m_txDelay = 100U;
	uint32_t m_dmrDelay = 0U;
	float m_rxLevel = 50.0F;
	float m_rfLevel = 100.0F;
	float m_cwIdTXLevel = 50.0F;
	float m_dstarTXLevel = 50.0F;
	float m_dmrTXLevel = 50.0F;
	float m_ysfTXLevel = 50.0F;
	float m_p25TXLevel = 50.0F;
	float m_nxdnTXLevel = 50.0F;
	float m_pocsagTXLevel = 50.0F;
	float m_m17TXLevel = 50.0F;
	float m_fmTXLevel = 50.0F;
	float m_ax25TXLevel = 50.0F;
	int   m_ax25RXTwist = 6;
	uint32_t m_ax25TXDelay = 300U;
	uint32_t m_ax25SlotTime = 30U;
	uint32_t m_ax25PPersist = 128U;
	bool m_debug = false;
	bool m_useCOSAsLockout = false;
	bool m_dstarEnabled = false;
	bool m_dmrEnabled = false;
	bool m_ysfEnabled = false;
	bool m_p25Enabled = false;
	bool m_nxdnEnabled = false;
	bool m_pocsagEnabled = false;
	bool m_ax25Enabled = false;
	bool m_m17Enabled = false;
	bool m_fmEnabled = false;
	int m_rxDCOffset = 0;
	int m_txDCOffset = 0;
signals:
	void data_ready();
	void modem_data_ready(QByteArray);
	void connected(bool);
    void modem_ready();
};

#endif // SERIALMODEM_H
