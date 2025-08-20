#include "Drone.h"

static const float PI = 3.14159265359f;
static const float TO_DEG = 180.0f / PI;
static const float TO_RAD = PI / 180.0f;
namespace DroneClient {

    // Реализация статического метода GetBytes
    array<Byte>^ Drone::GetBytes(Object^ data)
    {
        int size = Marshal::SizeOf(data);   
        array<Byte>^ arr = gcnew array<Byte>(size);

        IntPtr ptr = IntPtr::Zero;
        try
        {
            ptr = Marshal::AllocHGlobal(size);
            Marshal::StructureToPtr(data, ptr, true);
            Marshal::Copy(ptr, arr, 0, size);
        }
        finally
        {
            Marshal::FreeHGlobal(ptr);
        }
        return arr;
    }

    // Реализация статического метода FromBytes
    Object^ Drone::FromBytes(array<Byte>^ arr, Type^ type)
    {
        Object^ mem = gcnew Object();

        int size = Marshal::SizeOf(type);
        IntPtr ptr = IntPtr::Zero;
        try
        {
            ptr = Marshal::AllocHGlobal(size);
            Marshal::Copy(arr, 0, ptr, size);
            mem = Marshal::PtrToStructure(ptr, type);
        }
        finally
        {
            Marshal::FreeHGlobal(ptr);
        }
        return mem;
    }

    // Реализация приватного метода SendDataMotor4
    array<Byte>^ Drone::SendDataMotor4()
    {

        DroneData::DataMotor4 mot4;

        mot4.Head.Size = Marshal::SizeOf(DroneData::DataMotor4::typeid);
        mot4.Head.Mode = DroneData::DataMode::Response;
        mot4.Head.Type = DroneData::DataType::DataMotor4;
  

        setMotors();

        mot4.UL = MotorUL;
        mot4.UR = MotorUR;
        mot4.DL = MotorDL;
        mot4.DR = MotorDR;

        return GetBytes(mot4);
    }

    array<Byte>^ Drone::RecvDataAcc(array<Byte>^ data)
    {
        DroneData::DataAcc imu = (DroneData::DataAcc)FromBytes(data, DroneData::DataAcc::typeid);

        AccX = imu.Acc.X; AccY = imu.Acc.Y; AccZ = imu.Acc.Z;
        TimeAcc = imu.Time;

        return gcnew array<Byte>(0);
    }

    array<Byte>^ Drone::RecvDataGyr(array<Byte>^ data)
    {
      DroneData::DataGyr imu = (DroneData::DataGyr)FromBytes(data, DroneData::DataGyr::typeid);

      GyrX = imu.Gyr.X; GyrY = imu.Gyr.Y; GyrZ = imu.Gyr.Z;
      prevTimeGyr = TimeGyr;
      TimeGyr = imu.Time;

      //updateData();
      return gcnew array<Byte>(0);
    }

    array<Byte>^ Drone::RecvDataRange(array<Byte>^ data)
    {
      DroneData::DataRange pos = (DroneData::DataRange)FromBytes(data, DroneData::DataRange::typeid);

      LaserRange = pos.LiDAR;
      static float prevTimeRange = TimeRange;
      TimeRange = pos.Time;

      dtRange = TimeRange - prevTimeRange;

      return gcnew array<Byte>(0);
    }

    array<Byte>^ Drone::RecvDataLocal(array<Byte>^ data)
    {
        DroneData::DataLocal pos = (DroneData::DataLocal)FromBytes(data, DroneData::DataLocal::typeid);

        PosX = pos.Local.X; PosY = pos.Local.Y;

        return gcnew array<Byte>(0);
    }

    array<Byte>^ Drone::RecvDataBar(array<Byte>^ data)
    {
        DroneData::DataBar bar = (DroneData::DataBar)FromBytes(data, DroneData::DataBar::typeid);
        Bar = bar.Pressure;

        return gcnew array<Byte>(0);
    }


    array<Byte>^ Drone::ClientRequestResponse(DroneData::DataHead head, array<Byte>^ body)
    {
        array<Byte>^ zero = gcnew array<Byte>(0);

        switch (head.Type)
        {
        case DroneData::DataType::DataAcc:
            if (head.Mode == DroneData::DataMode::Request)
            {
                return zero; // Запрос данных (не реализовано)
            }
            else
            {
                return RecvDataAcc(body); // Пришли данные
            }

        case DroneData::DataType::DataGyr:
          if (head.Mode == DroneData::DataMode::Request)
          {
            return zero; // Запрос данных (не реализовано)
          }
          else
          {
            return RecvDataGyr(body); // Пришли данные
          }

        case DroneData::DataType::DataRange:
            if (head.Mode == DroneData::DataMode::Request)
            {
                return zero; // Запрос данных (не реализовано)
            }
            else
            {
                return RecvDataRange(body); // Пришли данные
            }

        case DroneData::DataType::DataLocal:
          if (head.Mode == DroneData::DataMode::Request)
          {
            return zero; // Запрос данных (не реализовано)
          }
          else
          {
            return RecvDataLocal(body); // Пришли данные
          }

        case DroneData::DataType::DataBar:
            if (head.Mode == DroneData::DataMode::Request)
            {
                return zero; // Запрос данных (не реализовано)
            }
            else
            {
                return RecvDataBar(body); // Пришли данные

            }
        case DroneData::DataType::DataMotor4:
            if (head.Mode == DroneData::DataMode::Request)
            {
                return SendDataMotor4(); // Запрос данных
            }
            else
            {
                return zero; // Пришли данные (не реализовано)
            }
        }

        return zero;
    }


    static float Clamp01(float v)
    {
        if (v < 0.0f) return 0.0f;
        if (v > 1.0f) return 1.0f;
        return v;
    }

    /* ───────────── PD-регулятор и микширование ───────── */
    void Drone::setMotors()
    {
        /* ---------- входные каналы --------------------- */
        array<UInt16>^ ch = joy->Channels;
        float fpow = (ch[2] - 1000) * 0.001f;       // 0…1

        /* ---------- желаемые углы ---------------------- */
        const float maxAngle = 20.0f;
         desPitch = -(ch[1] - 1499) * maxAngle / 500.0f;
         desRoll = (ch[0] - 1499) * maxAngle / 500.0f;

         
        /* ---------- PD-регулятор по горизонтали ----------------------- */
        static float prevErrPitch = 0.0f, prevErrRoll = 0.0f;
        const float errPitch = -(desPitch - pitch);
        const float errRoll = desRoll - roll;

        float dPitch=0, dRoll=0;

        float dt = dtGyr * 0.001f;                // период 10 мс (100 Гц)
        if (!dt) dt = 0.015f;
        if (dt>0.0001f)
        { 
         dPitch = (errPitch - prevErrPitch) / dt;
         dRoll = (errRoll - prevErrRoll) / dt;
        }
        const float Kp = 0.21f;               
        const float Kd = 0.1f;

        const float forcePitch = Kp * errPitch + Kd * dPitch;
         float forceRoll = Kp * errRoll + Kd * dRoll;
        prevErrPitch = errPitch;
        prevErrRoll = errRoll;



        /* ---------- PD-регулятор по вертикали ----------------------- */
        float correctRange = 0.0f;
        const float KpRange = 1.5f;
        const float KdRange = 3.0f;

        TrueRange = LaserRange * tilt;
        if (ch[5] > 1500 && !altHold)
        {
            altHold = true;
            altRef = TrueRange;
        }
        if (ch[5] < 1500)
        {
            altHold = false;
        }

        if (altHold)
        {
            static float prevErr = 0.0f;
            const float dt = 0.02f;                       
            const float err = altRef - TrueRange;
            const float der = (err - prevErr) / dt;        

            correctRange = KpRange * err + KdRange * der;         

            prevErr = err;
        }

        /* ---------- распределение на моторы ------------ */
        fpow += correctRange;
        MotorUL = fpow - forcePitch + forceRoll;
        MotorUR = fpow - forcePitch - forceRoll;
        MotorDL = fpow + forcePitch + forceRoll;
        MotorDR = fpow + forcePitch - forceRoll;




    }




    // Реализация конструктора
    Drone::Drone()
    {
        DroneStreamData = gcnew array<Byte>(DroneStreamCount); // Инициализация массива
        DroneStreamIndex = 0;
        DroneStreamHead.Mode = DroneData::DataMode::None;
        DroneStreamHead.Size = 0;
        DroneStreamHead.Type = DroneData::DataType::None;

        this->joy = gcnew Joypad();

        this->joy->Start("COM7", 115200);
          
    }

    // Реализация метода DataStream
    List<array<Byte>^>^ Drone::DataStream(array<Byte>^ data, int size)
    {
        System::Collections::Generic::List<array<Byte>^>^ ret = gcnew System::Collections::Generic::List<array<Byte>^>();

        if (data == nullptr) return ret; // Последовательность не сформирована

        if (size + DroneStreamIndex > DroneStreamCount) return nullptr; // Ошибка переполнения

        Array::Copy(data, 0, DroneStreamData, DroneStreamIndex, size);
        DroneStreamIndex += size;

        while (true)
        {
            if (DroneStreamHead.Size == 0) // Заголовок еще не получен
            {
                if (DroneStreamIndex < DroneData::DataHead::StrLen) return ret;
                DroneStreamHead = (DroneData::DataHead)FromBytes(DroneStreamData, DroneData::DataHead::typeid);
            }

            if (DroneStreamHead.Size > DroneStreamIndex) break; // Пакет еще не полный

            array<Byte>^ body = gcnew array<Byte>(DroneStreamHead.Size);
            Array::Copy(DroneStreamData, 0, body, 0, DroneStreamHead.Size);

            int shift = DroneStreamHead.Size;

            DroneStreamIndex -= shift;
            Array::Copy(DroneStreamData, shift, DroneStreamData, 0, DroneStreamIndex); // Сдвиг массива

            DroneStreamHead.Size = 0; // Сброс заголовка

            ret->Add(ClientRequestResponse(DroneStreamHead, body));
        }

        return ret;
    }

    //------------------
    void Drone::StartSendLoop(DroneSimulator::NetClient^ client)
    {
        if (_sendThread != nullptr && _sendThread->IsAlive)
            return;

        _runSend = true;
        _sendThread = gcnew System::Threading::Thread(gcnew System::Threading::ParameterizedThreadStart(this, &Drone::SendRequestLoop));
        _sendThread->IsBackground = true;
        _sendThread->Start(client); // передаём NetClient^
    }

    void Drone::StopSendLoop()
    {
        _runSend = false;
        if (_sendThread != nullptr && _sendThread->IsAlive)
            _sendThread->Join();
        _sendThread = nullptr;
    }

    void Drone::SendRequestLoop(Object^ clientObj)
    {
        DroneSimulator::NetClient^ client = dynamic_cast<DroneSimulator::NetClient^>(clientObj);
        if (client == nullptr) return;

        while (_runSend)
        {
            try
            {
                client->Send(SendRequest());
            }
            catch (Exception^ ex)
            {
                System::Diagnostics::Debug::WriteLine("Send error: " + ex->Message);
            }
            System::Threading::Thread::Sleep(1); // ~1 мс
        }
    }

    //------------------



    // Реализация метода SendRequest
    array<Byte>^ Drone::SendRequest()
    {
      DroneData::DataHead^ acc = gcnew DroneData::DataHead();
      acc->Size = DroneData::DataHead::StrLen;
      acc->Mode = DroneData::DataMode::Request;
      acc->Type = DroneData::DataType::DataAcc;

      DroneData::DataHead^ gyr = gcnew DroneData::DataHead();
      gyr->Size = DroneData::DataHead::StrLen;
      gyr->Mode = DroneData::DataMode::Request;
      gyr->Type = DroneData::DataType::DataGyr;

      DroneData::DataHead^ range = gcnew DroneData::DataHead();
      range->Size = DroneData::DataHead::StrLen;
      range->Mode = DroneData::DataMode::Request;
      range->Type = DroneData::DataType::DataRange;

      DroneData::DataHead^ local = gcnew DroneData::DataHead();
      local->Size = DroneData::DataHead::StrLen;
      local->Mode = DroneData::DataMode::Request;
      local->Type = DroneData::DataType::DataLocal;

      DroneData::DataHead^ bar = gcnew DroneData::DataHead();
      bar->Size = DroneData::DataHead::StrLen;
      bar->Mode = DroneData::DataMode::Request;
      bar->Type = DroneData::DataType::DataBar;

      List<array<byte>^>^ list = gcnew List<array<byte>^>();

      list->Add(GetBytes(acc));
      list->Add(GetBytes(gyr));
      list->Add(GetBytes(range));
      list->Add(GetBytes(local));
      list->Add(GetBytes(bar));



      list->Add(SendDataMotor4());

      int count = 0;

      for each(array<byte>^ d in list) count += d->Length;

      array<byte>^ send = gcnew array<byte>(count);

      count = 0;
      for each (array<byte> ^ d in list)
      {
        d->CopyTo(send, count);
        count += d->Length;
      }

      return send;
    }


    void Drone::calcPosition()
    {
        static float k = 0.1f;
        float dt = dtGyr;
        this->posXcalc += this->inX * dt * dt * 0.001f;
        this->posYcalc += this->inY * dt * dt * 0.001f;

        this->posXcalc = k * this->PosX + (1 - k) * this->posXcalc;
        this->posYcalc = k * this->PosY + (1 - k) * this->posYcalc;
    }

    void Drone::calcHeight()
    {
        static float k = 0.1f;
        float dt = dtGyr ;
        this->inHeight += (this->inZ-1.0f) * dt * dt ;
        this->inHeight = k * this->LaserRange + (1 - k) * this->inHeight;
    }

   




    void Drone::StartUpdateLoop()
    {
        if (_updateThread != nullptr && _updateThread->IsAlive)
            return;

        _runUpdate = true;
        _updateThread = gcnew System::Threading::Thread(gcnew System::Threading::ThreadStart(this, &Drone::UpdateLoop));
        _updateThread->IsBackground = true;
        _updateThread->Start();
    }

    void Drone::StopUpdateLoop()
    {
        _runUpdate = false;
        this->pitch = 0.0f;
        this->roll = 0.0f;
        this->yaw = 360.0f;
        cleanOrientation();
        if (_updateThread != nullptr && _updateThread->IsAlive)
            _updateThread->Join();  // дождаться завершения
        _updateThread = nullptr;
    }

    void Drone::UpdateLoop()
    {
        while (_runUpdate)
        {


            updateData();
            System::Threading::Thread::Sleep(1); // 1 мс между обновлениями
        }
    }




    void Drone::updateData()
    {
        
        dtGyr = TimeGyr - prevTimeGyr;
        prevTimeGyr = TimeGyr;

        if (dtGyr > 0.1f)
        {
            Vec3 gyr{ this->GyrX,this->GyrY, -this->GyrZ };
            ORI result = addGyro(gyr, dtGyr*0.001f);

            this->pitch = result.Pitch;
            this->roll = result.Roll;
            this->yaw = result.Yaw;

            this->tilt = result.cosZ;
            this->inX = result.IneX;
            this->inY = result.IneY;
            this->inZ = result.IneZ;

            this->barHeight = computeBarHeight(Bar, 24.0f);

            calcPosition();
            calcHeight();

        }
 


    }
}