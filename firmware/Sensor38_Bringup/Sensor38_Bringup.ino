#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>

// GPIO numbers from the Sensor38 Rev A schematic, not module pad numbers.
constexpr uint8_t kSensorEnable = 3;
constexpr uint8_t kInt1 = 2;
constexpr uint8_t kSck = 4;
constexpr uint8_t kMosi = 5;
constexpr uint8_t kMiso = 6;
constexpr uint8_t kChipSelect = 7;
constexpr uint8_t kLedData = 8;
constexpr uint8_t kSda = 18;
constexpr uint8_t kScl = 19;

// The board connects TMP117 ADD0 to ground.
constexpr uint8_t kTmp117Address = 0x48;
constexpr uint8_t kAccelWhoAmI = 0x0F;
constexpr uint8_t kAccelControl1 = 0x10;
constexpr uint8_t kAccelControl3 = 0x12;
constexpr uint8_t kAccelControl4 = 0x13;
constexpr uint8_t kAccelInt1Control = 0x0D;
constexpr uint8_t kAccelStatus = 0x1E;
constexpr uint8_t kAccelXLow = 0x28;
constexpr float kAccelGPerCount = 0.000061f;  // ±2 g mode
constexpr float kTempCPerCount = 0.0078125f;
const SPISettings kAccelBus(10000000, MSBFIRST, SPI_MODE3);

struct Acceleration {
  int16_t x, y, z;
};

bool accelDetected = false;
bool temperatureDetected = false;
uint32_t lastReport = 0;
uint32_t lastWarning = 0;

void spiRead(uint8_t reg, uint8_t *bytes, size_t count) {
  SPI.beginTransaction(kAccelBus);
  digitalWrite(kChipSelect, LOW);
  SPI.transfer(reg | 0x80);
  for (size_t i = 0; i < count; ++i) {
    bytes[i] = SPI.transfer(0);
  }
  digitalWrite(kChipSelect, HIGH);
  SPI.endTransaction();
}

uint8_t accelRegister(uint8_t reg) {
  uint8_t value = 0;
  spiRead(reg, &value, 1);
  return value;
}

void spiWrite(uint8_t reg, uint8_t value) {
  SPI.beginTransaction(kAccelBus);
  digitalWrite(kChipSelect, LOW);
  SPI.transfer(reg & 0x7F);
  SPI.transfer(value);
  digitalWrite(kChipSelect, HIGH);
  SPI.endTransaction();
}

// Two's-complement conversion without relying on an out-of-range signed cast.
int16_t signedWord(uint8_t lo, uint8_t hi) {
  const uint16_t word = (static_cast<uint16_t>(hi) << 8) | lo;
  return static_cast<int16_t>(word < 0x8000 ? word : static_cast<int32_t>(word) - 65536);
}

bool readTempRegister(uint8_t reg, uint16_t &value) {
  Wire.beginTransmission(kTmp117Address);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0 ||
      Wire.requestFrom(kTmp117Address, static_cast<uint8_t>(2)) != 2) {
    return false;
  }
  const uint8_t high = Wire.read();
  value = (static_cast<uint16_t>(high) << 8) | static_cast<uint8_t>(Wire.read());
  return true;
}

bool configureAccelerometer() {
  if (accelRegister(kAccelWhoAmI) != 0x7B) {
    return false;
  }
  spiWrite(kAccelControl3, 0x44);    // BDU and address auto-increment
  spiWrite(kAccelControl4, 0x04);    // Disable the accelerometer's I2C interface
  spiWrite(kAccelInt1Control, 0x01); // Accelerometer data ready on INT1
  spiWrite(kAccelControl1, 0xA0);    // On at 26.667 kHz, ±2 g
  return (accelRegister(kAccelControl1) & 0xEC) == 0xA0;
}

bool readAcceleration(Acceleration &value) {
  const uint8_t status = accelRegister(kAccelStatus);
  if (status == 0xFF || (status & 0x01) == 0) {
    return false;
  }
  uint8_t data[6];
  spiRead(kAccelXLow, data, sizeof(data));
  value = {
    signedWord(data[0], data[1]),
    signedWord(data[2], data[3]),
    signedWord(data[4], data[5])
  };
  return true;
}

void setup() {
  digitalWrite(kSensorEnable, LOW);
  pinMode(kSensorEnable, OUTPUT);
  pinMode(kInt1, INPUT);
  // Enable the switched rail before enabling bus outputs and pull-ups.
  digitalWrite(kSensorEnable, HIGH);
  delay(25);
  digitalWrite(kChipSelect, HIGH);
  pinMode(kChipSelect, OUTPUT);
  SPI.begin(kSck, kMiso, kMosi, kChipSelect);
  Wire.begin(kSda, kScl, 100000);
  Wire.setTimeOut(25);
  Serial.begin(115200);
  accelDetected = configureAccelerometer();
  uint16_t id = 0;
  temperatureDetected = readTempRegister(0x0F, id) && (id & 0x0FFF) == 0x0117;

  Serial.println("Sensor38 Rev A bring-up");
  Serial.printf("IIS3DWB %s | TMP117 %s\n",
                accelDetected ? "OK" : "CHECK SPI",
                temperatureDetected ? "OK" : "CHECK I2C");
  Serial.println("ms,ax_g,ay_g,az_g,pp_x_g,pp_y_g,pp_z_g,temp_C,samples,int1_seen");
  rgbLedWrite(kLedData, 0, 0, 8);
}

void loop() {
  const uint32_t now = millis();
  if (now - lastReport < 1000) {
    delay(2);
    return;
  }
  lastReport = now;

  // Read at most 64 samples about 1 ms apart for a quick bench vibration check.
  // Consecutive output registers only. A full-bandwidth recorder needs the FIFO.
  Acceleration current{}, minimum{}, maximum{};
  unsigned samples = 0;
  bool sawInt1 = false;
  if (accelDetected) {
    for (unsigned i = 0; i < 64; ++i) {
      sawInt1 |= digitalRead(kInt1) == HIGH;
      if (readAcceleration(current)) {
        if (samples == 0) {
          minimum = maximum = current;
        } else {
          minimum.x = min(minimum.x, current.x);
          minimum.y = min(minimum.y, current.y);
          minimum.z = min(minimum.z, current.z);
          maximum.x = max(maximum.x, current.x);
          maximum.y = max(maximum.y, current.y);
          maximum.z = max(maximum.z, current.z);
        }
        ++samples;
      }
      delay(1);
    }
  }

  uint16_t rawTemp = 0;
  const bool tempOk = temperatureDetected && readTempRegister(0x00, rawTemp);
  const bool accelOk = samples != 0;
  const float temperature = tempOk
    ? signedWord(static_cast<uint8_t>(rawTemp), static_cast<uint8_t>(rawTemp >> 8)) * kTempCPerCount
    : NAN;
  Serial.printf("%lu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%u,%u\n",
    static_cast<unsigned long>(now),
    accelOk ? current.x * kAccelGPerCount : NAN,
    accelOk ? current.y * kAccelGPerCount : NAN,
    accelOk ? current.z * kAccelGPerCount : NAN,
    accelOk ? (maximum.x - minimum.x) * kAccelGPerCount : NAN,
    accelOk ? (maximum.y - minimum.y) * kAccelGPerCount : NAN,
    accelOk ? (maximum.z - minimum.z) * kAccelGPerCount : NAN,
    temperature, samples, sawInt1 ? 1U : 0U);

  if (accelOk && tempOk && sawInt1) {
    rgbLedWrite(kLedData, 0, 8, 0);
  } else {
    rgbLedWrite(kLedData, 8, 0, 0);
    if (now - lastWarning >= 5000) {
      Serial.printf("# check: SPI=%u I2C=%u INT1=%u\n",
                    accelOk ? 1U : 0U, tempOk ? 1U : 0U, sawInt1 ? 1U : 0U);
      lastWarning = now;
    }
  }
}
