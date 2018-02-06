

#ifndef _ENVISION_H
#define _ENVISION_H

// String class
#include "application.h"
#include "math.h"

struct command_subset{
    String       cmd;
    int         bytes;
    String      encoding;
};


struct env_cmd{

    command_subset version_request;
    command_subset logging;
    command_subset unique_name;
    command_subset LF;
    command_subset VLN;

    command_subset rmsLNG;
    command_subset rmsAmp;
    command_subset peakVLN;
    command_subset avgPower;
    command_subset PF;
    command_subset crestFactor;
    command_subset powerOutageCount;
};

class envision
{

    public:
        envision();
        int begin(int baudrate);
        int sendCommand(String cmd);
        uint32_t getResponse(command_subset cmd);
        int getResponse(command_subset cmdName, uint32_t *buffer);
        String getName();
        int currentStatus();

        float readLineFrequency();
        float readRMSLN();
        float readRMSNG();
        float readRMSCurrent();
        float readAVGPower();
        float readPeakLNV();
        float readCrestFactor();
        float readPowerFactor();
        uint16_t readPowerOutageCount();
        // fill MEASUREMNTS structure
        int readMeasurements();
        int averageMeasurements();
        float exponentialMovingAverage(float avg, float input, float windowSize);
        void flushSerial();

        void serialHandler(const char* c);
        void serialHandler(int c);

        void testHandler();

        struct measurements {
            float rmsLNV;
            float rmsLNG;
            float rmsAmp;
            float peakVLN;
            float avgPower;
            float PF;
            float lineFrequency;
            float crestFactor;
            uint16_t powerOutageCount;
            char timestamp[40];
        };

        struct env_headers_t {
            char csv_file_path[25];
            const char* rmsLNV_h = "Line_Neutral_Voltage_RMS";
            const char* rmsLNG_h = "Neutral_EGND_Voltage_RMS";
            const char* rmsAmp_h = "Current_RMS";
            const char* peakVLN_h = "Line_Neutral_Voltage_Peak";
            const char* avgPower_h = "Average_Power";
            const char* PF_h = "Power_Factor";
            const char* lineFrequency_h = "Line_Frequency";
            const char* crestFactor_h = "Crest_Factor";
            const char* powerOutageCount_h = "PowerOutageCount";
        };

        //char serialBuffer[156];
        String serialBuffer;

        bool isConnected = false;
        uint32_t baudRate;
        int MAX_ERROR = 10;
        int errorCount = 0;
        // window average, 5 samples
        float window_avg = 5;

        String unique_name;

        // instintaneous meansurement
        measurements meas;
        // average measurement
        measurements avg_meas;

        env_headers_t csv_headers;
        env_cmd commands;
};

#endif
