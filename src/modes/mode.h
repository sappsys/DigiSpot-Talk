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

#ifndef MODE_H
#define MODE_H

#include <QObject>
#include <QtNetwork>
#include <atomic>
#ifdef USE_FLITE
#include <flite/flite.h>
#endif
#include "imbe_vocoder/imbe_vocoder_api.h"
#ifdef VOCODER_PLUGIN
#include "vocoder_plugin.h"
#else
#include "mbe/vocoder_plugin_api.h"
#endif
#include "audioengine.h"
#include "serialambe.h"
#include "serialmodem.h"

class Mode : public QObject
{
    Q_OBJECT
public:
    Mode();
    ~Mode();
    void reconnect();
    static Mode* create_mode(QString);
    // Mode-thread only: switch the live audio device without reconnecting.
    void set_audio_device(const QString &device, bool output);
    void init(QString callsign, uint32_t dmrid, uint16_t nxdnid, char module, QString refname, QString host, int port, bool ipv6, QString vocoder, QString modem, QString audioin, QString audioout, bool mdirect);
    void set_modem_flags(bool rxInvert, bool txInvert, bool pttInvert, bool useCOSAsLockout, bool duplex)
    {
        m_rxInvert = rxInvert;
        m_txInvert = txInvert;
        m_pttInvert = pttInvert;
        m_useCOSAsLockout = useCOSAsLockout;
        m_duplex = duplex;
    }
    void set_modem_params(uint32_t baud, uint32_t rxfreq, uint32_t txfreq, uint32_t txDelay, float rxLevel, float rfLevel, uint32_t ysfTXHang, float cwIdTXLevel, float dstarTXLevel, float dmrTXLevel, float ysfTXLevel, float p25TXLevel, float nxdnTXLevel, float pocsagTXLevel, float m17TXLevel)
    {
        m_baud = baud;
        m_rxfreq = rxfreq;
        m_txfreq = txfreq;
        m_txDelay = txDelay;
        m_rxLevel = rxLevel;
        m_rfLevel = rfLevel;
        m_ysfTXHang = ysfTXHang;
        m_cwIdTXLevel = cwIdTXLevel;
        m_dstarTXLevel = dstarTXLevel;
        m_dmrTXLevel = dmrTXLevel;
        m_ysfTXLevel = ysfTXLevel;
        m_p25TXLevel = p25TXLevel;
        m_nxdnTXLevel = nxdnTXLevel;
        m_pocsagTXLevel = pocsagTXLevel;
        m_m17TXLevel = m17TXLevel;
    }
    virtual void set_dmr_params(uint8_t, QString, QString, QString, QString, QString, QString, QString, QString, QString, QString) {}
    virtual void set_iax_params(QString, QString, QString, QString, QString, int) {}
    bool get_hwrx() { return m_hwrx; }
    bool get_hwtx() { return m_hwtx; }
    void set_auto_tx_punch(bool on) { m_autoTxPunch.store(on, std::memory_order_relaxed); }
    bool is_auto_tx_punch() const { return m_autoTxPunch.load(std::memory_order_relaxed); }
    void set_hostname(std::string);
    void set_callsign(std::string);
    struct MODEINFO {
        qint64 ts;
        int status;
        int stream_state;
        QString callsign;
        QString gw;
        QString gw2;
        QString src;
        QString dst;
        QString usertxt;
        QString netmsg;
        uint32_t gwid;
        uint32_t srcid;
        uint32_t dstid;
        uint8_t slot;
        uint8_t cc;
        QString ambedesc;
        QString ambeprodid;
        QString ambeverstr;
        QString mmdvmdesc;
        QString mmdvm;
        QString host;
        QString module;
        QString gps;
        int port;
        bool path;
        char type;
        uint16_t frame_number;
        uint8_t frame_total;
        int count;
        uint32_t streamid;
        bool mode;
        bool sw_vocoder_loaded;
        bool hw_vocoder_loaded;
    } m_modeinfo{};
    enum{
        DISCONNECTED,
        TIMEOUT,
        CLOSED,
        CONNECTING,
        DMR_AUTH,
        DMR_CONF,
        DMR_OPTS,
        CONNECTED_RW,
        CONNECTED_RO
    };
    enum{
        STREAM_NEW,
        STREAMING,
        STREAM_END,
        STREAM_LOST,
        STREAM_IDLE,
        TRANSMITTING,
        TRANSMITTING_MODEM,
        STREAM_UNKNOWN
    };
signals:
    void update(Mode::MODEINFO);
    void update_log(QString);
    void update_output_level(unsigned short);
    void vocoder_problem(QString reason);
public slots:
    virtual void send_disconnect(){}
    virtual void hostname_lookup(QHostInfo){}
    virtual void mmdvm_direct_connect(){}

    void ambe_connect_status(bool);
    void ambe_failed(QString);
    void mmdvm_connect_status(bool);
    void begin_connect();
    void input_src_changed(int id, QString t) { m_ttsid = id; m_ttstext = t; }
    void start_tx();
    void stop_tx();
    void toggle_tx(bool);
    void deleteLater();
    void in_audio_vol_changed(qreal);
    void out_audio_vol_changed(qreal);
    bool load_vocoder_plugin();
    void swrx_state_changed(int s) {m_hwrx = !s && m_ambedev; }
    void swtx_state_changed(int s) {m_hwtx = !s && m_ambedev; }
    void agc_state_changed(int s);
    void mycall_changed(QString mc) { m_txmycall = mc; }
    void urcall_changed(QString uc) { m_txurcall = uc; }
    void rptr1_changed(QString r1) { m_txrptr1 = r1; }
    void rptr2_changed(QString r2) { m_txrptr2 = r2; }
    void usrtxt_changed(QString t) { m_txusrtxt = t; }
    void module_changed(char m) { m_module = m; m_modeinfo.streamid = 0; }
    void dst_changed(QString dst){ m_refname = dst; }
    void host_lookup();
    void debug_changed(bool debug){ m_debug = debug; }
    void link_connect_retry();
protected:
    // --- Link supervision shared by the reflector modes (M17/YSF/REF/XRF/DCS/P25/NXDN) ---
    // True only for datagrams from the reflector we resolved and connected to. Sockets are
    // unconnected, so without this any host on the Internet could inject control/voice frames.
    bool is_from_peer(const QHostAddress &sender, quint16 senderPort) const
    {
        if (m_address.isNull()) {
            return false;
        }
        if ((m_modeinfo.port > 0) && (senderPort != static_cast<quint16>(m_modeinfo.port))) {
            return false;
        }
        return sender.isEqual(m_address, QHostAddress::TolerantConversion);
    }
    // Send the connect/link request and keep resending it every 5 s while still CONNECTING.
    // Gives up (TIMEOUT) after kLinkMaxConnectRetries resends. Call again with a new packet
    // to move to a later login stage; the retry budget restarts.
    void link_start_connect(const QByteArray &packet);
    // Any valid datagram from the peer proves the link is alive.
    void link_rx_ok() { m_link_missed = 0; }
    // Call at the top of each keepalive send. Returns false (and tears the link down) when
    // nothing has been heard from the reflector for ~60 s.
    bool link_ping_tick();
    void link_lost(const QString &why);
    void link_dns_failed();
    void link_stop_retry();
    static const int kLinkRetryIntervalMs = 5000;
    static const int kLinkMaxConnectRetries = 6;
    static const int kLinkSilenceLimitMs = 60000;
    QTimer *m_link_retry_timer = nullptr;
    QByteArray m_link_connect_packet;
    int m_link_retries = 0;
    int m_link_missed = 0;
    // Drop the oldest queued RX codec bytes so network bursts cannot grow latency/memory
    // without bound. maxBytes should hold ~500 ms of codec frames.
    static void cap_queue(QQueue<uint8_t> &q, int maxBytes)
    {
        while (q.size() > maxBytes) {
            q.dequeue();
        }
    }
    QString m_mode;
    QUdpSocket *m_udp = nullptr;
    QHostAddress m_address;
    char m_module;
    uint8_t m_watchdog = 0;
    uint32_t m_dmrid;
    uint16_t m_nxdnid;
    QString m_refname;
    bool m_tx;
    uint16_t m_txcnt;
    uint16_t m_ttscnt;
    uint8_t m_ttsid;
    QString m_ttstext;
    QString m_txmycall;
    QString m_txurcall;
    QString m_txrptr1;
    QString m_txrptr2;
    QString m_txusrtxt;
#ifdef USE_FLITE
    cst_voice *voice_slt;
    cst_voice *voice_kal;
    cst_voice *voice_awb;
    cst_wave *tts_audio;
#endif
    QTimer *m_ping_timer = nullptr;
    QTimer *m_txtimer = nullptr;
    QTimer *m_rxtimer = nullptr;
    AudioEngine *m_audio = nullptr;
    QString m_audioin;
    QString m_audioout;
    bool m_mdirect = false;
    uint32_t m_rxwatchdog = 0;
    uint8_t m_attenuation = 1;
    uint8_t m_rxtimerint = 20;
    uint8_t m_txtimerint = 19;
    qreal m_pendingInVol = 0.5;
    qreal m_pendingOutVol = 1.0;
    bool m_pendingAgc = true;
    QQueue<uint8_t> m_rxcodecq;
    QQueue<uint8_t> m_txcodecq;
    QQueue<uint8_t> m_rxmodemq;

    // RX jitter buffer: prime 3 frames (60 ms) before the first dequeue, then conceal
    // (vocoder lost-frame repeat) for up to 5 consecutive late frames instead of going silent.
    bool m_rxJitterPrimed = false;
    int m_rxJitterPrimeTicks = 0;
    int m_rxConcealRun = 0;
    void rxJitterReset() { m_rxJitterPrimed = false; m_rxJitterPrimeTicks = 0; m_rxConcealRun = 0; }
    // Returns true when a codec frame may be consumed now; false while prebuffering.
    // allowTickPrime=false primes only on queue depth (used where the queue may legitimately
    // stay empty for a whole stream, e.g. YSF wide mode carrying IMBE instead of AMBE).
    bool rxJitterReady(int frameBytes, bool allowTickPrime = true)
    {
        if (!m_rxJitterPrimed) {
            if (m_rxcodecq.size() >= frameBytes * 3 || (allowTickPrime && ++m_rxJitterPrimeTicks >= 4)) {
                m_rxJitterPrimed = true;
            } else {
                return false;
            }
        }
        return m_rxcodecq.size() >= frameBytes;
    }
    // True when the stream is live but no frame arrived in time: caller should conceal one frame.
    bool rxShouldConceal()
    {
        if (!m_rxJitterPrimed || m_modeinfo.stream_state != STREAMING) return false;
        if (m_rxConcealRun >= 5) return false;
        ++m_rxConcealRun;
        return true;
    }
    imbe_vocoder vocoder;
#ifdef VOCODER_PLUGIN
    Vocoder *m_mbevocoder = nullptr;
#else
    VocoderPlugin *m_mbevocoder = nullptr;
#endif
    QString m_vocoder;
    QString m_modemport;
    SerialModem *m_modem = nullptr;
    SerialAMBE *m_ambedev = nullptr;
    bool m_hwrx = false;
    bool m_hwtx = false;
    bool m_ambeReady = false;   // the AMBE device is set up and the network connect has started
    bool m_ipv6 = false;
    std::atomic<bool> m_autoTxPunch { false };

    uint32_t m_baud;
    uint32_t m_rxfreq;
    uint32_t m_txfreq;
    uint32_t m_dmrColorCode;
    bool m_ysfLoDev;
    uint32_t m_ysfTXHang;
    uint32_t m_p25TXHang;
    uint32_t m_nxdnTXHang;
    bool m_duplex;
    bool m_rxInvert;
    bool m_txInvert;
    bool m_pttInvert;
    uint32_t m_txDelay;
    uint32_t m_dmrDelay;
    float m_rxLevel;
    float m_rfLevel;
    float m_cwIdTXLevel;
    float m_dstarTXLevel;
    float m_dmrTXLevel;
    float m_ysfTXLevel;
    float m_p25TXLevel;
    float m_nxdnTXLevel;
    float m_pocsagTXLevel;
    float m_fmTXLevel;
    float m_m17TXLevel;
    bool m_debug;
    bool m_useCOSAsLockout;
    bool m_dstarEnabled;
    bool m_dmrEnabled;
    bool m_ysfEnabled;
    bool m_p25Enabled;
    bool m_nxdnEnabled;
    bool m_pocsagEnabled;
    bool m_fmEnabled;
    int m_rxDCOffset;
    int m_txDCOffset;
};

#endif // MODE_H
