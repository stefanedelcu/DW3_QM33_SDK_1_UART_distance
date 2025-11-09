/*
 * Arduino I2C Slave Test for DWM3001CDK Ranging Data
 * 
 * Connect:
 * - Arduino A4 (SDA) to DWM3001CDK GPIO 26
 * - Arduino A5 (SCL) to DWM3001CDK GPIO 27  
 * - Common Ground
 */

#include <Wire.h>

#define SLAVE_ADDRESS 0x42  // Must match I2C_RANGING_SLAVE_ADDR

typedef struct __attribute__((packed)) {
    uint8_t header;              // 0xA5 - Packet identifier
    uint8_t length;              // Packet length (excluding header)
    int16_t distance_cm;         // Distance in centimeters
    int16_t azimuth_deg_x100;    // Azimuth angle in 0.01° units
    int16_t elevation_deg_x100;  // Elevation angle in 0.01° units
    uint8_t status;              // Ranging status/quality
    uint8_t rssi;                // RSSI value
    uint32_t timestamp_ms;       // Timestamp in milliseconds
    uint8_t checksum;            // XOR checksum
} i2c_ranging_packet_t;

void setup() {
    Serial.begin(115200);
    Wire.begin(SLAVE_ADDRESS);        // Join I2C bus as slave
    Wire.onReceive(receiveEvent);     // Register receive event
    Serial.println("I2C Slave ready - waiting for DWM3001CDK ranging data...");
}

void loop() {
    delay(100);
}

void receiveEvent(int howMany) {
    if (howMany == sizeof(i2c_ranging_packet_t)) {
        i2c_ranging_packet_t packet;
        uint8_t* ptr = (uint8_t*)&packet;
        
        // Read packet
        for (int i = 0; i < howMany; i++) {
            ptr[i] = Wire.read();
        }
        
        // Verify header
        if (packet.header == 0xA5) {
            // Calculate checksum
            uint8_t calc_checksum = 0;
            for (int i = 1; i < sizeof(packet) - 1; i++) {
                calc_checksum ^= ptr[i];
            }
            
            if (calc_checksum == packet.checksum) {
                // Valid packet - display data
                Serial.println("=== UWB Ranging Data ===");
                Serial.print("Distance: "); Serial.print(packet.distance_cm); Serial.println(" cm");
                Serial.print("Azimuth: "); Serial.print(packet.azimuth_deg_x100 / 100.0, 2); Serial.println("°");
                Serial.print("Elevation: "); Serial.print(packet.elevation_deg_x100 / 100.0, 2); Serial.println("°");
                Serial.print("Status: "); Serial.println(packet.status);
                Serial.print("RSSI: "); Serial.println(packet.rssi);
                Serial.print("Timestamp: "); Serial.print(packet.timestamp_ms); Serial.println(" ms");
                Serial.println();
            } else {
                Serial.println("Checksum error!");
            }
        } else {
            Serial.print("Invalid header: 0x"); Serial.println(packet.header, HEX);
        }
    } else {
        Serial.print("Wrong packet size: "); Serial.println(howMany);
        // Flush remaining bytes
        while (Wire.available()) {
            Wire.read();
        }
    }
}