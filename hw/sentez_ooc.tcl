# Kapi agi IP'lerinin kaynak tablosu: her IP tek basina (out-of-context) sentezlenir, LUT / FF / sentez sonrasi WNS yazilir.
# Kart ve bitstream yok; yalnizca sentez. Dosyalar: bu betigin yanindaki axi_gn_*.vhd (gen/gen_vhdl.py, GHDL ile 1000
# vektorde 0 hata). Parca xc7z010clg400-1, saat 100 MHz (s_axi_aclk), Vivado 2024.1 varsayilan sentez ayarlari.
# Kullanim (PowerShell, C:\fpga\ooc icinde):
#   C:\Xilinx\Vivado\2024.1\bin\vivado.bat -mode batch -nojournal -log ooc.log -source sentez_ooc.tcl
# Cikti: ooc_kaynak.csv (etiket,lut,ff,lutram,wns_ns,sure_s). Yaklasik 15-30 dakika.
set d [file dirname [file normalize [info script]]]
set part xc7z010clg400-1
set tags {}
foreach f [lsort [glob -nocomplain -directory $d axi_gn_*.vhd]] {
    lappend tags [string range [file rootname [file tail $f]] 7 end]
}
if {[llength $tags] == 0} { error "Bulunamadi: $d/axi_gn_*.vhd (ooc.zip'i bu klasore acin)" }
puts "OOC: [llength $tags] IP: $tags"
set xdc $d/ooc_saat.xdc
set x [open $xdc w]
puts $x {create_clock -period 10.000 -name clk [get_ports s_axi_aclk]}
close $x
set csv [open $d/ooc_kaynak.csv w]
puts $csv "etiket,lut,ff,lutram,wns_ns,sure_s"
set i 0
foreach t $tags {
    incr i
    set t0 [clock seconds]
    create_project -in_memory -part $part
    read_vhdl $d/axi_gn_$t.vhd
    read_xdc $xdc
    synth_design -top axi_gn_$t -part $part -mode out_of_context -quiet
    set u [report_utilization -return_string]
    set lut -1; set ff -1; set lutram -1
    regexp {\|\s*Slice LUTs\*?\s*\|\s*(\d+)} $u -> lut
    regexp {\|\s*Slice Registers\s*\|\s*(\d+)} $u -> ff
    regexp {\|\s*LUT as Memory\s*\|\s*(\d+)} $u -> lutram
    set p [get_timing_paths -max_paths 1 -nworst 1 -setup]
    set wns [expr {[llength $p] ? [format %.3f [get_property SLACK $p]] : "yok"}]
    set s [expr {[clock seconds] - $t0}]
    puts $csv "$t,$lut,$ff,$lutram,$wns,$s"
    flush $csv
    puts "OOC $i/[llength $tags] $t: LUT $lut, FF $ff, WNS $wns ns ($s s)"
    close_project
}
close $csv
puts "OOC BITTI: $d/ooc_kaynak.csv"
