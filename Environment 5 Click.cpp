/******************************************************************************
 * @brief: Microcontroller code for the Environment click 5 CO2 sensor
 * 
 * @author: Philipp Hähne
 * @version: V 1.0.0
 * @date: 12.02.2026
 * 
 * @copyright MIT Liscene
 * 
 *  Copyright (c) 2026 Technische Universität Dresden
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to deal
 *  in the Software without restriction, including without limitation the rights
 *  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in all
 *  copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 * 
 *****************************************************************************/
//
//Based on the example of the Sensirion I2C STC3x library.
//

//
//include libraries
//
#include <Arduino.h>
#include <SensirionI2CSht4x.h>
#include <SensirionI2cStc3x.h>
#include <Wire.h>

// Make sure that we use the proper definition of NO_ERROR
#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

SensirionI2cStc3x stc3x_sensor;
SensirionI2cSht4x sht4x_sensor;

uint t_interval = 5000; //Interval between measurements in ms.
uint timer_start = 0;

static char errorMessage[64];
static int16_t error;

void PrintUint64(uint64_t& value) {
    Serial.print("0x");
    Serial.print((uint32_t)(value >> 32), HEX);
    Serial.print((uint32_t)(value & 0xFFFFFFFF), HEX);
}

void setup() {

    Serial.begin(115200);
    while (!Serial) {
        delay(100);
    }
    Wire.begin();
    stc3x_sensor.begin(Wire, STC31_C_I2C_ADDR_29);
    sht4x_sensor.begin(Wire, SHT40_I2C_ADDR_45);

    uint32_t stc3xProductId = 0;
    uint64_t stc3xSerialNumber = 0;
    uint32_t sht4xSerialNumber = 0;

    // make sure sensor is ready after power up.
    delay(14);

    //
    // Output SHT4x serial number.
    //
    error = sht4x_sensor.serialNumber(sht4xSerialNumber);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute serialNumber(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    Serial.print("SHT4x Serial Number = ");
    Serial.println(sht4xSerialNumber);

    //
    // Output the product identifier and serial number.
    //
    error = stc3x_sensor.getProductId(stc3xProductId, stc3xSerialNumber);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute getProductId(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
    Serial.print("STC3x Product id = ");
    Serial.println(stc3xProductId);
    Serial.print("STC3x Serial Number = ");
    PrintUint64(stc3xSerialNumber);
    Serial.println();
    Serial.println("time [ms]; CO2 [vol%]; temperature [°C]; rel. humidity [%]");

    //
    // Set gas mixture and CO2 range of the STC3x sensor. We use air with CO2 up to 25 vol%.
    //
    error = stc3x_sensor.setBinaryGas(3);
    if (error != NO_ERROR) {
        Serial.print("Error trying to execute setBinaryGas(): ");
        errorToString(error, errorMessage, sizeof errorMessage);
        Serial.println(errorMessage);
        return;
    }
}

void loop() {

    float stc3xCo2Concentration = 0.0;
    float stc3xTemperature = 0.0;
    float sht4xTemperature = 0.0;
    float sht4xRelativeHumidity = 0.0;

    //
    // timer
    //
    uint now = millis();
    while (now - timer_start >= t_interval) 
    {
      timer_start = now;
      //
      // Read humidity and temperature from external SHT4x sensor and use
      // it for compensation.
      error = sht4x_sensor.measureHighPrecision(sht4xTemperature,
                                                sht4xRelativeHumidity);
      if (error != NO_ERROR) {
          Serial.print("Error trying to execute measureLowestPrecision(): ");
          errorToString(error, errorMessage, sizeof errorMessage);
          Serial.println(errorMessage);
          return;
      }
      //
      // Humidity compensation.
      //
      error = stc3x_sensor.setRelativeHumidity(sht4xRelativeHumidity);
      if (error != NO_ERROR) {
          Serial.print("Error trying to execute setRelativeHumidity(): ");
          errorToString(error, errorMessage, sizeof errorMessage);
          Serial.println(errorMessage);
          return;
      }
      error = stc3x_sensor.setTemperature(sht4xTemperature);
      if (error != NO_ERROR) {
          Serial.print("Error trying to execute setTemperature(): ");
          errorToString(error, errorMessage, sizeof errorMessage);
          Serial.println(errorMessage);
          return;
      }
      //
      // Measure gas concentration:
      //
      error = stc3x_sensor.measureGasConcentration(stc3xCo2Concentration,
                                                  stc3xTemperature);
      if (error != NO_ERROR) {
          Serial.print("Error trying to execute measureGasConcentration(): ");
          errorToString(error, errorMessage, sizeof errorMessage);
          Serial.println(errorMessage);
          return;
      }
      //
      // Output data to serial monitor
      //
      Serial.print(now);
      Serial.print("; ");
      Serial.print(stc3xCo2Concentration);
      Serial.print("; ");
      Serial.print(sht4xTemperature);
      Serial.print("; ");
      Serial.println(sht4xRelativeHumidity);
    }
}