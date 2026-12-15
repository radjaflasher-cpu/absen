#include "rfid.h"
#include "config.h"
#include <SPI.h>
#include <MFRC522.h>

static MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);

void rfidBegin() {
  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  rfid.PCD_Init();
}

bool rfidReadUid(String& outUid) {
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return false;

  String uid = "";
  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
  }
  uid.toUpperCase();
  outUid = uid;

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
  return true;
}
