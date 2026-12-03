#pragma once

#include <span>
#include <vector>

#include "esphome/core/component.h"
#include "esphome/components/spi/spi.h"

namespace esphome {

// Only a pointer is stored here
namespace voltage_sampler {
class VoltageSampler;
}  // namespace voltage_sampler

namespace cc2500 {
// Command Strobes
static const uint8_t CC2500_SRES = 0x30;  // Reset chip
static const uint8_t CC2500_SFSTXON = 0x31;
static const uint8_t CC2500_SXOFF = 0x32;    // Turn off crystal oscillator.
static const uint8_t CC2500_SCAL = 0x33;     // Calibrate frequency synthesizer and turn it off
static const uint8_t CC2500_SRX = 0x34;      // Enable RX
static const uint8_t CC2500_STX = 0x35;      // Enable TX
static const uint8_t CC2500_SIDLE = 0x36;    // Exit RX / TX, turn off frequency synthesizer
static const uint8_t CC2500_SWOR = 0x38;     // Start automatic RX polling sequence
static const uint8_t CC2500_SPWD = 0x39;     // Enter power down mode
static const uint8_t CC2500_SFRX = 0x3A;     // Flush the RX FIFO buffer
static const uint8_t CC2500_SFTX = 0x3B;     // Flush the TX FIFO buffer
static const uint8_t CC2500_SWORRST = 0x3C;  // Reset real time clock
static const uint8_t CC2500_SNOP = 0x3D;     // No operation

// Configuration Registers
static const uint8_t REG_IOCFG2 = 0x00;    // GDO2 output pin configuration
static const uint8_t REG_IOCFG1 = 0x01;    // GDO1 output pin configuration
static const uint8_t REG_IOCFG0 = 0x02;    // GDO0 output pin configuration
static const uint8_t REG_FIFOTHR = 0x03;   // RX FIFO and TX FIFO thresholds
static const uint8_t REG_SYNC1 = 0x04;     // Sync word, high byte
static const uint8_t REG_SYNC0 = 0x05;     // Sync word, low byte
static const uint8_t REG_PKTLEN = 0x06;    // Packet length
static const uint8_t REG_PKTCTRL1 = 0x07;  // Packet automation control
static const uint8_t REG_PKTCTRL0 = 0x08;  // Packet automation control
static const uint8_t REG_ADDR = 0x09;      // Device address
static const uint8_t REG_CHANNR = 0x0A;    // Channel number
static const uint8_t REG_FSCTRL1 = 0x0B;   // Frequency synthesizer control
static const uint8_t REG_FSCTRL0 = 0x0C;   // Frequency synthesizer control
static const uint8_t REG_FREQ2 = 0x0D;     // Frequency control word, high byte
static const uint8_t REG_FREQ1 = 0x0E;     // Frequency control word, middle byte
static const uint8_t REG_FREQ0 = 0x0F;     // Frequency control word, low byte
static const uint8_t REG_MDMCFG4 = 0x10;   // Modem configuration
static const uint8_t REG_MDMCFG3 = 0x11;   // Modem configuration
static const uint8_t REG_MDMCFG2 = 0x12;   // Modem configuration
static const uint8_t REG_MDMCFG1 = 0x13;   // Modem configuration
static const uint8_t REG_MDMCFG0 = 0x14;   // Modem configuration
static const uint8_t REG_DEVIATN = 0x15;   // Modem deviation setting
static const uint8_t REG_MCSM2 = 0x16;     // Main Radio Control State Machine configuration
static const uint8_t REG_MCSM1 = 0x17;     // Main Radio Control State Machine configuration
static const uint8_t REG_MCSM0 = 0x18;     // Main Radio Control State Machine configuration
static const uint8_t REG_FOCCFG = 0x19;    // Frequency Offset Compensation configuration
static const uint8_t REG_BSCFG = 0x1A;     // Bit Synchronization configuration
static const uint8_t REG_AGCCTRL2 = 0x1B;  // AGC Control
static const uint8_t REG_AGCCTRL1 = 0x1C;  // AGC Control
static const uint8_t REG_AGCCTRL0 = 0x1D;  // AGC Control
static const uint8_t REG_WOREVT1 = 0x1E;   // High byte Event 0 timeout
static const uint8_t REG_WOREVT0 = 0x1F;   // Low byte Event 0 timeout
static const uint8_t REG_WORCTRL = 0x20;   // Wake On Radio control
static const uint8_t REG_FREND1 = 0x21;    // Front end RX configuration
static const uint8_t REG_FREND0 = 0x22;    // Front end TX configuration
static const uint8_t REG_FSCAL3 = 0x23;    // Frequency synthesizer calibration
static const uint8_t REG_FSCAL2 = 0x24;    // Frequency synthesizer calibration
static const uint8_t REG_FSCAL1 = 0x25;    // Frequency synthesizer calibration
static const uint8_t REG_FSCAL0 = 0x26;    // Frequency synthesizer calibration
static const uint8_t REG_RCCTRL1 = 0x27;   // RC oscillator configuration
static const uint8_t REG_RCCTRL0 = 0x28;   // RC oscillator configuration
static const uint8_t REG_FSTEST = 0x29;    // Frequency synthesizer calibration control
static const uint8_t REG_PTEST = 0x2A;     // Production test
static const uint8_t REG_AGCTEST = 0x2B;   // AGC test
static const uint8_t REG_TEST2 = 0x2C;     // Various test settings
static const uint8_t REG_TEST1 = 0x2D;     // Various test settings
static const uint8_t REG_TEST0 = 0x2E;     // Various test settings
// static const uint8_t REG_ = 0x2F;

// Status Registers
static const uint8_t REG_PARTNUM = 0x30;         // CC2500 part number
static const uint8_t REG_VERSION = 0x31;         // Current version number
static const uint8_t VAL_PARTNUM = 0x80;         // Expected PARTNUM (datasheet PARTNUM register)
static const uint8_t VAL_VERSION = 0x03;         // Expected VERSION (datasheet VERSION register)
static const uint8_t REG_FREQEST = 0x32;         // Frequency offset estimate
static const uint8_t REG_LQI = 0x33;             // Demodulator estimate for Link Quality
static const uint8_t REG_RSSI = 0x34;            // Received signal strength indication
static const uint8_t REG_MARCSTATE = 0x35;       // Control state machine state
static const uint8_t REG_WORTIME1 = 0x36;        // High byte of WOR timer
static const uint8_t REG_WORTIME0 = 0x37;        // Low byte of WOR timer
static const uint8_t REG_PKTSTATUS = 0x38;       // Current GDOx status and packet status
static const uint8_t REG_VCO_VC_DAC = 0x39;      // Current setting from PLL calibration module
static const uint8_t REG_TXBYTES = 0x3A;         // Underflow and number of bytes in the TX FIFO
static const uint8_t REG_RXBYTES = 0x3B;         // Overflow and number of bytes in the RX FIFO
static const uint8_t REG_RCCTRL1_STATUS = 0x3C;  // Last RC oscillator calibration result
static const uint8_t REG_RCCTRL2_STATUS = 0x3D;  // Last RC oscillator calibration result

static const uint8_t REG_PATABLE = 0x3E;  // Output Power Programming
static const uint8_t REG_FIFO = 0x3F;

static const uint8_t VAL_IOCFG2_DEFAULT = 0x29;  // CHIP_RDYn
static const uint8_t VAL_IOCFG1_DEFAULT = 0x2E;  // High impedance (3-state)
static const uint8_t VAL_IOCFG0_DEFAULT = 0x3F;
static const uint8_t VAL_IOCFG0_TEMPERATURE = 0x80;
static const uint8_t VAL_FIFOTHR_DEFAULT = 0x07;
static const uint8_t VAL_PKTLEN_DEFAULT = 0xFF;
static const uint8_t VAL_PKTCTRL1_DEFAULT = 0x04;
static const uint8_t VAL_PKTCTRL0_DEFAULT = 0x45;
static const uint8_t VAL_ADDR_DEFAULT = 0x00;
static const uint8_t VAL_FSCTRL1_DEFAULT = 0x0F;
static const uint8_t VAL_FSCTRL0_DEFAULT = 0x00;
static const uint8_t VAL_FREQ1_DEFAULT = 0xC4;
static const uint8_t VAL_FREQ0_DEFAULT = 0xEC;
static const uint8_t VAL_MDMCFG4_DEFAULT = 0x8C;
static const uint8_t VAL_MDMCFG3_DEFAULT = 0x22;
static const uint8_t VAL_MDMCFG2_DEFAULT = 0x02;
static const uint8_t VAL_MDMCFG1_DEFAULT = 0x22;
static const uint8_t VAL_MDMCFG0_DEFAULT = 0xF8;
static const uint8_t VAL_DEVIATN_DEFAULT = 0x47;
// static const uint8_t VAL_DEVIATN  = 0x01;
// static const uint8_t VAL_MCSM2    = 0x07;
// static const uint8_t VAL_MCSM1    = 0x30;
static const uint8_t VAL_MCSM0_DEFAULT = 0x36;
static const uint8_t VAL_MCSM0 = 0x18;  // Automatically calibrate when going from IDLE to RX or TX (or FSTXON)
static const uint8_t VAL_FOCCFG_DEFAULT = 0x36;
static const uint8_t VAL_BSCFG_DEFAULT = 0x6C;

// AGCCTRL2 – AGC Control settings
// Reduces the maximum allowable DVGA gain.
static const uint8_t MAX_DVGA_GAIN_ALL = 0b00000000;  // All gain settings can be used
static const uint8_t MAX_DVGA_GAIN_1 = 0b01000000;    // The highest gain setting can not be used
static const uint8_t MAX_DVGA_GAIN_2 = 0b10000000;    // The 2 highest gain settings can not be used
static const uint8_t MAX_DVGA_GAIN_3 = 0b11000000;    // The 3 highest gain settings can not be used
// Sets the maximum allowable LNA + LNA 2 gain relative to the
// maximum possible gain.
static const uint8_t MAX_LNA_GAIN_MAX_GAIN = 0b00000000;               // Maximum possible LNA + LNA 2 gain
static const uint8_t MAX_LNA_GAIN_2_6DB_BELOW_MAX_GAIN = 0b00001000;   // Approx. 2.6 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_6_1DB_BELOW_MAX_GAIN = 0b00010000;   // Approx. 6.1 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_7_4DB_BELOW_MAX_GAIN = 0b00011000;   // Approx. 7.4 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_9_2DB_BELOW_MAX_GAIN = 0b00100000;   // Approx. 9.2 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_11_5DB_BELOW_MAX_GAIN = 0b00101000;  // Approx. 11.5 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_14_6DB_BELOW_MAX_GAIN = 0b00110000;  // Approx. 14.6 dB below maximum possible gain
static const uint8_t MAX_LNA_GAIN_17_1DB_BELOW_MAX_GAIN = 0b00111000;  // Approx. 17.1 dB below maximum possible gain
// These bits set the target value for the averaged amplitude from
// the digital channel filter (1 LSB = 0 dB).
static const uint8_t MAGN_TARGET_24DB = 0b00000000;
static const uint8_t MAGN_TARGET_27DB = 0b00000001;
static const uint8_t MAGN_TARGET_30DB = 0b00000010;
static const uint8_t MAGN_TARGET_33DB = 0b00000011;
static const uint8_t MAGN_TARGET_36DB = 0b00000100;
static const uint8_t MAGN_TARGET_38DB = 0b00000101;
static const uint8_t MAGN_TARGET_40DB = 0b00000110;
static const uint8_t MAGN_TARGET_42DB = 0b00000111;
// Resets AGCCTRL2 to default settings
static const uint8_t VAL_AGCCTRL2_DEFAULT = 0x03;

static const uint8_t VAL_AGCCTRL1_DEFAULT = 0x40;
static const uint8_t VAL_AGCCTRL0_DEFAULT = 0x91;
// static const uint8_t VAL_WOREVT1  = 0x87;
// static const uint8_t VAL_WOREVT0  = 0x6B;
// static const uint8_t VAL_WORCTRL  = 0xF8;
static const uint8_t VAL_FREND1_DEFAULT = 0x56;
static const uint8_t VAL_FREND0_DEFAULT = 0x10;
static const uint8_t VAL_FSCAL3_DEFAULT = 0xA9;
static const uint8_t VAL_FSCAL2_DEFAULT = 0x0A;
static const uint8_t VAL_FSCAL1_DEFAULT = 0x20;
static const uint8_t VAL_FSCAL0_DEFAULT = 0x0D;
static const uint8_t VAL_RCCTRL1_DEFAULT = 0x41;
static const uint8_t VAL_RCCTRL0_DEFAULT = 0x00;
static const uint8_t VAL_FSTEST_DEFAULT = 0x59;
static const uint8_t VAL_PTEST_DEFAULT = 0x7F;
// Upper bound for starting the synthesizer (calibration and settling) for a temperature read
static const uint32_t FSTXON_TIMEOUT_US = 2000;

// Header bits for register access (datasheet 10.2): status registers need read + burst
static const uint8_t READ_BURST = 0xC0;
static const uint8_t READ_SINGLE = 0x80;
static const uint8_t WRITE_BURST = 0x40;

// RXBYTES fields (datasheet RXBYTES register description)
static const uint8_t RXBYTES_OVERFLOW = 0x80;
static const uint8_t RXBYTES_NUM_MASK = 0x7F;
// Largest payload that fits the 64 byte RX FIFO with the length byte and two status bytes
static const uint8_t RX_MAX_PAYLOAD = 61;
// Crystal frequency of common CC2500 modules
static constexpr uint32_t XOSC_HZ = 26000000;
// Data rate in baud from MDMCFG4.DRATE_E and MDMCFG3.DRATE_M (datasheet section 12)
static constexpr uint32_t data_rate(uint8_t mdmcfg4, uint8_t mdmcfg3) {
  return uint32_t(((256ULL + mdmcfg3) << (mdmcfg4 & 0x0F)) * XOSC_HZ >> 28);
}
// Typical RSSI offset in dB for a data rate, the closest of datasheet Table 25 (17.3)
static constexpr uint8_t rssi_offset(uint32_t data_rate) { return data_rate < 4900 ? 71 : data_rate < 50000 ? 69 : 72; }
// Packets read from the RX FIFO in one go before they're passed to the clients
static const uint8_t RX_BUFFER_SIZE = 128;
static const uint8_t TX_FIFO_SIZE = 64;
// Upper bound for a transmission to finish before the next one starts
static const uint32_t TX_TIMEOUT_US = 50000;
// Calibrate the frequency synthesizer when no transmission did so for this long (datasheet 19.2)
static const uint32_t CALIBRATION_INTERVAL_MS = 5 * 60 * 1000;
// Attempts to read the chip ID in setup
static const uint8_t CHIP_ID_ATTEMPTS = 3;

// MCSM1: CCA_MODE unchanged (11), RXOFF_MODE and TXOFF_MODE to RX, so the radio keeps receiving
static const uint8_t VAL_MCSM1 = 0x3F;
// IOCFG2: asserts at sync word, de-asserts at the end of the packet (sent or received)
static const uint8_t VAL_IOCFG2_SYNC = 0x06;

// Chip status byte (datasheet 10.1): bit 7 is CHIP_RDYn, low once power and crystal are stable
static const uint8_t STATUS_CHIP_RDYN = 0x80;
// Upper bound for the chip to become ready after reset or wake-up
static const uint32_t CHIP_READY_TIMEOUT_US = 10000;

// MARCSTATE.MARC_STATE values (datasheet MARCSTATE register description)
static const uint8_t MARCSTATE_MASK = 0x1F;
static const uint8_t MARCSTATE_IDLE = 0x01;
static const uint8_t MARCSTATE_RX = 0x0D;
static const uint8_t MARCSTATE_FSTXON = 0x12;
static const uint8_t MARCSTATE_TX = 0x13;
static const uint8_t MARCSTATE_TX_END = 0x14;
static const uint8_t MARCSTATE_TXFIFO_UNDERFLOW = 0x16;
static const uint8_t VAL_TEST2_DEFAULT = 0x88;
static const uint8_t VAL_TEST1_DEFAULT = 0x31;
static const uint8_t VAL_TEST0_DEFAULT = 0x0B;

enum class Modulation : uint8_t { TWO_FSK = 0b000, GFSK = 0b001, OOK = 0b011, MSK = 0b111 };

struct Command {
  uint8_t device_address = 0;
  uint8_t channel;
  //	Modulation modulation = Modulation::TWO_FSK;
  //	bool manchester_encoding = false;
  uint8_t length;
  const uint8_t *data;
};

class CC2500Client;

/// A configuration register and the value a client wants in it
struct RegisterSetting {
  uint8_t address;
  uint8_t value;
};

class CC2500Component : public Component,
                        public spi::SPIDevice<spi::BIT_ORDER_MSB_FIRST, spi::CLOCK_POLARITY_LOW,
                                              spi::CLOCK_PHASE_LEADING, spi::DATA_RATE_2MHZ> {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;

  void enable_temperature_sensor() { this->temperature_sensor_enabled_ = true; }
  void set_temperature_sampler(voltage_sampler::VoltageSampler *sampler) { this->temperature_sampler_ = sampler; }
  voltage_sampler::VoltageSampler *get_temperature_sampler() { return this->temperature_sampler_; }
  /// Received packets since boot, and those with a valid CRC
  uint32_t get_packets_received() const { return this->packets_received_; }
  uint32_t get_packets_valid() const { return this->packets_valid_; }
  void set_gdo2_pin(InternalGPIOPin *gdo2_pin) { this->gdo2_pin_ = gdo2_pin; }
  void set_output_power(uint8_t output_power) { this->output_power_ = output_power; }

  void add_device(CC2500Client *device);

  /// Prepare the radio for reading the temperature voltage on GDO0. Returns false when the radio is in a
  /// transient state in which the sensor output is not valid. Starts the synthesizer (FSTXON) when
  /// the radio is idle; end_temperature_read() returns it to IDLE when return_to_idle is set.
  bool begin_temperature_read(bool &return_to_idle);
  void end_temperature_read(bool return_to_idle);
  /// Send a packet on command.channel. The radio uses variable packet length, so command.data[0] must be
  /// the length of the rest of the packet (command.length - 1). At most 64 bytes, including that byte.
  void send(Command command);

 protected:
  void read_fifo_();
  void handle_packets_();
  void calibrate_();
  void handle_packet_(uint8_t *packet, uint8_t length);
  void flush_rx_();
  void write_client_settings_();
  void reset_();
  void write_reg_(uint8_t address, uint8_t value);
  /// Read a configuration register or the RX FIFO
  uint8_t read_reg_(uint8_t address);
  /// Read a byte after the given header byte (address with read and burst bits)
  uint8_t read_(uint8_t header);
  void write_reg_(uint8_t address, const uint8_t *data, uint8_t length);
  void send_strobe_(uint8_t strobe);
  uint8_t read_status_(uint8_t address);
  bool wait_chip_ready_();
  static void IRAM_ATTR receive_interrupt_(CC2500Component *cc2500);

  bool temperature_sensor_enabled_{false};
  uint8_t partnum_{0};
  uint8_t version_{0};
  voltage_sampler::VoltageSampler *temperature_sampler_{nullptr};
  InternalGPIOPin *gdo2_pin_{nullptr};
  // 0xBB -2dB
  // 0xFE 0dB
  // 0xFF +1dB
  optional<uint8_t> output_power_;
  std::vector<CC2500Client *> devices_;
  uint8_t max_packet_length_ = 0;
  // Receive on the channel of the first registered client, channel 0 without clients
  uint8_t rx_channel_{0};
  // Read back from the modem configuration in setup(), so they follow the configured data rate
  uint32_t data_rate_{0};
  uint8_t rssi_offset_{0};
  // Number of register settings written from the client
  uint8_t client_settings_{0};
  bool rx_channel_set_{false};
  bool rx_channel_conflict_{false};
  uint8_t tx_channel_{0};

  // Set from the GDO2 interrupt at the end of a packet
  volatile bool interrupt_received_{false};
  // The next end-of-packet interrupt is for our own transmission
  bool transmitting_{false};
  // Length byte of a packet whose payload is still arriving, 0 when none
  uint8_t rx_length_{0};
  // Packets read from the RX FIFO, handled in loop()
  uint8_t rx_buffer_[RX_BUFFER_SIZE];
  uint8_t rx_used_{0};
  // Last frequency synthesizer calibration, done on IDLE -> RX or TX
  uint32_t last_calibration_{0};
  uint32_t packets_received_{0};
  uint32_t packets_valid_{0};
};

/**
 * Base class for CC2500Device, un-templated.
 */
class CC2500Client {
 public:
  CC2500Client(uint8_t device_address, uint8_t channel, uint8_t packet_length)
      : device_address_(device_address), channel_(channel), packet_length_(packet_length) {}
  virtual ~CC2500Client() = default;

  void set_parent(CC2500Component *parent);
  /// Send a packet on this client's channel, see CC2500Component::send() for the packet format
  void send(const uint8_t *data, uint8_t length);
  /// Called for every received packet with a valid CRC. data holds the length byte, the payload and the
  /// two status bytes (RSSI and LQI/CRC). Return true when the packet was handled by this client.
  virtual bool receive(uint8_t *data, uint8_t length, float rssi, uint8_t lqi) { return this->receive(data, length); }
  virtual bool receive(uint8_t *data, uint8_t length) { return false; }
  uint8_t get_channel() const { return this->channel_; }
  uint8_t get_packet_length() const { return this->packet_length_; }
  /// Configuration registers for the client's protocol, such as frequency, data rate, modulation and receiver
  /// settings, written over the reset defaults. Registers the hub needs itself are skipped.
  virtual std::span<const RegisterSetting> get_register_settings() const { return {}; }

 protected:
  CC2500Component *parent_{nullptr};
  uint8_t device_address_;
  uint8_t channel_;
  uint8_t packet_length_;
};

/**
 * The CC2500Device is what components using the CC2500 will create.
 *
 * @tparam DEVICE_ADDRESS Device address, passed in Command::device_address but not used by the CC2500
 *                        component (address filtering is off); put addresses in the packet payload
 * @tparam CHANNEL Channel to send on; the CC2500 receives on the channel of the first registered client
 * @tparam PACKET_LENGTH Largest payload this client receives, excluding the length byte; used for PKTLEN
 */
template<uint8_t DEVICE_ADDRESS, uint8_t CHANNEL, uint8_t PACKET_LENGTH> class CC2500Device : public CC2500Client {
 public:
  CC2500Device() : CC2500Client(DEVICE_ADDRESS, CHANNEL, PACKET_LENGTH) {}
};

}  // namespace cc2500
}  // namespace esphome
