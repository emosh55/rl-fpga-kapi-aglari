@echo off
rem Otomatik uretildi: gen/hls4ml_paket.py. Her ag icin Vitis HLS C sentezi (csim/cosim yok).
rem Kullanim: C:\fpga\h4 icinde  .\hls_hepsi.bat   Gunluk: <ag>\hls.log
set HLS=C:\Xilinx\Vitis_HLS\2024.1\bin\vitis_hls.bat
if not exist "%HLS%" (echo HATA: %HLS% yok & exit /b 1)
echo [%time%] 1/12 cp_lin4 (8 MAC) basladi
pushd cp_lin4
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist cp_lin4\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] cp_lin4 TAMAM) else (echo [%time%] cp_lin4 HATA: cp_lin4\hls.log)
echo [%time%] 2/12 cp_lin8 (8 MAC) basladi
pushd cp_lin8
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist cp_lin8\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] cp_lin8 TAMAM) else (echo [%time%] cp_lin8 HATA: cp_lin8\hls.log)
echo [%time%] 3/12 ac_lin4 (18 MAC) basladi
pushd ac_lin4
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ac_lin4\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ac_lin4 TAMAM) else (echo [%time%] ac_lin4 HATA: ac_lin4\hls.log)
echo [%time%] 4/12 ac_lin8 (18 MAC) basladi
pushd ac_lin8
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ac_lin8\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ac_lin8 TAMAM) else (echo [%time%] ac_lin8 HATA: ac_lin8\hls.log)
echo [%time%] 5/12 ll_lin4 (32 MAC) basladi
pushd ll_lin4
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ll_lin4\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ll_lin4 TAMAM) else (echo [%time%] ll_lin4 HATA: ll_lin4\hls.log)
echo [%time%] 6/12 ll_lin8 (32 MAC) basladi
pushd ll_lin8
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ll_lin8\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ll_lin8 TAMAM) else (echo [%time%] ll_lin8 HATA: ll_lin8\hls.log)
echo [%time%] 7/12 cp_16 (96 MAC) basladi
pushd cp_16
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist cp_16\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] cp_16 TAMAM) else (echo [%time%] cp_16 HATA: cp_16\hls.log)
echo [%time%] 8/12 ac_16 (144 MAC) basladi
pushd ac_16
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ac_16\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ac_16 TAMAM) else (echo [%time%] ac_16 HATA: ac_16\hls.log)
echo [%time%] 9/12 cp_16x16 (352 MAC) basladi
pushd cp_16x16
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist cp_16x16\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] cp_16x16 TAMAM) else (echo [%time%] cp_16x16 HATA: cp_16x16\hls.log)
echo [%time%] 10/12 ll_32 (384 MAC) basladi
pushd ll_32
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ll_32\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ll_32 TAMAM) else (echo [%time%] ll_32 HATA: ll_32\hls.log)
echo [%time%] 11/12 ac_16x16 (400 MAC) basladi
pushd ac_16x16
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ac_16x16\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ac_16x16 TAMAM) else (echo [%time%] ac_16x16 HATA: ac_16x16\hls.log)
echo [%time%] 12/12 ll_64x64 (4864 MAC) basladi
pushd ll_64x64
call "%HLS%" -f build_prj.tcl > hls.log 2>&1
popd
if exist ll_64x64\klasik_prj\solution1\syn\report\csynth.xml (echo [%time%] ll_64x64 TAMAM) else (echo [%time%] ll_64x64 HATA: ll_64x64\hls.log)
echo HLS BITTI
