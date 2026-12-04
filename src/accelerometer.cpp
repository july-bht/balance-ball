#include <cstdint>
#include <cstring>
#include <thread>
#include <iostream>
#include <algorithm>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "broker.hpp"
#include "accelerometer.hpp"

// Initialize SPI bus
void Accelerometer::initSPI(std::string path_name) {

    // Open the SPI device file
     fd = open(path_name.c_str(), O_RDWR);

     // Error handling if the file cannot be opened
     if (fd < 0) {
         perror("open");
         exit(EXIT_FAILURE);
     }

     // SPI settings: mode 0, 8 bits per word, 1 MHz
     uint8_t mode = SPI_MODE_0;
     uint8_t bits = SPI_BITS_PER_WORD;
     uint32_t speed = SPI_SPEED;

     // Write the SPI settings to the device using ioctl
     ioctl(fd, SPI_IOC_WR_MODE, &mode);
     ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
     ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);

     // Dummy read of 0x7F (switches the BMI160 to SPI mode)
     readReg(0x7F, 1);
}

// Read from register
int Accelerometer::readReg(uint8_t reg, uint8_t nbytes) {
    
    // Check if nbytes exceeds MAXBUFSIZE
    if(nbytes > MAXBUFSIZE) {
        std::cerr << "Error: nbytes exceeds MAXBUFSIZE" << std::endl;
        return -1;
    }

    // Prepare the transmit buffer
    uint8_t buf[MAXBUFSIZE + 1] = {0};
    buf[0] = reg | BMI160_READ_BIT; // Set the read bit for the register address

    // Prepare the spi_ioc_transfer structure
    tx[0].tx_buf = (__u64)buf;
    tx[0].rx_buf = (__u64)buf;
    tx[0].len = (__u32)(nbytes + 1); // +1 for the register address
    tx[0].cs_change = 0;
    tx[0].delay_usecs = 0;
    tx[0].speed_hz = SPI_SPEED;
    tx[0].bits_per_word = SPI_BITS_PER_WORD;
    
    // Perform the SPI transfer using ioctl
    if (ioctl(fd, SPI_IOC_MESSAGE(1), &tx) < 0) {
        perror("ioctl()");
        return -1;
    }
    
    // Recived data starts at buf[1]
    for (int i = 0; i < nbytes; ++i) {
        buffer[i] = buf[i + 1];
    }
    return 0;
}

// Write to register
int Accelerometer::writeReg(uint8_t reg, uint8_t data) {
    
    // Prepare the transmit buffer
    uint8_t buf[2] = {0};
    buf[0] = reg & ~BMI160_READ_BIT; // Clear the read bit for the register address
    buf[1] = data; // Data to write

    // Prepare the spi_ioc_transfer structure
    tx[0].tx_buf = (__u64)buf;
    tx[0].rx_buf = (__u64)buf;
    tx[0].len = (__u32)sizeof(buf);
    tx[0].cs_change = 0;
    tx[0].delay_usecs = 0;
    tx[0].speed_hz = SPI_SPEED;
    tx[0].bits_per_word = SPI_BITS_PER_WORD;

    // Perform the SPI transfer using ioctl
    if (ioctl(fd, SPI_IOC_MESSAGE(1), &tx) < 0) {
        perror("ioctl()");
        return -1;
    }
    return 0;
}

//Turn on accelerometer
void Accelerometer::startAccel(void) {
    
    // Initialize the spi_ioc_transfer structure and buffer with zeros
    memset(&tx, 0, sizeof(tx)); // Clear the spi_ioc_transfer structure
    memset(&buffer, 0, sizeof(buffer)); // Clear the buffer

    // Write to the command register to start the accelerometer
    if (writeReg(BMI160_CMD_REG, 0x11) < 0) { // Write to the command register to start the accelerometer
        std::cerr << "Error: Failed to start accelerometer\n";
        return;
    }

    // Give the accelerometer some time to start up
    usleep(100000); // Sleep for 100 milliseconds
}

// Check if accelerometer data is available
bool Accelerometer::isAccelDataAvailable(void) {

    // Read the status register to check if accelerometer data is available
    if (readReg(BMI160_STATUS_REG, 1) < 0) { // Read the status register
        return false; // Return false if there was an error reading the status register
    }
    return (buffer[0] & 0x80) != 0; // Check if the data ready bit is set in the status register
}

// Read accelerometer data (6 bytes)
void Accelerometer::readAccel(void) {
    readReg(BMI160_ACCEL_REG, 6); // Read 6 bytes of accelerometer data starting from the accelerometer register
}

Accelerometer::Accelerometer(std::string path_name)
{
    initSPI(path_name); // Initialize the SPI bus with the given path name
    startAccel(); // Start the accelerometer

    // Debug: the BMI160 chip ID should be 0xd1
   // Check that the BMI160 answers (chip ID 0xd1)
    readReg(BMI160_CHIP_ID_REG, 1);
    if (buffer[0] != 0xd1) {
        std::cerr << "BMI160 not found (chip ID 0x" << std::hex << buffer[0] << std::dec << ")\n";
    }
    
    isActive = true;
}

Accelerometer::~Accelerometer()
{
    isActive = false;
    
    // Close file descriptor
    close(fd);
}

void Accelerometer::accelerometerThread()
{
    char buf[16];
    while (isActive)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        // Check if Accelerometer data is available
        // in while loop. Sleep for 100 
        // microseconds, if not
        while (!isAccelDataAvailable())
        {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }

        // Read acceleration
        readAccel();

        // Convert to doubles (x,y,z)
        double ax = (double)(((int16_t)(buffer[1] << 8 | buffer[0])) / BMI160_ACCEL_SENS);
        double ay = (double)(((int16_t)(buffer[3] << 8 | buffer[2])) / BMI160_ACCEL_SENS);
        double az = (double)(((int16_t)(buffer[5] << 8 | buffer[4])) / BMI160_ACCEL_SENS);
        // Encode data
        std::string data = Message::encodeAccelerometerData(ax, ay, az);

        // Create message & publish
        auto msg = std::make_unique<Message>("accl", data);
        Broker::getInstance().publish(std::move(msg));
    }
}
