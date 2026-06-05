#include "CC1101.h"

bool CC1101::begin() {
  reset();
  delayMicroseconds(50);

  if(!getChipInfo() || 
      !getFreqBand(freq, freqTable) ||
      !(drate > drateTable[mod][0] && drate < drateTable[mod][1])) 
    return false;

  setMod(mod);
  setFreq(freq);
  setDrate(drate);
  setPwr(freqBand, pwr, pwrTable);

  // setCCA(true);
  setAddr(addr);
  setCRC(isCRC);
  setFEC(isFEC);
  setAutoCalib(isAutoCalib);
  setManchester(isManchester);
  setAppendStatus(isAppendStatus);
  setDataWhitening(isDataWhitening);
  setSync(syncMode, syncWord, preambleLen);
  setPktLenMode(pktLenMode); 
  setPktLen(pktLen);

  return true;
}

bool CC1101::read(uint8_t *buff){
  // if (getState() == STATE_RX) {
  //   Serial.print("State is still rx, bytes in rxfifo: ");
  //   Serial.println(readStatusReg(REG_RXBYTES));
  //   yield();
  //   delay(500);
  //   return false;
  // };
  // bool isRead = readRxFifo(buff);
  // setState();
  // flushRxBuff();
  // setState(STATE_RX);
  // return isRead;

  if (getState() == STATE_RX) {
    return false;
  }
  bool isRead = readRxFifo(buff);
  setState(STATE_IDLE);
  flushRxBuff();
  setState(STATE_RX);
  return true;
};
bool CC1101::write(uint8_t *buff){
  // if (readStatusReg(REG_TXBYTES) != 0 || getState() != STATE_RX) {
  //   setState(STATE_IDLE);
  //   flushRxBuff();
  //   flushTxBuff();
  // }
  // setState(STATE_IDLE);
  // setState(STATE_TX);
  // writeTxFifo(buff);
  // waitForState();
  // flushTxBuff();
  // setState(STATE_RX);
  // return true;

  setState(STATE_IDLE);
  flushTxBuff();
  setState(STATE_TX);
  writeTxFifo(buff);
  waitForState();
  return true;
};
// bool CC1101::link(uint8_t *txBuff, uint8_t *rxBuff, const uint16_t timeoutMs) {
//   uint32_t lastMillis = millis();
//   setIdleState();
//   flushTxBuff();
//   setTxState();
//   writeTxFifo(txBuff);
//   waitForState();
//   flushRxBuff();
//   setRxState();
//   while (!enoughRxBytes()) {
//     if (millis() - lastMillis > timeoutMs) {
//       return false; // timeout
//     }
//     delay(1); // avoid watchdog
//   }
//   readRxFifo(rxBuff);
//   waitForState();
//   return true;
// };
// void CC1101::link2(uint8_t *txBuff, uint8_t *rxBuff, const uint16_t timeoutMs) {
//   uint32_t lastMillis;
//   setIdleState();
//   setTwoWay();
//   setTxState();
//   while(true) {
//     flushTxBuff();
//     writeTxFifo(txBuff);
//     waitForState(STATE_RX);
//     Serial.println("Sent packet.");
//     flushRxBuff();
//     lastMillis = millis();
//     while (true) { /* state goes to tx even when fifo is empty */
//       Serial.print("state: ");
//       Serial.println(getState());
//       if (readRegField(REG_RXBYTES, 6, 0) != 0) {
//         Serial.println("rxbytes > 0");
//         readRxFifo(rxBuff);
//         waitForState(STATE_TX);
//         Serial.println("Received packet.");
//         break;
//       // } else if (millis() - lastMillis > timeoutMs) {
//       //   setIdleState();
//       //   setTxState();
//       //   Serial.println("timeout");
//       //   break;
//       // } else {
//         delay(500);
//       }
//     }
//   }
// };

void CC1101::setCCA(bool en) {
  writeRegField(REG_MCSM1, 5, 4, (uint8_t)en); // Set CCA
  if (en) {
    writeRegField(REG_MCSM1, 1, 0, 0); // Set TXOFF to IDLE
    writeRegField(REG_MCSM1, 3, 2, 0); // Set RXOFF to IDLE
  }
}
void CC1101::setCRC(bool en) {
  writeRegField(REG_PKTCTRL0, 2, 2, (byte)en); /* CRC_EN */
  writeRegField(REG_PKTCTRL1, 3, 3, (byte)en); /* Autoflush */
};
void CC1101::setFEC(bool en) {
  if(isVariablePktLen) return;

  writeRegField(REG_MDMCFG1, 7, 7, (byte)en);
};
void CC1101::setAddr(byte addr) {
  writeRegField(REG_PKTCTRL1, 1, 0, addr > 0 ? 1 : 0);
  writeReg(REG_ADDR, addr);
};
void CC1101::setSync(SyncMode syncMode, uint16_t syncWord, uint8_t preambleLen) {
  writeRegField(REG_MDMCFG2, 2, 0, syncMode);

  writeReg(REG_SYNC1, syncWord >> 8);
  writeReg(REG_SYNC0, syncWord & 0xff);

  writeRegField(REG_MDMCFG1, 6, 4, getPreambleIdx(preambleLen));
};
void CC1101::setAutoCalib(bool en) {
  writeRegField(REG_MCSM0, 5, 4, (byte)en);
};
void CC1101::setManchester(bool en) {
  if(mod == MOD_MSK || mod == MOD_4FSK) return;
  writeRegField(REG_MDMCFG2, 3, 3, (byte)en);
};
void CC1101::setAppendStatus(bool en) {
  writeRegField(REG_PKTCTRL1, 2, 2, (byte)en);
};
void CC1101::setDataWhitening(bool en) {
  writeRegField(REG_PKTCTRL0, 6, 6, (byte)en);
};
void CC1101::setPktLen(uint8_t len) {
  writeReg(REG_PKTLEN, len);
};
void CC1101::setPktLenMode(PktLenMode mode) { // TODO: infinite 
  writeRegField(REG_PKTCTRL0, 1, 0, (byte)mode);
};
void CC1101::setMod(Modulation mod){
  writeRegField(REG_MDMCFG2, 6, 4, (byte)mod);
};
void CC1101::setFreq(double freq){
  uint32_t f = ((freq * 65536.0) / CRYSTAL_FREQ); 

  writeReg(REG_FREQ0, f & 0xff);
  writeReg(REG_FREQ1, (f >> 8) & 0xff);
  writeReg(REG_FREQ2, (f >> 16) & 0xff);

};
void CC1101::setDrate(double drate){
  uint32_t xosc = CRYSTAL_FREQ * 1000;
  uint8_t e = log2((drate * (double)((uint32_t)1 << 20)) / xosc);
  uint32_t m = round(drate * ((double)((uint32_t)1 << (28 - e)) / xosc) - 256);

  if (m == 256) {
    m = 0;
    e++;
  }

  writeRegField(REG_MDMCFG4, e, 3, 0);
  // writeRegField(REG_MDMCFG3, 7, 0, (uint8_t)m);
  writeReg(REG_MDMCFG3, (uint8_t)m);
};
void CC1101::setPwr(FreqBand freqBand, PowerMW pwr, const uint8_t pwrTable[][8]){
  // if(mod == MOD_ASK_OOK) {
  //   uint8_t paTable[2] = {WRITE, pwrTable[freqBand][pwr]};
  //   writeRegBurst(REG_PATABLE, paTable, 2);
  //   writeRegField(REG_FREND0, 1, 2, 0);
  // } else {
  //   writeReg(REG_PATABLE, pwrTable[freqBand][pwr]);
  //   writeRegField(REG_FREND0, 0, 2, 0);
  // }
  if(mod == MOD_ASK_OOK) {
    writeRegField(REG_FREND0, 2, 0, 1);
  } else {
    writeRegField(REG_FREND0, 2, 0, 0);
  }
  writeReg(REG_PATABLE, pwrTable[freqBand][pwr]);
};

// void CC1101::setRxState() {
//   while(getState() != STATE_RX) {
//     if (state == STATE_RXFIFO_OVERFLOW) flushRxBuff();
//     else if (state != (STATE_CALIB || STATE_SETTLING)) strobe(REG_RX);
//     delayMicroseconds(50);
//   }
// };
// void CC1101::setTxState() {
//   while(getState() != STATE_TX) {
//     if(state == STATE_TXFIFO_UNDERFLOW) flushTxBuff();
//     else if (state != (STATE_CALIB || STATE_SETTLING)) strobe(REG_TX);
//     delayMicroseconds(50);
//   }
// };
// void CC1101::setIdleState() {
//   while(getState() != STATE_IDLE) {
//     strobe(REG_IDLE);
//     delayMicroseconds(50);
//   }
// };
// void CC1101::setTwoWay() {
//     writeRegField(REG_MCSM1, 0, 5, 4); /* Disabl CCA */
//     writeRegField(REG_MCSM1, 3, 1, 0); /* Set TXOFF to RX */
//     writeRegField(REG_MCSM1, 2, 3, 2); /* Set RXOFF to TX */
// };

// byte CC1101::getState() {
//   strobe(REG_NOP);
//   return state;
// };
bool CC1101::getFreqBand(double freq, const double freqTable[][2]) {
  for(int i = 0; i < 4; i++) {
    if(freq >= freqTable[i][0] && freq <= freqTable[i][1]) {
      freqBand = (FreqBand)i;
      return true;
    }
  }
  return false;
};
uint8_t CC1101::getPreambleIdx(uint8_t len) {
  switch (len) {
    case 16:
      return 0;
    break;
    case 24:
      return 1;
    break;
    case 32:
      return 2;
    break;
    case 48:
      return 3;
    break;
    case 64:
      return 4;
    break;
    case 96:
      return 5;
    break;
    case 128:
      return 6;
    break;
    case 192:
      return 7;
    break;
    default:
      return 0;;
  }
};

// void CC1101::waitForRxBytes() {
//   while (!enoughRxBytes()) delayMicroseconds(50);
// };
// bool CC1101::enoughRxBytes() {
//   if (readRegField(REG_RXBYTES, 6, 0) < (pktLen + (isVariablePktLen ? 1 : 0) + (addr > 0 ? 1 : 0))) return false;
//   return true;
// };

void CC1101::start() {
  spi.beginTransaction(spiSettings);
  digitalWrite(ss, LOW);

  #if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3)
    return;
  #endif

  while (digitalRead(miso));
}
void CC1101::stop() {
  digitalWrite(ss, HIGH);
  spi.endTransaction();
}
void CC1101::reset() {
  digitalWrite(ss, HIGH);
  delayMicroseconds(5);
  digitalWrite(ss, LOW);
  delayMicroseconds(5);
  digitalWrite(ss, HIGH);
  delayMicroseconds(40);

  // start();
  // spi.transfer(REG_RES);
  // stop();
  strobe(REG_RES);
}
void CC1101::flushRxBuff(){
  if(getState() != (STATE_IDLE || STATE_RXFIFO_OVERFLOW)) setState(STATE_IDLE);
  strobe(REG_FRX);
  delayMicroseconds(50);
};
void CC1101::flushTxBuff(){
  if(getState() != (STATE_IDLE || STATE_TXFIFO_UNDERFLOW)) setState(STATE_IDLE);
  strobe(REG_FTX);
  delayMicroseconds(50);
};
bool CC1101::getChipInfo() {
  partnum = readStatusReg(REG_PARTNUM);
  version = readStatusReg(REG_VERSION);

  if(partnum == PARTNUM && version == VERSION) return true;
  return false;
};
uint8_t CC1101::getState() {
  return (strobe(REG_NOP) >> 4) & 0b00111;
};
void CC1101::setState(State state) {
  byte currentState = getState();
  if (currentState == state) return;
  switch (state) {
    case STATE_IDLE: 
      strobe(REG_IDLE);
      break;
    case STATE_RX: 
      if (currentState == STATE_RXFIFO_OVERFLOW) {
        strobe(REG_FRX);
      }
      // if (currentState == (STATE_CALIB || STATE_SETTLING)) setState(); 
      // strobe(REG_RX);
      else if (currentState != STATE_CALIB || currentState != STATE_SETTLING) {
        strobe(REG_RX);
      } 
      break;
    case STATE_TX: 
      if (currentState == STATE_TXFIFO_UNDERFLOW) {
        strobe(REG_FTX);
      } 
      // if (currentState == (STATE_CALIB || STATE_SETTLING)) setState(); 
      // strobe(REG_TX);
      else if (currentState != STATE_CALIB || currentState != STATE_SETTLING) {
        strobe(REG_TX);
      };
      break;
  }
  waitForState(state);
};
void CC1101::waitForState(State state) {
  while (getState() != state){
    delayMicroseconds(50);
    // Serial.printf("waiting for state: %d, currentState: %d", state, getState());
    // Serial.println();
  };
};
bool CC1101::readRxFifo(uint8_t *buff) {
  uint8_t len = isVariablePktLen ? readReg(REG_FIFO) : pktLen;
  if(addr != 0) (void)readReg(REG_FIFO);
  if (readRegField(REG_RXBYTES, 6, 0) < len) return false;
  readRegBurst(REG_FIFO, buff, len);
  if(isAppendStatus) {
    uint8_t r = readReg(REG_FIFO);
    // if(r >= 128) rssi = ((rssi - 256) / 2) - RSSI_OFFSET;
    // else rssi = (rssi / 2) - RSSI_OFFSET;
    rssi = ((r >= 128 ? (r - 256) : r) / 2) - RSSI_OFFSET;  
    lqi = readReg(REG_FIFO) & 0x7f;
    if(!(r >> 7) & 1) return false; // CRC Mismatch
  }
  return true;
};
void CC1101::writeTxFifo(uint8_t *buff) {
  uint8_t len = isVariablePktLen ? sizeof(buff) : pktLen;
  if (isVariablePktLen) writeReg(REG_FIFO, len);
  if (addr != 0) writeReg(REG_FIFO, addr);
  // writeReg(REG_FIFO, len);
  writeRegBurst(REG_FIFO, buff, len);
};

uint8_t CC1101::strobe(byte addr) {
  start();
  uint8_t data = spi.transfer(addr);
  stop();
  return data;
};
uint8_t CC1101::readReg(byte addr) {
  start();
  // spi.transfer(0x80 | (addr & 0b111111));
  spi.transfer(addr | READ);
  uint8_t data = spi.transfer(WRITE);
  stop();

  return data;
};
uint8_t CC1101::readStatusReg(byte addr){
  start();
  // byte header = 0x80 | (addr & 0b111111);
  // header |= 0x40;
  // spi.transfer(header);
  spi.transfer(addr | READ_BURST);
  uint8_t data = spi.transfer(WRITE);
  stop();

  return data;
};
uint8_t CC1101::readRegField(byte addr, byte hi, byte lo){
  return readStatusReg((addr) >> lo) & ((1 << (hi - lo + 1)) -1);
};
void CC1101::readRegBurst(byte addr, uint8_t *buff, size_t len){
  start();
  // spi.transfer(0x80 | 0x40 | (addr & 0b111111));
  spi.transfer(addr | READ_BURST);
  for (uint8_t i = 0; i < len; i++) {
    buff[i] = spi.transfer(WRITE);
  }
  stop();
};

void CC1101::writeReg(byte addr, uint8_t val){
  start();
    // spi.transfer(0x00 | (addr & 0b111111));
    spi.transfer(addr | WRITE);
    spi.transfer(val);
  stop();
};
// void CC1101::strobe(byte addr){
//   start();
//   // state =(spi.transfer(0x00 | (addr & 0b111111)) >> 4) & 0b00111;
//   state =(spi.transfer(addr) >> 4) & 0b00111;
//   // spi.transfer(0x00 | (addr & 0b111111)
//   // spi.transfer(addr);
//   stop();
// };
void CC1101::writeRegField(byte addr, byte hi, byte lo, uint8_t val){
  uint8_t mask = ((1 << (hi - lo + 1)) -1) << lo;
  writeReg(addr, (readReg(addr) & ~mask) | ((val <<= lo) & mask));
};
void CC1101::writeRegBurst(byte addr, uint8_t *buff, size_t len){
  start();
    // spi.transfer(0x00 | 0x40 | (addr & 0b111111));
    spi.transfer(addr | WRITE_BURST);
    for (uint8_t i = 0; i < len; i++) {
       spi.transfer(buff[i]);
    }
  stop();
};
