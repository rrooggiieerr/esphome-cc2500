#include "esphome/core/log.h"
#include "cc2500.h"

#include <algorithm>
#include <cinttypes>
#include <cstring>

namespace esphome {
namespace cc2500 {

static const char *const TAG = "cc2500";

// Convert raw bytes to a hex string for logging, truncated to fit dest
static void to_hex(char *dest, size_t dest_size, const uint8_t *values, size_t val_len) {
  static const char HEX_CHARS[] = "0123456789ABCDEF";
  size_t i = 0;
  for (; i < val_len && (i + 1) * 2 < dest_size; i++) {
    dest[i * 2] = HEX_CHARS[values[i] >> 4];
    dest[i * 2 + 1] = HEX_CHARS[values[i] & 0x0F];
  }
  dest[i * 2] = '\0';
}

void CC2500Component::setup() {
  ESP_LOGCONFIG(TAG, "Setting up CC2500 component...");
  this->spi_setup();

  // reset device (0x30)
  // this->send_strobe_(CC2500_SRES);
  this->reset_();
  this->reset_();

  // Check the chip answers over SPI before configuring it, retry with a reset as the first SPI
  // accesses after a reset of the ESP sometimes fail
  for (uint8_t attempt = 1;; attempt++) {
    this->partnum_ = this->read_status_(REG_PARTNUM);
    this->version_ = this->read_status_(REG_VERSION);
    if (this->partnum_ == VAL_PARTNUM || attempt >= CHIP_ID_ATTEMPTS)
      break;
    ESP_LOGD(TAG, "No CC2500 answer (PARTNUM=0x%02X), retrying", this->partnum_);
    delay(10);
    this->reset_();
  }
  if (this->partnum_ != VAL_PARTNUM) {
    ESP_LOGE(TAG, "No CC2500 found: PARTNUM=0x%02X VERSION=0x%02X, expected PARTNUM=0x%02X", this->partnum_,
             this->version_, VAL_PARTNUM);
    this->mark_failed();
    return;
  }
  if (this->version_ != VAL_VERSION)
    ESP_LOGW(TAG, "Unexpected CC2500 VERSION=0x%02X, expected 0x%02X", this->version_, VAL_VERSION);

  if (this->gdo2_pin_ != nullptr) {
    this->gdo2_pin_->setup();
    // GDO2 de-asserts at the end of the packet, so interrupt on the falling edge
    this->gdo2_pin_->attach_interrupt(CC2500Component::receive_interrupt_, this, gpio::INTERRUPT_FALLING_EDGE);

    // Output Pin Configuration
    // this->write_reg_(REG_IOCFG2, VAL_IOCFG2_DEFAULT);
    this->write_reg_(REG_IOCFG2, VAL_IOCFG2_SYNC);
  }

  // Packet Length
  // Packets longer than RX_MAX_PAYLOAD don't fit the RX FIFO and are discarded by the radio
  uint8_t packet_length = this->max_packet_length_;
  if (packet_length == 0 || packet_length > RX_MAX_PAYLOAD) {
    if (packet_length > RX_MAX_PAYLOAD)
      ESP_LOGW(TAG, "Packet length %u is longer than the supported %u", packet_length, RX_MAX_PAYLOAD);
    packet_length = RX_MAX_PAYLOAD;
  }
  this->max_packet_length_ = packet_length;
  this->write_reg_(REG_PKTLEN, packet_length);

  //    // GDO2 Output Pin Configuration
  //    // this->write_reg_(REG_IOCFG2, VAL_IOCFG2_DEFAULT);
  //    //this->write_reg_(REG_IOCFG2, 0x06);
  //
  //    // GDO1 Output Pin Configuration
  //    //this->write_reg_(REG_IOCFG1, 0x01);
  //    this->write_reg_(REG_IOCFG1, VAL_IOCFG1_DEFAULT);
  //
  //    // GDO0 Output Pin Configuration
  //    // this->write_reg_(REG_IOCFG0, 0x06); // 0x06
  //
  //    // RX FIFO and TX FIFO Thresholds
  //    //this->write_reg_(REG_FIFOTHR, 0x0D);
  //    this->write_reg_(REG_FIFOTHR, VAL_FIFOTHR_DEFAULT);
  //
  //    // Packet Length
  //    this->write_reg_(REG_PKTLEN, VAL_PKTLEN_DEFAULT); // 0xFF

  // Packet Automation Control
  this->write_reg_(REG_PKTCTRL1, VAL_PKTCTRL1_DEFAULT);
  this->write_reg_(REG_PKTCTRL0, VAL_PKTCTRL0_DEFAULT);

  // Frequency, data rate, modulation and receiver settings come from the client, over the reset defaults
  this->write_client_settings_();
  this->data_rate_ = data_rate(this->read_reg_(REG_MDMCFG4), this->read_reg_(REG_MDMCFG3));
  this->rssi_offset_ = rssi_offset(this->data_rate_);

  // this->write_reg_(REG_MCSM2, 0x07); // 0x07
  // this->write_reg_(REG_MCSM1, 0x30); // 0x30
  this->write_reg_(REG_MCSM1, VAL_MCSM1);

  // Main Radio Control State Machine
  // this->write_reg_(REG_MCSM0, VAL_MCSM0_DEFAULT);
  this->write_reg_(REG_MCSM0, VAL_MCSM0);

  // this->write_reg_(REG_WOREVT1, 0x87);
  // this->write_reg_(REG_WOREVT0, 0x6B);
  // this->write_reg_(REG_WORCTRL, 0xF8);

  // Front End TX configuration
  this->write_reg_(REG_FREND0, VAL_FREND0_DEFAULT);

  //    // Frequency Synthesizer Calibration
  //    //this->write_reg_(REG_FSCAL3, 0xEA); // 0xEA
  //    this->write_reg_(REG_FSCAL3, VAL_FSCAL3_DEFAULT); // 0xA9, Reset
  //    this->write_reg_(REG_FSCAL2, VAL_FSCAL2_DEFAULT); // 0x0A, Reset
  //    //this->write_reg_(REG_FSCAL1,  0x00); // 0x00
  //    this->write_reg_(REG_FSCAL1, VAL_FSCAL1_DEFAULT); // 0x20, Reset
  //    //this->write_reg_(REG_FSCAL0,  0x11); // 0x11
  //    this->write_reg_(REG_FSCAL0, VAL_FSCAL0_DEFAULT); // 0x11

  // RC Oscillator Configuration
  // this->write_reg_(REG_RCCTRL1, VAL_RCCTRL1_DEFAULT); // 0x41, Reset
  // this->write_reg_(REG_RCCTRL0, VAL_RCCTRL0_DEFAULT); // 0x00, Reset

  // Frequency Synthesizer Calibration Control
  // this->write_reg_(REG_FSTEST, VAL_FSTEST_DEFAULT); // 0x59, Reset. For test only. Do not write to this register.

  if (this->temperature_sensor_enabled_) {
    // Enable analog temperature sensor on GDO0
    this->write_reg_(REG_IOCFG0, VAL_IOCFG0_TEMPERATURE);
    this->write_reg_(REG_PTEST, VAL_PTEST_DEFAULT);
  }

  // Various Test Settings
  // this->write_reg_(REG_TEST2, VAL_TEST2_DEFAULT); // 0x88, Reset
  // this->write_reg_(REG_TEST1, VAL_TEST1_DEFAULT); // 0x31, Reset
  // this->write_reg_(REG_TEST0, VAL_TEST0_DEFAULT); // 0x0B, Reset

  // Output Power Programming
  this->write_reg_(REG_PATABLE, this->output_power_.value_or(0xFF));

  if (this->rx_channel_conflict_)
    ESP_LOGW(TAG, "Clients use different channels, receiving on channel %u only", this->rx_channel_);

  // Start receiving. Don't power down (SPWD), waking up from SLEEP isn't handled
  this->send_strobe_(CC2500_SIDLE);
  this->write_reg_(REG_CHANNR, this->rx_channel_);
  this->tx_channel_ = this->rx_channel_;
  this->send_strobe_(CC2500_SFRX);
  this->send_strobe_(CC2500_SRX);
  this->last_calibration_ = millis();
}

void IRAM_ATTR CC2500Component::receive_interrupt_(CC2500Component *cc2500) {
  // This is an interrupt handler - we can't call any virtual method from this method
  cc2500->interrupt_received_ = true;
}

void CC2500Component::dump_config() {
  ESP_LOGCONFIG(TAG, "CC2500 component:");
  LOG_PIN("  CS PIN: ", this->cs_);
  ESP_LOGCONFIG(TAG, "  PARTNUM: 0x%02X, VERSION: 0x%02X", this->partnum_, this->version_);
  if (!this->is_failed()) {
    ESP_LOGCONFIG(TAG, "  Radio state: 0x%02X, channel: %u", this->read_status_(REG_MARCSTATE) & MARCSTATE_MASK,
                  this->read_reg_(REG_CHANNR));
  }
  LOG_PIN("  GDO2 Pin: ", this->gdo2_pin_);
  ESP_LOGCONFIG(TAG, "  Receive channel: %u, max packet length: %u", this->rx_channel_, this->max_packet_length_);
  ESP_LOGCONFIG(TAG, "  Data rate: %" PRIu32 " baud, RSSI offset: %u dB", this->data_rate_, this->rssi_offset_);
  ESP_LOGCONFIG(TAG, "  Register settings from the client: %u", this->client_settings_);
  if (this->output_power_.has_value())
    ESP_LOGCONFIG(TAG, "  Output power: %d", this->output_power_.value());
  ESP_LOGCONFIG(TAG, "  Temperature sensor: %s", this->temperature_sensor_enabled_ ? "enabled" : "disabled");
}

uint8_t CC2500Component::read_status_(uint8_t address) {
  // A single read of a register the radio is updating can be corrupt (datasheet 10.3), so read
  // until two consecutive values match
  uint8_t value = this->read_(address | READ_BURST);
  for (uint8_t i = 0; i < 4; i++) {
    uint8_t next = this->read_(address | READ_BURST);
    if (next == value)
      break;
    value = next;
  }
  return value;
}

bool CC2500Component::begin_temperature_read(bool &return_to_idle) {
  return_to_idle = false;
  uint8_t state = this->read_status_(REG_MARCSTATE) & MARCSTATE_MASK;
  switch (state) {
    case MARCSTATE_IDLE: {
      // With the default PTEST the sensor output is only valid while the frequency synthesizer runs
      // (datasheet 11.2), so start it without transmitting. MCSM0 calibrates on IDLE -> FSTXON.
      this->send_strobe_(CC2500_SFSTXON);
      uint32_t start = micros();
      do {
        state = this->read_status_(REG_MARCSTATE) & MARCSTATE_MASK;
        if (state == MARCSTATE_FSTXON)
          break;
        delayMicroseconds(50);
      } while (micros() - start < FSTXON_TIMEOUT_US);
      if (state != MARCSTATE_FSTXON) {
        ESP_LOGW(TAG, "Synthesizer did not start for the temperature read (state 0x%02X)", state);
        this->send_strobe_(CC2500_SIDLE);
        return false;
      }
      return_to_idle = true;
      return true;
    }
    case MARCSTATE_FSTXON:
      // Return to IDLE after reading
      return_to_idle = true;
      return true;
    case MARCSTATE_RX:
    case MARCSTATE_TX:
      // The frequency synthesizer is already running
      return true;
    default:
      ESP_LOGV(TAG, "Radio in transient state 0x%02X, skipping temperature read", state);
      return false;
  }
}

void CC2500Component::end_temperature_read(bool return_to_idle) {
  if (return_to_idle)
    this->send_strobe_(CC2500_SIDLE);
}

void CC2500Component::loop() {
  if (this->interrupt_received_) {
    this->interrupt_received_ = false;
    ESP_LOGV(TAG, "Interrupt");

    if (this->transmitting_) {
      // End of our own transmission; MCSM1 returns the radio to RX, on the transmit channel
      this->transmitting_ = false;
      if (this->tx_channel_ != this->rx_channel_) {
        this->send_strobe_(CC2500_SIDLE);
        this->write_reg_(REG_CHANNR, this->rx_channel_);
        this->tx_channel_ = this->rx_channel_;
        this->flush_rx_();
        return;
      }
      // A packet may have arrived after the transmission, before this interrupt was handled
    }

    // MCSM1 keeps the radio in RX
    this->read_fifo_();
  }
  // Also packets read before sending
  if (this->rx_used_ != 0)
    this->handle_packets_();

  // MCSM1 goes from RX to TX and back without IDLE, so only sending calibrates (IDLE -> TX). While only
  // receiving, calibrate periodically, as the synthesizer drifts with the temperature.
  if (millis() - this->last_calibration_ > CALIBRATION_INTERVAL_MS)
    this->calibrate_();
}

void CC2500Component::calibrate_() {
  // Not during a transmission or a packet; tried again in the next loop
  if (this->transmitting_ || this->interrupt_received_ || this->rx_length_ != 0)
    return;
  // GDO2 is high from sync word to end of packet
  if (this->gdo2_pin_ != nullptr && this->gdo2_pin_->digital_read())
    return;
  if (this->read_status_(REG_RXBYTES) != 0)
    return;
  ESP_LOGV(TAG, "Calibrating frequency synthesizer");
  // MCSM0 calibrates on IDLE -> RX
  this->send_strobe_(CC2500_SIDLE);
  this->send_strobe_(CC2500_SRX);
  this->last_calibration_ = millis();
}

// Registers the hub configures itself, so not from a client
static bool is_hub_register(uint8_t address) {
  switch (address) {
    case REG_IOCFG2:    // End of packet interrupt
    case REG_IOCFG0:    // Temperature sensor
    case REG_PKTLEN:    // Longest packet of the clients
    case REG_PKTCTRL1:  // Status bytes appended, for CRC, RSSI and LQI
    case REG_PKTCTRL0:  // Variable packet length and CRC; data whitening from the client
    case REG_CHANNR:    // The client's channel
    case REG_MCSM1:     // RX after RX and TX
    case REG_MCSM0:     // Calibration
    case REG_FREND0:    // PATABLE index for output_power
      return true;
    default:
      // Status registers, PATABLE and FIFO aren't configuration registers
      return address >= REG_PARTNUM;
  }
}

void CC2500Component::write_client_settings_() {
  // The settings of the first client that has any; other clients should use the same radio configuration
  std::span<const RegisterSetting> settings;
  for (auto *device : this->devices_) {
    auto device_settings = device->get_register_settings();
    if (device_settings.empty())
      continue;
    if (settings.empty()) {
      settings = device_settings;
    } else if (!std::equal(settings.begin(), settings.end(), device_settings.begin(), device_settings.end(),
                           [](const RegisterSetting &a, const RegisterSetting &b) {
                             return a.address == b.address && a.value == b.value;
                           })) {
      ESP_LOGW(TAG, "Clients use different register settings, using those of the first");
    }
  }
  for (const auto &setting : settings) {
    if (setting.address == REG_PKTCTRL0) {
      // Data whitening is part of the protocol, packet length and CRC of the hub's packet handling
      this->write_reg_(REG_PKTCTRL0,
                       (VAL_PKTCTRL0_DEFAULT & ~PKTCTRL0_WHITE_DATA) | (setting.value & PKTCTRL0_WHITE_DATA));
      this->client_settings_++;
      continue;
    }
    if (is_hub_register(setting.address)) {
      ESP_LOGW(TAG, "Register 0x%02X is set by the hub, ignoring the client's 0x%02X", setting.address, setting.value);
      continue;
    }
    this->write_reg_(setting.address, setting.value);
    this->client_settings_++;
  }
}

void CC2500Component::flush_rx_() {
  // Flushing is only allowed in IDLE or RXFIFO_OVERFLOW
  this->send_strobe_(CC2500_SIDLE);
  this->send_strobe_(CC2500_SFRX);
  this->send_strobe_(CC2500_SRX);
  this->rx_length_ = 0;
}

void CC2500Component::read_fifo_() {
  // Packets that arrive while loop() is busy queue up in the RX FIFO. Read all complete packets first
  // and pass them to the clients afterwards, so the FIFO is emptied quickly while clients are slow.
  // A packet is: length byte, payload, RSSI and LQI/CRC status bytes.
  uint8_t *buffer = this->rx_buffer_;
  uint8_t &used = this->rx_used_;
  while (used + RX_MAX_PAYLOAD + 3 <= RX_BUFFER_SIZE) {
    uint8_t rxbytes = this->read_status_(REG_RXBYTES);
    if (rxbytes & RXBYTES_OVERFLOW) {
      ESP_LOGW(TAG, "RX FIFO overflow, flushing");
      this->flush_rx_();
      break;
    }
    uint8_t available = rxbytes & RXBYTES_NUM_MASK;

    if (this->rx_length_ == 0) {
      // Don't read the length byte while it's the only byte: the packet is still arriving
      if (available < 2)
        break;
      uint8_t length = this->read_reg_(REG_FIFO);
      if (length == 0 || length > RX_MAX_PAYLOAD) {
        ESP_LOGW(TAG, "Invalid packet length %u, flushing", length);
        this->flush_rx_();
        break;
      }
      this->rx_length_ = length;
      available--;
    }

    // Payload and the two status bytes; wait for the rest if the packet is still arriving
    uint8_t remaining = this->rx_length_ + 2;
    if (available < remaining)
      break;

    buffer[used] = this->rx_length_;
    this->enable();
    this->write_byte(REG_FIFO | READ_BURST);
    this->read_array(&buffer[used + 1], remaining);
    this->disable();
    used += remaining + 1;
    this->rx_length_ = 0;
  }
}

void CC2500Component::handle_packets_() {
  // A copy, as a client may send, which reads the FIFO into rx_buffer_
  uint8_t buffer[RX_BUFFER_SIZE];
  uint8_t used = this->rx_used_;
  memcpy(buffer, this->rx_buffer_, used);
  this->rx_used_ = 0;
  for (uint8_t i = 0; i < used; i += buffer[i] + 3)
    this->handle_packet_(&buffer[i], buffer[i] + 3);
}

void CC2500Component::handle_packet_(uint8_t *packet, uint8_t length) {
  ESP_LOGV(TAG, "Packet length: %d", length);

  // See 17.3 of the datasheet
  float rssi = uint8_t(packet[length - 2]);
  if (rssi >= 128)
    rssi = ((rssi - 256) / 2) - this->rssi_offset_;
  else
    rssi = (rssi / 2) - this->rssi_offset_;

  // See 17.6 of the datasheet
  uint8_t lqi = packet[length - 1] & 0b01111111;

  // See 15.4 of the datasheet
  bool checksum_valid = packet[length - 1] & 0b10000000;
  this->packets_received_++;

  if (!checksum_valid) {
    ESP_LOGW(TAG, "Invalid CRC checksum");
#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_DEBUG
    // A packet with bit errors still looks like a packet; a misread one has a wrong length or random bytes
    char s[(RX_MAX_PAYLOAD + 3) * 2 + 1];
    to_hex(s, sizeof(s), packet, length);
    ESP_LOGD(TAG, "  length: %u, RSSI: %.1f dBm, LQI: %u, data: 0x%s", length, rssi, lqi, s);
#endif
    return;
  }
  this->packets_valid_++;
  ESP_LOGV(TAG, "Packet: RSSI %.1f dBm, LQI %u", rssi, lqi);

  bool success = false;
  for (auto device : this->devices_) {
    if (device->receive(packet, length, rssi, lqi))
      success = true;
  }

#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_DEBUG
  if (!success) {
    char s[(RX_MAX_PAYLOAD + 3) * 2 + 1];
    to_hex(s, sizeof(s), packet, length);
    ESP_LOGD(TAG, "Unknown message format");
    ESP_LOGD(TAG, "  length: %d", length);
    ESP_LOGD(TAG, "  data: 0x%s", s);
  }
#endif
}

void CC2500Component::add_device(CC2500Client *device) {
  this->devices_.push_back(device);
  if (device->get_packet_length() > this->max_packet_length_)
    this->max_packet_length_ = device->get_packet_length();
  if (!this->rx_channel_set_) {
    this->rx_channel_ = device->get_channel();
    this->rx_channel_set_ = true;
  } else if (device->get_channel() != this->rx_channel_) {
    this->rx_channel_conflict_ = true;
  }
}

void CC2500Component::reset_() {
  // Datasheet 19.1.2
  if (!this->wait_chip_ready_())
    ESP_LOGW(TAG, "CC2500 not ready before reset");
  this->send_strobe_(CC2500_SRES);
  if (!this->wait_chip_ready_())
    ESP_LOGW(TAG, "CC2500 not ready after reset");
}

bool CC2500Component::wait_chip_ready_() {
  // Poll CHIP_RDYn in the status byte with SNOP strobes
  uint32_t start = micros();
  bool ready = false;
  this->enable();
  do {
    if ((this->transfer_byte(CC2500_SNOP) & STATUS_CHIP_RDYN) == 0) {
      ready = true;
      break;
    }
    delayMicroseconds(10);
  } while (micros() - start < CHIP_READY_TIMEOUT_US);
  this->disable();
  return ready;
}

void CC2500Component::write_reg_(uint8_t address, uint8_t value) {
  this->enable();
  this->write_byte(address);
  this->write_byte(value);
  this->disable();
}

uint8_t CC2500Component::read_(uint8_t header) {
  this->enable();
  this->write_byte(header);
  uint8_t value = this->transfer_byte(0x00);
  this->disable();
  return value;
}

uint8_t CC2500Component::read_reg_(uint8_t address) { return this->read_(address | READ_SINGLE); }

void CC2500Component::write_reg_(uint8_t address, const uint8_t *data, uint8_t length) {
  this->enable();
  this->write_byte(address);
  // Send data
  this->write_array(data, length);
  this->disable();
}

void CC2500Component::send_strobe_(uint8_t strobe) {
  this->enable();
  this->write_byte(strobe);
  this->disable();
}

void CC2500Component::send(Command command) {
  if (this->is_failed()) {
    ESP_LOGW(TAG, "CC2500 not available, not sending");
    return;
  }

  // Variable packet length: the first byte is the length of the rest of the packet
  if (command.length < 2 || command.length > TX_FIFO_SIZE || command.data[0] != command.length - 1) {
    ESP_LOGE(TAG, "Invalid packet: %u bytes, length byte %u", command.length, command.length > 0 ? command.data[0] : 0);
    return;
  }

  // Let a previous transmission finish, SIDLE below would abort it. After STX the radio calibrates
  // and settles before transmitting, so wait for a state that ends a transmission.
  if (this->transmitting_) {
    uint32_t start = micros();
    bool finished;
    do {
      uint8_t state = this->read_status_(REG_MARCSTATE) & MARCSTATE_MASK;
      finished = state == MARCSTATE_RX || state == MARCSTATE_IDLE || state == MARCSTATE_TXFIFO_UNDERFLOW;
      if (finished)
        break;
      delayMicroseconds(100);
    } while (micros() - start < TX_TIMEOUT_US);
    if (!finished)
      ESP_LOGW(TAG, "Previous transmission did not finish");
  }

#if ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_VERBOSE
  char s[TX_FIFO_SIZE * 2 + 1];
  to_hex(s, sizeof(s), command.data, command.length);
  ESP_LOGV(TAG, "Sending %u bytes on channel %u: 0x%s", command.length, command.channel, s);
#endif

  // Keep complete packets, such as an acknowledgement not handled yet, for the next loop()
  this->read_fifo_();
  this->send_strobe_(CC2500_SIDLE);
  // Drop a packet still being received; leaving IDLE also ended GDO2, so ignore that interrupt
  this->send_strobe_(CC2500_SFRX);
  this->rx_length_ = 0;
  this->interrupt_received_ = false;
  this->send_strobe_(CC2500_SFTX);

  this->write_reg_(REG_CHANNR, command.channel);
  this->tx_channel_ = command.channel;

  this->write_reg_(REG_FIFO | WRITE_BURST, command.data, command.length);
  //	this->send_strobe_(CC2500_SFRX);
  this->transmitting_ = true;
  // MCSM0 calibrates on IDLE -> TX
  this->send_strobe_(CC2500_STX);
  this->last_calibration_ = millis();
}

void CC2500Client::set_parent(CC2500Component *parent) {
  this->parent_ = parent;
  this->parent_->add_device(this);
}

void CC2500Client::send(const uint8_t *data, uint8_t length) {
  cc2500::Command command = cc2500::Command();
  command.channel = this->channel_;
  command.length = length;
  command.data = data;

  this->parent_->send(command);
}

}  // namespace cc2500
}  // namespace esphome
