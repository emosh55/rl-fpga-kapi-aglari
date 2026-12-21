# Bitstream oncesi guvenlik kontrolu (Arty Z7-10, xc7z010clg400-1)
# Her yeni tasarimda, uygulama (impl_1) bittikten sonra, karta yuklemeden ONCE calistirin.
# Vivado Tcl konsolu:
#   open_run impl_1
#   source -notrace C:/fpga/guvenlik_kontrol.tcl
# Sonda "GUVENLIK: GECTI" gormeden bitstream'i karta yuklemeyin. "DURDUR" cikarsa ciktinin tamamini inceleyin.
# Bu dosyayi kimse yerinde degistirmez; degisiklik commit ile yapilir.

# Baslangicta DURDUR durumunda: betik yarida hata verirse bitstream betikleri reddeder. GECTI yalnizca en sonda.
set ::guv_fail 1
set ::guv_proj ""
set ::guv_n 0
# Hangi proje ve tasarim denetleniyor? Yanlis Vivado penceresinde calistirmayi yakalamak icin.
if {[catch {current_project -quiet} prj] || $prj eq ""} { error "Acik proje yok. Once projeyi acin." }
if {[catch {current_design -quiet} dsn] || $dsn eq ""} {
    puts "Acik tasarim yok, impl_1 aciliyor..."
    open_run impl_1
    set dsn [current_design]
}
set guv_ad [get_property NAME $prj]
puts "Proje: $guv_ad   Klasor: [get_property DIRECTORY $prj]   Tasarim: $dsn"
# Yalnizca-PS taban gucu: d3_ps, 2026-11-16 (1.371 W, Tj 40.8 C). Yeni tasarim bundan en fazla 0.3 W fazla olabilir.
set guv_taban 1.371
proc guv_hata {msg} { incr ::guv_n; puts "HATA: $msg" }

puts "== 1. PL pinlerine giden portlar"
# DDR_* ve FIXED_IO_* portlari PS'nin sabit pinleridir; Vivado onlari kendisi ayarlar.
# Bu projede baska port OLMAMASI beklenir. Varsa her biri pin + LVCMOS33 almali (Arty Z7'de PL bankalari 3,3 V).
set pl_ports {}
foreach p [get_ports -quiet] {
    if {[string match DDR_* $p] || [string match FIXED_IO_* $p]} { continue }
    lappend pl_ports $p
}
puts "PL portu sayisi: [llength $pl_ports]"
foreach p $pl_ports {
    set pin [get_property PACKAGE_PIN $p]
    set ios [get_property IOSTANDARD $p]
    set dir [get_property DIRECTION $p]
    puts "  $p  pin=$pin  iostd=$ios  yon=$dir"
    if {$pin eq ""} { guv_hata "$p icin PACKAGE_PIN yok (Digilent Arty-Z7-10-Master.xdc'den alin)" }
    if {$ios ne "LVCMOS33"} { guv_hata "$p icin IOSTANDARD '$ios' (LVCMOS33 olmali)" }
}

puts "== 2. Pin uyarilari susturulmus mu (NSTD-1 / UCIO-1)"
foreach c {NSTD-1 UCIO-1} {
    set s [get_property SEVERITY [get_drc_checks $c]]
    puts "  $c onem derecesi: $s"
    if {$s ne "Error" && $s ne "Critical Warning"} {
        guv_hata "$c dusurulmus ($s). set_property SEVERITY satirini projeden kaldirin."
    }
}

puts "== 3. DRC (tasarim kurallari)"
report_drc -name guv_drc -file C:/fpga/guv_drc.txt
set v [get_drc_violations -quiet -name guv_drc -filter {SEVERITY == "Error" || SEVERITY == "Critical Warning"}]
puts "  Hata / kritik uyari sayisi: [llength $v]  (ayrinti: C:/fpga/guv_drc.txt)"
foreach x $v { puts "  $x  [get_property DESCRIPTION $x]" }
if {[llength $v] > 0} { guv_hata "DRC'de hata veya kritik uyari var" }

puts "== 4. Zamanlama (yanlis sonuc uretmemek icin)"
set ps [get_timing_paths -quiet -max_paths 1 -nworst 1 -setup]
set ph [get_timing_paths -quiet -max_paths 1 -nworst 1 -hold]
if {[llength $ps] == 0} {
    puts "  Zamanlanan yol yok (yalnizca PS tasariminda normal)"
} else {
    set wns [get_property SLACK $ps]
    set whs [get_property SLACK $ph]
    puts "  WNS (setup) = $wns ns   WHS (hold) = $whs ns"
    if {$wns eq "" || $wns < 0} { guv_hata "Setup zamanlamasi tutmuyor (WNS < 0)" }
    if {$whs ne "" && $whs < 0} { guv_hata "Hold zamanlamasi tutmuyor (WHS < 0)" }
}

puts "== 5. Guc ve sicaklik tahmini"
set pw [report_power -return_string]
set tot "?"; set tj "?"
regexp {Total On-Chip Power \(W\)\s*\|\s*([0-9.]+)} $pw -> tot
regexp {Junction Temperature \(C\)\s*\|\s*([0-9.]+)} $pw -> tj
puts "  Cip gucu = $tot W   Tahmini eklem sicakligi = $tj C"
puts "  Yalnizca-PS taban = $guv_taban W"
if {$tot ne "?" && $tot > $guv_taban + 0.3} { guv_hata "Cip gucu tabandan 0,3 W'tan fazla yuksek ($tot W > [expr {$guv_taban + 0.3}] W)" }
if {$tot eq "?" || $tot > 2.0} { guv_hata "Cip gucu okunamadi ya da 2,0 W'tan fazla (USB beslemesi icin fazla)" }
if {$tj eq "?" || $tj > 70.0} { guv_hata "Tahmini sicaklik okunamadi ya da 70 C'den yuksek" }

puts "=================================================="
set ::guv_fail [expr {$::guv_n > 0}]
if {!$::guv_fail} { set ::guv_proj $guv_ad }
if {$::guv_fail} {
    puts "Proje: $guv_ad"
    puts "GUVENLIK: DURDUR. Karta yuklemeyin, ciktiyi inceleyin."
} else {
    puts "Proje: $guv_ad"
    puts "GUVENLIK: GECTI. Bitstream yazilabilir ve karta yuklenebilir."
}
