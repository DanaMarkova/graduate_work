#pragma once

#include "DroneData.h"
#include <Windows.h>
#include <vcclr.h>
#include "Orientation.h"
#include "joypad.h"
#include "BarometricFilter.h"
#include "NetClient.h"


#using <System.dll>
#using <mscorlib.dll>


using namespace System;
using namespace System::Collections::Generic;
using namespace System::Runtime::InteropServices;

namespace DroneClient {

    public ref class Drone
    {
    public:
        float AccX, AccY, AccZ;
        float GyrX, GyrY, GyrZ;
        float Bar;
        float PosX, PosY;
        float LaserRange;

        unsigned int TimeAcc, TimeGyr, prevTimeGyr;
        float dtGyr;



        float posXcalc=1, posYcalc=1;
        float inX=1, inY=2, inZ=3;



        float MotorUL, MotorUR, MotorDL, MotorDR;

        float pitch, roll, yaw;
        float tilt;

        float TrueRange;
        float desPitch, desRoll, desYaw;




        float barHeight;
        unsigned int TimeRange;
        float dtRange;
        bool altHold = false;
        float altRef;

        float inHeight=0;

        Joypad^ joy;
        static array<Byte>^ GetBytes(Object^ data);
        static Object^ FromBytes(array<Byte>^ arr, Type^ type);

    private:
        array<Byte>^ SendDataMotor4();
        array<Byte>^ RecvDataAcc(array<Byte>^ data);
        array<Byte>^ RecvDataGyr(array<Byte>^ data);
        array<Byte>^ RecvDataRange(array<Byte>^ data);
        array<Byte>^ RecvDataLocal(array<Byte>^ data);
        array<Byte>^ RecvDataBar(array<Byte>^ data);
        array<Byte>^ ClientRequestResponse(DroneData::DataHead head, array<Byte>^ body);

        void setMotors();


        literal int DroneStreamCount = 512;
        array<Byte>^ DroneStreamData;
        int DroneStreamIndex;
        DroneData::DataHead DroneStreamHead;
        System::Threading::Thread^ _updateThread = nullptr;
        bool _runUpdate = false;

        System::Threading::Thread^ _sendThread = nullptr;
        bool _runSend = false;


        void UpdateLoop();
   
        void SendRequestLoop(Object^ clientObj);

    public:
        Drone(); // Конструктор для инициализации

        System::Collections::Generic::List<array<Byte>^>^ DataStream(array<Byte>^ data, int size);
        array<Byte>^ SendRequest();
        void calcPosition();
        void calcHeight();
        void updateData();
        void StartUpdateLoop();
        void StopUpdateLoop();

        void StartSendLoop(DroneSimulator::NetClient^ client);
        void StopSendLoop();




    };
}