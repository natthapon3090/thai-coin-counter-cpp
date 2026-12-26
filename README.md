# ระบบตรวจจับและนับเหรียญไทยอัตโนมัติ (CoinCounterApp)

โปรแกรมบน Windows สำหรับตรวจจับและนับเหรียญ 1, 5 และ 10 บาท จากภาพสดของกล้องสมาร์ตโฟน พัฒนาด้วย C++/CLI และโมเดล YOLO26s-seg (ONNX)

![ผลการตรวจจับ](docs/result.jpg)

## ความสามารถ

- รับภาพสดจากแอป DroidCam (MJPEG ผ่าน HTTP)
- ตรวจจับ จำแนก และนับเหรียญ พร้อมคำนวณยอดเงินรวม
- แสดงกรอบ ชนิดเหรียญ และค่าความมั่นใจ
- บันทึกภาพผลลัพธ์เป็น JPG หรือ PNG
- เหรียญ 2 บาทแสดงกรอบสีเทา แต่ไม่นำไปนับ

## ขั้นตอนประมวลผลภาพ

1. แยกเฟรม JPEG จากสตรีม และถอดรหัสภาพ
2. ปรับขนาดแบบ Letterbox เป็น 640×640
3. สลับ BGR เป็น RGB, ปรับค่าเป็น 0–1 และจัดเรียงแบบ CHW
4. ตรวจจับด้วยโมเดลผ่าน ONNX Runtime (CPU)
5. กรองค่าความมั่นใจ (0.50) ขนาด และสัดส่วนของกรอบ
6. ตัดกรอบซ้อนด้วย Non-Maximum Suppression (IoU 0.50)
7. นับและวาดผล

## สิ่งที่ต้องมี

- Windows 64 บิต
- Visual Studio ที่ติดตั้งชุดเครื่องมือ C++ และ C++/CLI support (โปรเจกต์ตั้งค่า Platform Toolset v145)
- .NET Framework 4.7.2
- NuGet: Microsoft.ML.OnnxRuntime 1.32.0 และ OpenCV 2.4.11 (โปรเจกต์อ้างอิงไว้ แม้โค้ดไม่ได้เรียกใช้)
- สมาร์ตโฟนที่ติดตั้ง DroidCam และอยู่ในเครือข่ายเดียวกับคอมพิวเตอร์

## วิธีติดตั้งและรัน

1. `git clone <ลิงก์ repository>`
2. เปิดโปรเจกต์ใน Visual Studio แล้วสั่ง Restore NuGet Packages
3. ที่ Project Properties > Linker > Additional Library Directories แก้ path ให้ตรงกับโฟลเดอร์ `packages\Microsoft.ML.OnnxRuntime.1.32.0\runtimes\win-x64\native` ในเครื่องของคุณ
4. เลือก `Release | x64` แล้ว Build
5. วาง `best.onnx` ในโฟลเดอร์ที่โปรแกรมทำงาน (โฟลเดอร์เดียวกับไฟล์ .exe เมื่อเปิดจาก .exe โดยตรง หรือโฟลเดอร์โปรเจกต์เมื่อรันจาก Visual Studio)
6. เปิด DroidCam บนมือถือ กรอก `IP:Port` ในโปรแกรม แล้วกด **Start Realtime Detection**

## โครงสร้างไฟล์

| ไฟล์ | หน้าที่ |
| --- | --- |
| `MainForm.*` | หน้าหลักและสรุปยอด |
| `CameraForm.*` | หน้าสแกนและการจัดการเธรด |
| `DetectorForm.*` | หน้าตรวจจับภาพนิ่ง (ยังไม่ได้เรียกจากหน้าหลัก) |
| `CoinEngine.*` | รับสตรีม ประมวลผลภาพ และรันโมเดล |
| `CoinTypes.h` | ข้อมูลกลางและการตั้งค่า |
| `best.onnx` | โมเดลที่ฝึกแล้ว |

## ชุดข้อมูลและสัญญาอนุญาต

- ชุดข้อมูลอ้างอิง: [Thai coin detect](https://universe.roboflow.com/a-r7rfa/thai-coin-detect-ddoje) บน Roboflow Universe, สัญญาอนุญาต [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)
- โมเดลฝึกด้วย [Ultralytics](https://docs.ultralytics.com) ซึ่งใช้สัญญาอนุญาต AGPL-3.0

## ผู้จัดทำ

| ชื่อ | รหัสนักศึกษา | ส่วนที่รับผิดชอบ |
| --- | --- | --- |
| นายวัชรพล วาระเพียง | 6810110321 | MainForm |
| นายดุษฎี คำเงิน | 6810110111 | CameraForm และเธรดสตรีมมิง |
| นายณัฐพนธ แก้วประดับ | 6810110096 | โมเดลและ DetectorForm |
