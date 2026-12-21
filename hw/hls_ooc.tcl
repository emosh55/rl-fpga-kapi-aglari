# hls4ml klasik ag IP'lerinin kaynak tablosu: Vitis HLS'in urettigi Verilog her ag icin tek basina (out-of-context)
# sentezlenir; LUT / FF / DSP / BRAM / sentez sonrasi WNS ve HLS raporundaki gecikme (cevrim) ile II yazilir.
# Kapi agi tablosuyla (hw/sentez_ooc.tcl) ayni ayarlar: xc7z010clg400-1, 100 MHz, Vivado 2024.1 varsayilan sentez.
# Fark: bu cekirdeklerde AXI-Lite kabugu ve argmax YOK (kapi agi IP'lerinde vardi, yaklasik 100 LUT).
# Once hls_hepsi.bat (Vitis HLS) calismis olmali. Kullanim (PowerShell, C:\fpga\h4 icinde):
#   C:\Xilinx\Vivado\2024.1\bin\vivado.bat -mode batch -nojournal -log hls_ooc.log -source hls_ooc.tcl
# Cikti: hls_kaynak.csv. Her ag icin bir "PORT" satiri da yazilir (AXI-Lite sarmalayicisi icin).
set d [file dirname [file normalize [info script]]]
set part xc7z010clg400-1
set sira [open $d/sira.txt r]
set tags {}
foreach s [split [read $sira] "\n"] {
    if {[llength $s] >= 3} {
        lappend tags [lindex $s 0]
        set proje([lindex $s 0]) [expr {[llength $s] >= 4 ? [lindex $s 3] : "klasik"}]
    }
}
close $sira
puts "HLS OOC: [llength $tags] ag: $tags"
set xdc $d/hls_saat.xdc
set x [open $xdc w]
puts $x {create_clock -period 10.000 -name clk [get_ports ap_clk]}
close $x

proc xml_al {xml etiket} {
    if {[regexp "<$etiket>\\s*(\[^<\]*?)\\s*</$etiket>" $xml -> v]} { return $v }
    return yok
}

set csv [open $d/hls_kaynak.csv w]
puts $csv "etiket,hls_gecikme_cevrim,hls_ii,hls_saat_ns,hls_lut,hls_ff,hls_dsp,lut,ff,dsp,bram,wns_ns,sure_s"
set i 0
foreach t $tags {
    incr i
    set t0 [clock seconds]
    set sol $d/$t/$proje($t)_prj/solution1
    set rap $sol/syn/report/csynth.xml
    set vdir $sol/syn/verilog
    set vs [lsort [glob -nocomplain -directory $vdir *.v]]
    if {![file exists $rap] || [llength $vs] == 0} {
        puts $csv "$t,yok,yok,yok,yok,yok,yok,yok,yok,yok,yok,yok,0"
        flush $csv
        puts "HLS OOC $i/[llength $tags] $t: HLS ciktisi yok, atlandi"
        continue
    }
    set f [open $rap r]; set xml [read $f]; close $f
    set gec [xml_al $xml Worst-caseLatency]
    set ii [xml_al $xml Interval-max]
    set hsaat [xml_al $xml EstimatedClockPeriod]
    set hlut -1; set hff -1; set hdsp -1
    if {[regexp {<AreaEstimates>.*?<Resources>(.*?)</Resources>} $xml -> res]} {
        set hlut [xml_al $res LUT]; set hff [xml_al $res FF]; set hdsp [xml_al $res DSP]
    }
    set eski [pwd]
    cd $vdir
    create_project -in_memory -part $part
    read_verilog $vs
    read_xdc $xdc
    synth_design -top $proje($t) -part $part -mode out_of_context -quiet
    set u [report_utilization -return_string]
    set lut -1; set ff -1; set dsp -1; set bram -1
    regexp {\|\s*Slice LUTs\*?\s*\|\s*(\d+)} $u -> lut
    regexp {\|\s*Slice Registers\s*\|\s*(\d+)} $u -> ff
    regexp {\|\s*DSPs\s*\|\s*(\d+)} $u -> dsp
    regexp {\|\s*Block RAM Tile\s*\|\s*([\d.]+)} $u -> bram
    set p [get_timing_paths -max_paths 1 -nworst 1 -setup]
    set wns [expr {[llength $p] ? [format %.3f [get_property SLACK $p]] : "yok"}]
    array unset gen
    set adlar {}
    foreach q [get_ports] {
        set ad [regsub {\[\d+\]$} $q {}]
        if {![info exists gen($ad)]} { set gen($ad) 0; lappend adlar $ad }
        incr gen($ad)
    }
    set pl {}
    foreach ad $adlar { lappend pl "$ad:$gen($ad)" }
    close_project
    cd $eski
    set s [expr {[clock seconds] - $t0}]
    puts $csv "$t,$gec,$ii,$hsaat,$hlut,$hff,$hdsp,$lut,$ff,$dsp,$bram,$wns,$s"
    flush $csv
    puts "HLS OOC $i/[llength $tags] $t: LUT $lut, FF $ff, DSP $dsp, BRAM $bram, WNS $wns ns, gecikme $gec cevrim, II $ii ($s s)"
    puts "PORT $t: [join $pl { }]"
}
close $csv
puts "HLS OOC BITTI: $d/hls_kaynak.csv"
