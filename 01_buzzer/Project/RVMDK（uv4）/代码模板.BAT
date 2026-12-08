SET PATH=C:\Keil_v5\ARM\ARMCC\Bin;D;C:\WorkBuddy\versions\5.12.3\resources\app.asar.unpacked\cli\vendor\sandbox-center-runtime-kit\shim\safe-bin;C:\Users\fs183\.workbuddy\binaries\node\versions\22.23.4-6;C:\Users\fs183\.workbuddy\binaries\node\versions\.locks;C:\Users\fs183\.workbuddy\binaries\python\versions\3.13.12;C:\Users\fs183\.workbuddy\binaries\node\cli-connector-packages;C:\Users\fs183\.workbuddy\binaries\python\envs\default\Scripts;C:\Users\fs183\.workbuddy\external-packages\pdf-cli;D;C:\WorkBuddy\versions\5.12.3\resources\app.asar.unpacked\cli\vendor\sandbox-center-runtime-kit\shim\safe-bin;D:\WorkBuddy\versions\5.12.3\resources\vendor\PortableGit\mingw64\bin;D:\WorkBuddy\versions\5.12.3\resources\vendor\PortableGit\usr\bin;C:\Users\fs183\bin;D:\WorkBuddy\versions\5.12.3\resources\app.asar.unpacked\cli\vendor\sandbox-center-runtime-kit\shim\safe-bin;C:\Users\fs183\.workbuddy\plugins\cache\workbuddy-builtin\weixinpay\1.11.107\bin;C:\Users\fs183\.workbuddy\binaries\node\versions\22.23.4-6;C:\Users\fs183\.workbuddy\binaries\node\versions\.locks;C:\Users\fs183\.workbuddy\binaries\python\versions\3.13.12;C:\Users\fs183\.workbuddy\binaries\node\cli-connector-packages;C:\Users\fs183\.workbuddy\binaries\python\envs\default\Scripts;C:\Users\fs183\.workbuddy\external-packages\pdf-cli;C:\Users\fs183\.workbuddy\binaries\node\versions\22.23.4-6;C:\Users\fs183\.workbuddy\binaries\node\versions\.locks;D:\python\Scripts\;D:\python\;C:\Windows\system32;C:\Windows;C:\Windows\System32\Wbem;C:\Windows\System32\WindowsPowerShell\v1.0\;C:\Windows\System32\OpenSSH\;C:\Program Files (x86)\NVIDIA Corporation\PhysX\Common;C:\Program Files\dotnet\;C:\Program Files (x86)\XELive\64bit\bin;C:\Program Files\NVIDIA Corporation\NVIDIA App\NvDLISR;C:\Program Files\Git\cmd;C:\Users\fs183\AppData\Local\Microsoft\WindowsApps;D:\Microsoft VS Code\bin;D:\Microsoft VS Code\bin\copilot-shim;C:\msys64\ucrt64\bin;C:\Users\fs183\.workbuddy\binaries\PortableGit\versions\1.3.0\bin;C:\Users\fs183\.workbuddy\binaries\PortableGit\versions\1.3.0\usr\bin
SET ARMCC5_ASMOPT=--diag_suppress=9931
SET ARMCC5_CCOPT=--diag_suppress=9931
SET ARMCC5_LINKOPT=--diag_suppress=9931
SET CPU_TYPE=STM32F103ZE
SET CPU_VENDOR=STMicroelectronics
SET UV2_TARGET=´úÂëÄ£°å
SET CPU_CLOCK=0x00B71B00
"C:\Keil_v5\ARM\ARMCC\Bin\ArmAsm" --Via ".\startup_stm32f10x_hd._ia"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\core_cm3.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\system_stm32f10x.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\misc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\stm32f10x_gpio.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\stm32f10x_rcc.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\beep.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmCC" --Via ".\main.__i"
"C:\Keil_v5\ARM\ARMCC\Bin\ArmLink" --Via ".\iSO-STM32.lnp"
"C:\Keil_v5\ARM\ARMCC\Bin\fromelf.exe" ".\iSO-STM32.axf" --i32combined --output ".\iSO-STM32.hex"
